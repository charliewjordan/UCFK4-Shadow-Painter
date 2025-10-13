/* File: irlink.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 14th October 2025 */
/* Descr: Manages IR polling and communications */ 

#include "irlink.h"
#include "ir_uart.h"
#include <stdbool.h>
#include <stdint.h>

#define IR_CODE_START     'S'   /* start trigger (either board) */
#define IR_CODE_CSTEP     'D'   /* countdown step (host to guest) */
#define IR_CODE_PLAY      'P'   /* begin play (host to guest) */
#define IR_CODE_ENDREQ    'X'   /* end request (host to guest) */
#define IR_CODE_COUNTVAL  'V'   /* guest ON-count value (guest to host) */
#define IR_CODE_END       'E'   /* final result (host to guest) */

#define TX_PERIOD_MS 10u        /* spacing between repeated frames (~1kHz poll) */
#define TX_REPEATS   32u        /* resend count for reliability */

/* Start trigger and simple TX queue */
static bool     local_start = false;
static bool     peer_start  = false;
static char     tx_code     = 0;
static uint8_t  tx_payload  = 0;
static uint8_t  tx_repeats  = 0;
static uint8_t  start_div   = 0;
static uint8_t  ctrl_div    = 0;

/* One-shot event latches */
static bool     ev_play     = false;
static bool     ev_endreq   = false;
static bool     ev_countval = false;
static uint8_t  ev_count_on = 0;
static bool     ev_end      = false;
static char     ev_end_res  = 0;
static bool     ev_cstep    = false;
static uint8_t  ev_cstep_val= 0;

/* Payload FSM for 1-byte payload frames */
typedef enum { RX_IDLE=0, RX_WAIT_D, RX_WAIT_V, RX_WAIT_E } rx_state_t;
static rx_state_t rx_state = RX_IDLE;

/* After the host first sends control, keep beacons for a short grace window. */
static uint8_t  beacon_grace = 0;   /* ticks (~ms) to continue sending 'S' */

/* Queue a paced, repeated control frame. */
static inline void tx_request(char code, uint8_t payload, uint8_t repeats)
{
    tx_code    = code;
    tx_payload = payload;
    tx_repeats = repeats;
    ctrl_div   = 0;
}

/* Stop 'S' beacons once real control is established. */
static inline void stop_beacons(void)
{
    local_start  = false;
    beacon_grace = 0;
}

/* Initialise IR UART and clear internal state */
void irlink_init(void)
{
    ir_uart_init();

    local_start = peer_start = false;

    tx_code = 0; 
    tx_payload = 0; 
    tx_repeats = 0;
    start_div = 0;
    ctrl_div  = 0;

    ev_play = ev_endreq = ev_countval = ev_end = ev_cstep = false;
    ev_count_on = 0; 
    ev_end_res = 0; 
    ev_cstep_val = 0;

    rx_state = RX_IDLE;
    beacon_grace = 0;
}

/* Mark that this board pressed Start; begin periodic 'S' beacons. */
void irlink_trigger_start(void)
{
    local_start = true;
    beacon_grace = 0;   /* not in grace period until we first send control */
}

/* True if either board has triggered Start (local or peer) */
bool irlink_should_start(void)  
{ 
    return local_start || peer_start; 
}

/* True if this board is the one that pressed Start (becomes host) */
bool irlink_local_pressed(void) 
{ 
    return local_start; 
}

/* Host: send current countdown step (3,2,1,0). Repeated automatically. */
void irlink_send_cstep(uint8_t step)        
{ 
    /* Start a brief grace window so guest can still see some 'S' beacons
       in case the very first 'D' header is dropped on its side. */
    if (local_start && beacon_grace == 0) {
        beacon_grace = 40u;  /* ~40 ms of additional 'S' after first control */
    }
    tx_request(IR_CODE_CSTEP, step, TX_REPEATS); 
}

/* Host: tell guest to enter PLAY now. */
void irlink_send_play(void)                  
{ 
    if (local_start && beacon_grace == 0) {
        beacon_grace = 40u;  /* same grace on first 'P' if no prior 'D' seen */
    }
    tx_request(IR_CODE_PLAY, 0u, TX_REPEATS);
}

/* Host: request guest to send its ON-count (end-of-round). */
void irlink_send_endreq(void)                
{ 
    tx_request(IR_CODE_ENDREQ, 0u, TX_REPEATS); 
}

/* Guest→Host: send ON-count value. */
void irlink_send_countval(uint8_t on_count) 
{ 
    tx_request(IR_CODE_COUNTVAL, on_count, TX_REPEATS); 
}

