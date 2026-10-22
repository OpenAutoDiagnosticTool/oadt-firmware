// Header Guards
#ifndef MCP2515_H
#define MCP2515_H

#include <stdint.h>
#include "CANController.h"


// Derived MCP2515 Implementation of CANController
class MCP2515 : public CANController {
    public:
        // Define MCP2515-Specific Input Pins in Constructor
        MCP2515(
            uint RESET_PIN,
            uint CS_PIN,
            uint SO_PIN,
            uint SI_PIN,
            uint SCK_PIN,
            uint INT_PIN,
            int bitrate = 500000
        ) : 
        RESET_PIN_(RESET_PIN),
        CS_PIN_(CS_PIN),
        SO_PIN_(SO_PIN),
        SI_PIN_(SI_PIN),
        SCK_PIN_(SCK_PIN),
        INT_PIN_(INT_PIN),
        bitrate_(bitrate) {};

        // Define Required Overwritten Implementations for Interface 
        int set_bitrate(int bitrate) override;
        int transmit(CANFrame frame) override;
        CANFrame* receive() override;

        // Define MCP2515-Specific Public Classes
        int read_register(uint8_t addr, uint8_t &out);
        int write_register(uint8_t addr, uint8_t value);

        // Define Optional Overwritten Shutdown Method (for Controller Reset)
        void shutdown();


    private:
        uint RESET_PIN_;
        uint CS_PIN_;
        uint SO_PIN_;
        uint SI_PIN_;
        uint SCK_PIN_;
        uint INT_PIN_;
        int bitrate_;
};

#endif