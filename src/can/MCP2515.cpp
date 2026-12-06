#include "MCP2515.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"
#include "pico/sync.h"
#include "hardware/gpio.h"

// [DEBUG]
//#include <stdio.h>

// Method to Initialize the MCP2515 Chip
int MCP2515::init() {
    // TODO
    // Filter Out Possible Pin Definitions To See if Valid

    // Define Spi Type
    spi_ = (SPI_PORT_ == 0) ? spi0 : spi1;

    instance_ = this;

    // Initialize SPI Communication (SET SPI FREQUENCY HERE)
    // SPEED BROUGHT DOWN TO 5MHZ DUE TO BAD WAVEFORM DETECTED WITH OSCILLOCOPE!
    spi_init(spi_, 5 * 1000000);

    /* PIN DEFINITIONS */  
    // Setup Reset & Interrupt GPIO Pins
    gpio_init(RESET_PIN_);
    gpio_set_dir(RESET_PIN_, GPIO_OUT);

    gpio_init(INT_PIN_);
    gpio_set_dir(INT_PIN_, GPIO_IN);

    // Setup MUXed SPI Pins
    gpio_set_function(SO_PIN_, GPIO_FUNC_SPI);
    gpio_set_function(SI_PIN_,  GPIO_FUNC_SPI);
    gpio_set_function(SCK_PIN_, GPIO_FUNC_SPI);
  
    gpio_init(CS_PIN_);
    gpio_set_dir(CS_PIN_, GPIO_OUT);
    gpio_put(CS_PIN_, 1);   // idle high

    // Added LED Indicator Functionality:
    // Yellow Status LED Activated when CAN Message is Transmitted/Received.
    // Red Status LED Activated when CAN Message Transmission/Reception Fails, Resets upon Successful Transmission.
    gpio_init(STATUS_LED_PIN_);
    gpio_set_dir(STATUS_LED_PIN_, GPIO_OUT);
    gpio_put(STATUS_LED_PIN_, 0);

    gpio_init(ERROR_LED_PIN_);
    gpio_set_dir(ERROR_LED_PIN_, GPIO_OUT);
    gpio_put(ERROR_LED_PIN_, 0);

    // Initialize TX & RX Semaphores
    sem_init(&tx0_sem, 0, 1);
    sem_init(&tx1_sem, 0, 1);
    sem_init(&tx2_sem, 0, 1);
    sem_init(&rx0_sem, 0, 1);
    sem_init(&rx1_sem, 0, 1);

    // Initialize Interrupt Function with INT pin
    gpio_set_irq_enabled_with_callback(INT_PIN_, GPIO_IRQ_EDGE_FALL, true, &MCP2515::interrupt_handler);

    // Reset chip to default settings
    reset();


    return 0;
}

/*Helper Method to change the operation mode of the chip 
0 = Normal
1 = Sleep
2 = Loopback
3 = Listen-Only
4 = Configuration
*/
int MCP2515::set_mode(int mode) {
    // Check to see if the mode is supported.
    if (mode < 0 || mode > 4) return 1;

    // Send BIT MODIFY command to CANCTRL register [7:5] bits
    return(modify_register(0x0F, 0xE0, (mode) * 0x20));
}

// Method to BIT Modify Specific Register on Chip
int MCP2515::modify_register(uint8_t addr, uint8_t mask, uint8_t value) {
    // Check if Register is Valid Register
    static constexpr uint8_t valid_registers[21] = {
        0x30,0x40,0x50,0x60,0x70,0x28,0x29,0x2A,0x2B,
        0x0C,0x2C,0x0D,0x2D,0x0F,0x1F,0x2F,0x3F,0x4F,0x5F,0x6F,0x7F
    };

    bool found = 0;
    for (uint8_t reg : valid_registers) {
        if (reg == addr) {
            found = 1;
            break;
        }
    }
    
    if (!found) return 1;

    // Create SPI Instruction
    uint8_t bit_mod_comm[4] = {0x05, addr, mask, value};

    gpio_put(CS_PIN_, 0);
    // Send Bit Modify Instruction to MCP2515 Chip
    spi_write_blocking(spi_, bit_mod_comm, 4);
    gpio_put(CS_PIN_, 1);

    return 0;
}

