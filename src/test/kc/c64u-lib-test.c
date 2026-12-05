/// Comprehensive compilation & smoke test for the KickC Enhanced C64U Library (<c64u.h>)
#include <c64u.h>

static uint8_t palette_buf[48];
static uint8_t io_buf[64];
static char status_buf[40];

void main(void) {
    // 1. Debug register & detection
    c64u_debug_write(0x01);
    uint8_t dbg = c64u_debug_read();
    bool present = c64u_is_present();

    // 2. Turbo control (incl. __bit MMIO flags & uint4_t speed)
    if (c64u_turbo_available()) {
        c64u_turbo_max();
        uint8_t mhz = c64u_turbo_measure_mhz();
        c64u_turbo_set(C64U_SPEED_32MHZ, true);
        C64U_TURBO_BADLINES_OFF = false;
        if (C64U_TURBO_ACTIVE) {
            c64u_turbo_off();
        }
        c64u_debug_write(mhz);
    }
    c64u_turbo_c128_enable(false);
    c64u_scpu_normal();

    // 3. Memory: REU, GeoRAM, EasyFlash
    if (reu_is_present()) {
        reu_stash(io_buf, 0x000000, 64);
        reu_fetch(io_buf, 0x000000, 64);
    }
    if (c64u_georam_is_present()) {
        c64u_georam_write(0x003ff0, io_buf, 32);
        c64u_georam_read(0x003ff0, io_buf, 32);
    }
    c64u_ef_set_bank(0);
    c64u_ef_set_control(C64U_EF_CTRL_MEM);

    // 4. Audio: Multi-SID & Ultimate Audio 7-channel DMA Sampler
    c64u_sid_silence(C64U_ULTISID1_CH0);
    c64u_sid_silence(C64U_ULTISID2_CH0);
    c64u_sid_silence(C64U_SID_SOCKET1);
    if (c64u_sampler_is_present()) {
        c64u_sampler_reset();
        c64u_sampler_set_loop(0, 0x000100, 0x000800);
        c64u_sampler_play(0, 0x000000, 0x001000, 0x011b, 0x3f, 0x07, C64U_SAMPLE_8BIT | C64U_SAMPLE_REPEAT);
        c64u_sampler_stop(0);
        c64u_sampler_clear_irq(0);
    }

    // 5. UCI: Palette, Control, DOS, Network, HTTP
    if (uci_is_present()) {
        uci_ctrl_get_hwinfo(status_buf, 40);
        uci_get_palette(palette_buf);
        palette_buf[0] = 0x10;
        palette_buf[1] = 0x20;
        palette_buf[2] = 0x30;
        uci_set_palette(palette_buf);
        uci_set_palette_color(1, 0xff, 0xff, 0xff);
        uci_reset_palette();

        if (uci_dos_open_file(DOS_MODE_READ, "test.bin", status_buf)) {
            uci_dos_read_data(64, io_buf);
            uci_dos_close_file(status_buf);
        }

        uint8_t ip[4];
        if (uci_net_get_ip(ip)) {
            uint8_t sock = uci_net_open_tcp("example.com", 80);
            if (sock != 0xff) {
                uci_net_close_socket(sock);
            }
        }

        uint8_t hdr = uci_http_header_create(HTTP_VERB_GET, "http://example.com/");
        if (hdr != 0xff) {
            uci_http_exchange_raw(hdr, 0xff, io_buf, 64);
            uci_http_header_free(hdr);
        }
    }

    // 6. ACIA / Hayes Modem
    c64u_acia_init(C64U_ACIA_CTRL_INT_CLK | C64U_ACIA_BAUD_19200,
                   C64U_ACIA_CMD_DTR | C64U_ACIA_CMD_RX_IRQ_DIS | C64U_ACIA_CMD_TX_RTS_ON);
    c64u_acia_at_cmd("ATZ");

    if (present && dbg == 0x01) {
        c64u_debug_write(0xff);
    }

    if (dbg == 0x99) {
        // Exercise remaining API surface to ensure 100% compile & assembly coverage
        c64u_turbo_get();
        c64u_scpu_turbo();

        uci_set_base(C64U_UCI_DEFAULT_BASE);
        uci_use_easyflash(false);
        uci_get_iec_device();
        uci_status();
        uci_abort();
        uci_clear_error();

        uci_dos_identify(status_buf, 40);
        uci_dos_write_data(io_buf, 16, status_buf);
        uci_dos_file_seek(0x00000100, status_buf);
        uci_dos_change_dir("/usb0", status_buf);
        uci_dos_get_path(status_buf, 40);
        uci_dos_create_dir("/usb0/test", status_buf);
        uci_dos_delete_file("old.bin", status_buf);
        uci_dos_rename_file("a.bin", "b.bin", status_buf);
        uci_dos_load_reu(0x000000, 0x001000, status_buf);
        uci_dos_save_reu(0x000000, 0x001000, status_buf);
        uci_dos_mount_disk(8, "disk.d64", status_buf);
        uci_dos_unmount_disk(8, status_buf);
        uci_dos_get_time(io_buf, 16);

        uci_net_get_interface_count();
        uci_net_set_interface(0);
        uint8_t udp = uci_net_open_udp("192.168.1.1", 1234);
        uci_net_write_socket(udp, io_buf, 8);
        uci_net_read_socket(udp, io_buf, 64);

        uci_ctrl_load_reu(0x000000, "preload.reu");
        uci_ctrl_load_config("game.cfg");
        uci_ctrl_enable_disk_a(true);
        uci_ctrl_enable_disk_b(false);
        uci_ctrl_freeze();
        uci_ctrl_reboot();

        uci_http_free_all();
        uint8_t h2 = uci_http_header_create(HTTP_VERB_POST, "http://example.com/");
        uci_http_header_add(h2, "Content-Type", "application/json");
        uci_http_header_free(h2);

        c64u_acia_set_base(C64U_ACIA_DEFAULT_BASE);
        if (c64u_acia_rx_ready() && c64u_acia_tx_ready()) {
            char ch = c64u_acia_getc();
            c64u_acia_putc(ch);
        }
    }
}
