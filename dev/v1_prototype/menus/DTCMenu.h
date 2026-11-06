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

        int OBD_mode_4_request(ECUReply replies[8], int& count);

        MCP2515* controller_;
        OBDParser* parser_;
};

#endif
