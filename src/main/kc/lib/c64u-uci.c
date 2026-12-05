/// @file c64u-uci.c
/// @brief Commodore 64 Ultimate (C64U) Ultimate Command Interface (UCI) implementation.

#include <c64u-uci.h>

static volatile uint8_t* uci_base = (uint8_t*)0xdf1b;

void uci_set_base(uint16_t base) {
    uci_base = (uint8_t*)base;
}

void uci_use_easyflash(bool easyflash_active) {
    uci_base = (uint8_t*)(easyflash_active ? C64U_UCI_EASYFLASH_BASE : C64U_UCI_DEFAULT_BASE);
}

bool uci_is_present(void) {
    return (uci_base[UCI_REG_DATA_ID] & UCI_ID_MASK) == (UCI_ID_VALUE & UCI_ID_MASK);
}

uint8_t uci_get_iec_device(void) {
    return uci_base[UCI_REG_IEC_DEV];
}

uint8_t uci_status(void) {
    return uci_base[UCI_REG_CTRL_STAT];
}

void uci_wait_idle(void) {
    uint8_t st = uci_base[UCI_REG_CTRL_STAT];
    if (st & UCI_STAT_ERROR) {
        uci_base[UCI_REG_CTRL_STAT] = UCI_CTRL_CLR_ERR;
    }
    while ((uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_STATE_MASK) != UCI_STATE_IDLE) {
        if (uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_ERROR) {
            uci_base[UCI_REG_CTRL_STAT] = UCI_CTRL_CLR_ERR;
        }
    }
}

void uci_begin_cmd(uint8_t target, uint8_t cmd) {
    uci_wait_idle();
    uci_base[UCI_REG_DATA_ID] = target;
    uci_base[UCI_REG_DATA_ID] = cmd;
}

void uci_write_byte(uint8_t b) {
    uci_base[UCI_REG_DATA_ID] = b;
}

void uci_write_bytes(const uint8_t* data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        uci_base[UCI_REG_DATA_ID] = data[i];
    }
}

void uci_write_u16(uint16_t v) {
    uci_base[UCI_REG_DATA_ID] = (uint8_t)(v & 0xff);
    uci_base[UCI_REG_DATA_ID] = (uint8_t)(v >> 8);
}

void uci_write_u32(uint32_t v) {
    uci_base[UCI_REG_DATA_ID] = (uint8_t)(v & 0xff);
    uci_base[UCI_REG_DATA_ID] = (uint8_t)((v >> 8) & 0xff);
    uci_base[UCI_REG_DATA_ID] = (uint8_t)((v >> 16) & 0xff);
    uci_base[UCI_REG_DATA_ID] = (uint8_t)((v >> 24) & 0xff);
}

void uci_write_str(const char* str) {
    while (*str) {
        uci_base[UCI_REG_DATA_ID] = (uint8_t)(*str++);
    }
}

void uci_wait_response(void) {
    while ((uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_STATE_MASK) == UCI_STATE_BUSY) { }
}

void uci_exec(void) {
    uci_base[UCI_REG_CTRL_STAT] = UCI_CTRL_PUSH_CMD;
    uci_wait_response();
}

void uci_send_cmd(uint8_t target, uint8_t cmd, const uint8_t* args, uint16_t arg_len) {
    uci_begin_cmd(target, cmd);
    if (args && arg_len > 0) {
        uci_write_bytes(args, arg_len);
    }
    uci_exec();
}

uint16_t uci_read_data(uint8_t* buf, uint16_t max_len) {
    uint16_t count = 0;
    while (uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_DATA_AV) {
        uint8_t b = uci_base[UCI_REG_RESP_DATA];
        if (buf && count < max_len) {
            buf[count] = b;
        }
        count++;
    }
    return count;
}

uint8_t uci_read_status(char* buf, uint8_t max_len) {
    uint8_t count = 0;
    while (uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_STAT_AV) {
        uint8_t b = uci_base[UCI_REG_STAT_DATA];
        if (buf && count + 1 < max_len) {
            buf[count] = (char)b;
            count++;
        }
    }
    if (buf && max_len > 0) {
        buf[count] = '\0';
    }
    return count;
}

void uci_accept_data(void) {
    uci_base[UCI_REG_CTRL_STAT] = UCI_CTRL_DATA_ACC;
    while (uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_DATA_ACC) { }
}

