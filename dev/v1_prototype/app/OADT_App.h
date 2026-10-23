// Header Guards
#ifndef OADT_App_H
#define OADT_App_H

#include "AppConfigSettings.h"
#include "Menu.h"
#include "USB_Terminal.h"
#include "MCP2515_Handler.h"

class OADT_App {
    public:
        int init(AppConfigSettings);
        int read_state();
        void start_menu(MenuID);
        void shutdown();

    private:
        AppConfigSettings config;
        Terminal* terminal;
        CANController* can_controller;
        Menu* menus[4];
        OBDParser* parser;
};

#endif