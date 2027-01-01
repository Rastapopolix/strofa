/* SPDX-License-Identifier: GPL-3.0-only
 * Strofa: the FM-1 firmware's unity build, on Tessera's platform (Theo Dainis; Felucca's, by Leo Kuroshita, under it):
 *   python3 tessera/tools/build.py --app .
 * After Achuma's app.c. The platform keeps the boot, USB, the audio interrupt and the update entry; this file defines the app_* hooks and hands
 * the panel, the screen and the sound to src/strofa.c, the same code as the browser's. The songs (src/save.c) are kept in one
 * flash sector, STA_SECTOR, written only while stopped. MIDI: src/midi.c; what is on the USB
 * port while it is a host: src/host.c. */
#include "build_options.h"
#ifndef MELODEE_CACHE_RAM
#define MELODEE_CACHE_RAM 0
#endif
#ifndef MELODEE_CORE1_TEST
#define MELODEE_CORE1_TEST 0
#endif
#define MELODEE_FLASH 1                                 /* the update entry needs the driver */
#define MELODEE_OTA 1                                   /* always replaceable over USB */
#define MELODEE_OTA_DRYRUN 0
#define MELODEE_USB_AUDIO 1
#define UH_NAME8_TEST 1
#define UH_CDC 1                                        /* a crow on the host (src/crow.c) */
#define UH_MULTI 1                                      /* and MIDI devices beside it, on a hub */
#define MELODEE_USB_HOST 1
#define MELODEE_CDC 0
#define MELODEE_UART 1
#ifndef MELODEE_ID
#define MELODEE_ID "FM-1_787"                           /* "STR" on a phone's keys */
#endif
#ifndef MELODEE_VERSION
#define MELODEE_VERSION "v0.1-test"
#endif
#define APP_USB_BCD 0x0B01                       /* (its own: docs/design/new-firmware.md has the list) */
#define APP_USB_STR2 {24, 3, 'S', 0, 't', 0, 'r', 0, 'o', 0, 'f', 0, 'a', 0, ' ', 0, 'F', 0, 'M', 0, '-', 0, '1', 0}
#define APP_USB_STR3 {20, 3, 'S', 0, 't', 0, 'r', 0, 'o', 0, 'f', 0, 'a', 0, ' ', 0, 'I', 0, 'n', 0}
#define APP_USB_STR4 {22, 3, 'S', 0, 't', 0, 'r', 0, 'o', 0, 'f', 0, 'a', 0, ' ', 0, 'O', 0, 'u', 0, 't', 0}
#define TESS_BIG_SCREEN 0
#include <stdint.h>
/* the songs' flash sector, and with it what the flash driver may write (before the HAL, whose files are compiled with this). Never anything in the app area
 * [0x4000, 0x93000): the bootloader checks all of it. Reel, Rinse, Insular, Achuma, Carpincho, Ferric and Tessera MIDI's slot D use this sector too, so what
 * is there is looked at first, and never written over without the player's yes (save.c, SV_OTHER) */
#define STA_SECTOR 0xF9000u
#define FL_RANGE_OK(off, n) (FL_STORE_OK(off, n) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || FL_IN(off, n, STA_SECTOR, STA_SECTOR + 0x1000u))
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_power.h"
#include "fm1_clock.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_cache.h"
#include "fm1_multicore.h"
#include "fm1_input.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_adc.h"
#include "fm1_lcd_hw.h"
#include "melodee_tables.h"
#include "libc.c"
#ifndef LCD_BAUD
#define LCD_BAUD 1u                                     /* 30 MHz, as Soft Wax found clean */
#endif
#include "lcd.c"
#include "gfx.c"
#include "core.h"
#define MIDI_TIME_NOW() fm1_ticks()
#define MIDI_TICKS_PER_MS (1000u * FM1_TICKS_PER_US)
#include "usb.c"
#include "midi_uart.c"
/* F0 7D 'S' 'T' ..: the songs' backup (sta_sysex); 'T' 'P': the travelling phrase (src/travel.c). Collected here (the USB interrupt), handled in the main loop, one at a time */
static uint8_t sta_sx[80], sta_sx_at, sta_sx_on;
static volatile uint8_t sta_sx_n;                       /* a whole message waits: its length (0: none) */
static void app_sysex_byte(uint8_t b)
{
    if (b >= 0xF8u) return;                             /* (realtime, anywhere) */
    if (b == 0xF0u) { sta_sx_on = !sta_sx_n; sta_sx_at = 0; return; }
    if (!sta_sx_on) return;
    if (b == 0xF7u) {
        sta_sx_on = 0;
        if (sta_sx_at > 3u && sta_sx[0] == 0x7Du && ((sta_sx[1] == 'S' && sta_sx[2] == 'T') || (sta_sx[1] == 'T' && sta_sx[2] == 'P'))) { RING_PUBLISH(); sta_sx_n = sta_sx_at; }
    } else if (b & 0x80u || sta_sx_at >= sizeof sta_sx) sta_sx_on = 0;
    else sta_sx[sta_sx_at++] = b;
}
static int app_sysex_short(const uint8_t *m, uint32_t n) { (void)m; (void)n; return 0; }
static void hexs(char *b, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}
static void scr_wake_now(void);                         /* device.c */
static void crash_where(char *b, uint32_t audio, uint32_t stage, uint32_t page, uint32_t ms)
{
    (void)stage; (void)page; (void)ms;
    str_cpy(b, audio ? "IN AUDIO" : "MAIN LOOP", 10);
}

