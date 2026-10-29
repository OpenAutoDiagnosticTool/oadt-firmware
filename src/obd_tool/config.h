/*
 * config.h - All the settings you might need to change, in one place.
 *
 * Edit this file to match your wiring and your MCP2515 board. Nothing
 * else in the project should contain pin numbers or board-specific values.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---------- SPI wiring: Pico 2 <-> MCP2515 ---------- */
#define MCP2515_SPI_PORT    spi0        /* Which of the Pico's SPI blocks to use  */
#define MCP2515_PIN_MISO    4          /* Data from MCP2515 to Pico (SO)         */
#define MCP2515_PIN_CS      1          /* Chip select, active low                */
#define MCP2515_PIN_SCK     6          /* SPI clock                              */
#define MCP2515_PIN_MOSI    3          /* Data from Pico to MCP2515 (SI)         */
#define MCP2515_PIN_RESET   0          /* Hardware reset, active low (0 = held in reset) */
#define MCP2515_SPI_BAUD    1000000     /* 1 MHz is conservative; chip max is 10  */
#define MCP2515_DIAGNOSTICS 5           /* 5 = print wiring diagnostics at boot   */
#define MCP2515_SCOPE_TEST  0          /* 1 = loop SPI traffic forever for a scope */

/* ---------- MCP2515 board hardware ---------- */
/* The crystal fitted on your MCP2515 module: 16 (MHz).
 * This determines the bit-timing values used to get exactly 500 kbps.
 * If this is wrong, the bus speed will be wrong and no ECU will ACK you. */
#define MCP2515_CRYSTAL_MHZ 16

/* ---------- OBD-II addressing (ISO 15765-4, 11-bit IDs) ---------- */
#define OBD_REQUEST_ID      0x7DF       /* Broadcast request: every ECU listens   */
#define OBD_RESPONSE_ID_MIN 0x7E8       /* ECU #1 replies on 0x7E8, ECU #2 on     */
#define OBD_RESPONSE_ID_MAX 0x7EF       /* 0x7E9, ... up to ECU #8 on 0x7EF       */

#endif /* CONFIG_H */
