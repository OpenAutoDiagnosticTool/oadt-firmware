// Header Guards
#ifndef OBD_PARSER_H
#define OBD_PARSER_H

#include <stdint.h>

// Simple Parser Class to Handle
class OBDParser {
    public:
        // Support for service modes 1 & 2 sensor translation
        int convert_sensor_data(
            uint8_t PID, 
            uint8_t* data, 
            uint8_t data_length,
            char* cb,
            int buf_len
        );

        // Support for converting raw DTC bytes into character codes
        int convert_DTC(uint16_t DTC_Data, char buf[6]);

        // Support for converting Negative Response Codes (NRC) into readable text
        int convert_NRC(uint8_t nrc, char* cb, int buf_len);

        // Parser-supported helper bitmask array
        uint8_t parser_supported_PIDs[32] = {
            0x0C,   // PIDs 0x00-0x07: 0x04, 0x05
            0x3F,   // PIDs 0x08-0x0F: 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F
            0xC0,   // PIDs 0x10-0x17: 0x10, 0x11
            0x01,   // PIDs 0x18-0x1F: 0x1F
            0x40,   // PIDs 0x20-0x27: 0x21
            0x00, 0x00, 0x00,   // 0x28-0x3F
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // 0x40-0x7F
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,   // 0x80-0xBF
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00    // 0xC0-0xFF
        };
};

#endif
