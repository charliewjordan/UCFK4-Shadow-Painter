/* File: irlink.h */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Manages IR polling and communications */ 

#ifndef IRLINK_H
#define IRLINK_H
#include <stdbool.h>
#include <stdint.h>

void irlink_init(void);
void irlink_poll(void);
void irlink_trigger_start(uint32_t now_ms);
bool irlink_should_start(void);
bool irlink_local_pressed(void);
bool irlink_local_delay_done(uint32_t now_ms, uint32_t delay_ms);

#endif 
