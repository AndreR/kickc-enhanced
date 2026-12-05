/// @file c64u.h
/// @brief Master Header for Commodore 64 Ultimate (C64U) & Ultimate 64 Hardware Library.
///
/// Includes all C64U subsystems:
/// - <c64u-turbo.h> : 1-64 MHz CPU turbo, badline stall control, SuperCPU registers
/// - <c64u-mem.h>   : 16 MB REU (<reu.h>), GeoRAM ($DE00/$DFFE/$DFFF), EasyFlash
/// - <c64u-audio.h> : Multi-SID / UltiSID mapping & 7-channel Ultimate Audio DMA sampler
/// - <c64u-uci.h>   : Ultimate Command Interface (DOS, Network, Control/Palette, SoftIEC, HTTP)
/// - <c64u-acia.h>  : MOS 6551 ACIA (SwiftLink/Turbo232) & Hayes AT modem bridge
/// - Hardware Debug Register ($D7FF) for REST-API & UDP debug streaming

#ifndef _C64U_H
#define _C64U_H

#ifndef __C64__
#error "Target platform must be C64"
#endif

#include <stdint.h>
#include <stdbool.h>

#include <c64u-turbo.h>
#include <c64u-mem.h>
#include <c64u-audio.h>
#include <c64u-uci.h>
#include <c64u-acia.h>

/// Hardware Debug Register ($D7FF)
/// Values written here are observable externally via HTTP REST API
/// (/v1/machine:debugreg) and the real-time UDP Debug Stream.
volatile uint8_t* const C64U_DEBUG_REG = (uint8_t*)0xd7ff;

/// Write a status/checkpoint byte to the C64U Hardware Debug Register ($D7FF).
void c64u_debug_write(uint8_t val);

/// Read the C64U Hardware Debug Register ($D7FF).
uint8_t c64u_debug_read(void);

/// Detect if running on a C64U / Ultimate 64 (or 1541 Ultimate) by checking
/// UCI ($DF1D/$DE1D), Turbo ($D031), or Ultimate Audio ($DF21).
bool c64u_is_present(void);

#endif // _C64U_H
