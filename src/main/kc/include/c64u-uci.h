/// @file c64u-uci.h
/// @brief Commodore 64 Ultimate (C64U) Ultimate Command Interface (UCI) Driver.
///
/// Communicates with the 100 MHz RISC-V firmware over I/O registers $DF1B-$DF1F
/// (or $DE1B-$DE1F when an EasyFlash .crt is active).
///
/// Covers all 6 firmware targets:
/// - $01 / $02: Ultimate DOS (USB/SD FAT32/exFAT files, directories, REU DMA, disk mounts, RTC)
/// - $03: Network (Ethernet/Wi-Fi interfaces, IP, TCP/UDP sockets)
/// - $04: Control (Runtime 16-color RGB palette, HW info, REU preload, config, freeze, reboot)
/// - $05: Software IEC (Fast SoftIEC load/save/open/partitions)
/// - $06: HTTP Client (Firmware-handled HTTP/HTTPS GET/POST/PUT/JSON requests)

#ifndef _C64U_UCI_H
#define _C64U_UCI_H

#include <stdint.h>
#include <stdbool.h>

// -----------------------------------------------------------------------------
// UCI Hardware Base & Register Offsets
// -----------------------------------------------------------------------------

const uint16_t C64U_UCI_DEFAULT_BASE   = 0xdf1b; ///< Standard UCI base ($DF1B-$DF1F)
const uint16_t C64U_UCI_EASYFLASH_BASE = 0xde1b; ///< EasyFlash relocated UCI base ($DE1B-$DE1F)

/// Register offsets from UCI base
const uint8_t UCI_REG_IEC_DEV   = 0x00; ///< $DF1B (R): Configured SoftIEC device number
const uint8_t UCI_REG_CTRL_STAT = 0x01; ///< $DF1C (W): Control, (R): Status
const uint8_t UCI_REG_DATA_ID   = 0x02; ///< $DF1D (W): Command Data, (R): ID ($C9 / $49)
const uint8_t UCI_REG_RESP_DATA = 0x03; ///< $DF1E (R): Response Data Queue
const uint8_t UCI_REG_STAT_DATA = 0x04; ///< $DF1F (R): Status String Queue

/// Identification byte ($DF1D read, bit 7 cleared when UCI IRQ is active)
const uint8_t UCI_ID_VALUE      = 0xc9;
const uint8_t UCI_ID_MASK       = 0x7f;

/// Control Register Bits ($DF1C write)
const uint8_t UCI_CTRL_PUSH_CMD = 0x01; ///< Push written command bytes to firmware
const uint8_t UCI_CTRL_DATA_ACC = 0x02; ///< Acknowledge received response/status block
const uint8_t UCI_CTRL_ABORT    = 0x04; ///< Abort current command
const uint8_t UCI_CTRL_CLR_ERR  = 0x08; ///< Clear error flag

/// Status Register Bits ($DF1C read)
const uint8_t UCI_STAT_CMD_BUSY = 0x01; ///< Command push busy
const uint8_t UCI_STAT_DATA_ACC = 0x02; ///< Data accept pending
const uint8_t UCI_STAT_ABORT_P  = 0x04; ///< Abort pending
const uint8_t UCI_STAT_ERROR    = 0x08; ///< State error
const uint8_t UCI_STAT_STATE_MASK = 0x30; ///< State machine bits (5..4)
const uint8_t UCI_STATE_IDLE      = 0x00; ///< Idle
const uint8_t UCI_STATE_BUSY      = 0x10; ///< Command processing
const uint8_t UCI_STATE_DATA_LAST = 0x20; ///< Final response block ready
const uint8_t UCI_STATE_DATA_MORE = 0x30; ///< More response blocks follow
const uint8_t UCI_STAT_STAT_AV  = 0x40; ///< Status queue has bytes available
const uint8_t UCI_STAT_DATA_AV  = 0x80; ///< Response data queue has bytes available

// -----------------------------------------------------------------------------
// UCI Target IDs
// -----------------------------------------------------------------------------

const uint8_t UCI_TARGET_DOS1    = 0x01;
const uint8_t UCI_TARGET_DOS2    = 0x02;
const uint8_t UCI_TARGET_NETWORK = 0x03;
const uint8_t UCI_TARGET_CONTROL = 0x04;
const uint8_t UCI_TARGET_SOFTIEC = 0x05;
const uint8_t UCI_TARGET_HTTP    = 0x06;