/* ---- Strofa ---- */
#define STROFA_FM1 1
#define EXPORT(n) static
#define ST_POOL __attribute__((section(".pool")))
#define ST_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#define ST_LOOP __attribute__((noinline, section(".dsp_text")))
#define ST_TABLE __attribute__((section(".dsp_tables")))
#define ST_LOCK() const uint32_t lock_ = irq_save()
#define ST_FREE() irq_restore(lock_)
#define ST_FENCE() RING_PUBLISH()
#define ST_SEND(st, a, b) midi_out_event(((st) >= 0xF8 ? 15u : (uint32_t)(st) >> 4) | (uh.on ? (uint32_t)st_to_ << 4 : 0u) | (uint32_t)(st) << 8 | (uint32_t)(a) << 16 | (uint32_t)(b) << 24)      /* (USB; from the audio, as it wants) */
static int uh_diag_line(uint32_t i, char *b);            /* usb_host.c */
#define HOST_SCAN(i, b) uh_diag_line((uint32_t)(i), b)
#define ST_BLOCK 128
#define ST_BUILD MELODEE_VERSION
#include "st_names.h"                                   /* its short names, apart from the platform's */
#define UI_MS() fm1_ms
#include "../src/strofa.c"
#include "st_names_end.h"
static int crow_wants(void) { return st_crow_wants_(); }
static uint32_t crow_take(uint8_t *b, uint32_t max) { return st_crow_take_(b, max); }
static void crow_in(const uint8_t *b, uint32_t n) { st_crow_in_(b, n); }
#define DEV_LIGHTS st_own_lights
#define DEV_DARK st_own_dark
#define DEV_POWER(l) st_power_is(l)
#include "device.c"
typedef char sta_block_fits[(uint32_t)CTL <= (uint32_t)ST_BLOCK ? 1 : -1];