// Safe baby modify method to prevent modification of excluded registers
int MCP2515::safe_modify_register(uint8_t addr, uint8_t mask, uint8_t value) {
    // Returns 0 if register modified successfully
    // Returns 1 if register modify command fails
    // Returns 2 if register is in exclusion list
    
    // Register Invalid
    if (addr >= 0x80) {
        return 1;
    }

    // Prevent the user from BIT MODIFYing compatible TXRTSCTRL, BFPCTRL, CANINTF, and EFLG registers
    static constexpr uint8_t banned_regs[] = {0x0C,0x0D,0x2C,0x2D};
    for (uint8_t reg : banned_regs) {
        if (addr == reg) return 2;
    } 
    
    return(modify_register(addr, mask, value));
}

// Helper Method to Set CAN Protocol Data Bitrate
int MCP2515::set_bitrate(int bitrate) {
    static constexpr int max_attempts = 3;
    // First, check if requested bit rate is valid.
    // This is found with maximum BRP division supported with MCP2515.
    // Max BRP is 64x, so at most 64x smaller bitrate can be supported.

    // First, check if bitrate is in valid range.
    if (bitrate <= 0 || osc_freq_ <= 0 || bitrate > 1000000) return 1;

    int found_n = 0;
    int found_div = 0;

    // Search N from 20 down to 8. Higher N gives finer sample-point control,
    // and N <= 20 lets us keep the sample point near 85-87% within segment limits.
    for (int n = 20; n >= 8; n--) {
        int denom = 2 * n * bitrate;
        if (osc_freq_ % denom != 0) continue;

        int brp_plus_1 = osc_freq_ / denom;
        if (brp_plus_1 < 1 || brp_plus_1 > 64) continue;

        found_n = n;
        found_div = brp_plus_1;
        break;
    }

    if (found_n == 0) return 1;  // No exact timing exists for this osc/bitrate
    uint8_t brp = (uint8_t)(found_div - 1);

    // Segment split: Sync = 1, PS2 ~ 12.5% of the bit (min 2), PS1 up to 8, rest is PropSeg
    int ps2 = (found_n + 4) / 8;
    if (ps2 < 2) ps2 = 2;

    int rem = found_n - 1 - ps2;          // TQ left for PropSeg + PS1
    int ps1 = (rem - 1 < 8) ? rem - 1 : 8;
    int prop = rem - ps1;

    if (ps1 < 1 || prop < 1 || prop > 8 || ps2 > 8) return 1;
    uint8_t cnf1 = brp;                                          // SJW = 1 TQ, BRP
    uint8_t cnf2 = 0x80 | ((ps1 - 1) << 3) | (prop - 1);         // BTLMODE=1, SAM=0
    uint8_t cnf3 = (uint8_t)(ps2 - 1);                           // PHSEG2

    /* --------------------------------------------------------*/
    /* END CLAUDE SECTION*/
    /* --------------------------------------------------------*/

    // Send bit modify command to CNF1 to update BRP, then use register read to check if successful
    // Must complete successful write within certain number of attempts
    for (int attempt = 0; attempt < max_attempts; attempt++) {
        if (write_register(0x28, cnf3)) continue;
        if (write_register(0x29, cnf2)) continue;
        if (write_register(0x2A, cnf1)) continue;

        uint8_t r3 = 0, r2 = 0, r1 = 0;
        if (read_register(0x28, r3)) continue;
        if (read_register(0x29, r2)) continue;
        if (read_register(0x2A, r1)) continue;

        if (r3 == cnf3 && r2 == cnf2 && r1 == cnf1) return 0;
    }
    
    // Maximum number of attempts reached, failed to set bitrate.
    return 1;
}

