/* File: display.h  */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Draws to the LED matrix. Shows the countdown, gameplay, drumroll, and result screen */

#ifndef DISPLAY_H
#define DISPLAY_H
#include <stdint.h>
#include <stdbool.h>

void display_init(void);
void display_column(uint8_t pattern, uint8_t col);

/* Turn off all columns (used before sampling inputs to prevent ghosting) */
void display_blank_all(void);

/* Draw exactly one column for the current frame */
void display_draw_play_col(uint8_t col, uint32_t ticks, uint32_t blink_ms);
void display_draw_countdown_col(uint8_t col, uint32_t elapsed_ms);
void display_draw_drumroll_col(uint8_t col, uint32_t elapsed_ms, uint32_t blink_ms);
void display_draw_reveal_col(uint8_t col, bool hold_on, bool tie);
void display_draw_sync_col(uint8_t col, uint32_t ticks);

#endif