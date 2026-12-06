#include "SensorMenu.h"
#include "can/CanFrame.h"
#include "obd/OBDParser.h"
#include <stdio.h>

// String literals used for menu outputs
static constexpr char normal_mode_fail_msg[] =
"MCP2515 Chip failed to go into normal mode!"
"Check hardware wiring!"
"\nPRESS ANY KEY TO RETURN TO MAIN MENU"; 

static constexpr char transmission_error[] =
"TRANSMISSION ERROR ENCOUNTERED! Check testboard wiring & power!\n";

static constexpr char reception_error[] = 
"RECEIVER ERROR ENCOUNTERED! Check testboard wiring & power!\n";

static constexpr char sensor_menu_msg[] = 
"SENSOR DATA MENU\n"
"Input one of these keys to choose an option:\n"
"[1] Poll PID's\n"
"[2] Snapshot all supported PID's\n"
"[3] Show freezeframe data\n"
"[Esc] Return to Main Menu";

static constexpr char active_polling_msg[] =
"POLL PID'S MENU\n"
"Input one of these keys to choose an option:\n"
"[1] Poll all supported PID's (PID's supported by parser and ECU)\n"
"[2] Poll sensor data only (live engine sensors)\n"
"[Esc] Return to Sensor Menu\n"
"While polling: Press 'S' to Pause/Resume (Snapshot), 'Esc' to Stop Polling\n";

static constexpr char poll_return_msg[] =
"\n\nPRESS ANY KEY TO RETURN TO POLL PID'S MENU";

// One line header redrawn every polling refresh (keeps total output short enough to avoid scrolling)
static constexpr char polling_header_msg[] =
"LIVE DATA (PID's supported by parser and ECU)   [S] Pause/Resume   [Esc] Stop";

static constexpr char live_sensors_header_msg[] =
"LIVE SENSORS (ENGINE CHARACTERIZATION)   [S] Pause/Resume   [Esc] Stop";

static constexpr char no_live_sensors_msg[] =
"No live sensors supported by this vehicle!";

// Live sensor PID's polled by "Poll sensor data only" (same bitmask format as parser_supported_PIDs).
// Byte n covers PIDs (n*8) to (n*8 + 7), MSB = lowest PID: bit for a PID is 0x80 >> (PID % 8)
static constexpr uint8_t live_sensor_PIDs[32] = {
    0x0C,   // PIDs 0x00-0x07: 0x04 engine load, 0x05 coolant temp
    0x1F,   // PIDs 0x08-0x0F: 0x0B MAP, 0x0C RPM, 0x0D vehicle speed, 0x0E timing advance, 0x0F intake air temp
    0xC0,   // PIDs 0x10-0x17: 0x10 MAF air flow, 0x11 throttle position
    0x01,   // PIDs 0x18-0x1F: 0x1F run time since engine start
    0x00,   // PIDs 0x20-0x27
    0x01,   // PIDs 0x28-0x2F: 0x2F fuel tank level
    0x00, 0x00, 0x00,   // PIDs 0x30-0x47
    0x40,   // PIDs 0x48-0x4F: 0x49 accelerator pedal position D
    0x00,   // PIDs 0x50-0x57
    0x08,   // PIDs 0x58-0x5F: 0x5C engine oil temp
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // PIDs 0x60-0xAF
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    // PIDs 0xB0-0xFF
};

static constexpr char snapshot_msg[] =
"Snapshot of all supported PID's! (PID's supported by parser and ECU)";

static constexpr char polling_paused_msg[] =
"\nSNAPSHOT (POLLING PAUSED): Press 'S' to resume, 'Esc' to stop";

// PID display layout: number of columns per row, and width (padding) of every column in characters.
// Column n starts at terminal column (n * column_width) + 1. Terminal must be column_count * column_width wide.
static constexpr int column_count = 2;
static constexpr int column_width = 60;

// Blank lines between the polling header (instructions) and the PID data
static constexpr int header_spacing = 1;

static constexpr char freeze_frame_msg[] =
"Freeze frame data (sensor values stored when DTC was set)\n";

static constexpr char no_freeze_frame_msg[] =
"\nNo freeze frame data stored on ECU.";

static constexpr char return_msg[] =
"\n\nPRESS ANY KEY TO RETURN TO SENSOR MENU";

