/// @file c64u-acia.c
/// @brief Commodore 64 Ultimate (C64U) MOS 6551 ACIA & Hayes Modem implementation.

#include <c64u-acia.h>

static volatile struct MOS6551_ACIA* acia_regs = (struct MOS6551_ACIA*)0xde00;

void c64u_acia_set_base(uint16_t base) {
    acia_regs = (struct MOS6551_ACIA*)base;
}

void c64u_acia_init(uint8_t control, uint8_t command) {
    acia_regs->STATUS  = 0x00; // Programmed reset
    acia_regs->CONTROL = control;
    acia_regs->COMMAND = command;
}

bool c64u_acia_rx_ready(void) {
    return (acia_regs->STATUS & C64U_ACIA_STAT_RDRF) != 0;
}

bool c64u_acia_tx_ready(void) {
    return (acia_regs->STATUS & C64U_ACIA_STAT_TDRE) != 0;
}

void c64u_acia_putc(char c) {
    while ((acia_regs->STATUS & C64U_ACIA_STAT_TDRE) == 0) { }
    acia_regs->DATA = c;
}

char c64u_acia_getc(void) {
    while ((acia_regs->STATUS & C64U_ACIA_STAT_RDRF) == 0) { }
    return acia_regs->DATA;
}

void c64u_acia_puts(const char* str) {
    while (*str) {
        c64u_acia_putc(*str++);
    }
}

void c64u_acia_at_cmd(const char* at_cmd) {
    c64u_acia_puts(at_cmd);
    c64u_acia_putc('\r');
}