static int sta_open(void);                              /* the sector, the backup (after the flash driver) */
static void sta_songs(void);
static uint32_t sta_master = 1024u;
static uint16_t sta_ink[128];                            /* what each byte of the screen is now, for the panel */
static void sta_inks(void)                               /* src/look.c's colours, day or night, when they have changed */
{
    static uint32_t was = ~0u;
    const uint32_t is = (uint32_t)st_look_now() | (uint32_t)st_is_day() << 8;
    const uint8_t *c;
    uint32_t i;
    if (is == was) return;
    was = is; c = st_colours();
    for (i = 0; i < 128u; i++) { const uint8_t *k = c + 3u * (i & 31u); sta_ink[i] = swap16((uint16_t)((k[0] >> 3) << 11 | (k[1] >> 2) << 5 | k[2] >> 3)); }
}
static void app_boot_settings(void) { ux.bg = 0; ux.theme = ux.text = ux.ink = 0x67F0u; }
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void) { lcd_fill(0, 0, 240, 240, 0); }
extern uint8_t _resource_start[], _resource_end[];      /* the platform's free memory (app.ld): 139 KB at least, for the echo and the reverb */
static void app_boot_state(void)
{
    if ((uint32_t)(_resource_end - _resource_start) < st_WET * sizeof(short)) return;   /* (never: the linker promises more) */
    st_ring = (short *)(void *)_resource_start;
    memset(st_ring, 0, st_WET * sizeof(short));
    st_init(44100.0f);
    (void)sta_open();
    sta_inks();
}
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}
static void app_loop_start(uint32_t ms) { (void)ms; }
/* the ports 1-4 of src/host.c, as Soft Wax's sw_devs: a device is put back at the port it had, by its VID:PID (kept as a byte, st_pt_.id); a new one keeps the port it got */
static uint8_t sta_hash(uint32_t id) { const uint32_t h = (id * 2654435761u) >> 24; return (uint8_t)(h ? h : 1u); }
static void sta_ports(void)
{
    uint32_t p, q, s;
    for (p = 0; p < UH_DEVS; p++) {
        char b[9];
        uint8_t h;
        s = uh.on ? uh_port_slot(p) : UH_DEVS;
        st_host_port((int)p, "");
        if (s == UH_DEVS || !uh_mid[p]) continue;
        h = sta_hash(uh_mid[p]);
        if (h != st_pt_.id[p]) {
            for (q = 0; q < UH_DEVS && !(q != p && st_pt_.id[q] == h); q++) {}
            if (q < UH_DEVS && !(uh_mid[q] && uh_port_slot(q) != UH_DEVS && sta_hash(uh_mid[q]) == st_pt_.id[q])) { uh_port_swap(p, q); return; }   /* (the rest at the next look) */
            st_pt_.id[p] = h;
        }
               if (uh_d[s].cdc) continue;                      /* (crow: not MIDI) */
        b[0] = 0;
        if (uh_d[s].name[0]) (void)uh_name8(b, uh_d[s].name);
        st_host_port((int)p, b[0] ? b : "MIDI");
    }
}
/* what the host found, for the screen (src/host.c): each MIDI device by name, or why there is nothing */
static void sta_usb(void)
{
    static const uint8_t WHY[16] = {[UH_R_HUB] = 1, [UH_R_NOMIDI] = 2, [UH_R_LOW] = 3, [UH_R_RESET] = 4, [UH_R_ENABLE] = 4, [UH_R_DESC] = 4, [UH_R_ADDR] = 4, [UH_R_CFG] = 4, [UH_R_SETCFG] = 4, [UH_R_HUBFAIL] = 4, [UH_R_DEEP] = 4};
    uint32_t s, p, why = 0;
    int n = 0;
    if (uh.on) {
        for (s = 0; s < UH_DEVS; s++) if (uh_d[s].addr && !uh_d[s].cdc) st_host_dev(n++, uh_d[s].name);
        why = WHY[uh_dg.root & 15u];
        if (why == 4u && uh.tries < UH_ROOT_TRIES) why = 0; /* (it is asked again) */
        for (s = 0; s < UH_HUBS; s++) for (p = 0; p < uh_dg.ports[s]; p++) if (WHY[uh_dg.res[s][p] & 15u] > why) why = WHY[uh_dg.res[s][p] & 15u];
    }
    st_host_is(n, uh_crow != 0, (int)why);
}
static void app_usb_host(void) { { const int q = st_ports_ask(); if (q) uh_port_swap((uint32_t)q & 3u, (uint32_t)q >> 2 & 3u); } sta_ports(); uh.want = st_host_asks(); uh.msg = 0; st_crow_is(uh_crow != 0, uh.on); sta_usb(); }
static void app_usb_retried(uint32_t ms) { (void)ms; }
static void app_usb_audio_switched(void) {}
static void app_master(uint32_t k10) { sta_master = k10; pn.master = (uint16_t)k10; }
static uint32_t app_uboot_buttons(void) { return 3u; }  /* OCT- and OCT+ held 5 s */
static void app_uboot_countdown(uint32_t left) { (void)left; }
static void app_uboot_screen(const char *what, uint32_t wake)
{
    (void)wake;
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, what, T_THEME, 1);
}
static void app_service(uint32_t ms) { (void)ms; sta_songs(); }
static void app_service_after(uint32_t ms) { (void)ms; }
static void app_quiet(void) { st_go(0, 0, 0); }               /* (an update begins) */
static void app_redraw(void) { gfx_forget(); }

