/* File: config.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Central configuration: CPU clock, matrix geometry, and all timing constants */ 

#ifndef CONFIG_H
#define CONFIG_H

/* Project configuration: clock, LED matrix geometry, and timings. */
#define W 5u
#define H 7u
#define TOTAL_TILES (W * H)

/* Timings (milliseconds). */
#define BLINK_MS        120u
#define COUNTDOWN_MS   4000u
#define GAME_MS       45000u
#define DRUMROLL_MS    1500u
#define DRUM_BLINK_MS   100u 

/* 'Sync' state screen animation period (ms per step) */
#define SYNC_STEP_MS    300u

/* Extra hold for the board whose user pressed Start (ms)to compensate IR latency */
#define START_PRESS_DELAY_MS 50u

#endif