// -----------------------------------------------------------------------------
// Target $01 / $02: Ultimate DOS Commands
// -----------------------------------------------------------------------------

const uint8_t DOS_CMD_IDENTIFY       = 0x01;
const uint8_t DOS_CMD_OPEN_FILE      = 0x02;
const uint8_t DOS_CMD_CLOSE_FILE     = 0x03;
const uint8_t DOS_CMD_READ_DATA      = 0x04;
const uint8_t DOS_CMD_WRITE_DATA     = 0x05;
const uint8_t DOS_CMD_FILE_SEEK      = 0x06;
const uint8_t DOS_CMD_FILE_INFO      = 0x07;
const uint8_t DOS_CMD_FILE_STAT      = 0x08;
const uint8_t DOS_CMD_DELETE_FILE    = 0x09;
const uint8_t DOS_CMD_RENAME_FILE    = 0x0a;
const uint8_t DOS_CMD_COPY_FILE      = 0x0b;
const uint8_t DOS_CMD_CHANGE_DIR     = 0x11;
const uint8_t DOS_CMD_GET_PATH       = 0x12;
const uint8_t DOS_CMD_OPEN_DIR       = 0x13;
const uint8_t DOS_CMD_READ_DIR       = 0x14;
const uint8_t DOS_CMD_COPY_UI_PATH   = 0x15;
const uint8_t DOS_CMD_CREATE_DIR     = 0x16;
const uint8_t DOS_CMD_COPY_HOME_PATH = 0x17;
const uint8_t DOS_CMD_LOAD_REU       = 0x21;
const uint8_t DOS_CMD_SAVE_REU       = 0x22;
const uint8_t DOS_CMD_MOUNT_DISK     = 0x23;
const uint8_t DOS_CMD_UMOUNT_DISK    = 0x24;
const uint8_t DOS_CMD_SWAP_DISK      = 0x25;
const uint8_t DOS_CMD_GET_TIME       = 0x26;
const uint8_t DOS_CMD_SET_TIME       = 0x27;
const uint8_t DOS_CMD_ECHO           = 0xf0;

/// File open mode flags for DOS_CMD_OPEN_FILE
const uint8_t DOS_MODE_READ          = 0x01;
const uint8_t DOS_MODE_WRITE         = 0x02;
const uint8_t DOS_MODE_CREATE_NEW    = 0x04;
const uint8_t DOS_MODE_CREATE_ALWAYS = 0x08;

// -----------------------------------------------------------------------------
// Target $03: Network Commands
// -----------------------------------------------------------------------------

const uint8_t NET_CMD_IDENTIFY            = 0x01;
const uint8_t NET_CMD_GET_INTERFACE_COUNT = 0x02;
const uint8_t NET_CMD_SET_INTERFACE       = 0x03;
const uint8_t NET_CMD_GET_NETADDR         = 0x04;
const uint8_t NET_CMD_GET_IPADDR          = 0x05;
const uint8_t NET_CMD_SET_IPADDR          = 0x06;
const uint8_t NET_CMD_OPEN_TCP            = 0x07;
const uint8_t NET_CMD_OPEN_UDP            = 0x08;
const uint8_t NET_CMD_CLOSE_SOCKET        = 0x09;
const uint8_t NET_CMD_OPEN_UDP_LOCAL      = 0x0a;
const uint8_t NET_CMD_READ_SOCKET         = 0x10;
const uint8_t NET_CMD_WRITE_SOCKET        = 0x11;

// -----------------------------------------------------------------------------
// Target $04: Control Commands (System & Runtime RGB Palette)
// -----------------------------------------------------------------------------

