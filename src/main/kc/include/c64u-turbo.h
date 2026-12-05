/// @file c64u-turbo.h
/// @brief Commodore 64 Ultimate (C64U) & Ultimate 64 CPU Turbo & Timing Control.
///
/// Supports dynamic 6510 CPU speed scaling up to 64 MHz (63x PHI2 on C64U / U64 Elite II,
/// 48 MHz / 47x PHI2 on U64 Elite I), badline/sprite-DMA stall suppression,
/// C128-compatible $D030 turbo enable, SuperCPU registers ($D07A/$D07B/$D0BC),
/// and runtime speed measurement.
///
/// Note: Turbo registers must be enabled in C64U settings ("Turbo Control") or via .cfg;
/// otherwise register reads return $FF.

#ifndef _C64U_TURBO_H
#define _C64U_TURBO_H

#include <stdint.h>
#include <stdbool.h>

/// C128-compatible Turbo Enable Bit ($D030)
/// Write bit 0: 0 = 1 MHz + badlines, 1 = configured turbo active.
/// Read bit 0: 0 = turbo off, 1 = turbo on.
volatile uint8_t* const C64U_TURBO_ENABLE = (uint8_t*)0xd030;

/// U64 / C64U Turbo Control Register ($D031)
/// Bits 0-3: Speed index ($0..$F).
/// Bit 7: 0 = normal badline/sprite-DMA stalls, 1 = stalls disabled.
volatile uint8_t* const C64U_TURBO_CTRL   = (uint8_t*)0xd031;

/// SuperCPU Normal 1 MHz Register ($D07A, write-only)
volatile uint8_t* const C64U_SCPU_NORMAL  = (uint8_t*)0xd07a;

/// SuperCPU Turbo Register ($D07B, write-only)
volatile uint8_t* const C64U_SCPU_TURBO   = (uint8_t*)0xd07b;

/// SuperCPU Detect Register ($D0BC)
volatile uint8_t* const C64U_SCPU_DETECT  = (uint8_t*)0xd0bc;

/// Bit 0 of $D030: Direct bit-addressable Turbo Enable flag
__bit(0xd030, 0) volatile bool C64U_TURBO_ACTIVE;

/// Bit 7 of $D031: Direct bit-addressable Badline/Sprite-DMA stall disable flag
__bit(0xd031, 7) volatile bool C64U_TURBO_BADLINES_OFF;

/// Mask for $D031 bits 0-3 speed index
const uint8_t C64U_TURBO_SPEED_MASK  = 0x0f;

/// Bit 0 of $D030: Turbo enable flag
const uint8_t C64U_TURBO_ENABLE_BIT  = 0x01;

/// Speed indices for $D031 bits 0-3 (C64U / U64 Elite II frequencies;
/// index 4 is 5 MHz and index 15 is 48 MHz on original U64 Elite I).
enum C64USpeed : uint4_t {
    C64U_SPEED_1MHZ  = 0x0,
    C64U_SPEED_2MHZ  = 0x1,
    C64U_SPEED_3MHZ  = 0x2,
    C64U_SPEED_4MHZ  = 0x3,
    C64U_SPEED_6MHZ  = 0x4,
    C64U_SPEED_8MHZ  = 0x5,
    C64U_SPEED_10MHZ = 0x6,
    C64U_SPEED_12MHZ = 0x7,
    C64U_SPEED_14MHZ = 0x8,
    C64U_SPEED_16MHZ = 0x9,
    C64U_SPEED_20MHZ = 0xa,
    C64U_SPEED_24MHZ = 0xb,
    C64U_SPEED_32MHZ = 0xc,
    C64U_SPEED_40MHZ = 0xd,
    C64U_SPEED_48MHZ = 0xe,
    C64U_SPEED_64MHZ = 0xf
};

/// Check if U64/C64U turbo registers ($D031) are enabled in firmware settings.
/// @return true if turbo control register is readable (not $FF), false otherwise.
bool c64u_turbo_available(void);

/// Bit 7 of $D031: Disable badline and sprite-DMA CPU stalls
const uint8_t C64U_TURBO_NO_BADLINES = 0x80;

/// Set CPU turbo speed index ($0..$F) and optional badline/sprite-DMA stall suppression.
/// @param speed 4-bit speed index (0..15, use enum C64USpeed values C64U_SPEED_1MHZ .. C64U_SPEED_64MHZ).
/// @param disable_badlines If true, sets bit 7 of $D031 to disable badline & sprite-DMA stalls.
void c64u_turbo_set(uint4_t speed, bool disable_badlines);

/// Enable maximum turbo speed (64 MHz on C64U/Elite II, 48 MHz on Elite I) with badline stalls disabled ($D031 = $8F).
void c64u_turbo_max(void);

/// Restore standard 1 MHz C64 timing with badlines enabled ($D031 = $00, $D030 = $00).
void c64u_turbo_off(void);

/// Read current $D031 turbo control register value.
uint8_t c64u_turbo_get(void);

/// Enable turbo via C128-compatible $D030 register (bit 0 = 1).
void c64u_turbo_c128_enable(bool enable);

/// Enable SuperCPU turbo mode via $D07B (requires SuperCPU mode in firmware).
void c64u_scpu_turbo(void);

/// Disable SuperCPU turbo mode (1 MHz) via $D07A.
void c64u_scpu_normal(void);

/// Measure effective CPU speed in MHz using a single raster-line timing loop.
/// Useful for distinguishing 1 MHz, 48 MHz (U64 I), and 64 MHz (C64U / U64 II) at runtime.
/// @return Approximate measured speed in MHz (e.g. 1, 48, or 64).
uint8_t c64u_turbo_measure_mhz(void);

#endif // _C64U_TURBO_H
