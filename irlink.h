/* File: irlink.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 15th October 2025 */
/* Descr: IR link helpers built on ir_uart: start sync, countdown, play, results, and mirror-paint. */

#ifndef IRLINK_H
#define IRLINK_H
#include <stdbool.h>
#include <stdint.h>

/* Init & polling (call irlink_poll() once per main loop tick). */
void irlink_init(void);
void irlink_poll(void);

/* Start synchronisation:
   - irlink_trigger_start(): this board pressed Start (becomes provisional host).
   - irlink_should_start(): true if local or peer has requested start.
   - irlink_local_pressed(): true iff THIS board pressed Start (host). */
void irlink_trigger_start(void);
bool irlink_should_start(void);
bool irlink_local_pressed(void);

/* Host → Guest control frames */
void irlink_send_cstep(uint8_t step);        /* countdown: 3,2,1,0 (0='G') */
void irlink_send_play(void);                 /* begin play */
void irlink_send_endreq(void);               /* request guest ON-count */
void irlink_send_end(char result_code);      /* final result: 'R','O','T' */

/* Guest → Host value */
void irlink_send_countval(uint8_t on_count); /* guest ON-count at end */

/* Guest-facing one-shot readers */
bool irlink_recv_cstep_p(uint8_t* step_out);
bool irlink_recv_play_p(void);
bool irlink_recv_endreq_p(void);
bool irlink_recv_end_p(char* result_out);

/* Host-facing one-shot reader */
bool irlink_recv_countval_p(uint8_t* on_out);

/* Mirror paint (either direction):
   Pack (x,y,on) into one byte and send. Receiver reads once via *_recv_paint_p. */
void irlink_send_paint(uint8_t x, uint8_t y, bool on);
bool irlink_recv_paint_p(uint8_t* x, uint8_t* y, bool* on);

#endif