const uint8_t CTRL_CMD_IDENTIFY          = 0x01;
const uint8_t CTRL_CMD_READ_RTC          = 0x02;
const uint8_t CTRL_CMD_FINISH_CAPTURE    = 0x03;
const uint8_t CTRL_CMD_FREEZE            = 0x05;
const uint8_t CTRL_CMD_REBOOT            = 0x06;
const uint8_t CTRL_CMD_LOAD_REU          = 0x08;
const uint8_t CTRL_CMD_SAVE_REU          = 0x09;
const uint8_t CTRL_CMD_U64_SAVEMEM       = 0x0f;
const uint8_t CTRL_CMD_DECODE_TRACK      = 0x11;
const uint8_t CTRL_CMD_ENCODE_TRACK      = 0x12;
const uint8_t CTRL_CMD_EASYFLASH         = 0x20;
const uint8_t CTRL_CMD_GET_HWINFO        = 0x28;
const uint8_t CTRL_CMD_GET_DRVINFO       = 0x29;
const uint8_t CTRL_CMD_ENABLE_DISK_A     = 0x30;
const uint8_t CTRL_CMD_DISABLE_DISK_A    = 0x31;
const uint8_t CTRL_CMD_ENABLE_DISK_B     = 0x32;
const uint8_t CTRL_CMD_DISABLE_DISK_B    = 0x33;
const uint8_t CTRL_CMD_DISK_A_POWER      = 0x34;
const uint8_t CTRL_CMD_DISK_B_POWER      = 0x35;
const uint8_t CTRL_CMD_GET_RAMDISKINFO   = 0x40;
const uint8_t CTRL_CMD_LOAD_CONFIG       = 0x50;
const uint8_t CTRL_CMD_GET_PALETTE       = 0x51;
const uint8_t CTRL_CMD_SET_PALETTE       = 0x52;
const uint8_t CTRL_CMD_SET_PALETTE_COLOR = 0x53;
const uint8_t CTRL_CMD_RESET_PALETTE     = 0x54;

// -----------------------------------------------------------------------------
// Target $05: Software IEC Commands
// -----------------------------------------------------------------------------

const uint8_t SOFTIEC_CMD_IDENTIFY      = 0x01;
const uint8_t SOFTIEC_CMD_LOAD_SU       = 0x10;
const uint8_t SOFTIEC_CMD_LOAD_EX       = 0x11;
const uint8_t SOFTIEC_CMD_SAVE          = 0x12;
const uint8_t SOFTIEC_CMD_OPEN          = 0x13;
const uint8_t SOFTIEC_CMD_CLOSE         = 0x14;
const uint8_t SOFTIEC_CMD_CHKIN         = 0x15;
const uint8_t SOFTIEC_CMD_CHKOUT        = 0x16;
const uint8_t SOFTIEC_CMD_ADD_PARTITION = 0x20;
const uint8_t SOFTIEC_CMD_DEL_PARTITION = 0x21;
const uint8_t SOFTIEC_CMD_GET_FATNAME   = 0x22;
const uint8_t SOFTIEC_CMD_GET_IECNAME   = 0x23;

// -----------------------------------------------------------------------------
// Target $06: HTTP Client Commands
// -----------------------------------------------------------------------------

const uint8_t HTTP_CMD_IDENTIFY         = 0x01;
const uint8_t HTTP_CMD_FREE_ALL         = 0x10;
const uint8_t HTTP_CMD_HEADER_CREATE    = 0x11;
const uint8_t HTTP_CMD_HEADER_FREE      = 0x12;
const uint8_t HTTP_CMD_HEADER_ADD       = 0x13;
const uint8_t HTTP_CMD_HEADER_QUERY     = 0x14;
const uint8_t HTTP_CMD_HEADER_LIST      = 0x15;
const uint8_t HTTP_CMD_BODY_CREATE      = 0x21;
const uint8_t HTTP_CMD_BODY_FREE        = 0x22;
const uint8_t HTTP_CMD_BODY_ADD_INT     = 0x23;
const uint8_t HTTP_CMD_BODY_ADD_BOOL    = 0x24;
const uint8_t HTTP_CMD_BODY_ADD_STRING  = 0x25;
const uint8_t HTTP_CMD_BODY_ADD_OBJECT  = 0x26;
const uint8_t HTTP_CMD_BODY_ADD_ARRAY   = 0x27;
const uint8_t HTTP_CMD_BODY_UP          = 0x28;
const uint8_t HTTP_CMD_BODY_REMOVE      = 0x29;
const uint8_t HTTP_CMD_BODY_QUERY       = 0x2a;
const uint8_t HTTP_CMD_BODY_MOVE        = 0x2b;
const uint8_t HTTP_CMD_BODY_ADD_BINARY  = 0x2c;
const uint8_t HTTP_CMD_BODY_ADD         = 0x2d;
const uint8_t HTTP_CMD_BODY_CLEAR       = 0x2e;
const uint8_t HTTP_CMD_DO_EXCHANGE_OBJ  = 0x31;
const uint8_t HTTP_CMD_DO_EXCHANGE_RAW  = 0x32;

