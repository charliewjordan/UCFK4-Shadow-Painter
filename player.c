/* File: player.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Descr: Player position, movement, and paint mode */

#include "player.h"
#include "config.h"
#include "field.h"

#define P0_X (W / 2)
#define P0_Y (H / 2)

static player_t p = { P0_X, P0_Y };
static bool paint_on = true;   /* host paints ON; guest sets this false */

static inline uint8_t clamp_u8(int v, uint8_t lo, uint8_t hi)
{
    if (v < (int)lo) { return lo; }
    if (v > (int)hi) { return hi; }
    return (uint8_t)v;
}

void player_init_center(void)
{
    p.x = P0_X;
    p.y = P0_Y;
}

player_t player_get(void)
{
    return p;
}

void player_claim_and_move(int dx, int dy)
{
    field_set(p.x, p.y, paint_on ? 1 : 0);
    p.x = clamp_u8((int)p.x + dx, 0, W - 1);
    p.y = clamp_u8((int)p.y + dy, 0, H - 1);
}

void player_set_paint_on(bool on)
{
    paint_on = on;
}

bool player_paint_on_p(void)
{
    return paint_on;
}