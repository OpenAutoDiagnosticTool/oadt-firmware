/*
 * mcp2515.c - MCP2515 CAN controller driver implementation.
 *
 * Layout of this file:
 *   1. Chip constants (SPI commands, register addresses)
 *   2. Low-level SPI helpers (read/write a register)
 *   3. Public API (init / send / receive)
 */
#include "mcp2515.h"

#include <string.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "config.h"
#include <stdio.h>

/* ====================================================================== */
/* 1. Chip constants                                                      */
/* ====================================================================== */

/* SPI instruction bytes: the first byte of every SPI transaction tells the
 * MCP2515 what we want it to do. */
#define SPI_CMD_RESET        0xC0   /* Reset chip to power-on defaults        */
#define SPI_CMD_READ         0x03   /* Read register(s): followed by address  */
#define SPI_CMD_WRITE        0x02   /* Write register(s): address, then value */
#define SPI_CMD_BIT_MODIFY   0x05   /* Change only some bits: addr, mask, val */
#define SPI_CMD_LOAD_TXB0    0x40   /* Fill TX buffer 0 starting at its ID    */
#define SPI_CMD_RTS_TXB0     0x81   /* "Request To Send" TX buffer 0          */
#define SPI_CMD_READ_RXB0    0x90   /* Read RX buffer 0 (also clears its flag)*/
#define SPI_CMD_READ_RXB1    0x94   /* Read RX buffer 1 (also clears its flag)*/

/* Register addresses */
#define REG_CANSTAT          0x0E   /* Status: top 3 bits = current mode      */
#define REG_CANCTRL          0x0F   /* Control: top 3 bits = requested mode   */
#define REG_CNF3             0x28   /* Bit timing config 3                    */
#define REG_CNF2             0x29   /* Bit timing config 2                    */
#define REG_CNF1             0x2A   /* Bit timing config 1                    */
#define REG_CANINTE          0x2B   /* Interrupt enable                       */
#define REG_CANINTF          0x2C   /* Interrupt flags (bit0=RX0 full, bit1=RX1 full) */
#define REG_TXB0CTRL         0x30   /* TX buffer 0 control (bit3 = TXREQ)     */
#define REG_RXB0CTRL         0x60   /* RX buffer 0 control                    */
#define REG_RXB1CTRL         0x70   /* RX buffer 1 control                    */

/* Operating modes (live in the top 3 bits of CANCTRL/CANSTAT) */
#define MODE_MASK            0xE0
#define MODE_NORMAL          0x00   /* Send and receive on the bus            */
#define MODE_CONFIG          0x80   /* Only mode where settings can be changed*/

/* Bit masks used below */
#define TXREQ_BIT            0x08   /* In TXB0CTRL: 1 = frame waiting/sending */
#define RX0IF_BIT            0x01   /* In CANINTF: RX buffer 0 has a frame    */
#define RX1IF_BIT            0x02   /* In CANINTF: RX buffer 1 has a frame    */
#define EXIDE_BIT            0x08   /* In received SIDL: 1 = extended frame   */

/* RXBnCTRL values: 0x60 = "accept every frame, ignore filters".
 * 0x04 additionally lets buffer 0 overflow into buffer 1 (rollover). */
#define RXB0CTRL_ACCEPT_ALL_ROLLOVER 0x64
#define RXB1CTRL_ACCEPT_ALL          0x60

#define TX_TIMEOUT_MS        50

/* ====================================================================== */
/* 2. Low-level SPI helpers                                               */
/* ====================================================================== */

/* Chip select is active-low: pull low to begin a transaction, high to end. */
static inline void cs_begin(void) { gpio_put(MCP2515_PIN_CS, 0); }
static inline void cs_end(void)   { gpio_put(MCP2515_PIN_CS, 1); }

/* Read a single register. */
static uint8_t reg_read(uint8_t addr) {
    uint8_t cmd[2] = { SPI_CMD_READ, addr };
    uint8_t value;

    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, cmd, 2);        /* "read from addr" */
    spi_read_blocking(MCP2515_SPI_PORT, 0x00, &value, 1);/* clock the value in */
    cs_end();
    return value;
}

