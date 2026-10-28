// Header Guards
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include "terminal/Terminal.h"
#include "can/mcp2515/MCP2515.h"
#include "../Menu.h"

class MainMenu : public Menu {
    public:
        // Define Constructor
        MainMenu(Terminal* terminal) : Menu(MenuID::Main, terminal) {};

        int enter() override {};

    private:
        MCP2515* mcp2515;
};

#endif
