/*
 * obd.c - OBD-II service implementation.
 *
 * OBD-II messages ride inside CAN frames using a tiny wrapper called
 * ISO-TP. For short messages (up to 7 bytes) it is a "single frame":
 *
 *   byte 0      : length of the message that follows (low nibble)
 *   byte 1      : service ID (request) / service ID + 0x40 (positive reply)
 *   byte 2..7   : parameters (unused bytes are padding)
 *
 * A negative reply instead looks like:  [len] 7F [service] [reason code]
 */
#include "obd.h"

#include "pico/stdlib.h"
#include "mcp2515.h"
#include "config.h"

/* ---------- Protocol constants ---------- */
#define SID_CLEAR_DTC         0x04   /* Service 04: clear trouble codes        */
#define POSITIVE_REPLY_OFFSET 0x40   /* Positive reply SID = request SID + 0x40*/
#define NEGATIVE_REPLY_SID    0x7F   /* Marks a "request refused" message      */

#define ISOTP_TYPE_MASK       0xF0   /* High nibble of byte 0: frame type      */
#define ISOTP_TYPE_SINGLE     0x00   /* 0 = single frame                       */
#define ISOTP_LEN_MASK        0x0F   /* Low nibble of byte 0: payload length   */

/* ---------- Timing ---------- */
#define REPLY_WINDOW_MS       300    /* Normal time to wait for ECU replies    */
#define PENDING_WINDOW_MS     5000   /* Extended wait after "response pending" */

/* ====================================================================== */
/* Helpers                                                                */
/* ====================================================================== */

/* Is this CAN ID one an ECU would use to answer an OBD request? */
static bool is_obd_response_id(uint32_t id) {
    return id >= OBD_RESPONSE_ID_MIN && id <= OBD_RESPONSE_ID_MAX;
}

/* Find the slot already used for this ECU, or claim a new one.
 * One ECU may reply twice (a "pending" message, then the final answer),
 * so we update its existing entry instead of listing it twice.
 * Returns NULL only if the table is full (can't happen with 8 valid IDs). */
static obd_ecu_reply_t *find_or_add_reply(obd_result_t *result, uint32_t ecu_id) {
    for (int i = 0; i < result->count; i++) {
        if (result->replies[i].ecu_id == ecu_id) return &result->replies[i];
    }
    if (result->count >= OBD_MAX_ECUS) return NULL;

    obd_ecu_reply_t *slot = &result->replies[result->count++];
    slot->ecu_id = ecu_id;
    slot->kind   = OBD_REPLY_PENDING;
    slot->nrc    = 0;
    return slot;
}

/* Interpret one received frame as a reply to our Mode 04 request and record
 * it in the result. Returns true if the ECU asked for extra time. */
static bool handle_clear_dtc_reply(const can_frame_t *frame, obd_result_t *result) {
    /* Only single-frame ISO-TP messages are expected for Mode 04. */
    if ((frame->data[0] & ISOTP_TYPE_MASK) != ISOTP_TYPE_SINGLE) return false;
    uint8_t length = frame->data[0] & ISOTP_LEN_MASK;

    obd_ecu_reply_t *reply = find_or_add_reply(result, frame->id);
    if (reply == NULL) return false;

    /* Positive reply: [01] [44] -> "04 + 0x40 = 44" means success. */
    if (length >= 1 && frame->data[1] == (SID_CLEAR_DTC + POSITIVE_REPLY_OFFSET)) {
        reply->kind = OBD_REPLY_POSITIVE;
        return false;
    }

    /* Negative reply: [03] [7F] [04] [reason] */
    if (length >= 3 &&
        frame->data[1] == NEGATIVE_REPLY_SID &&
        frame->data[2] == SID_CLEAR_DTC) {

        uint8_t nrc = frame->data[3];
        if (nrc == OBD_NRC_RESPONSE_PENDING) {
            reply->kind = OBD_REPLY_PENDING;   /* final answer still to come */
            return true;                       /* ask caller to keep waiting */
        }
        reply->kind = OBD_REPLY_NEGATIVE;
        reply->nrc  = nrc;
    }
    return false;
}

/* ====================================================================== */
/* Public API                                                             */
/* ====================================================================== */

obd_status_t obd_clear_dtcs(obd_result_t *result) {
    result->count = 0;

    /* Build the request: a single-frame ISO-TP message, 1 byte long (just
     * the service ID 0x04), padded with zeros to a full 8-byte frame. */
    can_frame_t request = {
        .id   = OBD_REQUEST_ID,                     /* broadcast to all ECUs */
        .dlc  = 8,
        .data = { 0x01, SID_CLEAR_DTC, 0, 0, 0, 0, 0, 0 }
    };

    /* Discard old traffic so we only look at replies to THIS request. */
    mcp2515_flush_rx();

    if (mcp2515_send(&request) != MCP2515_OK) {
        return OBD_ERR_TX_FAILED;
    }

    /* Listen for replies until the window closes. If an ECU says
     * "response pending", we push the deadline out to give it more time. */
    absolute_time_t deadline = make_timeout_time_ms(REPLY_WINDOW_MS);
    while (!time_reached(deadline)) {
        can_frame_t frame;
        if (!mcp2515_receive(&frame))        continue;   /* nothing yet     */
        if (!is_obd_response_id(frame.id))   continue;   /* not from an ECU */

        if (handle_clear_dtc_reply(&frame, result)) {
            deadline = make_timeout_time_ms(PENDING_WINDOW_MS);
        }
    }

    return (result->count > 0) ? OBD_OK : OBD_ERR_NO_RESPONSE;
}

const char *obd_nrc_str(uint8_t nrc) {
    switch (nrc) {
        case OBD_NRC_CONDITIONS_NOT_CORRECT:
            return "conditions not correct (turn engine off, ignition on)";
        case 0x11: return "service not supported";
        case 0x12: return "sub-function not supported";
        case 0x13: return "incorrect message length";
        case 0x31: return "request out of range";
        default:   return "unknown reason";
    }
}
