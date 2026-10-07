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
    printf("Summary: %d cleared, %d refused, %d unfinished\n",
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

int main(void) {
    stdio_init_all();
    sleep_ms(2000);   /* Give the USB serial connection time to come up. */

    printf("\n=== Pico 2 OBD-II tool ===\n");

    /* Start the CAN controller; stop here if the hardware isn't working,
     * since nothing else can succeed without it. */
    mcp2515_status_t status = mcp2515_init();
    if (status != MCP2515_OK) {
        printf("CAN init failed: %s\n", mcp2515_status_str(status));
        while (true) sleep_ms(1000);
    }
    printf("CAN ready at 500 kbps. Press 'c' to clear DTCs.\n");

    /* Main loop: wait for a keypress (100 ms at a time) and act on it. */
    while (true) {
        int key = getchar_timeout_us(100000);
        if (key == 'c' || key == 'C') {
            do_clear_dtcs();
        }
    }
}
