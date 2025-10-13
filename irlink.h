/* File: irlink.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 14th October 2025 */
/* Descr: Manages IR polling and communications */ 

#ifndef IRLINK_H
#define IRLINK_H
#include <stdbool.h>
#include <stdint.h>

/* Init & polling */
void irlink_init(void);
void irlink_poll(void);

/* Start triggers*/
void irlink_trigger_start(void);
bool irlink_should_start(void);
bool irlink_local_pressed(void);

/* Host control frames */
void irlink_send_cstep(uint8_t step);
void irlink_send_play(void);
void irlink_send_endreq(void);
void irlink_send_countval(uint8_t on_count);
void irlink_send_end(char result_code);

/* Guest event readers (one-shot) */
bool irlink_recv_cstep_p(uint8_t* step_out);
bool irlink_recv_play_p(void);
bool irlink_recv_endreq_p(void);
bool irlink_recv_countval_p(uint8_t* on_out);
bool irlink_recv_end_p(char* result_out);

#endif
