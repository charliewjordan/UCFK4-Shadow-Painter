/* File: field.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 16th October 2025 */
/* Descr: Board storage and helpers */

#ifndef FIELD_H
#define FIELD_H
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

void     field_clear(void);
void     field_set(uint8_t x, uint8_t y, bool on);
void     field_fill(bool on);
bool     field_get(uint8_t x, uint8_t y);
uint8_t  field_count_on(void);
uint8_t  field_build_column(uint8_t col);

/* Checkerboard column pattern (used on tie) */
uint8_t  field_checkerboard_column(uint8_t col);

#endif