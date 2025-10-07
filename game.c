#ifndef F_CPU
#define F_CPU 8000000UL
#endif
#include <util/delay.h>

#include "system.h"
#include "navswitch.h"
#include "button.h"
#include "ledmat.h"

#include <stdint.h>
#include <stdbool.h>

#define BLINK_MS        120u
#define COUNTDOWN_MS   4000u

#define W 5u
#define H 7u

typedef enum { MODE_COUNTDOWN, MODE_PLAY } mode_t;

static uint8_t field[W][H];
static uint8_t px = 2;
static uint8_t py = 3;
static uint32_t ticks = 0;
static uint32_t mode_start_ms = 0;
static mode_t mode = MODE_COUNTDOWN;

/* Frame scheduler:
   0..4 = draw column c
   5    = BLANK ALL + settle + read inputs */
static uint8_t phase6 = 0;

static const uint8_t GLYPH_3[5] = { 0x1E, 0x02, 0x0E, 0x02, 0x1E };
static const uint8_t GLYPH_2[5] = { 0x1E, 0x02, 0x1E, 0x10, 0x1E };
static const uint8_t GLYPH_1[5] = { 0x00, 0x10, 0x10, 0x10, 0x10 };
static const uint8_t GLYPH_G[5] = { 0x1E, 0x10, 0x16, 0x12, 0x1E };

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

static void field_clear(void)
{
    for (uint8_t x = 0; x < W; x++)
        for (uint8_t y = 0; y < H; y++)
            field[x][y] = 0;
}

static void reset_round_with_countdown(void)
{
    field_clear();
    px = 2; py = 3;
    phase6 = 0;
    mode = MODE_COUNTDOWN;
    mode_start_ms = ticks;
}

static uint8_t build_field_column(uint8_t col)
{
    uint8_t pat = 0;
    for (uint8_t y = 0; y < H; y++)
        if (field[col][y]) pat |= (1u << y);

    /* Player blink: XOR over tile so visible on any background. */
    const uint8_t blink   = (uint8_t)((ticks / BLINK_MS) & 1u);
    if (px == col) {
        const uint8_t tile_on = field[px][py] ? 1u : 0u;
        const uint8_t pix_on  = (uint8_t)(tile_on ^ blink);
        if (pix_on) pat |= (1u << py);
        else        pat &= (uint8_t)~(1u << py);
    }
    return pat;
}

static void claim_and_move(int dx, int dy)
{
    field[px][py] = 1;

    int nx = (int)px + dx;
    int ny = (int)py + dy;

    if (nx < 0) nx = 0;
    if (nx > (int)(W - 1)) nx = (int)(W - 1);
    if (ny < 0) ny = 0;
    if (ny > (int)(H - 1)) ny = (int)(H - 1);

    px = (uint8_t)nx;
    py = (uint8_t)ny;
}

static void draw_play_column(uint8_t c)
{
    uint8_t pattern = build_field_column(c);
    ledmat_display_column(pattern, c);
}

static void draw_countdown_column(uint8_t c)
{
    uint32_t elapsed = ticks - mode_start_ms;
    char face;
    if      (elapsed < 1000u) face = '3';
    else if (elapsed < 2000u) face = '2';
    else if (elapsed < 3000u) face = '1';
    else if (elapsed < 4000u) face = 'G';
    else { mode = MODE_PLAY; phase6 = 0; return; }

    const uint8_t* g = glyph_for_char(face);
    uint8_t pattern = g ? g[c] : 0;
    ledmat_display_column(pattern, c);
}

static void blank_all_columns(void)
{
    for (uint8_t c = 0; c < W; c++) {
        ledmat_display_column(0, c);
    }
}


int main(void)
{
    system_init();
    navswitch_init();
    button_init();
    ledmat_init();

    ticks = 0;
    reset_round_with_countdown();

    for (;;) {
        _delay_ms(1);
        ticks++;

        if (phase6 < 5) {
            if (mode == MODE_PLAY) {
                draw_play_column(phase6);
            } else {
                draw_countdown_column(phase6);
            }
            phase6++;
        } else {
            blank_all_columns();
            _delay_us(50);

            navswitch_update();
            button_update();

            if (button_push_event_p(0)) {
                reset_round_with_countdown();
                continue;
            }

            if (mode == MODE_PLAY) {
                if (navswitch_push_event_p(NAVSWITCH_NORTH)) claim_and_move(0, -1);
                if (navswitch_push_event_p(NAVSWITCH_SOUTH)) claim_and_move(0, +1);
                if (navswitch_push_event_p(NAVSWITCH_WEST))  claim_and_move(-1, 0);
                if (navswitch_push_event_p(NAVSWITCH_EAST))  claim_and_move(+1, 0);
            }

            phase6 = 0;
        }
    }
}
