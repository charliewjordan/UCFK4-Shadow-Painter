/* File: config.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 16th October 2025 */
/* Descr: Central configuration: CPU clock, matrix geometry, and all timing constants */

#ifndef CONFIG_H
#define CONFIG_H

/* LED matrix geometry */
#define W 5u
#define H 7u
#define TOTAL_TILES (W * H)

/* Timings (ms) */
#define BLINK_MS             120u
#define COUNTDOWN_MS        4000u
#define GAME_MS            45000u
#define DRUMROLL_MS         2000u
#define DRUM_BLINK_MS        100u
#define SYNC_STEP_MS         300u

/* IR robustness for end-of-round exchange */
#define END_RESEND_MS           120u  /* host resends final END during drumroll */
#define ENDREQ_RESEND_MS        120u  /* host resends ENDREQ until COUNTVAL arrives */
#define COUNTVAL_RESEND_MS      120u  /* guest resends COUNTVAL during a short window */
#define COUNTVAL_WINDOW_MS      1000u /* how long the guest keeps re-sending COUNTVAL */
#define COUNTDOWN_RESEND_MS     100u  /* Re-broadcast current countdown digit this often (host to guest) */
#define ENDREQ_DOUBLE_WINDOW_MS 85u  /* Guest must see two ENDREQ frames within this window to accept (noise filter) */

#endif