bool uci_has_more_data(void) {
    return (uci_base[UCI_REG_CTRL_STAT] & UCI_STAT_STATE_MASK) == UCI_STATE_DATA_MORE;
}

void uci_abort(void) {
    uci_base[UCI_REG_CTRL_STAT] = UCI_CTRL_ABORT;
}

void uci_clear_error(void) {
    uci_base[UCI_REG_CTRL_STAT] = UCI_CTRL_CLR_ERR;
}

bool uci_finish_status(char* status_buf, uint8_t max_len) {
    char local_buf[4];
    char* target_buf = status_buf ? status_buf : local_buf;
    uint8_t target_len = status_buf ? max_len : 4;
    uci_read_status(target_buf, target_len);
    uci_accept_data();
    return (target_buf[0] == '0' && target_buf[1] == '0');
}

// -----------------------------------------------------------------------------
// Target $01: Ultimate DOS
// -----------------------------------------------------------------------------

bool uci_dos_identify(char* id_buf, uint8_t max_len) {
    uci_send_cmd(UCI_TARGET_DOS1, DOS_CMD_IDENTIFY, (uint8_t*)0, 0);
    uint16_t n = uci_read_data((uint8_t*)id_buf, max_len > 0 ? max_len - 1 : 0);
    if (id_buf && max_len > 0) {
        id_buf[(uint8_t)n] = '\0';
    }
    return uci_finish_status((char*)0, 0);
}

bool uci_dos_open_file(uint8_t mode, const char* filename, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_OPEN_FILE);
    uci_write_byte(mode);
    uci_write_str(filename);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_close_file(char* status_buf) {
    uci_send_cmd(UCI_TARGET_DOS1, DOS_CMD_CLOSE_FILE, (uint8_t*)0, 0);
    return uci_finish_status(status_buf, 40);
}

uint16_t uci_dos_read_data(uint16_t len, uint8_t* dst) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_READ_DATA);
    uci_write_u16(len);
    uci_exec();

    uint16_t total = 0;
    while (true) {
        uint16_t rem = (len > total) ? (len - total) : 0;
        uint16_t n = uci_read_data(dst + total, rem);
        total += n;
        bool more = uci_has_more_data();
        uci_accept_data();
        if (!more) break;
        uci_wait_response();
    }
    return total;
}

