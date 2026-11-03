#include "SensorMenu.h"
#include "can/CanFrame.h"

// String literals used for menu outputs
static constexpr char normal_mode_fail_msg[] =
"MCP2515 Chip failed to go into normal mode!"
"Check hardware wiring!"
"\nPRESS ANY KEY TO RETURN TO MAIN MENU"; 

static constexpr char transmission_error[] =
"\nTRANSMISSION ERROR ENCOUNTERED! Check testboard wiring & power!\n";

static constexpr char reception_error[] = 
"\nRECEIVER ERROR ENCOUNTERED! Check testboard wiring & power!\n";

int SensorMenu::enter() {
    // Set MCP2515 Into Normal Mode
    if (mcp2515->set_mode(0)) {
        // Mode Setting Failed, Display Configuration Error
        terminal_->display((char*)normal_mode_fail_msg);

        terminal_->wait_key();
        return 1;
    }

    int request_PID = 0x00;
    
    // Create PID 0x00 Request Frame
    CAN_DFrame request_frame;
    CAN_DFrame response;
    request_frame.id = 0x7E8;
    request_frame.DLC = 8;
    request_frame.Data[0] = 2;
    request_frame.Data[1] = 1;
    for (int request_PID = 0x00; request_PID <= 0xC0; request_PID+=0x20) {
        // Setup next CAN Data frame
        request_frame.Data[3] = request_PID;

        // Send CAN Frame
        if(mcp2515->transmit(request_frame)) {
            terminal_->display(transmission_error);
            terminal_->wait_key();
            return 1;
        }

        // Receive Frame
        if(mcp2515->receive(response)) {
            terminal_->display(reception_error);
            terminal_->wait_key();
            return 1;
        }


    }


    



    return 0;
}