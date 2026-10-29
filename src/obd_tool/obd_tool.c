/*
 * main.c - Application entry point and user interface.
 *
 * This file only handles the "front end": starting the hardware, reading
 * keypresses from the USB serial terminal, and printing results. All the
 * protocol work lives in obd.c, and all the chip work lives in mcp2515.c.
 *
 * Usage: open a serial terminal on the Pico, then press 'c' to clear DTCs.
 */
#include <stdio.h>
#include "pico/stdlib.h"

#include "config.h"
#include "mcp2515.h"
#include "obd.h"

/* Print one line per ECU describing what it answered. */
static void print_clear_result(const obd_result_t *result) {
    int cleared = 0, refused = 0, unfinished = 0;

    for (int i = 0; i < result->count; i++) {
        const obd_ecu_reply_t *r = &result->replies[i];

        switch (r->kind) {
            case OBD_REPLY_POSITIVE:
                printf("  ECU 0x%03X: codes cleared\n", (unsigned)r->ecu_id);
                cleared++;
                break;
            case OBD_REPLY_NEGATIVE:
                printf("  ECU 0x%03X: refused, NRC 0x%02X (%s)\n",
                       (unsigned)r->ecu_id, r->nrc, obd_nrc_str(r->nrc));
                refused++;
                break;
            case OBD_REPLY_PENDING:
                printf("  ECU 0x%03X: said 'busy' but never finished\n",
                       (unsigned)r->ecu_id);
                unfinished++;
                break;
        }
    }
    printf("Summary (ECUs, not DTCs): %d cleared, %d refused, %d unfinished\n",
           cleared, refused, unfinished);
}

/* Run the "clear codes" action end to end and report the outcome. */
static void do_clear_dtcs(void) {
    obd_result_t result;

    printf("Sending Mode 04 (clear DTCs)...\n");
    obd_status_t status = obd_clear_dtcs(&result);

    switch (status) {
        case OBD_OK:
            print_clear_result(&result);
            break;
        case OBD_ERR_TX_FAILED:
            printf("Could not send: no ACK on the bus. "
                   "Check ignition, wiring, and bitrate.\n");
            break;
        case OBD_ERR_NO_RESPONSE:
            printf("Request sent, but no ECU responded.\n");
            break;
    }
}

/* Send one harmless frame (Mode 01 PID 00, "which PIDs do you support?")
 * so the transceiver output can be checked on a scope. With no other node
 * on the bus nobody ACKs it, so the chip retransmits it until the send
 * times out (~50 ms) - plenty of frames to capture. */
static void do_test_frame(void) {
    can_frame_t frame = {
        .id   = OBD_REQUEST_ID,
        .dlc  = 8,
        .data = { 0x02, 0x01, 0x00, 0x55, 0x55, 0x55, 0x55, 0x55 },
    };

    printf("Sending test frame 0x%03X: 02 01 00 55 55 55 55 55\n",
           (unsigned)frame.id);
    mcp2515_status_t status = mcp2515_send(&frame);
    printf("Result: %s\n", mcp2515_status_str(status));
}

int main(void) {
    stdio_init_all();
    sleep_ms(5000);   /* Give the USB serial connection time to come up. */

    printf("\n=== Pico 2 OBD-II tool ===\n");

    /* Start the CAN controller; stop here if the hardware isn't working,
     * since nothing else can succeed without it. */
    mcp2515_status_t status = mcp2515_init();
    if (status != MCP2515_OK) {
        printf("CAN init failed: %s\n", mcp2515_status_str(status));
        printf("Check wiring and bitrate, then reset the Pico.\n");
        while (true) sleep_ms(1000);
    }
    printf("CAN ready at 500 kbps. Press 'c' to clear DTCs, "
           "'t' to send a test frame.\n");

    /* Main loop: wait for a keypress (100 ms at a time) and act on it. */
    while (true) {
        int key = getchar_timeout_us(100000);
        if (key == 'c' || key == 'C') {
            do_clear_dtcs();
        } else if (key == 't' || key == 'T') {
            do_test_frame();
        }
    }
}
