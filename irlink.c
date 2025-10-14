/* File: irlink.c */
/* Authers: Naya Ghazzoul and Charles Jordan */
/* Date: 15th October 2025 */
/* Descr: IR link helpers on top of ir_uart. Non-blocking TX: one byte per poll tick. */

#include "irlink.h"
#include "ir_uart.h"
#include <stdbool.h>
#include <stdint.h>

/* Frame codes */
#define IR_CODE_START     'S'   /* start trigger (either board) */
#define IR_CODE_CSTEP     'D'   /* countdown step (host → guest) */
#define IR_CODE_PLAY      'P'   /* begin play (host → guest) */
#define IR_CODE_ENDREQ    'X'   /* end request (host → guest) */
#define IR_CODE_COUNTVAL  'V'   /* ON-count (guest → host) */
#define IR_CODE_END       'E'   /* final result (host → guest) */
#define IR_CODE_PAINT     'M'   /* mirror paint (either direction) */

/* TX pacing & reliability */
#define TX_PERIOD_MS 2u
#define TX_REPEATS   40u        /* resend each frame this many times */

/* --- Start beacons --- */
static bool     local_start  = false;
static bool     peer_start   = false;
static uint8_t  start_div    = 0;    /* pace 'S' beacons */
static uint8_t  beacon_grace = 0;    /* keep 'S' briefly after first control */

/* --- Non-blocking TX state --- */
typedef enum { TX_IDLE=0, TX_SEND_CODE, TX_SEND_PAYLOAD } tx_phase_t;
static tx_phase_t tx_phase = TX_IDLE;
static char     tx_code    = 0;
static uint8_t  tx_payload = 0;
static uint8_t  tx_repeats = 0;
static uint8_t  ctrl_div   = 0;

static inline bool code_has_payload(char c)
{
    return (c == IR_CODE_CSTEP) ||
           (c == IR_CODE_COUNTVAL) ||
           (c == IR_CODE_END) ||
           (c == IR_CODE_PAINT);
}

static inline void tx_request(char code, uint8_t payload, uint8_t repeats)
{
    tx_code    = code;
    tx_payload = payload;
    tx_repeats = repeats;
    tx_phase   = TX_SEND_CODE;
    ctrl_div   = 0;
}

static inline void stop_beacons(void)
{
    local_start  = false;
    beacon_grace = 0;
}

/* --- One-shot RX events --- */
static bool     ev_play     = false;
static bool     ev_endreq   = false;
static bool     ev_countval = false;
static uint8_t  ev_count_on = 0;
static bool     ev_end      = false;
static char     ev_end_res  = 0;
static bool     ev_cstep    = false;
static uint8_t  ev_cstep_val= 0;

/* Mirror paint event */
static bool     ev_paint    = false;
static uint8_t  ev_px       = 0;
static uint8_t  ev_py       = 0;
static bool     ev_pon      = false;

/* RX payload FSM */
typedef enum { RX_IDLE=0, RX_WAIT_D, RX_WAIT_V, RX_WAIT_E, RX_WAIT_M } rx_state_t;
static rx_state_t rx_state = RX_IDLE;

/* Mirror paint payload pack/unpack:
   bits 0..2 = x (0..4), bits 3..5 = y (0..6), bit6 = on (1=ON), bit7=0. */
static inline uint8_t pack_paint(uint8_t x, uint8_t y, bool on)
{
    return (uint8_t)((x & 0x07u) | ((y & 0x07u) << 3) | (on ? 0x40u : 0x00u));
}
static inline void unpack_paint(uint8_t b, uint8_t* x, uint8_t* y, bool* on)
{
    if (x)  { *x  = (uint8_t)(b & 0x07u); }
    if (y)  { *y  = (uint8_t)((b >> 3) & 0x07u); }
    if (on) { *on = (bool)((b & 0x40u) != 0); }
}

/* --- Public API --- */
void irlink_init(void)
{
    ir_uart_init();

    local_start = false;
    peer_start  = false;
    start_div = 0;
    beacon_grace = 0;

    tx_phase = TX_IDLE;
    tx_code = 0;
    tx_payload = 0;
    tx_repeats = 0;
    ctrl_div = 0;

    ev_play = false;
    ev_endreq = false;
    ev_countval = false;
    ev_end = false;
    ev_cstep = false;
    ev_paint = false;

    ev_count_on = 0;
    ev_end_res = 0;
    ev_cstep_val = 0;
    ev_px = 0;
    ev_py = 0;
    ev_pon = false;

    rx_state = RX_IDLE;
}

void irlink_trigger_start(void)
{
    local_start = true;   /* host beacons 'S' until control begins */
}

bool irlink_should_start(void)
{
    return local_start || peer_start;
}

bool irlink_local_pressed(void)
{
    return local_start;
}

