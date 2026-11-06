#include "DTCMenu.h"
#include <stdio.h>

// String literals used for menu outputs
static constexpr char normal_mode_fail_msg[] =
"MCP2515 Chip failed to go into normal mode!"
"Check hardware wiring!"
"\nPRESS ANY KEY TO RETURN TO MAIN MENU";

static constexpr char transmission_error[] =
"TRANSMISSION ERROR ENCOUNTERED! Check testboard wiring & power!\n";

static constexpr char no_response_error[] =
"Request sent, but no ECU responded!\n";

static constexpr char dtc_menu_msg[] =
"DTC HANDLER MENU\n"
"Input one of these keys to choose an option:\n"
"[1] Read stored DTC's\n"
"[2] Clear stored DTC's\n"
"[Esc] Return to Main Menu";

static constexpr char clear_confirm_msg[] =
"WARNING: This will clear ALL stored DTC's and freeze frame data!\n"
"Engine should be OFF with ignition ON.\n"
"Press 'Enter' to confirm, any other key to cancel.\n";

static constexpr char return_msg[] =
"\nPRESS ANY KEY TO RETURN TO DTC MENU";

int DTCMenu::enter() {
    // Set MCP2515 Into Normal Mode
    if (controller_->set_mode(0)) {
        // Mode Setting Failed, Display Configuration Error
        terminal_->display(normal_mode_fail_msg);

        terminal_->wait_key();
        return 1;
    }

    int state = 0;
    bool active = true;
    char input;
    char line_buffer[128] = {'0'};
    char nrc_buffer[64] = {'0'};
    ECUReply replies[8];
    int count = 0;
    int status = 0;
    while(active) {
        switch(state) {
            case 0:
                terminal_->clear();
                terminal_->display(dtc_menu_msg);

                // Choose menu option
                input = terminal_->wait_key();
                switch(input) {
                    case '1':
                        // Mode 3 not yet implemented
                        break;
                    case '2':
                        state = 1;
                        break;
                    case 27:
                        active = false;
                        state = 0;
                        break;
                    default:
                        state = 0;
                        break;
                }

                break;

            case 1:
                // Clear DTC confirmation screen
                terminal_->clear();
                terminal_->display(clear_confirm_msg);

                input = terminal_->wait_key();
                if (input == 13) {
                    state = 2;
                } else {
                    state = 0;
                }
                break;

            case 2:
                // Send mode 4 request and display results
                terminal_->clear();
                terminal_->display("Sending Mode 04 (clear DTC's)...\n");

                status = OBD_mode_4_request(replies, count);
                if (status == 1) {
                    // Transmission error already displayed
                    state = 0;
                    break;
                }

                if (status == 2) {
                    terminal_->display(no_response_error);
                } else {
                    int cleared = 0, refused = 0, unfinished = 0;

                    for (int i = 0; i < count; i++) {
                        switch(replies[i].kind) {
                            case 1:
                                snprintf(line_buffer, 128, "ECU 0x%03X: codes cleared\n", replies[i].id);
                                cleared++;
                                break;
                            case 2:
                                parser_->convert_NRC(replies[i].nrc, nrc_buffer, 64);
                                snprintf(line_buffer, 128, "ECU 0x%03X: refused, %s\n", replies[i].id, nrc_buffer);
                                refused++;
                                break;
                            default:
                                snprintf(line_buffer, 128, "ECU 0x%03X: said 'busy' but never finished\n", replies[i].id);
                                unfinished++;
                                break;
                        }
                        terminal_->display(line_buffer);
                    }

                    snprintf(line_buffer, 128, "Summary (ECU's, not DTC's): %d cleared, %d refused, %d unfinished\n",
                        cleared, refused, unfinished);
                    terminal_->display(line_buffer);
                }

                terminal_->display(return_msg);
                terminal_->wait_key();
                state = 0;
                break;
        }
    }

    return 0;
}

int DTCMenu::OBD_mode_4_request(ECUReply replies[8], int& count) {
    // Create Mode 4 Request Frame (no PID, just service ID)
    CAN_DFrame request_frame;
    CAN_DFrame response;
    count = 0;
    request_frame.id = 0x7DF;
    request_frame.DLC = 8;
    request_frame.Data[0] = 1;
    request_frame.Data[1] = 4;

    // Send CAN Frame
    if(controller_->transmit(request_frame)) {
        terminal_->display(transmission_error);
        terminal_->wait_key();
        return 1;
    }

    // Collect replies from every ECU until receive times out (no ECU talking).
    // Hard cap of 5 seconds in case an ECU keeps answering "response pending".
    absolute_time_t deadline = make_timeout_time_ms(5000);
    while (!time_reached(deadline)) {
        if (controller_->receive(response)) break;

        // Filter out bus traffic, ECU responses only!
        if (response.id < 0x7E8 || response.id > 0x7EF) continue;

        // Only single frame ISO-TP messages expected for mode 4
        if ((response.Data[0] & 0xF0) != 0x00) continue;

        // Positive reply: [01] [44], Negative reply: [03] [7F] [04] [NRC]
        bool positive = response.Data[1] == 0x44;
        bool negative = response.Data[1] == 0x7F && response.Data[2] == 0x04;
        if (!positive && !negative) continue;

        // Find existing slot for this ECU (pending -> final answer), or add new one
        int slot = 0;
        while (slot < count && replies[slot].id != response.id) slot++;
        if (slot == count) {
            if (count >= 8) continue;
            replies[slot].id = response.id;
            replies[slot].kind = 0;
            replies[slot].nrc = 0;
            count++;
        }

        if (positive) {
            replies[slot].kind = 1;
        } else if (response.Data[3] != 0x78) {
            // ECU refused, 0x78 means "response pending" so keep it pending
            replies[slot].kind = 2;
            replies[slot].nrc = response.Data[3];
        }
    }

    // Return 2 if no ECU responded
    return count ? 0 : 2;
}
