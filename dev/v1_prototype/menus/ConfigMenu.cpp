#include "ConfigMenu.h"
#include "terminal/USB_Terminal.h"
#include "can/MCP2515.h"

// String literals used for menu outputs
static constexpr char config_mode_fail_msg[] =
"MCP2515 Chip failed to go into configuration mode!"
"Check hardware wiring!"
"\nPRESS ANY KEY TO RETURN TO MAIN MENU"; 

static constexpr char config_menu_msg[] =
"CONFIGURATION MENU\n"
"Input one of these keys to choose an option:\n"
"[1] Change the CAN Controller Bitrate"
"[2] Read Mask/Filter Registers"
"[3] Manually Write to MCP2515 Register"
"[4] Manually Read value of MCP2515 Register"; 

static constexpr char bitrate_options_msg[] =
"\nBITRATE OPTIONS (Press Number to Select Corresponding Bitrate):"
"[1] 500Kbps"
"[2] 250Kbps"
"[3] 125Kbps"
"[Esc] Return to Config Menu\n";

static constexpr char bitrate_change_ok_msg[] = 
"Bitrate was changed successfully!"
"Press any key to continue";

static constexpr char bitrate_change_fail_msg[] = 
"Failed to change bitrate."
"Press any key to continue";

// Define Configuration Menu Implementation
int ConfigMenu::enter() {
    // Set MCP2515 Into Configuration Mode
    if (mcp2515->set_mode(1)) {
        // Mode Setting Failed, Display Configuration Error
        terminal_->display((char*)config_mode_fail_msg);

        terminal_->wait_key();
        return 1;
    }

    bool active = true;
    int state = 0;
    
    // Main Loop
    while (active) {
        switch(state) {
            case 0:
                // Clear screen
                terminal_->clear();
                terminal_->display(config_menu_msg);

                char input = terminal_->wait_key();
                switch(input) {
                    case '1':
                        state = 1;
                        break;
                    case '2':
                        state = 2;
                        break;
                    case '3':
                        break;
                    case '4':
                        break;
                    case 27:
                        // Escape key pressed, return to main menu
                        active = false;
                        break;
                    default:
                        // Invalid key pressed, refresh screen
                        break;
                }

                break;

            case 1:
                // Bitrate Changing Menu
                terminal_->clear();

                terminal_->display(bitrate_options_msg);

                char input = terminal_->wait_key();

                int status = 2;
                switch(input) {
                    case '1':
                        status = mcp2515->set_bitrate(500000);
                        break;
                    case '2':
                        status = mcp2515->set_bitrate(250000);
                        break;
                    case '3':
                        status = mcp2515->set_bitrate(125000);
                        break;
                    case 27:
                        state = 0;
                        break;
                    default:
                        // Let state machine refresh case 1
                        break;
                } 
                if (status == 0) {
                    // Show Set Bitmode Message OK
                    terminal_->display(bitrate_change_ok_msg);
                    terminal_->wait_key();
                } else if (status == 1) {
                    // Show Set Bitmode Failed
                    terminal_->display(bitrate_change_fail_msg);
                    terminal_->wait_key();
                }

            case 2:
                // 
            default:
                // Unknown state has been reached, return error code
                return 1;
        }
    }


    // State Machine Exited OK, Return Good
    return 0;
}