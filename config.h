/*File: Configuration.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 9th October 2025 */
/* Descr: Files to Use*/ 

#ifndef CONFIG_H
#define CONFIG_H

#ifndef F_CPU
#define F_CPU 8000000UL
#endif

#define W 5u
#define H 7u
#define TOTAL_TILES (W*H)

#define BLINK_MS        120u
#define COUNTDOWN_MS   4000u
#define GAME_MS       45000u
#define DRUMROLL_MS    1500u
#define DRUM_BLINK_MS   100u

#endif

