// Header Guards
#ifndef DTC_MENU_H
#define DTC_MENU_H

#include "terminal/USB_Terminal.h"
#include "can/MCP2515.h"
#include "Menu.h"
#include "obd/OBDParser.h"

class DTCMenu : public Menu {
    public:
        // Define Constructor
        constexpr DTCMenu(
        USB_Terminal* terminal,
        MCP2515* controller,
        OBDParser* parser) :
        Menu(MenuID::DTC, terminal),
        controller_(controller),
        parser_(parser) {};

        int enter() override;

    private:
        // One ECU's reply to a Mode 4 request
        struct ECUReply {
            uint16_t id;    // CAN ID the ECU answered from (0x7E8 - 0x7EF)
            uint8_t kind;   // 0 = pending, 1 = cleared, 2 = refused
            uint8_t nrc;    // Negative Response Code (only if refused)
        };

        // One ECU's reply to a Mode 3 request (may span multiple ISO-TP frames)
        struct ECUDTCs {
            uint16_t id = 0;            // CAN ID the ECU answered from (0x7E8 - 0x7EF)
            uint8_t kind = 0;           // 0 = pending/incomplete, 1 = received, 2 = refused
            uint8_t nrc = 0;            // Negative Response Code (only if refused)
            uint16_t length = 0;        // Total payload length the ECU said it would send
            uint16_t received = 0;      // Payload bytes received so far
            uint8_t next_seq = 0;       // Next expected consecutive frame sequence number
            uint8_t payload[64] = {0};  // [43] [count] [DTC hi] [DTC lo] ... (up to 31 DTC's)
        };

        int OBD_mode_3_request(ECUDTCs results[8], int& count);
        int OBD_mode_4_request(ECUReply replies[8], int& count);
        int send_flow_control(uint16_t ecu_id);

        MCP2515* controller_;
        OBDParser* parser_;

        // Mode 3 results kept in static storage instead of on the stack (~600 bytes)
        ECUDTCs dtc_results_[8] = {};
};

#endif
