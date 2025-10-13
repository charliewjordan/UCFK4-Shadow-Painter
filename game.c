/* File: game.c*/
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 14th October 2025 */
/* Descr: Runs the game: handles phases (sync, countdown, play and finish), reads inputs, and updates the display each tick */ 

#include "config.h"
#include "system.h"
#include "navswitch.h"
#include "button.h"
#include "display.h"
#include "player.h"
#include "field.h"
#include "irlink.h"
#include "pacer.h"
#include <util/delay.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_SYNC, MODE_COUNTDOWN, MODE_PLAY, MODE_DRUMROLL, MODE_REVEAL } mode_t;

/* ~1 ms tick and mode timing */
static volatile uint32_t ticks = 0;
static uint32_t mode_start_ms = 0;
static mode_t mode = MODE_SYNC;

/* Controlls whoi is hosting the game */
static bool is_leader = false;

/* Reveal state (winner hold or checkerboard on tie) */
static bool reveal_hold_on = false;
static bool reveal_tie  = false;

/* Result staging during drumroll */
static bool result_ready = false;    /* we have final result */
static char result_code  = 0;        /* 'R','O','T' */

/* 6-step frame scheduler for display and input 
    0-4: draw one column per tick  
    5: safety tick: blank all columns, wait blank_count time then read inputs */
static uint8_t phase6 = 0;

/* Countdown state, step(3,2,1,0), where 0 = 'G'. 255 = “unset” */
static uint8_t  cstep          = 255;
static uint32_t cstep_t0       = 0;   /* 1 Hz step timer */
static uint32_t cstep_repeat_t0= 0;   /* 100 ms re-broadcast timer */

static inline uint32_t elapsed(void) 
{ 
    return ticks - mode_start_ms; 
}

/* Enter 'SYNC': clear field, recenter, reset IR, optionally arrive already "pressed" */
static void start_sync(bool already_triggered)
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

/* Switch to 'COUNTDOWN' */
static void start_countdown(void)
{
    phase6 = 0;
    mode = MODE_COUNTDOWN;
    mode_start_ms = ticks;
    cstep_repeat_t0 = ticks;      /* arm immediate 100 ms resend schedule */
}

/* Switch to 'PLAY' */
static void start_play(void)
{
    phase6 = 0;
    mode = MODE_PLAY;
    mode_start_ms = ticks;
}

/* Switch to 'DRUMROLL' */
static void start_drumroll(void)
{
    phase6 = 0;
    mode = MODE_DRUMROLL;
    mode_start_ms = ticks;
    result_ready = false;
    result_code = 0;
}

/* Switch to 'REVEAL' */
static void start_reveal(bool on, bool tie)
{
    phase6 = 0;
    mode = MODE_REVEAL;
    reveal_hold_on = on;
    reveal_tie = tie;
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

int main(void)
{
    system_init();
    navswitch_init();
    button_init();
    display_init();
    irlink_init();

    /* Drive the main loop at 1 kHz so ticks roughly = milliseconds */
    pacer_init(1000);

    ticks = 0;
    start_sync(false);

    /* Hosts local ON-count cached while waiting for guest’s count */
    uint8_t leader_on_cached = 0;

    for (;;) {
        pacer_wait();
        ticks++;

        /* Steps 0..4: draw one column for current mode */
        if (phase6 < 5) {
            if (mode == MODE_SYNC) {
                display_draw_sync_col(phase6, ticks);
            } else if (mode == MODE_COUNTDOWN) {
                display_draw_countdown_col(phase6, (cstep <= 3u) ? cstep : 3u);
            } else if (mode == MODE_PLAY) {
                display_draw_play_col(phase6, ticks, BLINK_MS);
            } else if (mode == MODE_DRUMROLL) {
                display_draw_drumroll_col(phase6, elapsed(), DRUM_BLINK_MS);
            } else {
                display_draw_reveal_col(phase6, reveal_hold_on, reveal_tie);
            }
            phase6++;
            continue;
        }

        display_blank_all();
        _delay_us(50);

        navswitch_update();
        button_update();
        irlink_poll();

        /* Start button allowed only in SYNC and REVEAL */
        if (button_push_event_p(0)) {
            if (mode == MODE_SYNC) {
                irlink_trigger_start();
                is_leader = true;
            } else if (mode == MODE_REVEAL) {
                start_sync(false);
            }
        }

        /* Leader/follower coordination */
        if (mode == MODE_SYNC) {
            if (is_leader) {
                /* Host waits for start, then pushes step '3' */
                if (irlink_should_start()) {
                    cstep = 3;
                    cstep_t0 = ticks;
                    cstep_repeat_t0 = ticks;
                    irlink_send_cstep(3);
                    start_countdown();
                }
            } else {
                /* Guest: accept 'D'<step> immediately, even if no 'S' was seen. */
                uint8_t s;
                if (irlink_recv_cstep_p(&s)) {
                    cstep = s;
                    cstep_t0 = ticks;
                    cstep_repeat_t0 = ticks;    /* not used by guest but keep consistent */
                    start_countdown();
                }
            }

        } else if (mode == MODE_COUNTDOWN) {
            if (is_leader) {
                /* Re-broadcast current step every 100 ms to pull guest out of SYNC reliably */
                if ((ticks - cstep_repeat_t0) >= 100u) {
                    cstep_repeat_t0 = ticks;
                    irlink_send_cstep(cstep);
                }

                /* Every 1000 ms: step down; after Go, send 'P' and start PLAY */
                if ((ticks - cstep_t0) >= 1000u) {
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
                /* Follower advances only on IR messages */
                uint8_t s;
                if (irlink_recv_cstep_p(&s)) {
                    cstep = s;
                    cstep_t0 = ticks;
                    /* no local resend on guest */
                }
                if (irlink_recv_play_p()) {
                    start_play();
                }
            }
        } else if (mode == MODE_PLAY) {
            handle_inputs_play();

            if (is_leader) {
                if (elapsed() >= GAME_MS) {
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
            /* Compute/receive result, but remain in drumroll until DRUMROLL_MS elapses */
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

            /* Hold drumroll visuals for DRUMROLL_MS from entry, then reveal */
            if (result_ready && elapsed() >= DRUMROLL_MS) {
                if (result_code == 'T') {
                    start_reveal(false, true);
                } else if (result_code == 'R') {
                    start_reveal(true, false);
                } else {
                    start_reveal(false, false);
                }
            }
        }

        phase6 = 0;
    }
}
