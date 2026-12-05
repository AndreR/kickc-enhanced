/// @file c64u-turbo.c
/// @brief Commodore 64 Ultimate (C64U) & Ultimate 64 CPU Turbo & Timing Control implementation.

#include <c64u-turbo.h>
#include <c64.h>

bool c64u_turbo_available(void) {
    return (*C64U_TURBO_CTRL != 0xff);
}

void c64u_turbo_set(uint4_t speed, bool disable_badlines) {
    uint8_t val = (uint8_t)speed & C64U_TURBO_SPEED_MASK;
    if (disable_badlines) {
        val |= C64U_TURBO_NO_BADLINES;
    }
    *C64U_TURBO_CTRL = val;
}

void c64u_turbo_max(void) {
    *C64U_TURBO_CTRL = C64U_TURBO_NO_BADLINES | C64U_SPEED_64MHZ;
}

void c64u_turbo_off(void) {
    *C64U_TURBO_CTRL = 0x00;
    *C64U_TURBO_ENABLE = 0x00;
}

uint8_t c64u_turbo_get(void) {
    return *C64U_TURBO_CTRL;
}

void c64u_turbo_c128_enable(bool enable) {
    *C64U_TURBO_ENABLE = enable ? C64U_TURBO_ENABLE_BIT : 0x00;
}

void c64u_scpu_turbo(void) {
    *C64U_SCPU_TURBO = 0x00;
}

void c64u_scpu_normal(void) {
    *C64U_SCPU_NORMAL = 0x00;
}

uint8_t c64u_turbo_measure_mhz(void) {
    // Wait for a non-badline raster line (line 40, outside display window)
    while (VICII->RASTER != 40) { }
    while (VICII->RASTER == 40) { }
    // Now at start of raster line 41 (63 PHI2 cycles long on PAL).
    // Count 8-bit iterations until raster line changes to 42.
    // At 1 MHz: ~4-5 iterations; at 48 MHz: ~180+ iterations; at 64 MHz: wraps 8-bit or hits 16-bit > 250.
    uint16_t count = 0;
    while (VICII->RASTER == 41) {
        count++;
    }
    if (count < 16) return 1;
    if (count < 235) return 48;
    return 64;
}
