/*
 * obd.h - OBD-II diagnostic services built on top of the CAN driver.
 *
 * This module knows the OBD-II protocol but does NOT print anything or
 * touch hardware directly. It fills in result structures; the caller
 * (main.c) decides how to display them. That makes it easy to reuse
 * with a different UI later (LCD, buttons, etc.).
 *
 * Currently implemented:
 *   Mode 0x04 - Clear Diagnostic Trouble Codes
 */
#ifndef OBD_H
#define OBD_H

#include <stdint.h>

/* Maximum number of ECUs that can answer (response IDs 0x7E8..0x7EF). */
#define OBD_MAX_ECUS 8

/* Overall outcome of an OBD request. */
typedef enum {
    OBD_OK = 0,             /* Request sent and at least one ECU replied     */
    OBD_ERR_TX_FAILED,      /* Couldn't put the request on the bus           */
    OBD_ERR_NO_RESPONSE     /* Request sent, but no ECU answered in time     */
} obd_status_t;

/* What one ECU said in reply. */
typedef enum {
    OBD_REPLY_PENDING,      /* ECU said "working on it" but never finished   */
    OBD_REPLY_POSITIVE,     /* ECU confirmed the request succeeded           */
    OBD_REPLY_NEGATIVE      /* ECU refused; see `nrc` for the reason         */
} obd_reply_kind_t;

/* One ECU's reply. */
typedef struct {
    uint32_t         ecu_id;  /* CAN ID the ECU answered from (0x7E8...)      */
    obd_reply_kind_t kind;
    uint8_t          nrc;     /* Negative Response Code (only if NEGATIVE)    */
} obd_ecu_reply_t;

/* All ECU replies collected for one request. */
typedef struct {
    obd_ecu_reply_t replies[OBD_MAX_ECUS];
    int             count;    /* Number of valid entries in replies[]         */
} obd_result_t;

/* Common Negative Response Codes worth recognising. */
#define OBD_NRC_CONDITIONS_NOT_CORRECT 0x22  /* e.g. engine running          */
#define OBD_NRC_RESPONSE_PENDING       0x78  /* ECU needs more time          */

/*
 * Mode 0x04: ask every ECU to clear its stored DTCs (and freeze-frame data).
 *
 * Fills *result with each ECU's reply. Blocks for at least ~300 ms while
 * listening for answers (up to ~5 s if an ECU reports "response pending").
 */
obd_status_t obd_clear_dtcs(obd_result_t *result);

/* Human-readable text for an NRC byte (returns a generic string if unknown). */
const char *obd_nrc_str(uint8_t nrc);

#endif /* OBD_H */
