/* File: game.c*/
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Descr: Game loop and phases (sync, countdown, play, drumroll, reveal) */

#include "config.h"
#include "system.h"
#include "navswitch.h"
#include "button.h"
#include "display.h"
#include "player.h"
#include "field.h"
#include "irlink.h"
#include "pacer.h"
#include <avr/io.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_SYNC, MODE_COUNTDOWN, MODE_PLAY, MODE_DRUMROLL, MODE_REVEAL } mode_t;

/* ~1 ms tick and mode timing */
static volatile uint32_t ticks = 0;
static uint32_t mode_start_ms = 0;
static mode_t mode = MODE_SYNC;

/* Host flag (host = ON team) */
static bool is_leader = false;

/* Reveal state */
static bool reveal_hold_on = false;
static bool reveal_tie  = false;

/* Drumroll staging */
static bool result_ready = false;
static char result_code  = 0;

/* 6-step frame scheduler: 0..4 draw columns, 5 = inputs/IR */
static uint8_t phase6 = 0;

/* Countdown state */
static uint8_t  cstep          = 255;  /* 3,2,1,0 (0='G'); 255 unset */
static uint32_t cstep_t0       = 0;    /* 1 Hz step timer */
static uint32_t cstep_repeat_t0= 0;    /* host rebroadcast timer */


/* ----- Blue LED heartbeat on PC2 (only during MODE_PLAY) ----- */
#define BLUE_LED_DDR   DDRC
#define BLUE_LED_PORT  PORTC
#define BLUE_LED_BIT   PC2

#define LED_PERIOD_SLOW_MS  400u
#define LED_PERIOD_FAST_MS   80u

static bool     led_on = false;
static uint32_t led_t0 = 0;

static inline bool ms_since(uint32_t t0, uint32_t ms) { return (ticks - t0) >= ms; }


static inline uint16_t led_period_for_remaining(uint32_t remaining_ms)
{
    if (remaining_ms > GAME_MS) remaining_ms = GAME_MS;
    uint32_t num = (uint32_t)(LED_PERIOD_SLOW_MS - LED_PERIOD_FAST_MS) * remaining_ms;
    uint16_t period = (uint16_t)(LED_PERIOD_FAST_MS + (num / GAME_MS));
    if (period < LED_PERIOD_FAST_MS) period = LED_PERIOD_FAST_MS;
    if (period > LED_PERIOD_SLOW_MS) period = LED_PERIOD_SLOW_MS;
    return period;
}

static inline void blue_init(void)
{
    BLUE_LED_DDR  |=  _BV(BLUE_LED_BIT);
    BLUE_LED_PORT &= ~_BV(BLUE_LED_BIT);
}
static inline void blue_on(void)  { BLUE_LED_PORT |=  _BV(BLUE_LED_BIT); }
static inline void blue_off(void) { BLUE_LED_PORT &= ~_BV(BLUE_LED_BIT); }
static inline void led_off_reset(void) { blue_off(); led_on = false; led_t0 = ticks; }
static inline void led_play_heartbeat(void)
{
    uint32_t elapsed_ms   = ticks - mode_start_ms;
    uint32_t remaining_ms = (elapsed_ms < GAME_MS) ? (GAME_MS - elapsed_ms) : 0u;
    uint16_t period_ms    = led_period_for_remaining(remaining_ms);

    if (ms_since(led_t0, period_ms)) {
        led_t0 = ticks;
        led_on = !led_on;
        if (led_on) blue_on(); else blue_off();
    }
}

static inline void start_sync(bool already_triggered)
{
    field_clear();
    player_init_center();
    phase6 = 0;
    mode = MODE_SYNC;
    mode_start_ms = ticks;

    irlink_init();
    is_leader = false;
    led_off_reset();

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
    led_off_reset();
}


static inline void start_play(void)
{
    phase6 = 0;
    mode = MODE_PLAY;
    mode_start_ms = ticks;

    /* Host paints ON on blank field; Guest paints OFF on a red field */
    if (is_leader) {
        field_clear();
        player_set_paint_on(true);
    } else {
        field_fill(true);
        player_set_paint_on(false);
    }
    
}

/* Enter DRUMROLL */
static inline void start_drumroll(void)
{
    phase6 = 0;
    mode = MODE_DRUMROLL;
    mode_start_ms = ticks;
    result_ready = false;
    result_code = 0;
    led_off_reset();
}

/* Enter REVEAL */
static inline void start_reveal(bool on, bool tie)
{
    phase6 = 0;
    mode = MODE_REVEAL;
    reveal_hold_on = on;
    reveal_tie = tie;
    led_off_reset();
}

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

/* One-step movement per press */
static void handle_inputs_play_move(void)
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

/* Centre press: mirror-paint on the peer board */
static void handle_inputs_play_mirror_paint(void)
{
    if (navswitch_push_event_p(NAVSWITCH_PUSH)) {
        player_t me = player_get();
        uint8_t rx = me.x; /* mirror across long edge (x flips) */
        uint8_t ry = (uint8_t)(H - 1u - me.y);
        uint8_t on = player_paint_on_p() ? 1u : 0u;
        irlink_send_paint(rx, ry, on);
    }
}

/* Draw one column for the current mode */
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
    pacer_init(1000);   /* 1 kHz main loop */
    blue_init();
    led_off_reset();

    ticks = 0;
    start_sync(false);

    uint8_t leader_on_cached = 0;

    for (;;) {
        pacer_wait();
        ticks++;

        /* Draw 5 columns over 5 ticks, then do inputs/IR on the 6th */
        if (phase6 < 5) {
            draw_column_for_mode(phase6);
            phase6++;
            continue;
        }

        /* Safety tick: blank, then update inputs and IR */
        display_blank_all();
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

        if (mode == MODE_SYNC) {
            if (is_leader) {
                /* Host: wait until either board signalled start, then push '3' */
                if (irlink_should_start()) {
                    cstep = 3;
                    cstep_t0 = ticks;
                    cstep_repeat_t0 = ticks;
                    irlink_send_cstep(3);
                    start_countdown();
                }
            } else {
                /* Guest: accept step immediately (even if 'S' wasn't seen) */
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
                /* Re-broadcast current step to pull guest out of SYNC */
                if (ms_since(cstep_repeat_t0, COUNTDOWN_RESEND_MS)) {
                    cstep_repeat_t0 = ticks;
                    irlink_send_cstep(cstep);
                }
                /* Step every second; on Go send PLAY */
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
            handle_inputs_play_move();
            handle_inputs_play_mirror_paint();
            led_play_heartbeat();

            /* Apply any mirror-paint from peer */
            uint8_t x, y;
            bool on;
            while (irlink_recv_paint_p(&x, &y, &on)) {
                if (x < W && y < H) {
                    field_set(x, y, on ? 1 : 0);
                }
            }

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
            /* Compute/receive result, then hold the drumroll visuals for DRUMROLL_MS */
            if (is_leader) {
                if (!result_ready) {
                    uint8_t guest_on;
                    if (irlink_recv_countval_p(&guest_on)) {
                        uint16_t total_on   = (uint16_t)leader_on_cached + guest_on;
                        uint16_t both_tiles = (uint16_t)(2 * TOTAL_TILES);
                        result_code = (total_on * 2u == both_tiles) ? 'T'
                                   : (total_on * 2u  > both_tiles) ? 'R' : 'O';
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