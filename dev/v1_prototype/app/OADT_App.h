// Header Guards
#ifndef OADT_App_H
#define OADT_App_H

#include "AppConfigSettings.h"
#include "menus/Menu.h"
#include "terminal/USB_Terminal/USB_Terminal.h"
#include "can/mcp2515/MCP2515.h"
#include "obd/OBDParser.h"

class OADT_App {
    public:
        // Constructor with abstractions to allow flexibility in implementation.
        OADT_App(
            Terminal* terminal,
            CANController* controller,
            Menu** menus,
            OBDParser* parser,
            int num_menus
        ) :
        terminal_(terminal),
        can_controller_(controller),
        menus_(menus),
        parser_(parser),
        num_menus_(num_menus) {};

        int init();
        int read_state();
        void start_menu(MenuID);
        void shutdown();

    private:
        AppConfigSettings config_;
        Terminal* terminal_;
        CANController* can_controller_;
        Menu** menus_;
        OBDParser* parser_;
        int num_menus_;
};

#endif