// Method to Send Arbitrary CAN Dataframe Messages
// Note: This method will also ensure that Extended ID mode is enabled if extended = true.
int MCP2515::transmit(CAN_DFrame frame, bool flag_error) {
    int max_attempts = 5;
    int tx_timeout = 50; // TX Timeout in ms

    // First, Check if Standard Identifier & DLC in Valid Range
    if (frame.id >= 2048 || frame.DLC >= 16) return 1;

    // Clear stale receive data in the case that new data is received during transmission
    modify_register(0x2C, 0x01, 0x00);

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
        transmit_cmd[2] = (uint8_t)(((frame.id & 0x07) << 5) | frame.e_id >> 15) | 0x08;

        // Set EID8 Register
        transmit_cmd[3] = (uint8_t)(((frame.e_id >> 8) & 0x00FF));

        // Set EID0 Register
        transmit_cmd[4] = (uint8_t)(frame.e_id & 0x00FF);

    } else {
        // Set SIDL Register with EXIDE = 0 and arbitrary EID bits
        transmit_cmd[2] = ((uint8_t)(frame.id & 0x07) << 5) | 0x00;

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
    gpio_put(CS_PIN_, 0);
    spi_write_blocking(spi_, transmit_cmd, 6+frame.DLC);
    gpio_put(CS_PIN_, 1);
    
    // Wait for Interrupt pin to go low, showing that transmission is over.
    for (int attempt = 0; attempt < max_attempts; attempt++) {
        sem_reset(&tx0_sem, 0);

        // Turn CAN Activity LED On
        gpio_put(STATUS_LED_PIN_, 1);

        // Send RTS command for TX Buffer 0
        rts(0);

        // Wait for Interrupt pin to go low, showing that transmission is over.
        // Otherwise, transmission timed out.
        // This means transmission either lost during arbitration or was never sent.
        if (sem_acquire_timeout_ms(&tx0_sem, tx_timeout)) {
            // Int pin pulled low

            // Check if TX successful. If TX successful, return 0.
            // If TX not successful, continue.
            
            // Deactive Status LED
            gpio_put(STATUS_LED_PIN_, 0);

            // Check TXB0CTRL[4] TXERR
            uint8_t txb = 0x00;

            // Return 1 if register read failed
            if (read_register(0x30, txb)) {
                if (flag_error) gpio_put(ERROR_LED_PIN_, 1);
                return 1;
            }

            if ((txb & 0x70) == 0x00) {

                // DEBUG - CHECK MCP2515 REGISTERS
                /*
                // No Transmission Error, Return
                //uint8_t stat, inte, intf, txb, eflg, tec;
                //read_register(0x0E, stat);   // CANSTAT
                //read_register(0x2B, inte);   // CANINTE
                //read_register(0x2C, intf);   // CANINTF
                //read_register(0x30, txb);    // TXB0CTRL
                //read_register(0x2D, eflg);   // EFLG
                //read_register(0x1C, tec);    // TEC
                
                
                //printf("STAT=%02X INTE=%02X INTF=%02X TXB0=%02X EFLG=%02X TEC=%u INTpin=%d\n",
                //    stat, inte, intf, txb, eflg, tec, gpio_get(INT_PIN_));*/
                if (flag_error) gpio_put(ERROR_LED_PIN_, 0);
                return 0;
            }            
        } else {
            // Clear TXReq bit to stop TXBuffer0 tranmission
            modify_register(0x30, 0x08, 0);
        }  
    }        
    
    // DEBUG - CHECK MCP2515 REGISTERS
    /*
    uint8_t stat, inte, intf, txb, eflg, tec;
    read_register(0x0E, stat);   // CANSTAT
    read_register(0x2B, inte);   // CANINTE
    read_register(0x2C, intf);   // CANINTF
    read_register(0x30, txb);    // TXB0CTRL
    read_register(0x2D, eflg);   // EFLG
    read_register(0x1C, tec);    // TEC

    
    //printf("STAT=%02X INTE=%02X INTF=%02X TXB0=%02X EFLG=%02X TEC=%u INTpin=%d\n",
    //    stat, inte, intf, txb, eflg, tec, gpio_get(INT_PIN_));*/

    gpio_put(STATUS_LED_PIN_, 0);
    if (flag_error) gpio_put(ERROR_LED_PIN_, 1);
    return 1;
}

// Helper function to easily send Request to Send (RTS command) for specific TX buffer
// Buffers are 0-indexed, TXB0 is the first buffer
int MCP2515::rts(uint8_t buffer) {
    if (buffer > 2) return 1;

    uint8_t rts_cmd = (1 << buffer) | 0x80;
    gpio_put(CS_PIN_, 0);
    spi_write_blocking(spi_, &rts_cmd, 1);
    gpio_put(CS_PIN_, 1);
    return 0;
}

