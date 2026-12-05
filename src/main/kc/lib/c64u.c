/// @file c64u.c
/// @brief Master implementation for Commodore 64 Ultimate (C64U) Hardware Library.

#include <c64u.h>

void c64u_debug_write(uint8_t val) {
    *C64U_DEBUG_REG = val;
}

uint8_t c64u_debug_read(void) {
    return *C64U_DEBUG_REG;
}

bool c64u_is_present(void) {
    if (uci_is_present()) return true;
    if (c64u_turbo_available()) return true;
    if (c64u_sampler_is_present()) return true;
    return false;
}