/* Write a single register. */
static void reg_write(uint8_t addr, uint8_t value) {
    uint8_t cmd[3] = { SPI_CMD_WRITE, addr, value };

    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, cmd, 3);
    cs_end();
}

/* Change only the bits selected by `mask` in a register, leaving the rest
 * untouched. Example: bit_modify(R, 0x0F, 0x05) sets the low nibble to 5. */
static void reg_bit_modify(uint8_t addr, uint8_t mask, uint8_t value) {
    uint8_t cmd[4] = { SPI_CMD_BIT_MODIFY, addr, mask, value };

    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, cmd, 4);
    cs_end();
}

/* Send the single-byte RESET command and give the chip time to restart. */
static void chip_reset(void) {
    uint8_t cmd = SPI_CMD_RESET;

    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, &cmd, 1);
    cs_end();
    sleep_ms(10);
}

/* Read back which mode the chip is currently in. */
static uint8_t current_mode(void) {
    return reg_read(REG_CANSTAT) & MODE_MASK;
}

#if MCP2515_DIAGNOSTICS
/* Temporary wiring troubleshooter. Prints what the Pico actually sees on
 * each SPI line so a bad connection can be found without desoldering.
 * Turn off with MCP2515_DIAGNOSTICS 0 in config.h once the chip responds. */
static void run_diagnostics(void) {
    printf("\n--- MCP2515 diagnostics ---\n");

    /* Our output pins: confirm the Pico is driving them as expected. */
    printf("[1] CS    (GP%d) level: %d  (expect 1)\n",
           MCP2515_PIN_CS, gpio_get(MCP2515_PIN_CS));
    printf("[2] RESET (GP%d) level: %d  (expect 1)\n",
           MCP2515_PIN_RESET, gpio_get(MCP2515_PIN_RESET));

    /* MISO with pull-down (SDK default) vs pull-up. With CS high the
     * MCP2515 leaves SO floating, so it should follow whichever pull is on.
     * If it stays 0 with the pull-up, something is shorting it to GND. */
    gpio_pull_down(MCP2515_PIN_MISO);
    sleep_ms(1);
    int miso_pd = gpio_get(MCP2515_PIN_MISO);
    gpio_pull_up(MCP2515_PIN_MISO);
    sleep_ms(1);
    int miso_pu = gpio_get(MCP2515_PIN_MISO);
    printf("[3] MISO  (GP%d) idle: pull-down=%d pull-up=%d  (expect 0 and 1)\n",
           MCP2515_PIN_MISO, miso_pd, miso_pu);

    /* Register reads with MISO pulled up: 0xFF means nobody drove the line. */
    printf("[4] @%d Hz : CANSTAT=0x%02X CANCTRL=0x%02X  (expect 0x80 0x87)\n",
           MCP2515_SPI_BAUD, reg_read(REG_CANSTAT), reg_read(REG_CANCTRL));

    /* Same again at a very slow clock, to rule out signal quality. */
    spi_set_baudrate(MCP2515_SPI_PORT, 100000);
    chip_reset();
    printf("[5] @100000 Hz: CANSTAT=0x%02X CANCTRL=0x%02X  (expect 0x80 0x87)\n",
           reg_read(REG_CANSTAT), reg_read(REG_CANCTRL));
    spi_set_baudrate(MCP2515_SPI_PORT, MCP2515_SPI_BAUD);

    /* Interpretation. */
    uint8_t stat = reg_read(REG_CANSTAT);
    printf("Diagnosis: ");
    if (miso_pu == 0) {
        printf("MISO (GP%d) is stuck LOW -> solder bridge to GND or wrong pad.\n",
               MCP2515_PIN_MISO);
    } else if (miso_pd == 1) {
        printf("MISO (GP%d) is stuck HIGH -> bridge to VCC/another pin.\n",
               MCP2515_PIN_MISO);
    } else if (stat == 0xFF) {
        printf("Nothing drives MISO -> chip unpowered, CS not reaching chip,\n"
               "           or SO not connected to GP%d.\n", MCP2515_PIN_MISO);
    } else if (stat == 0x00) {
        printf("Chip answers with zeros -> RESET held low, no/bad SCK or SI,\n"
               "           or SI/SO swapped.\n");
    } else if ((stat & MODE_MASK) == MODE_CONFIG) {
        printf("Chip OK. Keep the MISO pull-up enabled.\n");
    } else {
        printf("Garbled reply (0x%02X) -> intermittent joint or noise on SCK.\n",
               stat);
    }
    printf("---------------------------\n\n");
}
#endif

