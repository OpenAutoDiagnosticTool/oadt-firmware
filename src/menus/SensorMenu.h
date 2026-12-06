// Header Guards
#ifndef SENSOR_DATA_MENU_H
#define SENSOR_DATA_MENU_H

#include "terminal/USB_Terminal.h"
#include "obd/OBDParser.h"
#include "can/MCP2515.h"
#include "Menu.h"

class SensorMenu : public Menu {
    public:
        // Define Constructor
        constexpr SensorMenu(
        USB_Terminal* terminal, 
        MCP2515* controller,
        OBDParser* parser) : 
        Menu(MenuID::Sensor, terminal),
        mcp2515(controller),
        parser(parser) {};

        int enter() override;

    private:
        int OBD_mode_1_request(uint8_t pid, CAN_DFrame& response);
        int OBD_mode_2_request(uint8_t pid, CAN_DFrame& response);
        long long display_supported_PIDs(const uint8_t supported_PIDs[32]);
        void poll_PIDs(const uint8_t PIDs[32], const char* header);
        void display_freeze_frame();
            
        MCP2515* mcp2515;
        OBDParser* parser;
};

#endif