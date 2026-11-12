#include "MainMenu.h"
#include <stdio.h>

// String literals used for menu outputs
// Boot Message
static constexpr char boot_msg[] = 
"Device connnected successfully! Press any key to continue!";

// Main Menu Message
static constexpr char main_menu_msg[] =
"OADT App\nInput one of these keys to choose an option:\n"
"[1] Enter Configuration Menu\n"
"[2] Enter Sensor Data Menu\n"
"[3] Enter DTC Handler Menu\n"
"[Enter] Refresh Main Menu\n"
"[Esc] Quit Program\n";

// Shutdown Confirmation Message
static constexpr char shutdown_confirm_msg[] =
"Are you sure you want to quit? Press enter to confirm.\n";

static constexpr char shutdown_msg[] =
"Shutting down OADT App...\n"
"Please disconnect the device and reconnect to reinitialize.\n";

int MainMenu::enter() {        
    // Wait Until the Micro-USB is connected to computer
    while (!stdio_usb_connected()) sleep_ms(100);

    // Display boot message once Micro-USB is connected
    terminal_->display(boot_msg);

    // Hide terminal cursor
    terminal_->hide_cursor();

    // Wait for user input to be pressed
    terminal_->wait_key();

    // Built-in initial hardware checks here
    bool hardware_ok = true;
    if (!hardware_ok) {
        // Display device diagnostics display here
    }

    uint8_t state = 0;
    bool active = true;
    char input;

    // Main state machine loop, needs to be broken out of w/break statement
    while (active) {
        switch(state) {
            case 0:
                // Entry point: clear screen and write main menu
                terminal_->clear();
                terminal_->display((char*)main_menu_msg);

                // Wait for user input, determine next state based off of this
                input = terminal_->wait_key();
                switch(input) {
                    case '1':
                        state = 1;
                        break;
                    case '2':
                        state = 2;
                        break;
                    case '3':
                        state = 3;
                        break;
                    case 13:
                        // Enter pressed, refresh screen
                        state = 0;
                        break;
                    case 27:
                        // Esc pressed, go into shutdown screen
                        state = 4;
                        break;
                    default:
                        // Non-valid input entered, simply refresh screen.
                        break;
                }
                break;
            case 1:
                // Go into config menu
                if (config_menu->enter()) {
                    // Config Menu Returned Error

                    // Display error msg?
                } else {
                    // Config Menu Returned OK
                }

                state = 0;
                break;
            case 2:
                if (sensor_menu->enter()) {
                    // Sensor menu returned error
                } else {
                    // Sensor menu returned OK
                }

                state = 0;
                break;
            case 3:
                if (dtc_menu->enter()) {
                    // DTC menu returned error
                } else {
                    // Sensor menu returned OK

                }

                state = 0;
                break;
            case 4:
                // Shutdown Confirmation Menu
                terminal_->display((char*)shutdown_confirm_msg);                

                input = terminal_->wait_key();
                if (input == 13) {
                    state = 5;
                } else {
                    state = 0;
                }
                break;
            case 5:
                // Shutdown activated;
                active = false;
                terminal_->display((char*)shutdown_msg);
                sleep_ms(3000);
                terminal_->clear();
                while (stdio_usb_connected()) sleep_ms(100);
                
                break;
            default:
                // Unknown state machine state reached, error code returned.
                return 1;
        }
    }

    // Return back to called top-level script
    return 0;
}