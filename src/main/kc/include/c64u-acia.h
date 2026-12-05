/// @file c64u-acia.h
/// @brief Commodore 64 Ultimate (C64U) MOS 6551 ACIA (SwiftLink / Turbo232) & Hayes Modem Bridge.
///
/// Provides serial register access (default $DE00-$DE03, configurable base)
/// and Hayes AT command helpers for the C64U Ethernet/Wi-Fi modem bridge.

#ifndef _C64U_ACIA_H
#define _C64U_ACIA_H

#include <stdint.h>
#include <stdbool.h>
#include <mos6551.h>

/// Default ACIA base address ($DE00)
const uint16_t C64U_ACIA_DEFAULT_BASE = 0xde00;

/// ACIA Status Register Bits
const uint8_t C64U_ACIA_STAT_PARITY_ERR  = 0x01;
const uint8_t C64U_ACIA_STAT_FRAMING_ERR = 0x02;
const uint8_t C64U_ACIA_STAT_OVERRUN     = 0x04;
const uint8_t C64U_ACIA_STAT_RDRF        = 0x08; ///< Receive Data Register Full
const uint8_t C64U_ACIA_STAT_TDRE        = 0x10; ///< Transmit Data Register Empty
const uint8_t C64U_ACIA_STAT_DCD         = 0x20; ///< Data Carrier Detect (active low)
const uint8_t C64U_ACIA_STAT_DSR         = 0x40; ///< Data Set Ready (active low)
const uint8_t C64U_ACIA_STAT_IRQ         = 0x80; ///< Interrupt Request

/// ACIA Control Register Constants (8N1 + Internal Clock + Baud)
const uint8_t C64U_ACIA_CTRL_INT_CLK     = 0x10; ///< Use internal baud generator
const uint8_t C64U_ACIA_CTRL_8N1         = 0x00; ///< 8 data bits, 1 stop bit
const uint8_t C64U_ACIA_BAUD_300         = 0x06;
const uint8_t C64U_ACIA_BAUD_1200        = 0x08;
const uint8_t C64U_ACIA_BAUD_2400        = 0x0a;
const uint8_t C64U_ACIA_BAUD_4800        = 0x0c;
const uint8_t C64U_ACIA_BAUD_9600        = 0x0e;
const uint8_t C64U_ACIA_BAUD_19200       = 0x0f;
const uint8_t C64U_ACIA_BAUD_38400       = 0x00; ///< SwiftLink/Turbo232 enhanced baud

/// ACIA Command Register Constants
const uint8_t C64U_ACIA_CMD_DTR          = 0x01; ///< Enable DTR
const uint8_t C64U_ACIA_CMD_RX_IRQ_DIS   = 0x02; ///< Disable RX IRQ (polling mode)
const uint8_t C64U_ACIA_CMD_TX_RTS_ON    = 0x08; ///< RTS active, TX IRQ disabled

/// Set ACIA I/O base address (default is $DE00).
void c64u_acia_set_base(uint16_t base);

/// Initialize the ACIA with given control and command register values.
/// Example: c64u_acia_init(C64U_ACIA_CTRL_INT_CLK | C64U_ACIA_BAUD_19200, C64U_ACIA_CMD_DTR | C64U_ACIA_CMD_RX_IRQ_DIS | C64U_ACIA_CMD_TX_RTS_ON);
void c64u_acia_init(uint8_t control, uint8_t command);

/// Check if a received byte is waiting in the ACIA data register.
bool c64u_acia_rx_ready(void);

/// Check if the ACIA transmit register is ready for a new byte.
bool c64u_acia_tx_ready(void);

/// Transmit a single byte (waits until TDRE is set).
void c64u_acia_putc(char c);

/// Receive a single byte (waits until RDRF is set).
char c64u_acia_getc(void);

/// Transmit a null-terminated string.
void c64u_acia_puts(const char* str);

/// Send a Hayes AT command string followed by CR ('\r') to the C64U modem bridge.
void c64u_acia_at_cmd(const char* at_cmd);

#endif // _C64U_ACIA_H
