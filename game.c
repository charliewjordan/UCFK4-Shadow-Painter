/* File: game.c*/
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 14th October 2025 */
/* Descr: Runs the game: phases (sync, countdown, play, finish), inputs, and display update */

#include "config.h"
#include "system.h"
#include "navswitch.h"
#include "button.h"
#include "display.h"
#include "player.h"
#include "field.h"
#include "irlink.h"
#include "pacer.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_SYNC, MODE_COUNTDOWN, MODE_PLAY, MODE_DRUMROLL, MODE_REVEAL } mode_t;

/* 1 ms tick and mode timing */
static volatile uint32_t ticks = 0;
static uint32_t mode_start_ms = 0;
static mode_t mode = MODE_SYNC;

/* Host flag */
static bool is_leader = false;

/* Reveal state */
static bool reveal_hold_on = false;
static bool reveal_tie  = false;

/* Drumroll staging: result kept here, reveal afterwards */
static bool result_ready = false;
static char result_code  = 0;

/* 6-step frame scheduler for display and input 
    0-4: draw one column per tick  
    5: safety tick: blank all columns, wait blank_count time then read inputs */
static uint8_t phase6 = 0;

/* Countdown state: steps (255 is unset) */
static uint8_t  cstep          = 255;
static uint32_t cstep_t0       = 0;
static uint32_t cstep_repeat_t0= 0;   /* resend window */

/* Return true when at least ms have elapsed since t0. */
static inline bool ms_since(uint32_t t0, uint32_t ms)
{
    return (ticks - t0) >= ms;
}

/* Enter SYNC: clear board, centre player, reset IR, optionally pre-trigger host */
static inline void start_sync(bool already_triggered)
{
    field_clear();
    player_init_center();
    phase6 = 0;
    mode = MODE_SYNC;
    mode_start_ms = ticks;

    irlink_init();
    is_leader = false;

    cstep = 255;
    cstep_t0 = 0;
    cstep_repeat_t0 = 0;

    if (already_triggered) {
        irlink_trigger_start();
        is_leader = true;
    }
}

/* Enter COUNTDOWN */
static inline void start_countdown(void)
{
    phase6 = 0;
    mode = MODE_COUNTDOWN;
    mode_start_ms = ticks;
    cstep_repeat_t0 = ticks;
}

/* Enter PLAY */
static inline void start_play(void)
{
    phase6 = 0;
    mode = MODE_PLAY;
    mode_start_ms = ticks;
}

/* Enter DRUMROLL */
static inline void start_drumroll(void)
{
    phase6 = 0;
    mode = MODE_DRUMROLL;
    mode_start_ms = ticks;
    result_ready = false;
    result_code = 0;
}

/* Enter REVEAL */
static inline void start_reveal(bool on, bool tie)
{
    phase6 = 0;
    mode = MODE_REVEAL;
    reveal_hold_on = on;
    reveal_tie = tie;
}

/* Map result code to reveal screen. */
static inline void reveal_from_code(char code)
{
    if (code == 'T') {
        start_reveal(false, true);
    } else if (code == 'R') {
        start_reveal(true, false);
    } else {
        start_reveal(false, false);
    }
}

/* Applies one step per press movement, no rapid movement by holding down direction */
static void handle_inputs_play(void)
{   
    if (navswitch_push_event_p(NAVSWITCH_NORTH)) {
        player_claim_and_move(0, -1);
    }
    if (navswitch_push_event_p(NAVSWITCH_SOUTH)) {
        player_claim_and_move(0, +1);
    }
    if (navswitch_push_event_p(NAVSWITCH_WEST)) {
        player_claim_and_move(-1, 0);
    }  
    if (navswitch_push_event_p(NAVSWITCH_EAST)) {
        player_claim_and_move(+1, 0);
    }
}

/* Draw one column for the current mode. */
static inline void draw_column_for_mode(uint8_t col)
{
    switch (mode) {
        case MODE_SYNC:      display_draw_sync_col(col, ticks); break;
        case MODE_COUNTDOWN: display_draw_countdown_col(col, (cstep <= 3u) ? cstep : 3u); break;
        case MODE_PLAY:      display_draw_play_col(col, ticks, BLINK_MS); break;
        case MODE_DRUMROLL:  display_draw_drumroll_col(col, ticks - mode_start_ms, DRUM_BLINK_MS); break;
        case MODE_REVEAL:    display_draw_reveal_col(col, reveal_hold_on, reveal_tie); break;
    }
}

