#include "system.h"
#include "navswitch.h"
#include "ledmat.h"

#include <stdint.h>
#include <stdbool.h>
#include <util/delay.h>
#ifndef F_CPU
#define F_CPU 8000000UL
#endif

#define BLINK_MS   120u

#define W 5u
#define H 7u


static uint8_t field[W][H];
static uint8_t px = 2;
static uint8_t py = 3;
static uint32_t ticks = 0;

static uint8_t scan_col = 0;

static void field_clear(void)
{
    for (uint8_t x = 0; x < W; x++) {
        for (uint8_t y = 0; y < H; y++) {
            field[x][y] = 0;
        }
    }
}

static uint8_t build_column_pattern(uint8_t col)
{
    uint8_t pat = 0;
    for (uint8_t y = 0; y < H; y++) {
        if (field[col][y]) {
            pat |= (1u << y);
        }
    }

    /* Player blink: XOR over tile so visible on any background. */
    const uint8_t blink   = (uint8_t)((ticks / BLINK_MS) & 1u);
    if (px == col) {
        const uint8_t tile_on = field[px][py] ? 1u : 0u;
        const uint8_t pix_on  = (uint8_t)(tile_on ^ blink);
        if (pix_on) {
            pat |= (1u << py);
        } else {
            pat &= (uint8_t)~(1u << py);
        }
    }

    return pat;
}

static void render_scan_step(void)
{
    uint8_t pattern = build_column_pattern(scan_col);
    ledmat_display_column(pattern, scan_col);
    scan_col = (uint8_t)((scan_col + 1u) % W);
}

static void claim_and_move(int dx, int dy)
{
    field[px][py] = 1;  /* paint tile we leave */

    int nx = (int)px + dx;
    int ny = (int)py + dy;

    if (nx < 0) nx = 0;
    if (nx > (int)(W - 1)) nx = (int)(W - 1);
    if (ny < 0) ny = 0;
    if (ny > (int)(H - 1)) ny = (int)(H - 1);

    px = (uint8_t)nx;
    py = (uint8_t)ny;
}

int main(void)
{
    system_init();
    navswitch_init();
    ledmat_init();

    field_clear();
    px = 2; py = 3;

    for (;;) {
        _delay_ms(1);
        ticks++;

        navswitch_update();

        if (navswitch_push_event_p(NAVSWITCH_NORTH)) claim_and_move(0, -1);
        if (navswitch_push_event_p(NAVSWITCH_SOUTH)) claim_and_move(0, +1);
        if (navswitch_push_event_p(NAVSWITCH_WEST))  claim_and_move(-1, 0);
        if (navswitch_push_event_p(NAVSWITCH_EAST))  claim_and_move(+1, 0);

        render_scan_step();
    }
}