/* ====================================================================== */
/* 3. Public API                                                          */
/* ====================================================================== */

mcp2515_status_t mcp2515_init(void) {
    /* --- Set up the Pico's side: SPI peripheral and pins --- */
    spi_init(MCP2515_SPI_PORT, MCP2515_SPI_BAUD);
    gpio_set_function(MCP2515_PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(MCP2515_PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(MCP2515_PIN_MOSI, GPIO_FUNC_SPI);

    /* CS is driven manually (as a normal GPIO), idle high = not selected. */
    gpio_init(MCP2515_PIN_CS);
    gpio_set_dir(MCP2515_PIN_CS, GPIO_OUT);
    cs_end();

        /* RESET is active low: while it is 0 the chip is held in reset and
     * ignores SPI. Pulse it low briefly, then release it high so the
     * chip starts up in a clean state. */
    gpio_init(MCP2515_PIN_RESET);
    gpio_set_dir(MCP2515_PIN_RESET, GPIO_OUT);
    gpio_put(MCP2515_PIN_RESET, 0);   /* assert reset              */
    sleep_ms(5);
    gpio_put(MCP2515_PIN_RESET, 1);   /* release reset: chip runs  */
    sleep_ms(10);                     /* let the oscillator settle */

    /* --- Reset the chip. It always wakes up in configuration mode. --- */
    chip_reset();

#if MCP2515_DIAGNOSTICS
    run_diagnostics();
#endif

#if MCP2515_SCOPE_TEST
    /* Repeat one known transaction forever so it can be captured on a
     * scope: RESET (0xC0), then READ CANSTAT (0x03 0x0E) -> expect 0x80. */
    printf("SCOPE TEST: looping RESET + READ CANSTAT every ~11 ms\n");
    while (true) {
        chip_reset();
        reg_read(REG_CANSTAT);
        sleep_ms(1);
    }
#endif

    if (current_mode() != MODE_CONFIG) {
        return MCP2515_ERR_NO_CHIP;   /* No reply => wiring or power problem */
    }

    /* --- Bit timing for 500 kbps (values depend on the crystal) --- */
#if MCP2515_CRYSTAL_MHZ == 16
    reg_write(REG_CNF1, 0x00);
    reg_write(REG_CNF2, 0xF0);
    reg_write(REG_CNF3, 0x86);
#elif MCP2515_CRYSTAL_MHZ == 8
    reg_write(REG_CNF1, 0x00);
    reg_write(REG_CNF2, 0x90);
    reg_write(REG_CNF3, 0x02);
#else
#error "Unsupported MCP2515_CRYSTAL_MHZ: add matching CNF1/2/3 values"
#endif

    /* --- Receive setup --- */
    reg_write(REG_CANINTE, 0x00);                       /* No interrupts: we poll */
    reg_write(REG_CANINTF, 0x00);                       /* Clear stale flags      */
    reg_write(REG_RXB0CTRL, RXB0CTRL_ACCEPT_ALL_ROLLOVER);
    reg_write(REG_RXB1CTRL, RXB1CTRL_ACCEPT_ALL);

    /* --- Leave configuration mode: go live on the bus --- */
    reg_bit_modify(REG_CANCTRL, MODE_MASK, MODE_NORMAL);
    sleep_ms(5);
    if (current_mode() != MODE_NORMAL) {
        return MCP2515_ERR_MODE_CHANGE;
    }
    return MCP2515_OK;
}

mcp2515_status_t mcp2515_send(const can_frame_t *frame) {
    /* Wait until TX buffer 0 is free (TXREQ bit clear). */
    absolute_time_t deadline = make_timeout_time_ms(TX_TIMEOUT_MS);
    while (reg_read(REG_TXB0CTRL) & TXREQ_BIT) {
        if (time_reached(deadline)) return MCP2515_ERR_TX_TIMEOUT;
    }

    /* Build the buffer-load message. The chip expects, in order:
     *   SIDH  = ID bits 10..3
     *   SIDL  = ID bits 2..0 in the top 3 bits (EXIDE=0 => standard frame)
     *   EID8, EID0 = unused for standard frames
     *   DLC   = number of data bytes
     *   D0..  = the data bytes
     */
    uint8_t dlc = frame->dlc > 8 ? 8 : frame->dlc;
    uint8_t msg[1 + 5 + 8];
    msg[0] = SPI_CMD_LOAD_TXB0;
    msg[1] = (uint8_t)(frame->id >> 3);
    msg[2] = (uint8_t)((frame->id & 0x07) << 5);
    msg[3] = 0;
    msg[4] = 0;
    msg[5] = dlc;
    memcpy(&msg[6], frame->data, dlc);

    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, msg, 6 + dlc);
    cs_end();

    /* Tell the chip to transmit what we just loaded. */
    uint8_t rts = SPI_CMD_RTS_TXB0;
    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, &rts, 1);
    cs_end();

    /* Wait for the chip to finish. TXREQ clears once the frame was sent
     * AND acknowledged by at least one other node. */
    deadline = make_timeout_time_ms(TX_TIMEOUT_MS);
    while (reg_read(REG_TXB0CTRL) & TXREQ_BIT) {
        if (time_reached(deadline)) {
            /* Nobody ACKed. Cancel, or the chip would retry forever. */
            reg_bit_modify(REG_TXB0CTRL, TXREQ_BIT, 0x00);
            return MCP2515_ERR_TX_TIMEOUT;
        }
    }
    return MCP2515_OK;
}

