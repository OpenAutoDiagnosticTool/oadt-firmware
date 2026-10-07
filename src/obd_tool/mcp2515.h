/*
 * mcp2515.h - Driver for the MCP2515 CAN controller (talks over SPI).
 *
 * This module knows NOTHING about OBD-II. It only knows how to:
 *   - set up the chip at 500 kbps,
 *   - send one standard (11-bit ID) CAN frame,
 *   - receive one standard CAN frame.
 *
 * The MCP2562 transceiver needs no software; it just converts the
 * MCP2515's logic-level signals to the differential CAN-H / CAN-L lines.
 */
#ifndef MCP2515_H
#define MCP2515_H

#include <stdbool.h>
#include <stdint.h>

/* One CAN frame (standard 11-bit identifier only). */
typedef struct {
    uint32_t id;        /* 11-bit CAN identifier                  */
    uint8_t  dlc;       /* Data length code: number of bytes, 0-8 */
    uint8_t  data[8];   /* Payload (bytes beyond dlc are unused)  */
} can_frame_t;

/* Result codes returned by driver functions. */
typedef enum {
    MCP2515_OK = 0,
    MCP2515_ERR_NO_CHIP,        /* Chip didn't answer: check wiring/power    */
    MCP2515_ERR_MODE_CHANGE,    /* Chip refused to switch operating mode     */
    MCP2515_ERR_TX_TIMEOUT      /* Frame not sent (usually: nobody ACKed it) */
} mcp2515_status_t;

/* Configure the Pico's SPI pins, reset the chip, set 500 kbps, and put the
 * chip into normal mode so it can talk on the bus. Call once at startup. */
mcp2515_status_t mcp2515_init(void);

/* Transmit one frame. Blocks up to ~50 ms. If no node on the bus ACKs the
 * frame, the MCP2515 would retry forever, so we abort and return
 * MCP2515_ERR_TX_TIMEOUT instead. */
mcp2515_status_t mcp2515_send(const can_frame_t *frame);

/* Fetch one received frame, if any is waiting. Non-blocking.
 * Returns true and fills *frame if a frame was read, false if nothing
 * was waiting. Extended-ID frames are silently skipped. */
bool mcp2515_receive(can_frame_t *frame);

/* Throw away any frames already sitting in the receive buffers. */
void mcp2515_flush_rx(void);

/* Human-readable text for a status code (handy for printing errors). */
const char *mcp2515_status_str(mcp2515_status_t status);

#endif /* MCP2515_H */
