/* File: player.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Description: Tracks the players position and movement, and paints the tile they leave */

#include "player.h"
#include "config.h"
#include "field.h"

#define P0_X (W / 2)
#define P0_Y (H / 2)

static player_t p = { P0_X, P0_Y };

static inline uint8_t clamp_u8(int v, uint8_t lo, uint8_t hi)
{
    if (v < (int)lo) {
        return lo;
    } 
    if (v > (int)hi) {
        return hi;
    }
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
    field_set(p.x, p.y, 1);
    p.x = clamp_u8((int)p.x + dx, 0, W - 1);
    p.y = clamp_u8((int)p.y + dy, 0, H - 1);
}