/* the screen: 120 x 120 bytes to two strips of 240 x 120, 2 x 2 each */
static void sta_blit(const uint8_t *fb)
{
    const uint16_t *pal = sta_ink;
    uint32_t x, y, s;
    for (s = 0; s < 2u; s++) {
        cv_begin(240, 120, 0);
        for (y = 0; y < 60u; y++) {
            const uint8_t *src = fb + (s * 60u + y) * 120u;
            uint16_t *d = cv_px + y * 480u;
            for (x = 0; x < 120u; x++) d[2u * x] = d[2u * x + 1u] = d[240u + 2u * x] = d[241u + 2u * x] = pal[src[x] & 127u];
        }
        cv_blit(0, s * 120u);
    }
}
static void sta_led(uint32_t id, uint32_t v)            /* 0 off, 1 dim, 2 lit */
{
    uint32_t p, r;
    for (p = 0; p < FM1_NCOL; p++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][p] == (int8_t)id) {
                const uint8_t m = (uint8_t)(1u << r);
                fm1_led[p] = v == 2u ? fm1_led[p] | m : fm1_led[p] & (uint8_t)~m;
                fm1_led_dim[0][p] = v == 1u ? fm1_led_dim[0][p] | m : fm1_led_dim[0][p] & (uint8_t)~m;
            }
}
static volatile uint32_t sta_cpu;
static void app_frame(uint32_t m)
{
    static uint32_t shown, keys_were, btns_were;
    uint32_t i, press, down, keys, btns, up, dt;
    const uint8_t *fb, *led;
    /* the matrix ids of B_FX .. B_OCTU, and of SELECT, ALGORITHM, PRESETS, KNOB 1 .. 4 (panel_link.c PN_BTN_DEF, PN_ENC_DEF) */
    static const uint8_t BTN[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t ENC[7] = {0, 1, 6, 2, 3, 4, 5};
    if (dev_frame()) return;                            /* the screen is dark, or waking */
    press = fm1_input_edges(0); down = fm1_input_note_edges(); keys = fm1_in.notes; btns = fm1_in.buttons;
    /* a press is the edge the platform kept; a release, a key that was down and is not (a tap between two frames: both) */
    for (i = 0; i < 27u; i++) if (down >> i & 1u) st_key_((int)i, 1);
    up = (keys_were | down) & ~keys; keys_were = keys;
    for (i = 0; i < 27u; i++) if (up >> i & 1u) st_key_((int)i, 0);
    if (press >> BTN[7] & 1u) st_btn(7, 1);             /* SAVE before what is pressed with it */
    for (i = 0; i < 14u; i++) if (i != 7u && press >> BTN[i] & 1u) st_btn((int)i, 1);
    up = (btns_were | press) & ~btns; btns_were = btns;
    for (i = 0; i < 14u; i++) if (up >> BTN[i] & 1u) st_btn((int)i, 0);
    for (i = 0; i < 7u; i++) { int32_t d = fm1_enc_take(ENC[i]); if (d) { { const int32_t by = dev_spin(i, d); st_enc((int)i, st_own_accel ? d * by : d); } } }
    dt = m - shown;
    if (dt < 33u) return;
    shown = m;
    st_load_is((int)(sta_cpu * 100u >> 8));
    fb = st_panel(dt > 100u ? 0.1f : (float)dt * 0.001f);
    led = st_lights();
    sta_inks();
    dev_lights();
    for (i = 0; i < 27u; i++) sta_led(14u + i, led[14u + i]);
    for (i = 0; i < 14u; i++) sta_led(BTN[i], led[i]);
    sta_blit(fb);
    dev_shown();
}

/* ---- the audio interrupt ---- */
static void app_audio_half(void) {}
static void sta_midi_in(void)                           /* clock, Start, Continue, Stop and notes: USB or TRS */
{
    uint32_t left = 64u;
    if (midi_in_overflow) { mi_r = mi_w; RING_PUBLISH(); midi_in_overflow = 0; st_midi_in(0xB0, 123, 0, 0); }      /* (some were lost: let go of all) */
    while (mi_r != mi_w && left--) {
        const uint32_t at = mi_r % MQ, q = midi_in_q[at], st = q >> 8 & 0xFFu, t = midi_in_time[at];
        if (midi_render_timed && (int32_t)(t - midi_render_time) > 0) break;   /* (a later block's) */
        mi_r++;
        if (st >= 0xF0u && st != 0xFEu && !dev_clock(st, midi_in_source[at] == 2u ? 9u : uh.on ? 2u + (midi_in_q[at] >> 4 & 7u) : 1u, fm1_ms)) { RING_PUBLISH(); continue; }   /* (another clock is followed) */
        if (st == 0xF8u) st_clock_in(t, (float)FM1_TICKS_PER_US * 1000000.0f);
        else if (st == 0xFAu || st == 0xFBu) st_start_in(st == 0xFBu);
        else if (st == 0xFCu) st_stop_in();
        else if (st == 0xF2u) st_song_at((int)(q >> 16 & 0x7Fu) | (int)(q >> 24 & 0x7Fu) << 7);
        else if (st >= 0x80u && st < 0xF0u) st_midi_in((int)st, (int)(q >> 16 & 0x7Fu), (int)(q >> 24 & 0x7Fu), midi_in_source[at] == 2u ? st_SRC_TRS : uh.on ? (int)(q >> 4 & 7u) : 0);
        RING_PUBLISH();
    }
}
static void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    const float vol = (float)sta_master * (32767.0f / 1024.0f);
    static float left[2];
    const float *o;
    uint32_t i;
    (void)t_out;
    if (!st_ring) { memset(out, 0, n * 8u); return; }
    sta_midi_in();
    o = st_mix((int)n);
    for (i = 0; i < n; i++) {
        uint32_t c;                                     /* what the rounding leaves over goes to the next sample: turned low, it stays smooth */
        for (c = 0; c < 2u; c++) { const float y = o[c * n + i] * vol + left[c]; const int32_t q = (int32_t)y; left[c] = y - (float)q; out[2u * i + c] = q; }
    }
}
static const int32_t *app_audio_stems(void) { return 0; }
static uint32_t app_audio_usb_q12(void) { return 4096u; }
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / 44100u);
    sta_cpu = q8 > sta_cpu ? q8 : sta_cpu - ((sta_cpu - q8) >> 6);
    return q8;
}
#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
static uint8_t flash_ok;
static int sta_put(const uint8_t *im)                   /* the image into the sector, read back; 1: right. The sound stops for the erase (0.05 - 0.3 s) */
{
    uint8_t b[128];
    uint32_t tries, i, j, took, f;
    int rc;
    if (!flash_ok) return 0;
    for (tries = 0; tries < 2u; tries++) {
        fm1_wdt_feed();
        f = irq_save();
        audio_silence();
        fm1__led_lines(0);
        rc = FL_FAR(fl_erase4k_ram)(STA_SECTOR, &took);
        irq_restore(f);
        if (rc || fl_write(STA_SECTOR, im, st_SAVE_N)) continue;
        for (i = 0; i < (uint32_t)st_SAVE_N; i += sizeof b) {
            if (st_read(STA_SECTOR + i, b, sizeof b)) break;
            for (j = 0; j < sizeof b && b[j] == im[i + j]; j++) {}
            if (j < sizeof b) break;
        }
        if (i >= (uint32_t)st_SAVE_N) return 1;
    }
    return 0;
}
static int sta_open(void) { return st_save_open(flash_ok && !st_read(STA_SECTOR, st_sv_im, st_SAVE_N)); }

