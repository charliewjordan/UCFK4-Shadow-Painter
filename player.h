/* File: player.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 16th October 2025 */
/* Descr: Player position, movement, and paint mode */

#ifndef PLAYER_H
#define PLAYER_H
#include <stdint.h>
#include <stdbool.h>

/* Player coordinates */
typedef struct { uint8_t x, y; } player_t;

void     player_init_center(void);
player_t player_get(void);

/* Paint current tile, then move by (dx,dy) clamped to bounds */
void     player_paint_and_move(int dx, int dy);

/* Select whether leaving a tile paints it ON (true) or OFF (false) */
void     player_set_paint_on(bool on);
bool     player_paint_on_p(void);

#endif