// Method to Receive Arbitrary CAN Messages on RX0 Buffer
int MCP2515::receive(CAN_DFrame &frame, bool flag_error) {
    int rx_timeout = 1000; // One second RX timeout

    // Two situations can arise:
    // One - Data was already read into buffer before function was called.
    // Two - Data has yet to be received - reset semaphore and wait on a timeout.

    // First, check to see if new data has been received that has not been cleared.
    // When not in active reception mode, the interrupt is disabled, so the flag must
    // be checked instead.
    uint8_t interrupts;
    bool stale_data = false;
    
    if (read_register(0x2C, interrupts)) return 1;

    if (interrupts & 0x01) {
        // Stale data is being kept on receive buffer, need to read.
        stale_data = true;
    } else {
        // No message have been received yet, turn on RX interrupts.
        modify_register(0x2B, 0x01, 0x01);

        // NOTE: It is not specified if the INT pin will go low if the enable pin is set
        // AFTER the flag is already set. This could cause a race condition where while modifying
        // the CANINTE register to include RX interrupts, an RX message came in!

        // Suspiciously read receive flag again to mitigate this possible race condition.
        if(read_register(0x2C, interrupts)) {
            modify_register(0x2B, 0x01, 0x00);
        }

        // Throw stale data flag if tricky race condition is found.
        stale_data = (interrupts & 0x01 == 0x01);
    }

    if (!stale_data) {
        // Handle semaphore interrupt method
        sem_reset(&rx0_sem, 0);

        bool timed_out = true;
        if (sem_acquire_timeout_ms(&rx0_sem, rx_timeout)) {
            // Int pin pulled low.
            timed_out = false;
            gpio_put(STATUS_LED_PIN_, 1);
        }

        // Disable further RX interrupts
        modify_register(0x2B, 0x01, 0x00);

        gpio_put(STATUS_LED_PIN_, 0);

        // May want to change this int if you want to display separate timeout error.
        if (timed_out) {
            if (flag_error) gpio_put(ERROR_LED_PIN_, 1);
            return 1;
        }
    }

    // Read RX0 buffer
    uint8_t rx_data[14];
    if (read_RX_buffer(0, rx_data)) {
        if (flag_error) gpio_put(ERROR_LED_PIN_, 1);
        return 1;
    }
    
    // Parse RX Buffer into CAN Dataframe struct
    frame.id = (rx_data[1] << 3) + (rx_data[2] >> 5);

    // See if frame is extended or not
    if (rx_data[2] & 0x04) {
        // Frame has an extended ID
        frame.extended = true;

        // Parse Extended ID
        frame.e_id = ((rx_data[2] & 0x03) << 16) + rx_data[3] << 8 + rx_data[4];
    } else {
        // Frame doesn't have an extended ID
        frame.extended = false;
    }

    frame.DLC = rx_data[5] & 0x0F;

    for (int i = 0; i < frame.DLC; i++) {
        frame.Data[i] = rx_data[6+i];
    }

    if (flag_error) gpio_put(ERROR_LED_PIN_, 0);
    return 0;
}

int MCP2515::read_RX_buffer(uint8_t buffer_num, uint8_t data[14]) {
    // Check if buffer is in valid range
    if (buffer_num > 1) return 1;
    
    uint8_t read_RXbuf_cmd[14] = {0x00};

    // Create READ RX BUFFER instruction byte
    if (buffer_num == 0) {
        read_RXbuf_cmd[0] = 0x90; 
    } else {
        read_RXbuf_cmd[0] = 0x94;
    }

    gpio_put(CS_PIN_, 0);
    spi_write_read_blocking(spi_, read_RXbuf_cmd, data, 14);
    gpio_put(CS_PIN_, 1);

    return 0;    
}

// Method to Read Arbitrary Chip Register
// No exclusion, open public interface.
int MCP2515::read_register(uint8_t addr, uint8_t &out) {
    // Check if register valid
    if (addr & 0x80) return 1;

    // Create SPI Instruction
    uint8_t read_reg_cmd[3] = {0x03, addr, 0x00};
    uint8_t response[3] = {0x00, 0x00, 0x00};

    gpio_put(CS_PIN_, 0);
    // Complete Write-Read Operation
    spi_write_read_blocking(spi_, read_reg_cmd, response, 3);
    gpio_put(CS_PIN_, 1);

    // Define response
    out = response[2];

    return 0;
}

// TODO: Method to Read Mask Filters

