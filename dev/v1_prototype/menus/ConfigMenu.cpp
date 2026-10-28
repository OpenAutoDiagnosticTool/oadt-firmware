#include "ConfigMenu.h"
#include "terminal/Terminal.h"
#include "can/mcp2515/MCP2515.h"

// Define Configuration Menu Implementation
int ConfigMenu::enter() {
    // Set MCP2515 Into Configuration Mode
    if (mcp2515->set_mode(1)) {
        // Mode Setting Failed, Display Configuration Error

        return 1;
    }

    // Main Loop



    // State Machine Exited OK, Return Good
    return 0;
}