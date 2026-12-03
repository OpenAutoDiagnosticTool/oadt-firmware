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
            0x08,   // PIDs 0x00-0x07: 0x04
            0xFF,   // PIDs 0x08-0x0F
            0xF8,   // PIDs 0x10-0x17
            0xFF,   // PIDs 0x18-0x1F
            0xFF,   // PIDs 0x20-0x27
            0xFF,   // PIDs 0x28-0x2F
            0xFF,   // PIDs 0x30-0x37
            0xFF,   // PIDs 0x38-0x3F
            0xEB,   // PIDs 0x40-0x47
            0xFF,   // PIDs 0x48-0x4F
            0xB0,   // PIDs 0x50-0x57
            0x0E,   // PIDs 0x58-0x5F
            0xF8,   // PIDs 0x60-0x67
            0x00, 0x00, 0x00,   // PIDs 0x68-0x7F
            0x01,               // PIDs 0x80-0x87
            0x40,               // PIDs 0x88-0x8F
            0x00, 0x00,         // PIDs 0x90-0x9F
            0x0D,               // PIDs 0xA0-0xA7
            0x00, 0x00, 0x00,   // PIDs 0xA8-0xBF
            0x01,               // PIDs 0xC0-0xC7
            0x01,               // PIDs 0xC8-0xCF
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00 // PIDs 0xD0-0xFF
        };
};

#endif