int main(void)
{
    system_init();
    navswitch_init();
    button_init();
    display_init();
    irlink_init();

    /* 1 kHz main loop pacing */
    pacer_init(1000);

    ticks = 0;
    start_sync(false);

    /* Hosts ON-count cached while waiting for guest */
    uint8_t leader_on_cached = 0;

    for (;;) {
        pacer_wait();
        ticks++;

        /* Draw one column per tick. */
        if (phase6 < 5) {
            draw_column_for_mode(phase6);
            phase6++;
            continue;
        }

        /* Safety tick: blank, update inputs, service IR. */
        display_blank_all();
        navswitch_update();
        button_update();
        irlink_poll();

        /* Start button allowed only in SYNC and REVEAL. */
        if (button_push_event_p(0)) {
            if (mode == MODE_SYNC) {
                irlink_trigger_start();
                is_leader = true;
            } else if (mode == MODE_REVEAL) {
                start_sync(false);
            }
        }

        if (mode == MODE_SYNC) {
            if (is_leader) {
                /* Host: waits for either-press, then pushes 3. */
                if (irlink_should_start()) {
                    cstep = 3;
                    cstep_t0 = ticks;
                    cstep_repeat_t0 = ticks;
                    irlink_send_cstep(3);
                    start_countdown();
                }
            } else {
                /* Guest: accepts D and its step  */
                uint8_t s;
                if (irlink_recv_cstep_p(&s)) {
                    cstep = s;
                    cstep_t0 = ticks;
                    cstep_repeat_t0 = ticks;
                    start_countdown();
                }
            }

        } else if (mode == MODE_COUNTDOWN) {
            if (is_leader) {
                /* Re-broadcast current step periodically to pull guest out of SYNC */
                if (ms_since(cstep_repeat_t0, COUNTDOWN_RESEND_MS)) {
                    cstep_repeat_t0 = ticks;
                    irlink_send_cstep(cstep);
                }
                /* Step every second on Go send PLAY */
                if (ms_since(cstep_t0, 1000u)) {
                    cstep_t0 = ticks;
                    if (cstep > 0) {
                        cstep--;
                        irlink_send_cstep(cstep);
                    } else {
                        irlink_send_play();
                        start_play();
                    }
                }
            } else {
                uint8_t s;
                if (irlink_recv_cstep_p(&s)) {
                    cstep = s;
                    cstep_t0 = ticks;
                }
                if (irlink_recv_play_p()) {
                    start_play();
                }
            }

        } else if (mode == MODE_PLAY) {
            handle_inputs_play();

            if (is_leader) {
                if (ms_since(mode_start_ms, GAME_MS)) {
                    leader_on_cached = field_count_on();
                    irlink_send_endreq();
                    start_drumroll();
                }
            } else {
                if (irlink_recv_endreq_p()) {
                    uint8_t guest_on = field_count_on();
                    irlink_send_countval(guest_on);
                    start_drumroll();
                }
            }

        } else if (mode == MODE_DRUMROLL) {
            /* Compute/receive result, then hold drumroll visuals until timeout. */
            if (is_leader) {
                if (!result_ready) {
                    uint8_t guest_on;
                    if (irlink_recv_countval_p(&guest_on)) {
                        uint16_t total_on   = (uint16_t)leader_on_cached + guest_on;
                        uint16_t both_tiles = (uint16_t)(2 * TOTAL_TILES);
                        if (total_on * 2u == both_tiles) { 
                            result_code = 'T'; 
                        } else if (total_on * 2u > both_tiles) { 
                            result_code = 'R'; 
                        } else { 
                            result_code = 'O'; 
                        }
                        result_ready = true;
                        irlink_send_end(result_code);
                    }
                }
            } else {
                if (!result_ready) {
                    char res;
                    if (irlink_recv_end_p(&res)) {
                        result_code = res;
                        result_ready = true;
                    }
                }
            }

            if (result_ready && ms_since(mode_start_ms, DRUMROLL_MS)) {
                reveal_from_code(result_code);
            }
        }

        phase6 = 0;
    }
}
