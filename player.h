/* File: player.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Description: Tracks the players position and movement, and paints the tile they leave */

#ifndef PLAYER_H
#define PLAYER_H
#include <stdint.h>

/* Player coordinates are 0 to(W-1) in x and 0 to (H-1) in (y) */
typedef struct { uint8_t x, y; } player_t;

/* Place player at centre of field */
void     player_init_center(void);

/* Get current player position */
player_t player_get(void);

/* Paint current tile ON, then move by (dx,dy) clamped to bounds */
void     player_claim_and_move(int dx, int dy);

#endif
