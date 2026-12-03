// Generic C++ Libraries
#include <stdio.h>

// Pi Pico Libraries
#include "pico/stdlib.h"

// Custom Class Headers
#include "can/MCP2515.h"
#include "terminal/USB_Terminal.h"
#include "obd/OBDParser.h"
#include "menus/ConfigMenu.h"
#include "menus/DTCMenu.h"
#include "menus/MainMenu.h"
#include "menus/SensorMenu.h"

// Define Hardware Pin Wiring
#define SPI_PORT 0
#define RESET_PIN 27
#define CS_PIN 17
#define MISO_PIN 16
#define MOSI_PIN 19
#define SCK_PIN 18
#define INT_PIN 20
#define CAN_STATUS_LED_PIN 13
#define CAN_ERROR_LED_PIN 14

// Statically Initialize Controller Class (Define Controller Pins Here)
constinit MCP2515 controller{
    SPI_PORT, RESET_PIN, CS_PIN, MISO_PIN, MOSI_PIN, 
    SCK_PIN, INT_PIN, CAN_STATUS_LED_PIN, CAN_ERROR_LED_PIN
};

// Statically Initialize Terminal Class
constinit USB_Terminal terminal{};

// Statically Initialize OBD Parser
constinit OBDParser parser{};

// Statically Initialize All Menus
constinit ConfigMenu config_menu{&terminal, &controller};

constinit SensorMenu sensor_menu{&terminal, &controller, &parser};
constinit DTCMenu dtc_menu{&terminal, &controller, &parser};
constinit MainMenu main_menu{&terminal, &config_menu, &sensor_menu, &dtc_menu};

int main()
{
    // Enable on-board LED when booted
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_LED_PIN, 1);

    stdio_init_all();

    // Main App Loop (init() -> run menus -> init() -> ...)
    while (true) {        
        
        // Initialize Terminal
        terminal.init();
        
        // Initialize Controller
        controller.init();

        // Enter into entrypoint (main menu)
        main_menu.enter();

        // Test Debugging Probe
        /*
        gpio_put(PICO_DEFAULT_LED_PIN, 1);
        sleep_ms(500);
        gpio_put(PICO_DEFAULT_LED_PIN, 0);
        sleep_ms(500);
        */
    }

    return 1;
}
