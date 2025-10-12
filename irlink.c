/* File: irlink.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 12th October 2025 */
/* Descr: Manages IR polling and communications */ 

#include "irlink.h"
#include "../../drivers/ir_serial.h"
#define IR_START_BYTE  ('S')

static bool local_start = false;
static bool peer_start  = false;
static uint8_t tx_div = 0;
static uint32_t local_t0 = 0;

void irlink_init(void)
{
    ir_serial_init();
    local_start = false;
    peer_start = false;
    tx_div = 0;
    local_t0 = 0;
}

void irlink_trigger_start(uint32_t now_ms)
{
    local_start = true;
    local_t0 = now_ms;  /* mark time of local press */
}

void irlink_poll(void)
{
    /* Transmit 'S' roughly every 10 ms once locally triggered. */
    if (local_start) {
        if (++tx_div >= 10) {
            ir_serial_transmit((uint8_t)IR_START_BYTE);
            tx_div = 0;
        }
    }

    /* Non-blocking receive: a single 'S' latches peer_start. */
    uint8_t rx;
    if (ir_serial_receive(&rx) == IR_SERIAL_OK) {
        if (rx == (uint8_t)IR_START_BYTE) {
            peer_start = true;
        }
    }
}

bool irlink_should_start(void)
{
    return local_start || peer_start;
}

bool irlink_local_pressed(void)
{
    return local_start;
}

bool irlink_local_delay_done(uint32_t now_ms, uint32_t delay_ms)
{
    if (!local_start || local_t0 == 0) {
        return false;
    }
    return (now_ms - local_t0) >= delay_ms;
}
