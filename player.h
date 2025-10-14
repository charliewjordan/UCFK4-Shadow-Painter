/* File: player.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Descr: Player position, movement, and paint mode */

#ifndef PLAYER_H
#define PLAYER_H
#include <stdint.h>
#include <stdbool.h>

/* Player coordinates are 0..W-1 in x and 0..H-1 in y */
typedef struct { uint8_t x, y; } player_t;

void     player_init_center(void);
player_t player_get(void);

/* Paint current tile, then move by (dx,dy) clamped to bounds */
void     player_claim_and_move(int dx, int dy);

/* Select whether leaving a tile paints it ON (true) or OFF (false) */
void     player_set_paint_on(bool on);
/* True if current paint mode is ON */
bool     player_paint_on_p(void);

#endif