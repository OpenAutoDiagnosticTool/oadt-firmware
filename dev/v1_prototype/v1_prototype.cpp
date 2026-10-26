// Generic C++ Libraries
#include <stdio.h>

// Pi Pico Libraries
#include "pico/stdlib.h"
#include "hardware/watchdog.h"

// Main App Header
#include "app/OADT_App.h"

// Terminal Implementation Header
#include "terminal/USB_Terminal/USB_Terminal.h"

// Menu Headers
#include "menus/ConfigMenu/ConfigMenu.h"
#include "menus/DTCMenu/DTCMenu.h"
#include "menus/MainMenu/MainMenu.h"
#include "menus/SensorMenu/SensorMenu.h"

// OBD Parser Header
#include "obd/OBDParser.h"

int main()
{
    stdio_init_all();

    // TODO: Implement main app watchdog implementation
    // Example code for Raspberry Pi:
    /*
    // Watchdog example code
    if (watchdog_caused_reboot()) {
        printf("Rebooted by Watchdog!\n");
        // Whatever action you may take if a watchdog caused a reboot
    }
    
    // Enable the watchdog, requiring the watchdog to be updated every 100ms or the chip will reboot
    // second arg is pause on debug which means the watchdog will pause when stepping through code
    watchdog_enable(100, 1);
    
    // You need to call this function at least more often than the 100ms in the enable call to prevent a reboot
    watchdog_update();

    while (true) {
        printf("Hello, world!\n");
        sleep_ms(1000);
    }

    */

    // Instantiate Controller Class (Define Controller Pins Here)
    MCP2515 controller = MCP2515(

    );

    // Instantiate Terminal Class
    USB_Terminal terminal = USB_Terminal();

    // Instantiate OBD Parser
    OBDParser parser = OBDParser();

    // Instantiate Menus
    MainMenu main = MainMenu(&terminal);
    ConfigMenu config = ConfigMenu(&terminal, &controller);
    DTCMenu dtc = DTCMenu(&terminal, &controller, &parser);
    SensorMenu sensor = SensorMenu(&terminal, &controller, &parser);

    Menu* menus[4] = {&main, &config, &dtc, &sensor};

    // Instantiate App Class
    OADT_App app = OADT_App(&terminal, &controller, menus, &parser, 4);

    // Initialize and go into main app logic.
    app.init();
}