bool uci_dos_write_data(const uint8_t* src, uint16_t len, char* status_buf) {
    uci_send_cmd(UCI_TARGET_DOS1, DOS_CMD_WRITE_DATA, src, len);
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_file_seek(uint32_t offset, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_FILE_SEEK);
    uci_write_u32(offset);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_change_dir(const char* path, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_CHANGE_DIR);
    uci_write_str(path);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

uint16_t uci_dos_get_path(char* path_buf, uint16_t max_len) {
    uci_send_cmd(UCI_TARGET_DOS1, DOS_CMD_GET_PATH, (uint8_t*)0, 0);
    uint16_t n = uci_read_data((uint8_t*)path_buf, max_len > 0 ? max_len - 1 : 0);
    if (path_buf && max_len > 0) {
        path_buf[n] = '\0';
    }
    uci_accept_data();
    return n;
}

bool uci_dos_create_dir(const char* path, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_CREATE_DIR);
    uci_write_str(path);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_delete_file(const char* filename, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_DELETE_FILE);
    uci_write_str(filename);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_rename_file(const char* old_name, const char* new_name, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_RENAME_FILE);
    uci_write_str(old_name);
    uci_write_byte(0x00);
    uci_write_str(new_name);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_load_reu(uint32_t reu_addr, uint32_t length, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_LOAD_REU);
    uci_write_u32(reu_addr);
    uci_write_u32(length);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_save_reu(uint32_t reu_addr, uint32_t length, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_SAVE_REU);
    uci_write_u32(reu_addr);
    uci_write_u32(length);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_mount_disk(uint8_t drive_id, const char* image_path, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_MOUNT_DISK);
    uci_write_byte(drive_id);
    uci_write_str(image_path);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

bool uci_dos_unmount_disk(uint8_t drive_id, char* status_buf) {
    uci_begin_cmd(UCI_TARGET_DOS1, DOS_CMD_UMOUNT_DISK);
    uci_write_byte(drive_id);
    uci_exec();
    return uci_finish_status(status_buf, 40);
}

uint8_t uci_dos_get_time(uint8_t* time_buf, uint8_t max_len) {
    uci_send_cmd(UCI_TARGET_DOS1, DOS_CMD_GET_TIME, (uint8_t*)0, 0);
    uint8_t n = (uint8_t)uci_read_data(time_buf, max_len);
    uci_accept_data();
    return n;
}

// -----------------------------------------------------------------------------
// Target $03: Network
// -----------------------------------------------------------------------------

uint8_t uci_net_get_interface_count(void) {
    uci_send_cmd(UCI_TARGET_NETWORK, NET_CMD_GET_INTERFACE_COUNT, (uint8_t*)0, 0);
    uint8_t count = 0;
    uci_read_data(&count, 1);
    uci_accept_data();
    return count;
}

bool uci_net_set_interface(uint8_t iface) {
    uci_begin_cmd(UCI_TARGET_NETWORK, NET_CMD_SET_INTERFACE);
    uci_write_byte(iface);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

bool uci_net_get_ip(uint8_t* ip_out) {
    uci_send_cmd(UCI_TARGET_NETWORK, NET_CMD_GET_IPADDR, (uint8_t*)0, 0);
    uint16_t n = uci_read_data(ip_out, 4);
    bool ok = uci_finish_status((char*)0, 0);
    return ok && (n >= 4);
}

static uint8_t net_open_socket(uint8_t cmd, const char* host, uint16_t port) {
    uci_begin_cmd(UCI_TARGET_NETWORK, cmd);
    uci_write_u16(port);
    uci_write_str(host);
    uci_exec();
    uint8_t sock = 0xff;
    uci_read_data(&sock, 1);
    bool ok = uci_finish_status((char*)0, 0);
    return ok ? sock : 0xff;
}

uint8_t uci_net_open_tcp(const char* host, uint16_t port) {
    return net_open_socket(NET_CMD_OPEN_TCP, host, port);
}

uint8_t uci_net_open_udp(const char* host, uint16_t port) {
    return net_open_socket(NET_CMD_OPEN_UDP, host, port);
}

bool uci_net_close_socket(uint8_t socket_id) {
    uci_begin_cmd(UCI_TARGET_NETWORK, NET_CMD_CLOSE_SOCKET);
    uci_write_byte(socket_id);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

uint16_t uci_net_read_socket(uint8_t socket_id, uint8_t* buf, uint16_t max_len) {
    uci_begin_cmd(UCI_TARGET_NETWORK, NET_CMD_READ_SOCKET);
    uci_write_byte(socket_id);
    uci_write_u16(max_len);
    uci_exec();

    uint16_t total = 0;
    while (true) {
        uint16_t rem = (max_len > total) ? (max_len - total) : 0;
        uint16_t n = uci_read_data(buf + total, rem);
        total += n;
        bool more = uci_has_more_data();
        uci_accept_data();
        if (!more) break;
        uci_wait_response();
    }
    return total;
}

bool uci_net_write_socket(uint8_t socket_id, const uint8_t* data, uint16_t len) {
    uci_begin_cmd(UCI_TARGET_NETWORK, NET_CMD_WRITE_SOCKET);
    uci_write_byte(socket_id);
    uci_write_bytes(data, len);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

// -----------------------------------------------------------------------------
// Target $04: Control & Runtime RGB Palette
// -----------------------------------------------------------------------------

bool uci_set_palette(const uint8_t* rgb) {
    uci_send_cmd(UCI_TARGET_CONTROL, CTRL_CMD_SET_PALETTE, rgb, 48);
    return uci_finish_status((char*)0, 0);
}

bool uci_set_palette_color(uint4_t index, uint8_t r, uint8_t g, uint8_t b) {
    uci_begin_cmd(UCI_TARGET_CONTROL, CTRL_CMD_SET_PALETTE_COLOR);
    uci_write_byte((uint8_t)index & 0x0f);
    uci_write_byte(r);
    uci_write_byte(g);
    uci_write_byte(b);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

bool uci_get_palette(uint8_t* rgb) {
    uci_send_cmd(UCI_TARGET_CONTROL, CTRL_CMD_GET_PALETTE, (uint8_t*)0, 0);
    uint16_t n = uci_read_data(rgb, 48);
    bool ok = uci_finish_status((char*)0, 0);
    return ok && (n == 48);
}

bool uci_reset_palette(void) {
    uci_send_cmd(UCI_TARGET_CONTROL, CTRL_CMD_RESET_PALETTE, (uint8_t*)0, 0);
    return uci_finish_status((char*)0, 0);
}

uint8_t uci_ctrl_get_hwinfo(char* buf, uint8_t max_len) {
    uci_begin_cmd(UCI_TARGET_CONTROL, CTRL_CMD_GET_HWINFO);
    uci_write_byte(0x00);
    uci_exec();
    uint8_t n = (uint8_t)uci_read_data((uint8_t*)buf, max_len > 0 ? max_len - 1 : 0);
    if (buf && max_len > 0) {
        buf[n] = '\0';
    }
    uci_accept_data();
    return n;
}

void uci_ctrl_freeze(void) {
    uci_send_cmd(UCI_TARGET_CONTROL, CTRL_CMD_FREEZE, (uint8_t*)0, 0);
    uci_accept_data();
}

void uci_ctrl_reboot(void) {
    uci_send_cmd(UCI_TARGET_CONTROL, CTRL_CMD_REBOOT, (uint8_t*)0, 0);
    uci_accept_data();
}

bool uci_ctrl_load_reu(uint32_t reu_offset, const char* filename) {
    uci_begin_cmd(UCI_TARGET_CONTROL, CTRL_CMD_LOAD_REU);
    uci_write_u32(reu_offset);
    uci_write_str(filename);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

bool uci_ctrl_load_config(const char* filename) {
    uci_begin_cmd(UCI_TARGET_CONTROL, CTRL_CMD_LOAD_CONFIG);
    uci_write_str(filename);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

void uci_ctrl_enable_disk_a(bool enable) {
    uci_send_cmd(UCI_TARGET_CONTROL, enable ? CTRL_CMD_ENABLE_DISK_A : CTRL_CMD_DISABLE_DISK_A, (uint8_t*)0, 0);
    uci_accept_data();
}

void uci_ctrl_enable_disk_b(bool enable) {
    uci_send_cmd(UCI_TARGET_CONTROL, enable ? CTRL_CMD_ENABLE_DISK_B : CTRL_CMD_DISABLE_DISK_B, (uint8_t*)0, 0);
    uci_accept_data();
}

// -----------------------------------------------------------------------------
// Target $06: HTTP Client
// -----------------------------------------------------------------------------

void uci_http_free_all(void) {
    uci_send_cmd(UCI_TARGET_HTTP, HTTP_CMD_FREE_ALL, (uint8_t*)0, 0);
    uci_accept_data();
}

uint8_t uci_http_header_create(uint8_t verb, const char* url) {
    uci_begin_cmd(UCI_TARGET_HTTP, HTTP_CMD_HEADER_CREATE);
    uci_write_byte(verb);
    uci_write_str(url);
    uci_exec();
    uint8_t handle = 0xff;
    uci_read_data(&handle, 1);
    bool ok = uci_finish_status((char*)0, 0);
    return ok ? handle : 0xff;
}

void uci_http_header_free(uint8_t handle) {
    uci_begin_cmd(UCI_TARGET_HTTP, HTTP_CMD_HEADER_FREE);
    uci_write_byte(handle);
    uci_exec();
    uci_accept_data();
}

bool uci_http_header_add(uint8_t handle, const char* key, const char* value) {
    uci_begin_cmd(UCI_TARGET_HTTP, HTTP_CMD_HEADER_ADD);
    uci_write_byte(handle);
    uci_write_str(key);
    uci_write_byte(0x00);
    uci_write_str(value);
    uci_exec();
    return uci_finish_status((char*)0, 0);
}

uint16_t uci_http_exchange_raw(uint8_t hdr_handle, uint8_t body_handle, uint8_t* resp_buf, uint16_t max_len) {
    uci_begin_cmd(UCI_TARGET_HTTP, HTTP_CMD_DO_EXCHANGE_RAW);
    uci_write_byte(hdr_handle);
    if (body_handle != 0xff) {
        uci_write_byte(body_handle);
    }
    uci_exec();

    uint16_t total = 0;
    while (true) {
        uint16_t rem = (max_len > total) ? (max_len - total) : 0;
        uint16_t n = uci_read_data(resp_buf + total, rem);
        total += n;
        bool more = uci_has_more_data();
        uci_accept_data();
        if (!more) break;
        uci_wait_response();
    }
    return total;
}
