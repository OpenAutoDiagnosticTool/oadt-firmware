#include "MCP2515.h"
#include "hardware/spi.h"
#include <set>
#include <map>
#include "pico/stdlib.h"
#include "pico/sync.h"
#include "hardware/gpio.h"

// Method to Initialize the MCP2515 Chip
int MCP2515::init() {
    // TODO
    // Filter Out Possible Pin Definitions To See if Valid


    // Define Spi Type
    spi_ = (SPI_PORT_) ? spi0 : spi1;

    // Initialize SPI Communication
    spi_init(spi_, 10 * 1000000);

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
    gpio_set_function(CS_PIN_, GPIO_FUNC_SPI);

    // Reset Chip
    reset();

    // Initialize Helper Semaphore
    sem_init(&can_sem, 0, 1);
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
    spi_write_blocking(spi_, bit_mod_comm, 4);

    return 0;
}

// Helper Method to Set CAN Protocol Data Bitrate
int MCP2515::set_bitrate(int bitrate) {
    // First, check if requested bit rate is valid.
    // This is found with maximum BRP division supported with MCP2515.
    // Max BRP is 64x, so at most 64x smaller bitrate can be supported.

    // First, check if bitrate is in valid range.
    if (bitrate > osc_freq_ || bitrate < osc_freq_ / 64) return 1;

    // Check if bitrate is integer divisible by value.
    if (osc_freq_ % bitrate != 0) return 1;

    // Calculate BRP
    uint8_t BRP = (osc_freq_ / bitrate) - 1;

    // Send bit modify command to CNF1 to update BRP
    return(modify_register(0x2A, 0x3F, BRP));
}

// Method to Send Arbitrary CAN Dataframe Messages
// Note: This method will also ensure that Extended ID mode is enabled if extended = true.
int MCP2515::transmit(CAN_DFrame frame) {
    int max_attempts = 5;
    int tx_timeout = 50; // TX Timeout in ms

    // First, Check if Standard Identifier & DLC in Valid Range
    if (frame.id >= 2048 || frame.DLC >= 16) return 1;

    // Build Transmission Command
    uint8_t transmit_cmd[14];
    
    // Set Instruction Byte to Load TXB0
    transmit_cmd[0] = 0x40;

    // Set SIDH Register
    transmit_cmd[1] = (uint8_t) (frame.id >> 3);

    // If standard CAN Message being used, SIDH/SIDL buffers need to be filled.
    // If extended CAN Message being used, EID8, EID0 buffers also need to be used.
    if (frame.extended) {
        // Additional Extended ID Check
        if (frame.e_id >= 262144) return 1;

        // Set SIDL Register
        transmit_cmd[2] = (uint8_t)(((frame.id & 0x0005) << 5) | frame.e_id >> 15) | 0x08;

        // Set EID8 Register
        transmit_cmd[3] = (uint8_t)(((frame.e_id >> 8) & 0x00FF));

        // Set EID0 Register
        transmit_cmd[4] = (uint8_t)(frame.e_id & 0x00FF);

    } else {
        // Set SIDL Register with EXIDE = 0 and arbitrary EID bits
        transmit_cmd[2] = ((uint8_t)(frame.id & 0x0005) << 5) | 0x00;

        // Fill EID8 and EID0 registers will dummy 0's
        transmit_cmd[3] = 0x00;
        transmit_cmd[4] = 0x00;
    }

    // Set DLC Register
    transmit_cmd[5] = frame.DLC;

    // Set Data Registers
    for (int i=0; i<frame.DLC; i++) {
        transmit_cmd[6+i] = frame.Data[i];
    }

    // Transmit LOAD TX BUFFER command over SPI
    spi_write_blocking(spi_, transmit_cmd, 6+frame.DLC);

    // Send RTS command for TX Buffer 0
    rts(0);
    
    // Wait for Interrupt pin to go low, showing that transmission is over.
    for (int attempt = 0; attempt < max_attempts; attempt++) {
        sem_reset(&can_sem, 0);

        // Wait for Interrupt pin to go low, showing that transmission is over.
        // Otherwise, transmission timed out.
        // This means transmission either lost during arbitration or was never sent.
        
        // Two ways to implement this. One is to have an active interrupt with the interrupt pin.
        // Two is to simply wait a certain amount of time, then read the transmission buffer for results.
        gpio_set_irq_enabled_with_callback(INT_PIN_, GPIO_IRQ_EDGE_FALL, true, &gpio_callback);

        if (sem_acquire_timeout_ms(&can_sem, tx_timeout)) {
            // Int pin pulled low

            // Check if TX successful. If TX successful, return 0.
            // If TX not successful, continue.
            
            // Check TXB0CTRL[4] TXERR
            uint8_t txb = 0x00;

            // Return 1 if register read failed
            if (read_register(0x30, &txb)) return 1;

            if (txb & 0x10 == 0x00) {
                // No Transmission Error, Return

                // Disable interrupt pin IRQ    
                gpio_set_irq_enabled(INT_PIN_, GPIO_IRQ_EDGE_FALL, false);

                return 0;
            }            
        } else {
            // Clear TXReq bit to stop TXBuffer0 tranmission
            modify_register(0x30, 0x08, 0);
        }  
    }        

    // Disable interrupt pin IRQ    
    gpio_set_irq_enabled(INT_PIN_, GPIO_IRQ_EDGE_FALL, false);

    return 1;
}

// Helper function to easily send Request to Send (RTS command) for specific TX buffer
// Buffers are 0-indexed, TXB0 is the first buffer
int MCP2515::rts(uint8_t buffer) {
    if (buffer > 2) return 1;

    uint8_t rts_cmd = (1 << buffer) | 0x80;
    spi_write_blocking(spi_, &rts_cmd, 1);

    return 0;
}

// Method to Receive Arbitrary CAN Messages
CAN_DFrame* MCP2515::receive() {

}

// Method to Read Arbitrary Chip Register
int MCP2515::read_register(uint8_t addr, uint8_t &out) {
    // Check if register valid
    if (addr >= 0x80) return 1;

    // Create SPI Instruction
    uint8_t read_reg_cmd[3] = {0x03, addr, 0x00};
    uint8_t response[3] = {0x00, 0x00, 0x00};

    // Complete Write-Read Operation
    spi_write_read_blocking(spi_, read_reg_cmd, response, 3);

    // Define response
    out = response[2]

    return 0;
}

// Method to Write to Specific Chip Registers
int MCP2515::write_register(uint8_t addr, uint8_t value) {
    // Check if register valid
    if (addr | 0x80 == addr) return 1;

    // TODO: Filter out acceptable registers here!

    // Create SPI Instruction
    uint8_t write_reg_cmd[3] = {0x02, addr, value};

    spi_write_blocking(spi_, write_reg_cmd, 3);

    return 0;
}

// Method to Reset MCP2515
void MCP2515::reset() {
    gpio_put(RESET_PIN_, 0);
    sleep_ms(500);
    gpio_put(RESET_PIN_, 1);
}

// Method to Shutdown MCP2515
void MCP2515::shutdown() {
    reset();
}

// Helper method used with interrupts to provide asynchronous communication
void MCP2515::gpio_callback(uint8_t gpio, uint32_t events) {
    sem_release(&can_sem);
}