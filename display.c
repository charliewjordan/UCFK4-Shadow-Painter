/* File: display.c  */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Draws to the LED matrix. Shows the countdown, gameplay, drumroll, and result screen */

#include "display.h"
#include "config.h"
#include "ledmat.h"
#include "field.h"
#include "player.h"

static const uint8_t GLYPH_3[W] = { 0x1E, 0x02, 0x0E, 0x02, 0x1E };
static const uint8_t GLYPH_2[W] = { 0x1E, 0x02, 0x1E, 0x10, 0x1E };
static const uint8_t GLYPH_1[W] = { 0x04, 0x0C, 0x04, 0x04, 0x1E };
static const uint8_t GLYPH_G[W] = { 0x1E, 0x10, 0x16, 0x12, 0x1E };
static inline const uint8_t* glyph_for_char(char c)
{
    switch (c) {
        case '3': return GLYPH_3;
        case '2': return GLYPH_2;
        case '1': return GLYPH_1;
        case 'G': case 'g': return GLYPH_G;
        default: return 0;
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

/* Renders one column for countdown (3, 2, 1, Go by elapsed ms) */
void display_draw_countdown_col(uint8_t col, uint32_t elapsed_ms)
{
    char face = (elapsed_ms < 1000u) ? '3'

              : (elapsed_ms < 2000u) ? '2'
              : (elapsed_ms < 3000u) ? '1' : 'G';
    const uint8_t* g = glyph_for_char(face);
    display_column(g ? g[col] : 0, col);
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
    const uint8_t target_col = 2;
    uint8_t stage = (uint8_t)((ticks / SYNC_STEP_MS) % 4u);

    uint8_t pat = 0;
    if (col == target_col) {
        if (stage == 0) {
            pat = (1u << 5);
        } else if (stage == 1) {
            pat = (1u << 5) | (1u << 3);
        } else if (stage == 2) {
            pat = (1u << 5) | (1u << 3) | (1u << 1);
        } else {
            pat = 0;
        }                  
    }
    display_column(pat, col);
    
}