// Header Guards
#ifndef DTC_MENU_H
#define DTC_MENU_H

#include "terminal/Terminal.h"
#include "can/mcp2515/MCP2515.h"
#include "../Menu.h"
#include "obd/OBDParser.h"

class DTCMenu : public Menu {
    public:
        // Define Constructor
        DTCMenu(
        Terminal* terminal, 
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
