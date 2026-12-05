/// @file c64u-audio.c
/// @brief Commodore 64 Ultimate (C64U) Multi-SID & Ultimate Audio DMA Sampler implementation.

#include <c64u-audio.h>

void c64u_sid_silence(struct MOS6581_SID* sid) {
    sid->CH1_CONTROL = 0;
    sid->CH2_CONTROL = 0;
    sid->CH3_CONTROL = 0;
    sid->VOLUME_FILTER_MODE = 0;
}

bool c64u_sampler_is_present(void) {
    uint8_t ver = *C64U_SAMPLER_VERSION;
    return (ver != 0x00 && ver != 0xff);
}

uint8_t c64u_sampler_version(void) {
    return *C64U_SAMPLER_VERSION;
}

uint8_t c64u_sampler_irq_status(void) {
    return *C64U_SAMPLER_IRQ_STATUS;
}

void c64u_sampler_reset(void) {
    for (uint8_t i = 0; i < C64U_SAMPLER_VOICES; i++) {
        c64u_sampler_stop(i);
    }
}

void c64u_sampler_play(uint8_t voice, uint32_t reu_addr, uint32_t length, uint16_t rate, uint8_t volume, uint4_t pan, uint8_t flags) {
    if (voice >= C64U_SAMPLER_VOICES) return;
    struct C64U_SAMPLER_VOICE* v = &C64U_SAMPLER[voice];
    v->CONTROL = 0;
    v->VOLUME  = volume & C64U_SAMPLE_MAX_VOL;
    v->PAN     = (uint8_t)pan & 0x0f;
    v->START   = reu_addr;
    v->LENGTH  = length;
    v->RATE_H  = (uint8_t)(rate >> 8);
    v->RATE_L  = (uint8_t)(rate & 0xff);
    v->CONTROL = flags | C64U_SAMPLE_ENABLE;
}

void c64u_sampler_set_loop(uint8_t voice, uint32_t repeat_a, uint32_t repeat_b) {
    if (voice >= C64U_SAMPLER_VOICES) return;
    struct C64U_SAMPLER_VOICE* v = &C64U_SAMPLER[voice];
    v->REPEAT_A = repeat_a;
    v->REPEAT_B = repeat_b;
}

void c64u_sampler_stop(uint8_t voice) {
    if (voice >= C64U_SAMPLER_VOICES) return;
    struct C64U_SAMPLER_VOICE* v = &C64U_SAMPLER[voice];
    v->CONTROL = 0;
    v->VOLUME  = 0;
}

void c64u_sampler_clear_irq(uint8_t voice) {
    if (voice >= C64U_SAMPLER_VOICES) return;
    C64U_SAMPLER[voice].IRQ_CLEAR = 0x01;
}