bool mcp2515_receive(can_frame_t *frame) {
    /* Check the interrupt-flag register to see which buffer (if any) holds
     * a frame. We use the flags purely as "data ready" indicators. */
    uint8_t flags = reg_read(REG_CANINTF);
    uint8_t read_cmd;

    if (flags & RX0IF_BIT)      read_cmd = SPI_CMD_READ_RXB0;
    else if (flags & RX1IF_BIT) read_cmd = SPI_CMD_READ_RXB1;
    else                        return false;   /* nothing waiting */

    /* Read the 13-byte buffer: SIDH, SIDL, EID8, EID0, DLC, D0..D7.
     * Using the dedicated "read RX buffer" command automatically clears
     * the buffer's flag once CS goes high, so the buffer is freed. */
    uint8_t raw[13];
    cs_begin();
    spi_write_blocking(MCP2515_SPI_PORT, &read_cmd, 1);
    spi_read_blocking(MCP2515_SPI_PORT, 0x00, raw, 13);
    cs_end();

    if (raw[1] & EXIDE_BIT) return false;       /* skip 29-bit frames */

    frame->id  = ((uint32_t)raw[0] << 3) | (raw[1] >> 5);  /* rebuild 11-bit ID */
    frame->dlc = raw[4] & 0x0F;
    if (frame->dlc > 8) frame->dlc = 8;
    memcpy(frame->data, &raw[5], 8);
    return true;
}

void mcp2515_flush_rx(void) {
    can_frame_t discard;
    while (mcp2515_receive(&discard)) {
        /* keep reading until both buffers are empty */
    }
}

const char *mcp2515_status_str(mcp2515_status_t status) {
    switch (status) {
        case MCP2515_OK:               return "OK";
        case MCP2515_ERR_NO_CHIP:      return "MCP2515 not responding (check wiring/power)";
        case MCP2515_ERR_MODE_CHANGE:  return "MCP2515 failed to enter normal mode";
        case MCP2515_ERR_TX_TIMEOUT:   return "TX timeout: no ACK (check ignition, wiring, bitrate)";
        default:                       return "unknown error";
    }
}
