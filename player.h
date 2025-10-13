/* File: player.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Description: Tracks the players position and movement, and paints the tile they leave */ 

#ifndef PLAYER_H
#define PLAYER_H
#include <stdint.h>

typedef struct { uint8_t x, y; } player_t;

void     player_init_center(void);
player_t player_get(void);
void     player_claim_and_move(int dx, int dy);

#endif

