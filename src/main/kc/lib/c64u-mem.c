/// @file c64u-mem.c
/// @brief Commodore 64 Ultimate (C64U) GeoRAM & EasyFlash Memory implementation.

#include <c64u-mem.h>

void c64u_georam_select(uint8_t block, uint8_t page) {
    *C64U_GEORAM_BLOCK = block;
    *C64U_GEORAM_PAGE  = page & 0x3f;
}

bool c64u_georam_is_present(void) {
    c64u_georam_select(0, 0);
    uint8_t orig = C64U_GEORAM_WINDOW[0];
    C64U_GEORAM_WINDOW[0] = 0x5a;
    if (C64U_GEORAM_WINDOW[0] != 0x5a) {
        C64U_GEORAM_WINDOW[0] = orig;
        return false;
    }
    C64U_GEORAM_WINDOW[0] = 0xa5;
    bool ok = (C64U_GEORAM_WINDOW[0] == 0xa5);
    C64U_GEORAM_WINDOW[0] = orig;
    return ok;
}

static void georam_transfer(uint32_t georam_addr, uint8_t* c64_ptr, uint16_t count, bool is_write) {
    uint8_t block  = (uint8_t)(georam_addr >> 14);
    uint8_t page   = (uint8_t)((georam_addr >> 8) & 0x3f);
    uint8_t offset = (uint8_t)(georam_addr & 0xff);

    c64u_georam_select(block, page);

    for (uint16_t i = 0; i < count; i++) {
        if (is_write) {
            C64U_GEORAM_WINDOW[offset] = c64_ptr[i];
        } else {
            c64_ptr[i] = C64U_GEORAM_WINDOW[offset];
        }
        offset++;
        if (offset == 0) {
            page++;
            if (page >= 64) {
                page = 0;
                block++;
            }
            c64u_georam_select(block, page);
        }
    }
}

void c64u_georam_write(uint32_t georam_addr, const void* src, uint16_t count) {
    if (count == 0) return;
    georam_transfer(georam_addr, (uint8_t*)src, count, true);
}

void c64u_georam_read(uint32_t georam_addr, void* dst, uint16_t count) {
    if (count == 0) return;
    georam_transfer(georam_addr, (uint8_t*)dst, count, false);
}

void c64u_ef_set_bank(uint8_t bank) {
    *C64U_EF_BANK = bank & 0x3f;
}

void c64u_ef_set_control(uint8_t ctrl) {
    *C64U_EF_CONTROL = ctrl;
}
