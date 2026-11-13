#include "ConfigMenu.h"
#include "terminal/USB_Terminal.h"
#include "can/MCP2515.h"
#include <stdint.h>
#include <stdio.h>

// String literals used for menu outputs
static constexpr char config_mode_fail_msg[] =
"MCP2515 Chip failed to go into configuration mode!\n"
"Check hardware wiring!\n"
"\nPRESS ANY KEY TO RETURN TO MAIN MENU"; 

static constexpr char config_menu_msg[] =
"CONFIGURATION MENU\n"
"Input one of these keys to choose an option:\n"
"[1] Change the CAN Controller Bitrate\n"
"[2] Read Mask/Filter Registers\n"
"[3] Manually Write to MCP2515 Register\n"
"[4] Manually Read value of MCP2515 Register\n"
"[5] Reset MCP2515"; 

static constexpr char bitrate_options_msg[] =
"BITRATE OPTIONS\n"
"(Press Number to Select Corresponding Bitrate):\n"
"[1] 500Kbps\n"
"[2] 250Kbps\n"
"[3] 125Kbps\n"
"[Esc] Return to Config Menu\n\n";

static constexpr char bitrate_change_ok_msg[] = 
"Bitrate was changed successfully!\n"
"Bitrate Changed To: ";


static constexpr char bitrate_change_fail_msg[] = 
"Failed to change bitrate.\n"
"Press any key to continue";

static constexpr char manual_reg_write_prompt[] = 
"MANUAL CHIP REGISTER WRITE MENU\n"
"[Enter] Write to Register\n"
"[Esc] Return to Config Menu\n\n";

static constexpr char byte_format_msg[] = 
"Formats:\n"
"Unsigned Int (0-127)\n"
"Two-digit Hexadecimal 0xnn (case-insensitive)\n"
"Eight-bit Binary bnnnnnnnn\n\n";

static constexpr char byte_invalid_msg[] = "\nEntered register byte value is not in the correct format!";

static constexpr char invalid_register_msg[] = 
"\nEntered register value is not a valid register!\n"
"Register address must be from 0x00 to 0x7F!\n";

static constexpr char banned_register_msg[] = 
"\n\nEntered register value is banned from manual writing!\n"
"Banned registers incude:\n"
"All data registers TXBnSIDH-TXBnD7, RXBnSIDH-RXBnD7\n"
"BFPCTRL, TXRTSCTRL, CANINTF, EFLG\n";

static constexpr char manual_reg_read_prompt[] = 
"MANUAL CONTROL REGISTER READ MENU\n"
"[Enter] Read Register\n"
"[Esc] Return to Config Menu\n\n";

static constexpr char address_input_prompt[] = 
"8-Bit Register Address (Ex: 0x0E, b00001100, 119) >>> ";

static constexpr char mask_register_prompt[] = 
"RX Buffer Mask & Filter Registers [Press Any Key to Return]:";

static constexpr char confirm_reset_chip[] = 
"Are you sure that you want to reset the chip? Press 'Enter' to Confirm.\n";

