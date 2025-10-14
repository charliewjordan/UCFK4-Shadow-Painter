/* File: field.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Stores the board state and provides helpers to read, write, count, and format columns */

#ifndef FIELD_H
#define FIELD_H
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

/* Set all pixels OFF. */
void field_clear(void);

/* Set x,y to ON/OFF */
void field_set(uint8_t x, uint8_t y, bool on);

/* Read x,y; false */
bool field_get(uint8_t x, uint8_t y);

/* Count total ON pixels */
uint8_t field_count_on(void);

/* Return a packed 7-bit column */
uint8_t field_build_column(uint8_t col);

/* Checkerboard column pattern (used on pixel) */
uint8_t  field_checkerboard_column(uint8_t col);

#endif
