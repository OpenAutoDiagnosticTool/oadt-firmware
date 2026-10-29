// Header Guards
#ifndef OBD_PARSER_H
#define OBD_PARSER_H

// Simple Parser Class to Handle
class OBDParser {
    public:
        // Support for service modes 1 & 2 sensor translation
        int convert_sensor_data(
            int PID, 
            int* data, 
            size_t data_length,
            char* cb,
            size_t buf_len
        );

        // Support for converting raw DTC bytes into character codes
        int convert_DTC(uint16_t DTC_Data, char buf[5]);                
};

#endif