int SensorMenu::enter() {
    // Set MCP2515 Into Normal Mode
    if (mcp2515->set_mode(0)) {
        // Mode Setting Failed, Display Configuration Error
        terminal_->display((char*)normal_mode_fail_msg);

        terminal_->wait_key();
        return 1;
    }

    // Hide terminal cursor
    terminal_->hide_cursor();

    // Create PID 0x00 Request Frame
    int request_PID = 0x00;
    CAN_DFrame response;

    uint8_t pid = 0;

    // Supported PID Bit Array
    uint8_t supported_PIDs[32] = {0};
    for (int request_PID = 0x00; request_PID <= 0xC0; request_PID+=0x20) {
        // Send mode 1 request, if it fails on entry, quit menu.
        if (OBD_mode_1_request(request_PID, response)) return 1;
        
        // Add PID's to list of available PID's
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 8; j++) {
                if ((response.Data[i+3] >> (7-j)) & 1) {
                    pid = request_PID + (i * 8) + j + 1;
                    supported_PIDs[pid / 8] |= 0x80 >> (pid & 7); //Set supported_PIDs bit based on request results
                }
            }
        }

        // Raw display all supported PID's [DEBUG]
        /*
        for (int i=0; i<4; i++) {
            for (int j=0; j<8; j++) {
                if ((response.Data[i+3] >> (7-j)) & 1) {
                    terminal_->display_byte_hex((uint8_t) (i * 8) + j + j + request_PID);
                    
                    terminal_->display("\n");
                }
            }
        }
        */

        // Check if next range is valid
        if (!(response.Data[6] & 1)) break;
    }

    // Now, apply supported_PIDs bitmask against 32 bytes of parser supported bitmask
    for (int i=0; i < 32; i++) {
        supported_PIDs[i] &= parser->parser_supported_PIDs[i];
    }

    // Live sensor PID's = supported (ECU & parser) PID's that are also on the live sensor list
    uint8_t live_PIDs[32] = {0};
    bool live_PIDs_found = false;
    for (int i=0; i < 32; i++) {
        live_PIDs[i] = supported_PIDs[i] & live_sensor_PIDs[i];
        if (live_PIDs[i]) live_PIDs_found = true;
    }

    // Entry checks passed, ECU talking to us!
    int state = 0;
    bool active = true;
    char input;
    char line_buffer[128] = {'0'};
    int status = 0;
    while(active) {
        switch(state) {
            case 0:
                terminal_->clear();
                terminal_->display(sensor_menu_msg);

                // Choose menu option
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
                terminal_->clear();
                terminal_->display(active_polling_msg);

                // Poll PID's menu: ONLY ESCAPE returns to sensor menu, any other key redraws.
                // After polling stops ('Esc'), comes back to this menu.
                input = terminal_->wait_key();
                switch(input) {
                    case '1':
                        // Poll all supported PID's (ECU & parser)
                        poll_PIDs(supported_PIDs, polling_header_msg);
                        break;
                    case '2':
                        // Poll sensor data only: live engine sensors supported by ECU & parser
                        if (!live_PIDs_found) {
                            // No live sensors on this vehicle, nothing to poll
                            terminal_->clear();
                            terminal_->display(no_live_sensors_msg);
                            terminal_->display(poll_return_msg);
                            terminal_->wait_key();
                        } else {
                            poll_PIDs(live_PIDs, live_sensors_header_msg);
                        }
                        break;
                    case 27:
                        state = 0;
                        break;
                    default:
                        break;
                }
                break;

            case 2:
                // Snapshot: read every supported PID once, then hold the screen
                terminal_->clear();
                terminal_->display(snapshot_msg);
                snprintf(line_buffer, 128, "\nWorst request: %d us",
                    (int) display_supported_PIDs(supported_PIDs));
                terminal_->display(line_buffer);

                terminal_->display(return_msg);
                terminal_->wait_key();
                state = 0;
                break;

            case 3:
                // Freeze frame: sensor values ECU stored when a DTC was set
                terminal_->clear();
                terminal_->display(freeze_frame_msg);
                display_freeze_frame();

                terminal_->display(return_msg);
                terminal_->wait_key();
                state = 0;
                break;

        }
    }

    return 0;
}

