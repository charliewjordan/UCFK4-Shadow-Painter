/*File: field */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 9th October 2025 */
/* Description: Handles the pixels during the game*/ 


#include "field.h"

static uint8_t cells[W][H];  /* 1=ON, 0=OFF */

void field_init_blank(void) { field_clear(); }

void field_clear(void)
{
    for (uint8_t x = 0; x < W; x++)
        for (uint8_t y = 0; y < H; y++)
            cells[x][y] = 0;
}

void field_set(uint8_t x, uint8_t y, uint8_t id)
{
    if (x < W && y < H) cells[x][y] = id;
}

bool field_get(uint8_t x, uint8_t y)
{
    return (x < W && y < H) ? cells[x][y] : 0;
}

uint8_t field_count_on(void)
{
    uint8_t s = 0;
    for (uint8_t x = 0; x < W; x++)
        for (uint8_t y = 0; y < H; y++)
            s += cells[x][y] ? 1u : 0u;
    return s;
}

uint8_t field_build_column(uint8_t col)
{
    uint8_t pat = 0;
    if (col >= W) return 0;
    for (uint8_t y = 0; y < H; y++)
        if (cells[col][y]) pat |= (1u << y);
    return pat;
}

uint8_t field_checkerboard_column(uint8_t col)
{
    uint8_t pat = 0;
    if (col >= W) return 0;
    for (uint8_t y = 0; y < H; y++)
        if (((col + y) & 1u) == 0) pat |= (1u << y);
    return pat;
}

uint8_t field_count_player(uint8_t id)
{
    uint8_t count = 0;
    for (uint8_t x = 0; x < W; x++) {
        for (uint8_t y = 0; y < H; y++) {
            if (cells[x][y == id]) {
                count++;
            }
        }

    }
    return count;
}