// Method to Write to Specific Chip Registers
int MCP2515::write_register(uint8_t addr, uint8_t value) {
    // Check if register valid
    if (addr & 0x80) return 1;

    // Create SPI Instruction
    uint8_t write_reg_cmd[3] = {0x02, addr, value};

    gpio_put(CS_PIN_, 0);
    spi_write_blocking(spi_, write_reg_cmd, 3);
    gpio_put(CS_PIN_, 1);

    return 0;
}

// Safe baby method for register writing (public interface)
int MCP2515::safe_write_register(uint8_t addr, uint8_t value) {
    // Pass register addresses through an exclusion list before using write_register() method.
    
    // Returns '0' if successful
    // Returns '1' if write_register failed
    // Returns '2' if register on exclusion list

    // Register Invalid
    if (addr >= 0x80) {
        return 1;
    }

    // Prevent the user from writing to any TX/RX data registers
    if (addr > 0x30 && 0x00 < (addr & 0x0F) < 0x0E) {
        return 2;
    }

    // Prevent the user to write to TXRTSCTRL, BFPCTRL, CANINTF, and EFLG
    static constexpr uint8_t banned_regs[] = {0x0C,0x0D,0x2C,0x2D};
    for (uint8_t reg : banned_regs) {
        if (addr == reg) return 2;
    } 
    
    // Return output of write_register method.
    return(write_register(addr, value));
}

// Method to Reset MCP2515
void MCP2515::reset() {
    gpio_put(RESET_PIN_, 0);
    sleep_ms(500);
    gpio_put(RESET_PIN_, 1);    
    sleep_ms(500);
    
    // Configure Interrupt Enable Register
    // Enable TX0 buffer and Message Error interrupts
    // NOTE: If TX1/2 buffers utilized, this will need to be changed!
    // NOTE: RX0 / RX1 interrupts not enabled by default, since this would
    // break the interrupt system. This is because if you have an RX interrupt enabled,
    // clearing the interrupt pin ALSO allows the data to be overwritten ]=
    write_register(0x2B, 0x84); 

    // Disable RXnBF receiver pins (put into Hi-Z states)
    write_register(0x0C, 0x00);

    // NOTE: THIS WILL HAVE TO CHANGE IF CONNECTED TO REAL VEHICLE! WE DO NOT WANT
    // TO LISTEN TO ALL BUS TRAFFIC, BUT IT WILL HELP FOR v1_prototype IMPLEMENTATION!
    // Configure RX0 buffer to read ALL valid CAN messages (no filtering)
    // Additionally, disable RX0 -> RX1 rollover
    // This means that ALL bus traffic will go & wait through RX0!
    modify_register(0x60, 0x64, 0x60);

    // Default communication speed to 500kbps.
    set_bitrate(500000);
}

// Method to Shutdown MCP2515
void MCP2515::shutdown() {
    reset();
}

// Dedicted INT pin interrupt handler allows asynchronous communication
// Need to handle ALL interrupt flags since interrupt flags don't clear until
// all interrupt flags manually cleared with microcontroller.
void MCP2515::handle_interrupt(uint gpio, uint32_t events) {
    uint8_t interrupt_flags;
    uint8_t enabled_interrupts;
    
    // First, Send Read Command to see what flag bits are active
    read_register(0x2C, interrupt_flags);

    // Then, Send Read Command to see what interrupts are enabled
    read_register(0x2B, enabled_interrupts);

    // The interrupts that need to be cleared are the AND of the two registers

    // Handle Semaphores for TX + RX
    // Need two IF statements since many RX and TX can activate
    // at the same exact time, which could cause data to be missed on the RX side. 
    
    uint8_t active_bits = interrupt_flags & enabled_interrupts;
    if ((active_bits & 0x01) == 0x01) {
        sem_release(&rx0_sem);
    }

    if ((active_bits & 0x02) == 0x02) {
        sem_release(&rx1_sem);
    }

    if ((active_bits & 0x04) == 0x04) {
        sem_release(&tx0_sem);
    }

    if ((active_bits & 0x08) == 0x08) {
        sem_release(&tx1_sem);
    }

    if ((active_bits & 0x10) == 0x10) {
        sem_release(&tx2_sem);
    }

    // The interrupts that need to be cleared are the AND of the flag & enable registers
    modify_register(0x2C, active_bits, 0x00);
}    


void MCP2515::interrupt_handler(uint gpio, uint32_t events) {
    if (!instance_) return;
    instance_->handle_interrupt(gpio, events);
}    