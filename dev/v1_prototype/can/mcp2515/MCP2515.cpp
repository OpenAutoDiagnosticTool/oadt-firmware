#include "MCP2515.h"
#include "hardware/spi.h"
#include <set>
#include <map>

// Method to Initialize the MCP2515 Chip
int MCP2515::init() {
    // TODO
    // Filter Out Possible Pin Definitions To See if Valid


    // Define Spi Type
    spi = (SPI_PORT_) ? spi0 : spi1;

    // Initialize SPI Communication
    spi_init(spi, 10 * 1000000);

    /* PIN DEFINITIONS */  
    // Setup Reset & Interrupt GPIO Pins
    gpio_init(RESET_PIN_);
    gpio_set_dir(RESET_PIN_, GPIO_OUT);

    gpio_init(INT_PIN_);
    gpio_set_dir(INT_PIN_, GPIO_IN);

    gpio_init(INT_PIN_, GPIO_FUNC_SIO);

    // Setup MUXed SPI Pins
    gpio_set_function(SO_PIN_, GPIO_FUNC_SPI);
    gpio_set_function(SI_PIN_,  GPIO_FUNC_SPI);
    gpio_set_function(SCK_PIN_, GPIO_FUNC_SPI);

    // Setup Chip Select GPIO Pin & Set Default to HIGH
    gpio_init(CS_PIN_);
    gpio_set_dir(CS_PIN_, GPIO_OUT);
    gpio_put(CS_PIN_, 1);    

    // Reset Chip
    reset();
}

// Helper Method to change the configuration mode of the chip
int MCP2515::set_mode(int mode) {
    /*
    SUPPORTED MODES
    1 = Configuration
    2 = Sleep
    3 = Normal
    4 = Listen-Only
    5 = Loopback
    */

    // Some Modes May be Unsupported Later due to Security Concerns
    std::map<int, uint8_t> CNF_values = {
        (1, 0x00),
        (2, 0x20),
        (3, 0x40),
        (4, 0x60),
        (5, 0x80)
    };

    // Check to see if the mode is supported.
    if (CNF_values.find(mode) == CNF_values.end()) return 1;

    // Send BIT MODIFY command to CANCTRL register [7:5] bits
    return(modify_register(0x0F, 0xE0, CNF_values[mode]));
}


// Method to BIT Modify Specific Register on Chip
int MCP2515::modify_register(uint8_t addr, uint8_t mask, uint8_t value) {
    // Check if Register is Valid Register
    const std::set<uint8_t> valid_registers = {
        0x30,0x40,0x50,0x60,0x70,0x28,0x29,0x2A,0x2B,
        0x0C,0x2C,0x0D,0x2D,0x0F,0x1F,0x2F,0x3F,0x4F,0x5F,0x6F,0x7F
    };

    if (valid_registers.find(addr) == valid_registers.end()) return 1;

    // Create SPI Instruction
    uint8_t bit_mod_comm[4] = {0x05, addr, mask, value};

    // Send Bit Modify Instruction to MCP2515 Chip
    spi_write_blocking(spi, bit_mod_comm, 4);

    return 0;
}

// Helper Method to Set CAN Protocol Data Bitrate
int MCP2515::set_bitrate(int bitrate) {
    // First, check if requested bit rate is valid.
    // This is found with maximum BRP division supported with MCP2515.
    // Max BRP is 64x, so at most 64x smaller bitrate can be supported.

    // First, check if bitrate is in valid range.
    if (bitrate > osc_freq_ || bitrate < osc_freq / 64) return 1;

    // Check if bitrate is integer divisible by value.
    if (osc_freq_ % bitrate != 0) return 1;

    // Calculate BRP
    uint8_t BRP = (osc_freq_ / bitrate) - 1;

    // Send bit modify command to CNF1 to update BRP
    return(modify_register(0x2A, 0x3F, BRP));
}

// Method to Send Arbitrary CAN Messages
int MCP2515::transmit(CAN_DFrame frame) {
    // 
}

// Method to Receive Arbitrary CAN Messages
CAN_DFrame* MCP2515::receive() {

}

// Method to Read Arbitrary Chip Register
int read_register(uint8_t addr, uint8_t &out) {
    // Check if register valid
    if (addr | 0x80 == addr) return 1;

    // Create SPI Instruction
    uint8_t read_reg_cmd[3] = {0x03, addr, 0x00};
    uint8_t response[3] = {0x00, 0x00, 0x00};

    // Complete Write-Read Operation
    spi_write_read_blocking(spi, read_reg_cmd, response, 3);

    // Define response
    out = response[2]

    return 0;
}

// Method to Write to Specific Chip Registers
int write_register(uint8_t addr, uint8_t value) {
    // Check if register valid
    if (addr | 0x80 == addr) return 1;

    // TODO: Filter out acceptable registers here!

    // Create SPI Instruction
    uint8_t write_reg_cmd[3] = {0x02, addr, value};

    spi_write_blocking(spi, write_reg_cmd, 3);

    return 0;
}

// Method to Reset MCP2515
void reset() {
    gpio_put(RESET_PIN, 0);
    sleep_ms(500);
    gpio_put(RESET_PIN, 1);
}

// Method to Shutdown MCP2515
void shutdown() {
    reset();
}
