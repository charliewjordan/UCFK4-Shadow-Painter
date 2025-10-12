/* File: game.c*/
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Runs the game: handles phases (countdown, play and finish), reads inputs, and updates the display each tick */ 

#include "config.h"
#include "system.h"
#include "navswitch.h"
#include "button.h"
#include "display.h"
#include "player.h"
#include "field.h"
#include "irlink.h"
#include <util/delay.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_SYNC, MODE_COUNTDOWN, MODE_PLAY, MODE_DRUMROLL, MODE_REVEAL } mode_t;

/* ~1 ms tick and mode timing */
static volatile uint32_t ticks = 0;
static uint32_t mode_start_ms = 0;
static uint8_t blank_count = 50;
static mode_t mode = MODE_SYNC;

/* Reveal state (winner hold or checkerboard on tie) */
static bool reveal_hold_on = false;
static bool reveal_tie     = false;

/* 6-step frame scheduler for display and input 
    0-4: draw one column per tick  
    5: safety tick: blank all columns, wait blank_count time then read inputs */
static uint8_t phase6 = 0;

static inline uint32_t elapsed(void) { return ticks - mode_start_ms; }

/* Enter 'SYNC': clear field, recenter, reset IR, optionally arrive already "pressed */
static void start_sync(bool already_triggered)
{
    field_clear();
    player_init_center();
    phase6 = 0;
    mode = MODE_SYNC;
    mode_start_ms = ticks;

    irlink_init();
    if (already_triggered) {
        irlink_trigger_start(ticks);
    }
}

/* Switch to 'COUNTDOWN' */
static void start_countdown(void)
{
    phase6 = 0;
    mode = MODE_COUNTDOWN;
    mode_start_ms = ticks;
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

    ticks = 0;
    start_sync(false);  /* Wait in SYNC until either board presses Start*/

    for (;;) {
        _delay_ms(1);
        ticks++;

        /* Steps 0..4: draw one column for current mode */
        if (phase6 < 5) {
            if (mode == MODE_SYNC) {
                display_draw_sync_col(phase6, ticks);               
            } else if (mode == MODE_COUNTDOWN) {
                display_draw_countdown_col(phase6, elapsed());    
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

        /* Step 5: blank, settle, read inputs and IR (prevents faint columns) */
        display_blank_all();
        _delay_us(blank_count);

        navswitch_update();
        button_update();
        irlink_poll();

        if (button_push_event_p(0)) {
            if (mode == MODE_SYNC) {
                irlink_trigger_start(ticks);
            } else if (mode == MODE_REVEAL) {
                start_sync(false);
            }
        }

        if (mode == MODE_SYNC) {
            if (irlink_should_start()) {
                if (!irlink_local_pressed() || irlink_local_delay_done(ticks, START_PRESS_DELAY_MS)) {
                    start_countdown();
                }
            }
        } else if (mode == MODE_COUNTDOWN) {
            if (elapsed() >= COUNTDOWN_MS) start_play();

        } else if (mode == MODE_PLAY) {
            handle_inputs_play();
            if (elapsed() >= GAME_MS) start_drumroll();

        } else if (mode == MODE_DRUMROLL) {
            if (elapsed() >= DRUMROLL_MS) {
                uint8_t on = field_count_on();
                if (on * 2u == TOTAL_TILES) start_reveal(false, true);
                else                         start_reveal((on * 2u > TOTAL_TILES), false);
            }
        }
        phase6 = 0;
    }
}
