// Header Guards
#ifndef MCP2515_H
#define MCP2515_H

#include <stdint.h>
#include "../CANController.h"
#include "pico/stdlib.h"
#include "pico/sync.h"
#include "hardware/gpio.h"

// Derived MCP2515 Implementation of CANController
class MCP2515 : public CANController {
    public:
        // Define MCP2515-Specific Input Pins in Constructor
        MCP2515(
            int SPI_PORT,
            int RESET_PIN,
            int CS_PIN,
            int SO_PIN,
            int SI_PIN,
            int SCK_PIN,
            int INT_PIN,
            int bitrate = 500000,
            int osc_freq = 16000000
        ) : 
        SPI_PORT_(SPI_PORT),
        RESET_PIN_(RESET_PIN),
        CS_PIN_(CS_PIN),
        SO_PIN_(SO_PIN),
        SI_PIN_(SI_PIN),
        SCK_PIN_(SCK_PIN),
        INT_PIN_(INT_PIN),
        bitrate_(bitrate),
        osc_freq_(osc_freq) {};

        // Define Chip Initialization Sequence
        int init() override {};

        // Define Required Overwritten Implementations for Interface 
        int set_bitrate(int bitrate) override;
        int transmit(CAN_DFrame frame) override;
        CAN_DFrame* receive() override;

        // Define MCP2515-Specific Public Classes
        int read_register(uint8_t addr, uint8_t &out);
        int write_register(uint8_t addr, uint8_t value);
        int modify_register(uint8_t addr, uint8_t mask, uint8_t value);
        int rts(uint8_t buffer);
        
        // May be desired to more direct functionality in the future.
        //int load_tx_buffer(uint8_t buffer, uint8_t* data, uint8_t length);

        // May be desired for faster speeds in the future
        //int load_tx_data_only(uint8_t buffer, uint8_t* data, uint8_t length);

        // Helper function for common operation
        int set_mode(int mode);

        // Define Optional Overwritten Shutdown Method (for Controller Reset)
        void reset();
        void shutdown();


    private:
        // Semaphore interrupt function. Used for timeout & async operations.
        void gpio_callback(uint8_t gpio, uint32_t events);

        uint SPI_PORT_;
        uint RESET_PIN_;
        uint CS_PIN_;
        uint SO_PIN_;
        uint SI_PIN_;
        uint SCK_PIN_;
        uint INT_PIN_;
        uint bitrate_;
        uint osc_freq_;
        spi_inst_t* spi_;
        semaphore_t can_sem;
};

#endif