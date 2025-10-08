#include "config.h"
#include "system.h"
#include "navswitch.h"
#include "button.h"
#include "display.h"
#include "player.h"
#include "field.h"

#include <util/delay.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum { MODE_COUNTDOWN, MODE_PLAY, MODE_DRUMROLL, MODE_REVEAL } mode_t;

static volatile uint32_t ticks = 0;
static uint32_t mode_start_ms = 0;
static mode_t   mode = MODE_COUNTDOWN;

static bool reveal_hold_on = false;
static bool reveal_tie     = false;

/*0-4: draw col c; 5: blank+settle+read (prevents navswitch ghosting)*/
static uint8_t phase6 = 0;

static inline uint32_t elapsed(void) { return ticks - mode_start_ms; }

static void start_countdown(void)
{
    field_init_blank();
    player_init_center();
    phase6 = 0;
    mode = MODE_COUNTDOWN;
    mode_start_ms = ticks;
}

static void start_play(void)     { phase6 = 0; mode = MODE_PLAY;     mode_start_ms = ticks; }
static void start_drumroll(void) { phase6 = 0; mode = MODE_DRUMROLL; mode_start_ms = ticks; }
static void start_reveal(bool on, bool tie)
{
    phase6 = 0; mode = MODE_REVEAL; reveal_hold_on = on; reveal_tie = tie;
}

/*Edge-triggered navswitch to stop excesivly rapid movement*/
static void handle_inputs_play(void)
{
    /* player 1 Funkit */
    if (navswitch_push_event_p(NAVSWITCH_NORTH)) player_claim_and_move0(0, 0, -1);
    if (navswitch_push_event_p(NAVSWITCH_SOUTH)) player_claim_and_move(0, 0, +1);
    if (navswitch_push_event_p(NAVSWITCH_WEST))  player_claim_and_move(0, -1, 0);
    if (navswitch_push_event_p(NAVSWITCH_EAST))  player_claim_and_move(0, +1, 0);

    /* player 2 Funkit */
    if (navswitch2_push_event_p(NAVSWITCH_NORTH)) player_claim_and_move0(1, 0, -1);
    if (navswitch2_push_event_p(NAVSWITCH_SOUTH)) player_claim_and_move(1, 0, +1);
    if (navswitch2_push_event_p(NAVSWITCH_WEST))  player_claim_and_move(1, -1, 0);
    if (navswitch2_push_event_p(NAVSWITCH_EAST))  player_claim_and_move(1, +1, 0);
}

int main(void)
{
    system_init();
    navswitch_init(); //Funkit 1
    navswitch2_init(); //Funkit 2
    button_init();
    display_init();

    ticks = 0;
    start_countdown();

    for (;;) {
        _delay_ms(1);
        ticks++;
            /* Render exactly one column per tick. */
        if (phase6 < 5) {
            if (mode == MODE_PLAY)           display_draw_play_col(phase6, ticks, BLINK_MS);
            else if (mode == MODE_COUNTDOWN) display_draw_countdown_col(phase6, elapsed());
            else if (mode == MODE_DRUMROLL)  display_draw_drumroll_col(phase6, elapsed(), DRUM_BLINK_MS);
            else                             display_draw_reveal_col(phase6, reveal_hold_on, reveal_tie);
            phase6++;
            continue;
        }

        /* Ghost-free input sampling window. */
        display_blank_all();
        _delay_us(50);

        navswitch_update();
        navswitch2_update();
        button_update();
        
        if (mode == MODE_REVEAL) {
            if (button_push_event_p(0) && button_push_event_p(1)) {
                start_countdown();
                continue;
            }
        }


        if (mode == MODE_COUNTDOWN) {
            if (elapsed() >= COUNTDOWN_MS) start_play();
        } else if (mode == MODE_PLAY) {
            handle_inputs_play();
            if (elapsed() >= GAME_MS) start_drumroll();
        } else if (mode == MODE_DRUMROLL) {
            if (elapsed() >= DRUMROLL_MS) {
                uint8_t p1 = field_count_player(1);
                uint8_t p2 = field_count_player(2);

                if (p1 == p2) {
                    start_reveal(false, true); //tie
                } else if (p1 > p2) {
                    start_reveal(true, false); // Player 1 wins
                } else {
                    start_reveal(false, false); // Player 2 wins 
                }
        
            }
        } /* MODE_REVEAL: wait for button */

        phase6 = 0;
    }
}