void irlink_send_cstep(uint8_t step)
{
    if (local_start && beacon_grace == 0) {
        beacon_grace = 40u;  /* ~40ms extra 'S' beacons */
    }
    tx_request(IR_CODE_CSTEP, step, TX_REPEATS);
}

void irlink_send_play(void)
{
    if (local_start && beacon_grace == 0) {
        beacon_grace = 40u;
    }
    tx_request(IR_CODE_PLAY, 0u, TX_REPEATS);
}

void irlink_send_endreq(void)
{
    tx_request(IR_CODE_ENDREQ, 0u, TX_REPEATS);
}

void irlink_send_countval(uint8_t on_count)
{
    tx_request(IR_CODE_COUNTVAL, on_count, TX_REPEATS);
}

void irlink_send_end(char result_code)
{
    tx_request(IR_CODE_END, (uint8_t)result_code, TX_REPEATS);
}

/* Mirror paint */
void irlink_send_paint(uint8_t x, uint8_t y, bool on)
{
    tx_request(IR_CODE_PAINT, pack_paint(x, y, on), TX_REPEATS);
}

/* One-shot readers */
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
bool irlink_recv_play_p(void)
{
    if (!ev_play) {
        return false;
    }
    ev_play = false;
    return true;
}
bool irlink_recv_endreq_p(void)
{
    if (!ev_endreq) {
        return false;
    }
    ev_endreq = false;
    return true;
}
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
bool irlink_recv_paint_p(uint8_t* x, uint8_t* y, bool* on)
{
    if (!ev_paint) {
        return false;
    }
    ev_paint = false;
    if (x)  { *x  = ev_px; }
    if (y)  { *y  = ev_py; }
    if (on) { *on = ev_pon; }
    return true;
}

/* --- Poll once per tick: beacon, TX byte, RX byte(s) --- */
void irlink_poll(void)
{
    /* 1) Periodic 'S' after local press; keep during grace too. */
    if (local_start) {
        if (++start_div >= TX_PERIOD_MS) {
            start_div = 0;
            if (ir_uart_write_ready_p()) {
                ir_uart_putc((char)IR_CODE_START);
            }
        }
    }
    if (beacon_grace) {
        if (--beacon_grace == 0) {
            local_start = false; /* silence 'S' once control underway */
        }
    }

    /* 2) Non-blocking TX (one byte per poll) */
    if (tx_repeats && ++ctrl_div >= TX_PERIOD_MS) {
        ctrl_div = 0;

        if (tx_phase == TX_SEND_CODE) {
            if (ir_uart_write_ready_p()) {
                ir_uart_putc(tx_code);
                tx_phase = code_has_payload(tx_code) ? TX_SEND_PAYLOAD : TX_SEND_CODE;
                if (tx_phase == TX_SEND_CODE) {
                    if (--tx_repeats == 0) {
                        tx_code = 0;
                        tx_phase = TX_IDLE;
                    }
                }
            }
        } else if (tx_phase == TX_SEND_PAYLOAD) {
            if (ir_uart_write_ready_p()) {
                ir_uart_putc((char)tx_payload);
                if (--tx_repeats == 0) {
                    tx_code = 0;
                    tx_phase = TX_IDLE;
                } else {
                    tx_phase = TX_SEND_CODE;
                }
            }
        }
    }

    /* 3) RX with tiny payload FSM */
    while (ir_uart_read_ready_p()) {
        int16_t v = ir_uart_getc();
        if (v < 0) {
            break;
        }
        uint8_t ch = (uint8_t)v;

        /* Pending payload? */
        if (rx_state == RX_WAIT_D) { ev_cstep_val = ch; ev_cstep = true; rx_state = RX_IDLE; continue; }
        if (rx_state == RX_WAIT_V) { ev_count_on  = ch; ev_countval = true; rx_state = RX_IDLE; continue; }
        if (rx_state == RX_WAIT_E) { ev_end_res   = (char)ch; ev_end = true; rx_state = RX_IDLE; continue; }
        if (rx_state == RX_WAIT_M) { unpack_paint(ch, &ev_px, &ev_py, &ev_pon); ev_paint = true; rx_state = RX_IDLE; continue; }

        /* Header byte */
        switch (ch) {
            case IR_CODE_START:    peer_start = true;                                         break;
            case IR_CODE_CSTEP:    peer_start = true; stop_beacons(); rx_state = RX_WAIT_D;   break;
            case IR_CODE_PLAY:     peer_start = true; stop_beacons(); ev_play   = true;       break;
            case IR_CODE_ENDREQ:   peer_start = true; stop_beacons(); ev_endreq = true;       break;
            case IR_CODE_COUNTVAL: peer_start = true; stop_beacons(); rx_state = RX_WAIT_V;   break;
            case IR_CODE_END:      peer_start = true; stop_beacons(); rx_state = RX_WAIT_E;   break;
            case IR_CODE_PAINT:    peer_start = true; stop_beacons(); rx_state = RX_WAIT_M;   break;
            default: /* noise */   break;
        }
    }
}
