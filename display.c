/* File: display.c  */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 14th October 2025 */
/* Descr: Draws to the LED matrix. Shows the countdown, gameplay, drumroll, and result screen */

#include "display.h"
#include "config.h"
#include "ledmat.h"
#include "field.h"
#include "player.h"
#include "font.h"
#include "font5x7_1.h"

static inline char char_for_step(uint8_t step)
{
    switch (step) {
        case 3: return '3';
        case 2: return '2';
        case 1: return '1';
        case 0: return 'G';
        default: return ' ';
    }
}

void display_init(void)
{
    ledmat_init();
}

/* Writes one column */
void display_column(uint8_t pattern, uint8_t col)
{
    if (col < W) {
        ledmat_display_column(pattern, col);
    }
}

/* Turns all columns off (used before sampling inputs to stop ghosting) */
void display_blank_all(void)
{
    for (uint8_t c = 0; c < W; c++) {
        ledmat_display_column(0, c);
    }
}

/* Renders one column for play (tiles and blinking player) */
void display_draw_play_col(uint8_t col, uint32_t ticks, uint32_t blink_ms)
{
    uint8_t pat = field_build_column(col);
    player_t me = player_get();
    if (me.x == col) {
        uint8_t blink = (uint8_t)((ticks / blink_ms) & 1u);
        uint8_t tile_on = field_get(me.x, me.y) ? 1u : 0u;
        uint8_t pix_on  = (uint8_t)(tile_on ^ blink);
        if (pix_on) {
            pat |=  (1u << me.y);
        } else {
            pat &= ~(1u << me.y);
        }
    }
    display_column(pat, col);
}

/* Renders one column for countdown (3, 2, 1, Go) using the 5x7 font. */
void display_draw_countdown_col(uint8_t col, uint8_t step)
{
    char ch = char_for_step(step);

    uint8_t pat = 0;
    if (col < W && font_contains_p(&font5x7_1, ch)) {
        for (uint8_t row = 0; row < H; row++) {
            if (font_pixel_get(&font5x7_1, ch, col, row)) {
                pat |= (1u << row);
            }
        }
    }
    display_column(pat, col);
}

void display_draw_drumroll_col(uint8_t col, uint32_t elapsed_ms, uint32_t blink_ms)
{
    uint8_t on = (uint8_t)((elapsed_ms / blink_ms) & 1u) ? 0x7F : 0x00;
    display_column(on, col);
}

void display_draw_reveal_col(uint8_t col, bool hold_on, bool tie)
{
    if (tie) {
        display_column(field_checkerboard_column(col), col);
    } else {
        display_column(hold_on ? 0x7F : 0x00, col);
    }
}

void display_draw_sync_col(uint8_t col, uint32_t ticks)
{
    const uint8_t row = 3;
    uint8_t stage = (uint8_t)((ticks / SYNC_STEP_MS) % 4u);
    uint8_t pat = 0;
    if (stage == 0) {
        if (col == 0u) { pat = (1u << row); }
    } else if (stage == 1) {
        if (col == 0u || col == 2u) { pat = (1u << row); }
    } else if (stage == 2) {
        if (col == 0u || col == 2u || col == 4u) { pat = (1u << row); }
    } else {
        pat = 0;
    }

    display_column(pat, col);
}