/* ---- the backup (the install page; any SysEx tool): F0 7D 'S' 'T' cmd .. F7, after Reel's (presets.c) ----
 * The page asks, the FM-1 answers, one message at a time; a chunk's number and a count are two bytes, the high seven bits first:
 *   01             the songs, please  -> 10 nh nl (n chunks follow; 0: nothing saved yet), then 11 ih il data each
 *   02 ih il data  chunk i of one to restore  -> 12 ih il
 *   03 [1]         written, if it is whole and sound -> 13 r (0 written, and playing from now on; 1 not whole or not sound, nothing written;
 *                  2 the flash refused it; 3 no flash; 4 another firmware's data is there: 03 01 writes over it)
 * A chunk: 56 bytes, packed 7 bits a byte, the lowest first: 64 bytes. A backup file is the restore's own messages */
#define STA_BK 56u
#define STA_BK_N 69u
typedef char sta_bk_fits[STA_BK * STA_BK_N >= st_SAVE_N && STA_BK * (STA_BK_N - 1u) < st_SAVE_N ? 1 : -1];
static uint8_t sta_bk[STA_BK * STA_BK_N], sta_got[(STA_BK_N + 7u) / 8u];
static uint32_t sta_bk_out = STA_BK_N;                    /* the next chunk to send (STA_BK_N: none) */
static void sta_send(uint32_t cmd, const uint8_t *d, uint32_t n)
{
    uint8_t m[80];
    uint32_t i, k = 5;
    m[0] = 0xF0; m[1] = 0x7D; m[2] = 'S'; m[3] = 'T'; m[4] = (uint8_t)cmd;
    for (i = 0; i < n && k < sizeof m - 1u; i++) m[k++] = d[i] & 0x7Fu;
    m[k++] = 0xF7;
    (void)ota_wire_send(m, k);
}
static int sta_sound(const uint8_t *im)                 /* is it Strofa's, and whole? */
{
    if (im[0] != 'S' || im[1] != 'T' || im[2] != 'R' || im[3] != '1') return 0;
    return st_r32_(im + 4) == st_crc_(im, st_SAVE_N);
}
static uint32_t sta_restore(int over)
{
    uint32_t i;
    if (!flash_ok) return 3;
    for (i = 0; i < STA_BK_N; i++) if (!(sta_got[i >> 3] >> (i & 7u) & 1u)) return 1;
    if (!sta_sound(sta_bk)) return 1;
    if (st_sv_host == st_SV_OTHER && !over) return 4;
    st_go(0, 0, 0);
    if (!sta_put(sta_bk)) return 2;
    if (!sta_open()) st_fresh();                        /* no song was open in it: a new one */
    return 0;
}
static void sta_songs(void)                            /* each turn of the main loop */
{
    uint32_t n = sta_sx_n, i, acc = 0, nb = 0, k = 0;
    if (st_save_due()) st_save_done(sta_put(st_sv_im));
    if (n) {
        const uint8_t *m = sta_sx + 3;                  /* (after 7D 'S' 'T') */
        if (sta_sx[1] == 'T') st_travel_in(m, (int)(n - 3u));
        else if (m[0] == 0x01u) {
            uint8_t r[2] = {0, 0};
            memset(sta_bk, 0, sizeof sta_bk);
            sta_bk_out = STA_BK_N;
            if (flash_ok && !st_read(STA_SECTOR, sta_bk, st_SAVE_N) && sta_sound(sta_bk)) { r[1] = STA_BK_N; sta_bk_out = 0; }
            sta_send(0x10u, r, 2);
        } else if (m[0] == 0x02u && n == 3u + 3u + 64u && !m[1] && m[2] < STA_BK_N) {
            uint8_t a[2];
            const uint32_t c = m[2];
            if (!c) memset(sta_got, 0, sizeof sta_got);
            sta_bk_out = STA_BK_N;                       /* (a backup going out stops) */
            for (i = 0; i < 64u && k < STA_BK; i++) {
                acc |= (uint32_t)(m[3 + i] & 0x7Fu) << nb; nb += 7u;
                if (nb >= 8u) { sta_bk[c * STA_BK + k++] = (uint8_t)acc; acc >>= 8; nb -= 8u; }
            }
            sta_got[c >> 3] |= (uint8_t)(1u << (c & 7u));
            a[0] = 0; a[1] = (uint8_t)c;
            sta_send(0x12u, a, 2);
        } else if (m[0] == 0x03u) {
            uint8_t r = (uint8_t)sta_restore(n > 4u && m[1] == 1u);
            if (r != 4u) memset(sta_got, 0, sizeof sta_got);
            sta_send(0x13u, &r, 1);
        }
        RING_PUBLISH();
        sta_sx_n = 0;
    }
    if (so_w - so_r + 27u <= SXQ) { uint8_t t[80]; const int k_ = st_travel_next(t); if (k_) (void)ota_wire_send(t, (uint32_t)k_); }      /* a phrase, a message a turn */
    while (sta_bk_out < STA_BK_N && so_w - so_r + 24u <= SXQ) {   /* 24 packets a chunk: as there is room, never waiting */
        uint8_t d[2u + 64u];
        acc = nb = 0; k = 2;
        d[0] = 0; d[1] = (uint8_t)sta_bk_out;
        for (i = 0; i < STA_BK; i++) {
            acc |= (uint32_t)sta_bk[sta_bk_out * STA_BK + i] << nb; nb += 8u;
            while (nb >= 7u) { d[k++] = (uint8_t)(acc & 0x7Fu); acc >>= 7; nb -= 7u; }
        }
        sta_send(0x11u, d, k); sta_bk_out++;
    }
}
#include "ota.c"
#include "ota_hw.c"
static void app_boot_storage(void)                      /* only what an interrupted update left; the songs: sta_open, after st_init */
{
    uint32_t f = irq_save(), jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok) ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }
#include "main.c"