/* Host: send final result ('R','O','T') to guest. */
void irlink_send_end(char result_code)       
{ 
    tx_request(IR_CODE_END, (uint8_t)result_code, TX_REPEATS); 
}

/* Guest: read one latched countdown step (if any) */
bool irlink_recv_cstep_p(uint8_t* step_out)
{
    if (!ev_cstep) {
        return false;
    }
    ev_cstep = false;
    if (step_out) {
        *step_out = ev_cstep_val;
    }
    return true;
}

/* Guest: read PLAY command */
bool irlink_recv_play_p(void)
{
    if (!ev_play) {
        return false;
    }
    ev_play = false;
    return true;
}

/* Guest: read end-of-round request (must respond with ON-count) */
bool irlink_recv_endreq_p(void)
{
    if (!ev_endreq) {
        return false;
    }
    ev_endreq = false;
    return true;
}

/* Host: read guest ON-count (one-shot) */
bool irlink_recv_countval_p(uint8_t* on_out)
{
    if (!ev_countval) {
        return false;
    }
    ev_countval = false;
    if (on_out) {
        *on_out = ev_count_on;
    }
    return true;
}

/* Guest: read final result ('R','O','T') */
bool irlink_recv_end_p(char* result_out)
{
    if (!ev_end) {
        return false;
    }
    ev_end = false;
    if (result_out) {
        *result_out = ev_end_res;      
    }
    return true;
}

/* Service TX/RX once per main-loop tick. Non-blocking */
void irlink_poll(void)
{
    /* 1: Periodic 'S' after local press; keep during grace window too. */
    if (local_start) {
        if (++start_div >= TX_PERIOD_MS) {
            start_div = 0;
            if (ir_uart_write_ready_p()) {
                ir_uart_putc((char)IR_CODE_START);
            }
        }
    }
    /* Grace countdown; once it expires, silence beacons on host. */
    if (beacon_grace) {
        if (--beacon_grace == 0) {
            local_start = false;
        }
    }

    /* 2: Pending control frame, with optional payload */
    if (tx_repeats) {
        if (++ctrl_div >= TX_PERIOD_MS) {
            ctrl_div = 0;
            if (ir_uart_write_ready_p()) {
                ir_uart_putc(tx_code);
                if (tx_code == IR_CODE_CSTEP || tx_code == IR_CODE_COUNTVAL || tx_code == IR_CODE_END) {
                    while (!ir_uart_write_ready_p()) {
                        /* wait for payload slot */
                    }
                    ir_uart_putc((char)tx_payload);
                }
                tx_repeats--;
            }
        }
    }

    /* 3) RX: drain FIFO, payload-aware FSM */
    while (ir_uart_read_ready_p()) {
        int16_t v = ir_uart_getc();
        if (v < 0) {
            break;          
        }
        uint8_t ch = (uint8_t)v;

        /* Consume pending payload if any */
        if (rx_state == RX_WAIT_D) { 
            ev_cstep_val = ch; 
            ev_cstep = true; 
            rx_state = RX_IDLE; 
            continue; 
        }
        if (rx_state == RX_WAIT_V) { 
            ev_count_on  = ch; 
            ev_countval = true; 
            rx_state = RX_IDLE; 
            continue; 
        }
        if (rx_state == RX_WAIT_E) { 
            ev_end_res = (char)ch; 
            ev_end = true; 
            rx_state = RX_IDLE; 
            continue; 
        }

        /* Interpret header code */
        switch (ch) {
            case IR_CODE_START: {
                /* Traditional SYNC path: peer advertised 'S'. */
                peer_start = true;
            } break;

            case IR_CODE_CSTEP: {
                /* Control started; acknowledge SYNC and stop beacons. */
                peer_start = true;
                stop_beacons();
                rx_state = RX_WAIT_D;        /* expect 1 payload byte */
            } break;

            case IR_CODE_PLAY: {
                peer_start = true;
                stop_beacons();
                ev_play = true;
            } break;

            case IR_CODE_ENDREQ: {
                peer_start = true;
                stop_beacons();
                ev_endreq = true;
            } break;

            case IR_CODE_COUNTVAL: {
                peer_start = true;
                stop_beacons();
                rx_state = RX_WAIT_V;        /* expect 1 payload byte */
            } break;

            case IR_CODE_END: {
                peer_start = true;
                stop_beacons();
                rx_state = RX_WAIT_E;        /* expect 1 payload byte */
            } break;

            default: {
                /* ignore noise */
            } break;   
        }
    }
}