// Polls the PID's set in PIDs[] (same bitmask format as parser_supported_PIDs) until 'Esc' is pressed.
// Screen is redrawn in place every refresh, 'S' pauses/resumes. Shared by both polling menu options.
void SensorMenu::poll_PIDs(const uint8_t PIDs[32], const char* header) {
    char line_buffer[128] = {'0'};
    char input;
    bool polling = true;

    while (polling) {
        // Redraw in place from top of screen. Output must stay shorter than the
        // terminal window, otherwise every refresh scrolls the screen (flashing).
        terminal_->home();
        terminal_->display(header);
        terminal_->clear_eol();

        // Blank spacing lines, cleared so leftover start screen text doesn't show
        for (int i = 0; i < header_spacing; i++) {
            terminal_->display("\n");
            terminal_->clear_eol();
        }

        // Send transmit message with service mode 1 to get pid data
        absolute_time_t before_PIDs_refreshed = get_absolute_time();
        long long worst_latency = display_supported_PIDs(PIDs);
        absolute_time_t after_PIDs_refreshed = get_absolute_time();

        // Both timing metrics on one line, no trailing newline (avoids scrolling)
        snprintf(line_buffer, 128, "\n\nPoll Data Refresh Rate: %d samples per second\nHighest Request Latency: %.2f ms",
            (int) (1.0f / (float) (absolute_time_diff_us(before_PIDs_refreshed, after_PIDs_refreshed) / 1000000.0f)),
            (float) worst_latency / 1000.0f);
        terminal_->display(line_buffer);
        terminal_->clear_eol();
        terminal_->clear_below();

        // DEBUG
        // Wait for user entry to get next snapshot
        //terminal_->wait_key();

        // Get user input to stop polling on escape key on small timeout
        if(terminal_->wait_key(20, input)) continue;
        if (input == 27) polling = false;

        // 'S' toggles snapshot: freeze current values until 'S' or 'Esc' pressed
        if (input == 's' || input == 'S') {
            terminal_->display(polling_paused_msg);

            do {
                input = terminal_->wait_key();
            } while (input != 's' && input != 'S' && input != 27);

            // Resuming redraws from home, clear_below() wipes the paused message
            if (input == 27) polling = false;
        }
    }
}

void SensorMenu::display_freeze_frame() {
    CAN_DFrame response;
    char response_buffer[128] = {'0'};
    char dtc_buffer[6];
    uint8_t pid = 0;
    int status = 0;

    // PID 0x02: DTC that caused the freeze frame to be stored (0000 = no freeze frame)
    status = OBD_mode_2_request(0x02, response);
    if (status == 1) return;    // Error already displayed

    // Print Raw Response [DEBUG]
    terminal_->display(response);

    // ECU refused, reply too short to hold a DTC ([05] [42] [02] [frame] [A] [B]),
    // or returned 0000, no freeze frame stored
    uint16_t dtc = (response.Data[4] << 8) | response.Data[5];
    if (status == 2 || response.Data[0] < 5 || dtc == 0x0000) {
        terminal_->display(no_freeze_frame_msg);
        return;
    }

    // Convert raw DTC bytes into 5-character code (e.g. P0301)
    if (parser->convert_DTC(dtc, dtc_buffer)) {
        terminal_->display(no_freeze_frame_msg);
        return;
    }

    terminal_->display("\nSTORED BY DTC: ");
    terminal_->display(dtc_buffer);
    terminal_->display("\n");

    // Supported freeze frame PID bit array (can differ from mode 1 supported PIDs)
    uint8_t supported_PIDs[32] = {0};
    for (int request_PID = 0x00; request_PID <= 0xC0; request_PID+=0x20) {
        if (OBD_mode_2_request(request_PID, response)) break;

        // Mode 2 reply has an extra frame number byte, so bitmask is Data[4..7]
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 8; j++) {
                if ((response.Data[i+4] >> (7-j)) & 1) {
                    pid = request_PID + (i * 8) + j + 1;
                    supported_PIDs[pid / 8] |= 0x80 >> (pid & 7);
                }
            }
        }

        // Check if next range is valid
        if (!(response.Data[7] & 1)) break;
    }

    // Apply supported_PIDs bitmask against parser supported bitmask
    for (int i=0; i < 32; i++) {
        supported_PIDs[i] &= parser->parser_supported_PIDs[i];
    }

    for (int i=0; i<32; i++) {
        if (supported_PIDs[i] == 0x00) continue;

        for (int j=0; j<8; j++) {
            pid = 8 * i + j;
            // PID not supported, continue
            if (!(supported_PIDs[i] & (0x80 >> j))) continue;

            // Display PID data
            terminal_->display("\n");
            terminal_->display_byte_hex(pid);
            terminal_->display(": ");

            // Send transmit message with service mode 2 to get stored pid data
            if (OBD_mode_2_request(pid, response)) continue;

            // Mode 2 data starts at Data[4] (after [len] [42] [PID] [frame])
            if(parser->convert_sensor_data(
                pid, &(response.Data[4]),
                response.Data[0] - 0x03, response_buffer, 128)) continue;// Parser does not accept input

            terminal_->display(response_buffer);
        }
    }
}