// Define Configuration Menu Implementation
int ConfigMenu::enter() {
    // TODO: Add option to change from standard to extended frames.

    // Set MCP2515 Into Configuration Mode
    if (mcp2515->set_mode(4)) {
        // Mode Setting Failed, Display Configuration Error
        terminal_->display(config_mode_fail_msg);

        terminal_->wait_key();
        return 1;
    }

    bool active = true;
    bool valid = false;
    int bitrate = 500000;
    int state = 0;
    char input;
    char input_line[32];
    uint8_t input_byte;
    uint8_t reg;
    int status;
    char* end;
    
    // Main Loop
    while (active) {
        switch(state) {
            case 0:
                // Clear screen
                terminal_->clear();
                terminal_->display(config_menu_msg);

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
                    case '4':
                        state = 4;
                        break;
                    case '5':
                        state = 5;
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

                input = terminal_->wait_key();

                status = 2;
                switch(input) {
                    case '1':
                        bitrate = 500000;
                        break;
                    case '2':
                        bitrate = 250000;
                        break;
                    case '3':
                        bitrate = 125000;
                        break;
                    case 27:
                        state = 0;
                        status = 1;
                        break;
                    default:
                        status = 1;
                        break;
                }

                if (status == 1) { 
                    // User pressed escape, return to config menu
                    break;
                }

                status = mcp2515->set_bitrate(bitrate);

                if (status == 0) {
                    // Show Set Bitmode Message OK
                    terminal_->display(bitrate_change_ok_msg);
                    terminal_->display(bitrate/1000);
                    terminal_->display("Kbps\n");
                    terminal_->display("\nPRESS ANY KEY TO RETURN TO BITRATE MENU");

                    terminal_->wait_key();
                } else if (status == 1) {
                    // Show Set Bitmode Failed
                    terminal_->display(bitrate_change_fail_msg);
                    terminal_->wait_key();
                }
                break;
            case 2:
                // MCP2515 RX Mask & Filter Submenu
                terminal_->clear();
                terminal_->display(mask_register_prompt);
                valid = true;

                uint8_t sidh, sidl, eid8, eid0; 

                for (int i = 0; i < 3; i++) {
                    input_byte = 4 * i;
                    if (valid) {
                        if (mcp2515->read_register(input_byte, sidh) || 
                            mcp2515->read_register(input_byte+1, sidl) || 
                            mcp2515->read_register(input_byte+2, eid8) || 
                            mcp2515->read_register(input_byte+3, eid0)
                        ) {
                            valid = false;
                            continue;
                        }
                        
                        terminal_->display("\n\nRX Filter ");
                        terminal_->display(i);
                        terminal_->display("\nSIDH: ");
                        terminal_->display_byte_hex(sidh);
                        terminal_->display(" SIDL: ");
                        terminal_->display_byte_hex(sidl);
                        terminal_->display(" EID8: ");
                        terminal_->display_byte_hex(eid8);
                        terminal_->display(" EID0: ");
                        terminal_->display_byte_hex(eid0);
                    } else {
                        state = 0;
                        break;
                    }

                }

                for (int i = 0; i < 3; i++) {
                    input_byte = (4 * i) + 0x10;
                    if (valid) {
                        if (mcp2515->read_register(input_byte, sidh) || 
                            mcp2515->read_register(input_byte+1, sidl) || 
                            mcp2515->read_register(input_byte+2, eid8) || 
                            mcp2515->read_register(input_byte+3, eid0)
                        ) {
                            valid = false;
                            continue;
                        }

                        terminal_->display("\n\nRX Filter ");
                        terminal_->display(i+3);
                        terminal_->display("\nSIDH: ");
                        terminal_->display_byte_hex(sidh);
                        terminal_->display(" SIDL: ");
                        terminal_->display_byte_hex(sidl);
                        terminal_->display(" EID8: ");
                        terminal_->display_byte_hex(eid8);
                        terminal_->display(" EID0: ");
                        terminal_->display_byte_hex(eid0);
                    } else {
                        state = 0;
                        break;
                    }
                }

                for (int i = 0; i < 2; i++) {
                    input_byte = (4 * i) + 0x20;
                    if (valid) {
                        if (mcp2515->read_register(input_byte, sidh) || 
                            mcp2515->read_register(input_byte+1, sidl) || 
                            mcp2515->read_register(input_byte+2, eid8) || 
                            mcp2515->read_register(input_byte+3, eid0)
                        ) {
                            valid = false;
                            continue;
                        }

                        terminal_->display("\n\nRX Mask ");
                        terminal_->display(i);
                        terminal_->display("\nSIDH: ");
                        terminal_->display_byte_hex(sidh);
                        terminal_->display(" SIDL: ");
                        terminal_->display_byte_hex(sidl);
                        terminal_->display(" EID8: ");
                        terminal_->display_byte_hex(eid8);
                        terminal_->display(" EID0: ");
                        terminal_->display_byte_hex(eid0);
                    } else {
                        state = 0;
                        break;
                    }
                }

                terminal_->wait_key();
                state = 0;
                break;
            case 3:
                // Manual Register Write Submenu
                terminal_->clear();
                terminal_->display(manual_reg_write_prompt);
                terminal_->display(byte_format_msg);

                terminal_->display("ADDRESS BYTE\n");
                terminal_->display(address_input_prompt);
                valid = true;

                status = terminal_->wait_byte(input_byte);
                if (status == 1) {
                    // Error reached due to invalid input
                    terminal_->display(byte_invalid_msg);
                    valid = false;
                } else if (status == 2) {
                    state = 0;
                    break;
                }

                if (valid) {
                    terminal_->display("\n\nREGISTER VALUE BYTE\n");
                    terminal_->display(address_input_prompt);

                    status = terminal_->wait_byte(reg);
                    if (status == 1) {
                        // Error reached due to invalid input
                        terminal_->display(byte_invalid_msg);
                        valid = false;
                    } else if (status == 2) {
                        state = 0;
                        break;
                    }
                }

                if (valid) {
                    switch(mcp2515->safe_write_register(input_byte, reg)) {
                        case 0:
                            // Send register_read value
                            if (mcp2515->read_register(input_byte, reg)) {
                                // Register is not a valid chip register.
                                terminal_->display(invalid_register_msg);
                                valid = false;
                            } else {
                                // Display value read from the register.
                                terminal_->display("\n\nResponse: ");
                                terminal_->display_byte(reg);
                                terminal_->display("\n");
                            }
                            break;
                        case 1:
                            terminal_->display(invalid_register_msg);
                            break;
                        case 2:
                            terminal_->display(banned_register_msg);
                            break;
                        default:
                            // Unhandled state
                            return 1;
                    }
                }    
                    
                // Get user input, they can press "Esc" to leave menu
                input = terminal_->wait_key();
                if (input == 27) state = 0;

                break;
            case 4:
                // Manual Register Read Submenu
                terminal_->clear();
                terminal_->display(manual_reg_read_prompt);
                terminal_->display(byte_format_msg);
                terminal_->display(address_input_prompt);

                status = terminal_->wait_byte(input_byte);
                if (status == 1) {
                    // Error reached due to invalid input
                    terminal_->display(byte_invalid_msg);
                    valid = false;
                } else if (status == 2) {
                    state = 0;
                    break;
                } else {
                    // Valid input received, continue to main logic.
                    // Send register_read value
                    if (mcp2515->read_register(input_byte, reg)) {
                        // Register is not a valid chip register.
                        terminal_->display(invalid_register_msg);
                    } else {
                        // Display value read from the register.
                        terminal_->display("\nResponse: ");
                        terminal_->display_byte(reg);
                        terminal_->display("\n");
                    }

                }
                
                // Get user input, they can press "Esc" to leave menu
                input = terminal_->wait_key();
                if (input == 27) state = 0;

                break;
            case 5:
                terminal_->display(confirm_reset_chip);
                
                input = terminal_->wait_key();
                if (input == 27) {
                    state = 0;
                    break;
                }

                // Chip reset command menu
                mcp2515->reset();
                terminal_->display("\n\nMCP2515 Reset!");

                state = 0;
                terminal_->wait_key();

                break;
            default:
                // Unknown state has been reached, return error code
                return 1;
        }
    }


    // State Machine Exited OK, Return Good
    return 0;
}