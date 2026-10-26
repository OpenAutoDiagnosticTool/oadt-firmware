// Header Guards
#ifndef SENSOR_DATA_MENU_H
#define SENSOR_DATA_MENU_H

#include "terminal/Terminal.h"
#include "can/mcp2515/MCP2515.h"
#include "../Menu.h"

class SensorMenu : public Menu {
    public:
        // Define Constructor
        SensorMenu(
        Terminal* terminal, 
        MCP2515* controller,
        OBDParser* parser) : 
        Menu(MenuID::Config, terminal),
        mcp2515(controller) {};

        int enter() override {};

    private:
    
        MCP2515* mcp2515;
};

#endif