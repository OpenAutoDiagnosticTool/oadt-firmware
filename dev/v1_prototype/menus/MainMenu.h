// Header Guards
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include "terminal/USB_Terminal.h"
#include "can/MCP2515.h"
#include "Menu.h"
#include "ConfigMenu.h"
#include "DTCMenu.h"
#include "SensorMenu.h"

class MainMenu : public Menu {
    public:
        // Define Constructor
        constexpr MainMenu(
        USB_Terminal* terminal,
        ConfigMenu* config_menu,
        SensorMenu* sensor_menu,
        DTCMenu* dtc_menu) 
        : Menu(MenuID::Main, terminal),
        config_menu(config_menu),
        dtc_menu(dtc_menu),
        sensor_menu(sensor_menu) {};

        int enter() override {};

    private:
        ConfigMenu* config_menu;
        DTCMenu* dtc_menu;
        SensorMenu* sensor_menu;

};

#endif