// Displays supported PID's in column_count columns (fewer rows, so output fits in the terminal window).
// Returns the worst single request latency in us (-1 if no request succeeded).
long long SensorMenu::display_supported_PIDs(const uint8_t supported_PIDs[32]) {
    CAN_DFrame response;
    char response_buffer[128] = {'0'};
    char cells[column_count][column_width];     // Text for each column of the current row
    int column = 0;
    uint8_t pid = 0;
    long long int worst_latency = -1;

    // Draw a whole row at once, after all of its PID's are read, so a row never
    // shows half updated while waiting on a CAN reply
    auto draw_row = [this, &cells](int filled) {
        terminal_->display("\n");
        terminal_->clear_eol();     // Wipe the old row before redrawing it

        for (int c = 0; c < filled; c++) {
            terminal_->set_column(c * column_width + 1);
            terminal_->display(cells[c]);
        }
    };

    for (int i=0; i<32; i++) {
        if (supported_PIDs[i] == 0x00) continue;

        for (int j=0; j<8; j++) {
            pid = 8 * i + j;
            // PID not supported, continue
            if (!(supported_PIDs[i] & (0x80 >> j))) continue;

            // Send transmit message with service mode 1 to get pid data
            absolute_time_t before_request = get_absolute_time();
            bool failed = OBD_mode_1_request(pid, response);
            absolute_time_t after_request = get_absolute_time();

            //Add latency metric into OBD request
            if (!failed && absolute_time_diff_us(before_request, after_request) > worst_latency)
                worst_latency = absolute_time_diff_us(before_request, after_request);

            // Request failed or parser does not accept input, show PID with blank value
            if (failed || parser->convert_sensor_data(
                pid, &(response.Data[3]),
                response.Data[0] - 0x02, response_buffer, 128)) {
                response_buffer[0] = '\0';
            }

            // Cell is 1 character narrower than column, leaves a space before next column
            snprintf(cells[column], column_width - 1, "0x%02X: %s", pid, response_buffer);

            // Print Raw Response [DEBUG]
            //terminal_->display("\n");
            //terminal_->display(response);

            // Last column filled, draw the row
            column++;
            if (column == column_count) {
                draw_row(column);
                column = 0;
            }
        }
    }

    // Last row only partly filled, draw the columns it has
    if (column > 0) draw_row(column);

    return worst_latency;
}

int SensorMenu::OBD_mode_1_request(uint8_t pid, CAN_DFrame& response) {
    // Create PID 0x00 Request Frame
    CAN_DFrame request_frame;
    response.id = 0;
    response.DLC = 0;
    request_frame.id = 0x7DF;
    request_frame.DLC = 8;
    request_frame.Data[0] = 2;
    request_frame.Data[1] = 1;
    request_frame.Data[2] = pid;

    // Send CAN Frame
        if(mcp2515->transmit(request_frame)) {
            terminal_->display(transmission_error);
            terminal_->wait_key();
            return 1;
        }

        // Receive Frame, filter out bus traffic for ECU responding to request_PID only!
        while (response.id != 0x7E8 || response.Data[2] != pid) {
            if(mcp2515->receive(response)) {
                terminal_->display(reception_error);
                terminal_->wait_key();
                return 1;
            }
        }
        
        // Print Raw Response [DEBUG]
        //terminal_->display(response);

        // Read if response is not valid (rejected)
        if(response.Data[1] != 0x41) {
            terminal_->display(reception_error);
            terminal_->wait_key();
            return 1;
        }

        return 0;
}

int SensorMenu::OBD_mode_2_request(uint8_t pid, CAN_DFrame& response) {
    // Create Mode 2 Request Frame (freeze frame number 0)
    CAN_DFrame request_frame;
    response.id = 0;
    response.DLC = 0;
    request_frame.id = 0x7DF;
    request_frame.DLC = 8;
    request_frame.Data[0] = 3;
    request_frame.Data[1] = 2;
    request_frame.Data[2] = pid;
    request_frame.Data[3] = 0;

    // Send CAN Frame
    if(mcp2515->transmit(request_frame)) {
        terminal_->display(transmission_error);
        terminal_->wait_key();
        return 1;
    }

    // Receive Frame, filter out bus traffic for ECU responding to request_PID only!
    while (true) {
        if(mcp2515->receive(response)) {
            terminal_->display(reception_error);
            terminal_->wait_key();
            return 1;
        }

        if (response.id != 0x7E8) continue;

        // Positive reply: [len] [42] [PID] [frame] [data...]
        // ECU must echo requested frame number (0), otherwise reply isn't valid freeze frame data
        if (response.Data[1] == 0x42 && response.Data[2] == pid) {
            return (response.Data[3] == 0x00) ? 0 : 2;
        }

        // Negative reply: [03] [7F] [02] [NRC], ECU has no freeze frame data for this
        if (response.Data[1] == 0x7F && response.Data[2] == 0x02) return 2;
    }
}
