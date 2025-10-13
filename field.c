/* File: field.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Stores the board state (which tiles are on/off) and provides simple helpers to read, write, count, and format columns */ 

#include "field.h"

static uint8_t cells[W][H];  /* 1=ON, 0=OFF */

/* Sets all cells to OFF */
void field_clear(void)
{
    for (uint8_t x = 0; x < W; x++) {
        for (uint8_t y = 0; y < H; y++) {
            cells[x][y] = 0;
        }
    }
}

/* Sets a single cell (x,y) to ON/OFF; ignores out-of-range indices */
void field_set(uint8_t x, uint8_t y, bool on)
{
    if (x < W && y < H) {
        cells[x][y] = on ? 1u : 0u;
    } 
    
}

/* Returns ON/OFF for (x,y); false for out-of-range */
bool field_get(uint8_t x, uint8_t y)
{
    return (x < W && y < H) ? (cells[x][y] != 0) : false;
}

/* Returns the total number of ON cells in the grid */
uint8_t field_count_on(void)
{
    uint8_t s = 0;
    for (uint8_t x = 0; x < W; x++) {
        for (uint8_t y = 0; y < H; y++) {
            s += cells[x][y] ? 1u : 0u;
        }
    }
    return s;
}

/* Packs column (col) into a 7-bit pattern */
uint8_t field_build_column(uint8_t col)
{
    uint8_t pat = 0;
    if (col >= W) {
        return 0;
    }
    for (uint8_t y = 0; y < H; y++) {
        if (cells[col][y]) {
            pat |= (1u << y);
        }
    }
    return pat;
}

/* Returns a checkerboard pattern for col */
uint8_t field_checkerboard_column(uint8_t col)
{
    uint8_t pat = 0;
    if (col >= W) {
        return 0;
    }
    for (uint8_t y = 0; y < H; y++){
        if (((col + y) & 1u) == 0) { // (x+y) even
            pat |= (1u << y);
        }
    }
    return pat;
}