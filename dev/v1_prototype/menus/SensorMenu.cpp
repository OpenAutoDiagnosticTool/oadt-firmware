#include "SensorMenu.h"

// String literals used for menu outputs
static constexpr char config_mode_fail_msg[] =
"MCP2515 Chip failed to go into normal mode!"
"Check hardware wiring!"
"\nPRESS ANY KEY TO RETURN TO MAIN MENU"; 


int SensorMenu::enter() {
    // Set MCP2515 Into Normal Mode
    if (mcp2515->set_mode(2)) {
        // Mode Setting Failed, Display Configuration Error
        terminal_->display((char*)config_mode_fail_msg);

        terminal_->wait_key();
        return 1;
    }

    
    return 0;
}