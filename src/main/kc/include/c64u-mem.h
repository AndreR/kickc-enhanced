/// @file c64u-mem.h
/// @brief Commodore 64 Ultimate (C64U) Memory Expansions & Cartridge Hardware.
///
/// Covers:
/// - 16 MB REU (1750-compatible DMA at $DF00-$DF0A via <reu.h>)
/// - GeoRAM (up to 16 MB paged RAM window at $DE00-$DEFF, page $DFFE, block $DFFF)
/// - EasyFlash (1 MB Flash ROM + 256B RAM at $DF00, bank $DE00, control $DE02)

#ifndef _C64U_MEM_H
#define _C64U_MEM_H

#include <stdint.h>
#include <stdbool.h>
#include <reu.h>

// -----------------------------------------------------------------------------
// GeoRAM ($DE00-$DEFF window, $DFFE page, $DFFF block)
// Mutually exclusive with REU in C64U configuration.
// -----------------------------------------------------------------------------

/// GeoRAM 256-byte paged RAM window ($DE00-$DEFF)
volatile uint8_t* const C64U_GEORAM_WINDOW = (uint8_t*)0xde00;

/// GeoRAM Page Select Register ($DFFE, write-only, 0..63 within a 16 KB block)
volatile uint8_t* const C64U_GEORAM_PAGE   = (uint8_t*)0xdffe;

/// GeoRAM Block Select Register ($DFFF, write-only, selects 16 KB block)
volatile uint8_t* const C64U_GEORAM_BLOCK  = (uint8_t*)0xdfff;

/// Select a GeoRAM 16 KB block and 256-byte page (0..63).
void c64u_georam_select(uint8_t block, uint8_t page);

/// Detect if GeoRAM is enabled by writing and verifying test bytes in page 0.
/// Note: Temporarily modifies and restores byte 0 of block 0, page 0.
bool c64u_georam_is_present(void);

/// Write bytes from C64 RAM to a linear GeoRAM byte address (up to 4 MB via 8-bit block).
/// Automatically crosses 256-byte page and 16 KB block boundaries.
void c64u_georam_write(uint32_t georam_addr, const void* src, uint16_t count);

/// Read bytes from a linear GeoRAM byte address into C64 RAM.
/// Automatically crosses 256-byte page and 16 KB block boundaries.
void c64u_georam_read(uint32_t georam_addr, void* dst, uint16_t count);

// -----------------------------------------------------------------------------
// EasyFlash ($DE00 bank, $DE02 control, $DF00-$DFFF 256B RAM)
// Note: When an EasyFlash .crt is loaded, C64U firmware moves UCI to $DE1B-$DE1F.
// -----------------------------------------------------------------------------

/// EasyFlash Bank Register ($DE00, write-only, bits 0-5 = 16 KB bank 0..63)
volatile uint8_t* const C64U_EF_BANK    = (uint8_t*)0xde00;

/// EasyFlash Control Register ($DE02, write-only)
volatile uint8_t* const C64U_EF_CONTROL = (uint8_t*)0xde02;

/// EasyFlash 256-byte onboard RAM ($DF00-$DFFF)
volatile uint8_t* const C64U_EF_RAM     = (uint8_t*)0xdf00;

/// EasyFlash control register bits ($DE02)
const uint8_t C64U_EF_CTRL_MEM   = 0x01; ///< /GAME & /EXROM active control
const uint8_t C64U_EF_CTRL_EXROM = 0x02; ///< EXROM line state
const uint8_t C64U_EF_CTRL_GAME  = 0x04; ///< GAME line state
const uint8_t C64U_EF_CTRL_LED   = 0x80; ///< Cartridge status LED

/// Select EasyFlash 16 KB ROM bank (0..63).
void c64u_ef_set_bank(uint8_t bank);

/// Write EasyFlash control register ($DE02).
void c64u_ef_set_control(uint8_t ctrl);

#endif // _C64U_MEM_H
