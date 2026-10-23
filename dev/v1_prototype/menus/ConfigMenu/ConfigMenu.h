// Header Guards
#ifndef CONFIG_MENU_H
#define CONGIH_MENU_H

#include "Terminal.h"
#include "CANController.h"
#include "Menu.h"

class ConfigMenu : public Menu {
    public:
        // Define Constructor
        ConfigMenu(
        Terminal* terminal, 
        MCP2515* controller) : 
        Menu(MenuID::Config, terminal),
        mcp2515(controller) {};

        int enter() override {};

    private:
        MCP2515* mcp2515;
};
#endif