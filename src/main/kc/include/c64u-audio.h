/// @file c64u-audio.h
/// @brief Commodore 64 Ultimate (C64U) Multi-SID / UltiSID & 7-Channel Ultimate Audio DMA Sampler.
///
/// Covers:
/// - Multi-SID (up to 10 SIDs: 2x4 UltiSID FPGA cores + 2 physical sockets)
/// - Ultimate Audio 7-channel hardware DMA PCM sampler ($DF20-$DFFF) streaming from REU memory

#ifndef _C64U_AUDIO_H
#define _C64U_AUDIO_H

#include <stdint.h>
#include <stdbool.h>
#include <mos6581.h>

// -----------------------------------------------------------------------------
// Multi-SID / UltiSID Mapping ($D400-$D7E0)
// -----------------------------------------------------------------------------

/// Macro/helper to access a SID chip at any base address (e.g., 0xd400, 0xd420, ...).
#define C64U_SID_AT(addr) ((struct MOS6581_SID*)(addr))

/// Standard 10-SID mapping addresses (UltiSID Range Split = 1/4, Auto Mirroring = Off)
#define C64U_ULTISID1_CH0 ((struct MOS6581_SID*)0xd400)
#define C64U_ULTISID1_CH1 ((struct MOS6581_SID*)0xd480)
#define C64U_ULTISID1_CH2 ((struct MOS6581_SID*)0xd500)
#define C64U_ULTISID1_CH3 ((struct MOS6581_SID*)0xd580)

#define C64U_ULTISID2_CH0 ((struct MOS6581_SID*)0xd420)
#define C64U_ULTISID2_CH1 ((struct MOS6581_SID*)0xd4a0)
#define C64U_ULTISID2_CH2 ((struct MOS6581_SID*)0xd520)
#define C64U_ULTISID2_CH3 ((struct MOS6581_SID*)0xd5a0)

#define C64U_SID_SOCKET1  ((struct MOS6581_SID*)0xd440)
#define C64U_SID_SOCKET2  ((struct MOS6581_SID*)0xd460)

/// Silence all 3 voices and zero volume on a SID chip.
void c64u_sid_silence(struct MOS6581_SID* sid);

// -----------------------------------------------------------------------------
// Ultimate Audio: 7-Channel Hardware DMA Sampler ($DF20-$DFFF)
// Requires "Map Ultimate Audio $DF20-$DFFF" enabled in C64U settings.
// -----------------------------------------------------------------------------

/// Number of hardware DMA sampler voices mapped in $DF20-$DFFF
const uint8_t C64U_SAMPLER_VOICES = 7;

/// Base address of Ultimate Audio registers ($DF20)
const uint16_t C64U_SAMPLER_BASE  = 0xdf20;

/// Global Read Registers
volatile uint8_t* const C64U_SAMPLER_IRQ_STATUS = (uint8_t*)0xdf20;
volatile uint8_t* const C64U_SAMPLER_VERSION    = (uint8_t*)0xdf21;

/// Per-voice 32-byte register block (Voice 0 = $DF20, ..., Voice 6 = $DFE0)
struct C64U_SAMPLER_VOICE {
    volatile uint8_t  CONTROL;      ///< +$00: Control flags (bit 0=Enable, 1=Repeat, 2=IRQ, 4=16-bit, 7=Interleave)
    volatile uint8_t  VOLUME;       ///< +$01: 6-bit volume (0..63 / $00..$3F)
    volatile uint8_t  PAN;          ///< +$02: Stereo panning ($00..$0F, default $07)
    volatile uint8_t  _reserved0;   ///< +$03
    volatile uint32_t START;        ///< +$04..+$07: 32-bit REU/expansion sample start address
    volatile uint32_t LENGTH;       ///< +$08..+$0B: Sample length in bytes
    volatile uint16_t _reserved1;   ///< +$0C..+$0D
    volatile uint8_t  RATE_H;       ///< +$0E: Sample rate divider high byte
    volatile uint8_t  RATE_L;       ///< +$0F: Sample rate divider low byte
    volatile uint32_t REPEAT_A;     ///< +$10..+$13: Loop start offset
    volatile uint32_t REPEAT_B;     ///< +$14..+$17: Loop end offset
    volatile uint8_t  _reserved2[7];///< +$18..+$1E
    volatile uint8_t  IRQ_CLEAR;    ///< +$1F: Write to clear pending channel IRQ
};

/// Array of 7 sampler voices at $DF20..$DFFF
struct C64U_SAMPLER_VOICE* const C64U_SAMPLER = (struct C64U_SAMPLER_VOICE*)0xdf20;

static_assert(sizeof(struct C64U_SAMPLER_VOICE) == 32, "C64U_SAMPLER_VOICE must be 32 bytes");

/// Sampler Control Register Flags (+$00)
const uint8_t C64U_SAMPLE_ENABLE     = 0x01; ///< Gate: start/play sample
const uint8_t C64U_SAMPLE_REPEAT     = 0x02; ///< Loop between REPEAT_A and REPEAT_B
const uint8_t C64U_SAMPLE_IRQ        = 0x04; ///< Generate IRQ at sample/loop end
const uint8_t C64U_SAMPLE_8BIT       = 0x00; ///< 8-bit PCM format
const uint8_t C64U_SAMPLE_16BIT      = 0x10; ///< 16-bit little-endian PCM format
const uint8_t C64U_SAMPLE_INTERLEAVE = 0x80; ///< Skip odd samples (stereo-to-mono)

/// Maximum 6-bit volume value
const uint8_t C64U_SAMPLE_MAX_VOL    = 0x3f;

/// Detect if Ultimate Audio ($DF20-$DFFF) is enabled by reading the version register ($DF21).
/// @return true if version register is valid (e.g. $10 for v1.0, not $FF/$00).
bool c64u_sampler_is_present(void);

/// Read Ultimate Audio hardware version byte ($DF21, e.g., $10 = v1.0).
uint8_t c64u_sampler_version(void);

/// Read Ultimate Audio interrupt status bitmask ($DF20).
uint8_t c64u_sampler_irq_status(void);

/// Stop and mute all 7 sampler voices.
void c64u_sampler_reset(void);

/// Start playing a PCM sample from REU memory on a given voice (0..6).
/// @param voice Voice index (0..6).
/// @param reu_addr Start address in REU/expansion memory.
/// @param length Sample length in bytes.
/// @param rate 16-bit playback rate divider (written big-endian to RATE_H/RATE_L; default $011B).
/// @param volume 6-bit volume (0..63).
/// @param pan 4-bit stereo pan position (0..15, center ~7).
/// @param flags Control flags (C64U_SAMPLE_ENABLE is added automatically; combine C64U_SAMPLE_16BIT, C64U_SAMPLE_REPEAT, etc.).
void c64u_sampler_play(uint8_t voice, uint32_t reu_addr, uint32_t length, uint16_t rate, uint8_t volume, uint4_t pan, uint8_t flags);

/// Configure hardware A-B loop points for a voice (0..6).
void c64u_sampler_set_loop(uint8_t voice, uint32_t repeat_a, uint32_t repeat_b);

/// Stop playback and mute a single voice (0..6).
void c64u_sampler_stop(uint8_t voice);

/// Clear pending interrupt flag for a voice (0..6).
void c64u_sampler_clear_irq(uint8_t voice);

#endif // _C64U_AUDIO_H
