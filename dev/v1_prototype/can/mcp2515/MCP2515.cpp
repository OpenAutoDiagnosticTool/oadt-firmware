#include "MCP2515.h"
#include "hardware/spi.h"

// Method to Initialize the MCP2515 Chip
int MCP2515::init() {
    // Setup 10MHz Communication Module
    spi_init(SPI_PORT, 10 * 1000000);
}

// Method to change the configuration mode of the chip
int MCP2515::set_mode(int mode) {
    /*
    MODES
    1 = Configuration
    2 = Sleep
    3 = Normal
    4 = Listen-Only
    5 = Loopback
    */

    std::map<int, uint8_t> CNF_values = {
        (1, 0x00),
        (2, 0x20),
        (3, 0x40),
        (4, 0x60),
        (5, 0x80)
    };

    // Check to see if the mode is supported.
    if (!CNF_values.contains(mode)) return 1;

    // Send BIT MODIFY command to CANCTRL register [7:5] bits
    return(modify_register(0x0F, 0xE0, CNF_values[mode]));
}


// Method to BIT Modify Specific Register on Chip
int MCP2515::modify_register(uint8_t addr, uint8_t mask, uint8_t value) {


    return 0;
}

// Method to Set CAN Protocol Data Bitrate
int MCP2515::set_bitrate(int bitrate) {

}

// Method to Send Arbitrary CAN Messages
int MCP2515::transmit(CANFrame frame) {

}

// Method to Receive Arbitrary CAN Messages
CANFrame* MCP2515::receive() {

}

// Method to Read Arbitrary Chip Register
int read_register(uint8_t addr, uint8_t &out) {

}

// Method to Write to Specific Chip Registers
int write_register(uint8_t addr, uint8_t value) {

}

// Method to Shutdown MCP2515 (Activate Reset Pin)
void shutdown() {
    
}
