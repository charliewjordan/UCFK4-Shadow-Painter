/*File: Player */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 9th October 2025 */
/* Description: Player movement*/ 

#include "player.h"
#include "config.h"
#include "field.h"

static player_t p = {2, 3};

void player_init_center(void) 
{
    p.x = 2; 
    p.y = 3; 
}

player_t player_get(void) 
{ 
    return p; 
}

void player_claim_and_move(int dx, int dy)
{
    field_set(p.x, p.y, 1);
    int nx = (int)p.x + dx;
    int ny = (int)p.y + dy;
    if (nx < 0){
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
    
    p.x = (uint8_t)nx; 
    p.y = (uint8_t)ny;
}