/// HTTP Verb IDs for HTTP_CMD_HEADER_CREATE
enum C64UHttpVerb : uint8_t {
    HTTP_VERB_GET     = 1,
    HTTP_VERB_PUT     = 2,
    HTTP_VERB_POST    = 3,
    HTTP_VERB_PATCH   = 4,
    HTTP_VERB_DELETE  = 5,
    HTTP_VERB_HEAD    = 6,
    HTTP_VERB_OPTIONS = 7,
    HTTP_VERB_CONNECT = 8,
    HTTP_VERB_TRACE   = 9
};

/// HTTP Body Type IDs for HTTP_CMD_BODY_CREATE
const uint8_t HTTP_TYPE_BINARY      = 0x01;
const uint8_t HTTP_TYPE_JSON_OBJ    = 0x02;
const uint8_t HTTP_TYPE_JSON_ARRAY  = 0x03;
const uint8_t HTTP_TYPE_URL_ENCODED = 0x04;

// -----------------------------------------------------------------------------
// Core UCI Transport & State Machine API
// -----------------------------------------------------------------------------

/// Set UCI I/O base address (default $DF1B; use $DE1B when EasyFlash is active).
void uci_set_base(uint16_t base);

/// Switch UCI base between default ($DF1B) and EasyFlash-relocated ($DE1B).
void uci_use_easyflash(bool easyflash_active);

/// Check if UCI is enabled and responding ($DF1D & $7F == $49, i.e., $C9 or $49).
bool uci_is_present(void);

/// Read configured Software IEC device number ($DF1B).
uint8_t uci_get_iec_device(void);

/// Read raw UCI status register ($DF1C).
uint8_t uci_status(void);

/// Wait until the UCI state machine reaches IDLE. Clears any stale error state.
void uci_wait_idle(void);

/// Begin building a UCI command packet: waits for idle, writes target and command bytes.
void uci_begin_cmd(uint8_t target, uint8_t cmd);

/// Append raw bytes to the current UCI command packet.
void uci_write_bytes(const uint8_t* data, uint16_t len);

/// Append a single byte to the current UCI command packet.
void uci_write_byte(uint8_t b);

/// Append a 16-bit little-endian value to the current UCI command packet.
void uci_write_u16(uint16_t v);

/// Append a 32-bit little-endian value to the current UCI command packet.
void uci_write_u32(uint32_t v);

/// Append a null-terminated string (without the trailing '\0') to the UCI command packet.
void uci_write_str(const char* str);

/// Push the assembled command (PUSH_CMD) and wait for firmware response.
void uci_exec(void);

/// Send a complete command with optional raw argument buffer and wait for response.
void uci_send_cmd(uint8_t target, uint8_t cmd, const uint8_t* args, uint16_t arg_len);

/// Read available response data bytes from $DF1E into buf (returns bytes read).
uint16_t uci_read_data(uint8_t* buf, uint16_t max_len);

/// Read available ASCII status string from $DF1F into buf (null-terminated, returns length).
uint8_t uci_read_status(char* buf, uint8_t max_len);

/// Acknowledge current response/status block (DATA_ACC).
void uci_accept_data(void);

/// Check if firmware has more response blocks (UCI_STATE_DATA_MORE).
bool uci_has_more_data(void);

/// Wait for the next response block after uci_accept_data() when uci_has_more_data() was true.
void uci_wait_response(void);

/// Abort the current UCI transaction (ABORT).
void uci_abort(void);

/// Clear UCI error flag (CLR_ERR).
void uci_clear_error(void);

/// Convenience: read status string, accept data, and return true if status starts with "00".
bool uci_finish_status(char* status_buf, uint8_t max_len);

// -----------------------------------------------------------------------------
// High-Level Target $01/$02: Ultimate DOS API
// -----------------------------------------------------------------------------

