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
        Menu(MenuID::Config, terminal),
        controller_(controller),
        parser_(parser) {};

        int enter() override {};

    private:
        MCP2515* controller_;
        OBDParser* parser_;
};

#endif
