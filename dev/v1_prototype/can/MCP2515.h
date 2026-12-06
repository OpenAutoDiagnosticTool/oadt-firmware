// Header Guards
#ifndef MCP2515_H
#define MCP2515_H

#include <stdint.h>
#include "pico/stdlib.h"
#include "pico/sync.h"
#include "hardware/gpio.h"
#include "CANFrame.h"
#include "hardware/spi.h"

// Derived MCP2515 Implementation of CANController
class MCP2515 {
    public:
        // Define MCP2515-Specific Input Pins in Constructor
        constexpr MCP2515(
            int SPI_PORT,
            int RESET_PIN,
            int CS_PIN,
            int SO_PIN,
            int SI_PIN,
            int SCK_PIN,
            int INT_PIN,
            int STATUS_LED_PIN,
            int ERROR_LED_PIN,
            int bitrate = 5 * 1000000,
            int osc_freq = 16000000
        ) : 
        SPI_PORT_(SPI_PORT),
        RESET_PIN_(RESET_PIN),
        CS_PIN_(CS_PIN),
        SO_PIN_(SO_PIN),
        SI_PIN_(SI_PIN),
        SCK_PIN_(SCK_PIN),
        INT_PIN_(INT_PIN),
        STATUS_LED_PIN_(STATUS_LED_PIN),
        ERROR_LED_PIN_(ERROR_LED_PIN),
        bitrate_(bitrate),
        osc_freq_(osc_freq) {};

        // Define Chip Initialization Sequence
        int init();

        // Define Required Overwritten Implementations for Interface 
        int set_bitrate(int bitrate);
        int transmit(CAN_DFrame frame, bool flag_error = true);
        int receive(CAN_DFrame &frame, bool flag_error = true);

        // Define MCP2515-Specific Public Classes
        int read_register(uint8_t addr, uint8_t &out);
        int safe_write_register(uint8_t addr, uint8_t value);
        int safe_modify_register(uint8_t addr, uint8_t mask, uint8_t value);

        // Helper function for common mode setting operation
        int set_mode(int mode);

        // Define Optional Overwritten Shutdown Method (for Controller Reset)
        void reset();
        void shutdown();


    private:
        // Semaphore interrupt function. Used for timeout & async operations.
        static void interrupt_handler(uint gpio, uint32_t events);
        inline static MCP2515* instance_ = nullptr;

        void handle_interrupt(uint gpio, uint32_t events);

        // Define MCP2515-Specific Private Classes
        // These classes do not restrict the input and are used for core functionality.
        int write_register(uint8_t addr, uint8_t value);
        int modify_register(uint8_t addr, uint8_t mask, uint8_t value);
        int rts(uint8_t buffer);
        int read_RX_buffer(uint8_t buffer, uint8_t data[14]);

        uint SPI_PORT_;
        uint RESET_PIN_;
        uint CS_PIN_;
        uint SO_PIN_;
        uint SI_PIN_;
        uint SCK_PIN_;
        uint INT_PIN_;
        uint bitrate_;
        uint osc_freq_;
        uint STATUS_LED_PIN_;
        uint ERROR_LED_PIN_;
        spi_inst_t* spi_ = nullptr;        
        semaphore_t rx0_sem{};
        semaphore_t rx1_sem{};
        semaphore_t tx0_sem{};
        semaphore_t tx1_sem{};
        semaphore_t tx2_sem{};

};

#endif