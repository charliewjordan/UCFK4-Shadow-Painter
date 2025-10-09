/*File: Player.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 9th October 2025 */
/* Descr: Player movement*/ 

#include "player.h"
#include "config.h"
#include "field.h"

static player_t p = [2];

void player_init_center(void) 
{
    players[0].x = 2;
    players[0].y = 3;
    players[1].x = W - 3;
    players[1].y = H -3;
}
player_t player_get(int id) 
{
    return player[id];
}

void player_claim_and_move(int dx, int dy)
{
    player_t *p = &players[id]
    field_set(p->x, p->y, id + 1);
    int nx = (int)p->x + dx;
    int ny = (int)p->y + dy;

    if (nx < 0) {
        nx = 0;
    }
    if (nx > (int)(W - 1)) {
        nx = (int)(W - 1);
    }
    if (ny < 0) {
        ny = 0;
    }
    if (ny > (int)(H - 1)) { 
        ny = (int)(H - 1);
    }
    p->x = (uint8_t)nx;
    p->y = (uint8_t)ny;
}

