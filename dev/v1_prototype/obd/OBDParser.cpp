#include "OBDParser.h"
#include <cstdio>
#include <stdlib.h>

int OBDParser::convert_sensor_data(
    uint8_t PID, 
    uint8_t* data, 
    uint8_t data_length,
    char* cb,
    int buf_len) {

    static constexpr uint8_t PID_LEN[201] = {
        //  0   1   2   3   4   5   6   7   8   9   A   B   C   D   E   F
        4,  4,  2,  2,  1,  1,  1,  1,  1,  1,  1,  1,  2,  1,  1,  1,   // 0x00
        2,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,  2,  1,  1,  1,  2,   // 0x10
        4,  2,  2,  2,  4,  4,  4,  4,  4,  4,  4,  4,  1,  1,  1,  1,   // 0x20
        1,  2,  2,  1,  4,  4,  4,  4,  4,  4,  4,  4,  2,  2,  2,  2,   // 0x30
        4,  4,  2,  2,  2,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  4,   // 0x40
        4,  1,  1,  2,  2,  2,  2,  2,  2,  2,  1,  1,  1,  2,  2,  1,   // 0x50
        4,  1,  1,  2,  5,  2,  5,  3,  3,  7,  5,  5,  5, 11,  9,  3,   // 0x60
       10,  6,  5,  5,  5,  7,  7,  5,  9,  9,  7,  7,  9,  1,  1, 13,   // 0x70
        4, 41, 41,  9,  1, 10,  5,  5, 13, 41, 41,  7, 17,  1,  1,  7,   // 0x80
        3,  5,  2,  3, 12,  0,  0,  0,  9,  9,  6,  4, 17,  4,  2,  9,   // 0x90
        4,  9,  2,  9,  4,  4,  4,  4,  4,  4,  0,  0,  0,  0,  0,  0,   // 0xA0
        0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,   // 0xB0
        4,  0,  0,  2,  8,  4,  7,  2,  1                                // 0xC0
    };

    // Return 1, "Invalid Number of Bytes"
    if (PID_LEN[PID] == 0 || PID_LEN[PID] != data_length) return 1;

    switch(PID) {
        // 200 SAEJ1979 Standard PID's as part of OBD-II specifications.
        // Even with AI, verification of data will take a while.
        // For now, simply do the basic sensor values displayed on the test bench.
        case 4:
            // Calculated Engine Load (%)
            snprintf(cb, buf_len, "ENGINE LOAD: %u %%", (data[0] * 100u) / 255u);
            break;
        case 5:
            // Engine coolant temperature (°C)
            snprintf(cb, buf_len, "COOLANT TEMP: %d °C", (data[0] - 40));
            break;

        case 10:
            // Fuel pressure (kPa)
            snprintf(cb, buf_len, "FUEL PRESSURE: %u kPa", (data[0] * 3u));
            break;

        case 11:
            // Intake manifold absolute pressure (kPa)
            snprintf(cb, buf_len, "INTAKE MANIFOLD ABSOLUTE PRESSURE: %u kPa", data[0]);
            break;
        case 12:
            // Engine speed (rpm)
            snprintf(cb, buf_len, "ENGINE SPEED: %u RPM", ((data[0] * 256u) + data[1]) / 4);
            break;
        case 13:
            // Vehicle speed (km/hr)
            snprintf(cb, buf_len, "VEHICLE SPEED: %u km/hr", data[0]);
            break;
        case 14:
            // Timing advance (degrees)
            snprintf(cb, buf_len, "TIMING ADVANCE: %d °", (data[0] / 2) - 64);
            break;
        case 15:
            // Intake air temperature
            snprintf(cb, buf_len, "INTAKE AIR TEMP: %d °C", data[0] - 40);
            break;
        case 16:
            // Air flow rate from mass air flow sensor
            snprintf(cb, buf_len, "AIR FLOW RATE FROM MAF %u g/s", ((data[0] * 256u) + data[1]) / 100u);
            break;
        case 17:
            // Absolute throttle position (%)
            snprintf(cb, buf_len, "ABSOLUTE THROTTLE POSITION: %u %%", (data[0] * 100u) / 255u);
            break;

        case 31:
            // Run time since engine start (seconds)
            snprintf(cb, buf_len, "RUN TIME SINCE ENGINE START: %u s", (data[0] * 256u) +  data[1]);
            break;
        
        case 33:
            // Distance traveled with malfunction indicator lamp (MIL) on (km)
            snprintf(cb, buf_len, "DISTANCE TRAVELED WITH MIL ON: %u km", (data[0] * 256u) + data[1]);
            break;
            
        default:
            // PID not supported (SAD)
            return 2;
        
    }

    return 0;

}

int OBDParser::convert_DTC(uint16_t dtc, char buf[6]) {
    static constexpr char hex_string[] = "0123456789ABCDEF";

    // Convert raw DTC_Data into 5-digit character code (simple)
    switch(dtc >> 14) {
        case 0:
            buf[0] = 'P';
            break;
        case 1:
            buf[0] = 'C';
            break;
        case 2:
            buf[0] = 'B';
            break;
        case 3:
            buf[0] = 'U';
            break;
        default:
            // If this default statement executes, god help you.
            return 1;
    }

    buf[1] = '0' + ((dtc >> 12) & 3);
    buf[2] = hex_string[((dtc >> 8) & 0x0F)];
    buf[3] = hex_string[((dtc >> 4) & 0x0F)];
    buf[4] = hex_string[(dtc & 0x0F)];
    buf[5] = '\0'; // Null-terminate the string
    return 0;
}

int OBDParser::convert_NRC(uint8_t nrc, char* cb, int buf_len) {
    // Convert Negative Response Code (7F [service] [nrc]) into readable text
    switch(nrc) {
        case 0x11:
            snprintf(cb, buf_len, "service not supported");
            break;
        case 0x12:
            snprintf(cb, buf_len, "sub-function not supported");
            break;
        case 0x13:
            snprintf(cb, buf_len, "incorrect message length");
            break;
        case 0x22:
            snprintf(cb, buf_len, "conditions not correct (turn engine off, ignition on)");
            break;
        case 0x31:
            snprintf(cb, buf_len, "request out of range");
            break;
        case 0x78:
            snprintf(cb, buf_len, "response pending");
            break;
        default:
            // NRC not recognized, still display raw code
            snprintf(cb, buf_len, "unknown reason (NRC 0x%02X)", nrc);
            return 1;
    }

    return 0;
}
