/* File: display.c  */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 16th October 2025 */
/* Descr: Draws to the LED matrix. Shows the countdown, gameplay, drumroll, and result screen */

#include "display.h"
#include "config.h"
#include "ledmat.h"
#include "field.h"
#include "player.h"
#include "font.h"
#include "font5x7_1.h"

static const font_t* FONT = &font5x7_1;

#define SYNC_ROW  3
#define SYNC_COL0 0u
#define SYNC_COL1 2u
#define SYNC_COL2 4u

/* Map a countdown step to the font character */
static inline char char_for_step(uint8_t step)
{
    switch (step) {
        case 3: {
            return '3';            
        }
        case 2: {
            return '2';           
        }
        case 1: {
            return '1';
        }
        case 0: {
            return 'G';
        }
        
        default: {
            return ' ';
        }
    }
}

/* Builds a column bitmap for a font char for each column */
static inline uint8_t font_column(char ch, uint8_t col)
{
    uint8_t pat = 0;
    if (col < W && font_contains_p(FONT, ch)) {
        for (uint8_t row = 0; row < H; row++) {
            if (font_pixel_get(FONT, ch, col, row)) {
                pat |= (1u << row);
            }
        }
    }
    return pat;
}

void display_init(void)
{
    ledmat_init();
}

void display_column(uint8_t pattern, uint8_t col)
{
    if (col < W) {
        ledmat_display_column(pattern, col);
    }
}

void display_blank_all(void)
{
    for (uint8_t c = 0; c < W; c++) {
        ledmat_display_column(0, c);
    }
}

/* Combine the field column with player  */
void display_draw_play_col(uint8_t col, uint32_t ticks, uint32_t blink_ms)
{
    uint8_t pat = field_build_column(col);
    player_t me = player_get();

    /* Blink the player pixel by XORing with the underlying tile state */
    if (me.x == col) {
        uint8_t blink = (uint8_t)((ticks / blink_ms) & 1u);
        uint8_t tile_on = field_get(me.x, me.y) ? 1u : 0u;
        uint8_t pix_on  = (uint8_t)(tile_on ^ blink);

        if (pix_on) { pat |=  (1u << me.y); }
        else        { pat &= ~(1u << me.y); }
    }

    display_column(pat, col);
}

void display_draw_countdown_col(uint8_t col, uint8_t step)
{
    display_column(font_column(char_for_step(step), col), col);
}

void display_draw_drumroll_col(uint8_t col, uint32_t elapsed_ms, uint32_t blink_ms)
{
    uint8_t on = (uint8_t)((elapsed_ms / blink_ms) & 1u) ? 0x7F : 0x00;
    display_column(on, col);
}

void display_draw_reveal_col(uint8_t col, bool hold_on, bool tie)
{
    display_column(tie ? field_checkerboard_column(col) : (hold_on ? 0x7F : 0x00), col);
}

/* Elipses progress indicator in the centre row */
void display_draw_sync_col(uint8_t col, uint32_t ticks)
{
    uint8_t stage = (uint8_t)((ticks / SYNC_STEP_MS) % 4u);
    uint8_t pat = 0;

    if (stage == 0) {
        if (col == SYNC_COL0) { 
            pat = (1u << SYNC_ROW); 
        }
    } else if (stage == 1) {
        if (col == SYNC_COL0 || col == SYNC_COL1) { 
            pat = (1u << SYNC_ROW); 
        }
    } else if (stage == 2) {
        if (col == SYNC_COL0 || col == SYNC_COL1 || col == SYNC_COL2) { 
            pat = (1u << SYNC_ROW); 
        }
    } else {
        pat = 0;
    }
    display_column(pat, col);
}