bool uci_dos_identify(char* id_buf, uint8_t max_len);
bool uci_dos_open_file(uint8_t mode, const char* filename, char* status_buf);
bool uci_dos_close_file(char* status_buf);
uint16_t uci_dos_read_data(uint16_t len, uint8_t* dst);
bool uci_dos_write_data(const uint8_t* src, uint16_t len, char* status_buf);
bool uci_dos_file_seek(uint32_t offset, char* status_buf);
bool uci_dos_change_dir(const char* path, char* status_buf);
uint16_t uci_dos_get_path(char* path_buf, uint16_t max_len);
bool uci_dos_create_dir(const char* path, char* status_buf);
bool uci_dos_delete_file(const char* filename, char* status_buf);
bool uci_dos_rename_file(const char* old_name, const char* new_name, char* status_buf);
bool uci_dos_load_reu(uint32_t reu_addr, uint32_t length, char* status_buf);
bool uci_dos_save_reu(uint32_t reu_addr, uint32_t length, char* status_buf);
bool uci_dos_mount_disk(uint8_t drive_id, const char* image_path, char* status_buf);
bool uci_dos_unmount_disk(uint8_t drive_id, char* status_buf);
uint8_t uci_dos_get_time(uint8_t* time_buf, uint8_t max_len);

// -----------------------------------------------------------------------------
// High-Level Target $03: Network API
// -----------------------------------------------------------------------------

uint8_t uci_net_get_interface_count(void);
bool uci_net_set_interface(uint8_t iface);
bool uci_net_get_ip(uint8_t* ip_out);
uint8_t uci_net_open_tcp(const char* host, uint16_t port);
uint8_t uci_net_open_udp(const char* host, uint16_t port);
bool uci_net_close_socket(uint8_t socket_id);
uint16_t uci_net_read_socket(uint8_t socket_id, uint8_t* buf, uint16_t max_len);
bool uci_net_write_socket(uint8_t socket_id, const uint8_t* data, uint16_t len);

// -----------------------------------------------------------------------------
// High-Level Target $04: Control & Runtime RGB Palette API
// -----------------------------------------------------------------------------

/// Set all 16 VIC-II colors in RGB space (48 bytes: 16 * [R, G, B]).
bool uci_set_palette(const uint8_t* rgb);

/// Set a single VIC-II color index (4-bit: 0..15) to an RGB value.
bool uci_set_palette_color(uint4_t index, uint8_t r, uint8_t g, uint8_t b);

/// Read the current 16-color RGB palette (48 bytes: 16 * [R, G, B]) from C64U.
bool uci_get_palette(uint8_t* rgb);

/// Reset the RGB palette to the C64U default.
bool uci_reset_palette(void);

/// Query hardware product string (e.g. "Ultimate 64 II").
uint8_t uci_ctrl_get_hwinfo(char* buf, uint8_t max_len);

/// Trigger C64U freeze button action.
void uci_ctrl_freeze(void);

/// Reboot C64U machine.
void uci_ctrl_reboot(void);

/// Load a file directly into REU at reu_offset via Control Target.
bool uci_ctrl_load_reu(uint32_t reu_offset, const char* filename);

/// Load a .cfg configuration file via Control Target.
bool uci_ctrl_load_config(const char* filename);

/// Enable or disable emulated Drive A / Drive B.
void uci_ctrl_enable_disk_a(bool enable);
void uci_ctrl_enable_disk_b(bool enable);

// -----------------------------------------------------------------------------
// High-Level Target $06: HTTP Client API
// -----------------------------------------------------------------------------

/// Free all HTTP header and body handles held by firmware.
void uci_http_free_all(void);

/// Create an HTTP request header handle for the given verb and URL.
/// Returns handle (0..15) or 0xFF on error.
uint8_t uci_http_header_create(uint8_t verb, const char* url);

/// Free an HTTP header handle.
void uci_http_header_free(uint8_t handle);

/// Add a Key: Value HTTP header line to a header handle.
bool uci_http_header_add(uint8_t handle, const char* key, const char* value);

/// Execute a raw HTTP exchange (no body handle if body_handle == 0xFF).
/// Reads up to max_len response bytes into resp_buf and returns bytes read.
uint16_t uci_http_exchange_raw(uint8_t hdr_handle, uint8_t body_handle, uint8_t* resp_buf, uint16_t max_len);

#endif // _C64U_UCI_H
