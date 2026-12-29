/* SPDX-License-Identifier: GPL-3.0-only
 * Strofa: the FM-1 firmware's unity build, on Tessera's platform (Theo Dainis; Felucca's, by Leo Kuroshita, under it):
 *   python3 tessera/tools/build.py --app .
 * After Achuma's app.c. The platform keeps the boot, USB, the audio interrupt and the update entry; this file defines the app_* hooks and hands
 * the panel, the screen and the sound to src/strofa.c, the same code as the browser's. A first test build: it saves nothing, and writes to no flash
 * but the update entry's; no MIDI in or out, no USB host. */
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
#define MELODEE_USB_HOST 0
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
static void app_sysex_byte(uint8_t b) { (void)b; }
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
#define ST_LOCK() const uint32_t lock_ = irq_save()
#define ST_FREE() irq_restore(lock_)
#define ST_BLOCK 128
#define ST_UNDOS 8
#define ST_BUILD MELODEE_VERSION
#include "st_names.h"                                   /* its short names, apart from the platform's */
#include "../src/strofa.c"
#include "st_names_end.h"
#define DEV_LIGHTS 2
#define DEV_DARK 0
#define DEV_POWER(l) (void)(l)
#include "device.c"
typedef char sta_block_fits[(uint32_t)CTL <= (uint32_t)ST_BLOCK ? 1 : -1];

static uint32_t sta_master = 1024u;
static uint16_t sta_ink[128];                            /* what each byte of the screen is now, for the panel */
static void sta_inks(void)                               /* Tessera's MOSAIC inks, a part each, and white; faint: 42 in 100 */
{
    static const uint8_t K[7][3] = {{0, 0, 0}, {255, 208, 32}, {136, 192, 255}, {192, 150, 255}, {96, 255, 128}, {255, 88, 176}, {240, 240, 240}};
    uint32_t i;
    for (i = 0; i < 128u; i++) {
        const uint8_t *c = K[(i & 7u) % 7u];
        const uint32_t f = i & 8u ? 107u : 255u, a = c[0] * f / 255u, b = c[1] * f / 255u, d = c[2] * f / 255u;
        sta_ink[i] = swap16((uint16_t)((a >> 3) << 11 | (b >> 2) << 5 | d >> 3));
    }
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
    sta_inks();
}
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}
static void app_loop_start(uint32_t ms) { (void)ms; }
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
static void app_service(uint32_t ms) { (void)ms; }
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
    for (i = 0; i < 7u; i++) { int32_t d = fm1_enc_take(ENC[i]); if (d) { st_enc((int)i, d * dev_spin(i, d)); } }
    dt = m - shown;
    if (dt < 33u) return;
    shown = m;
    st_load_is((int)(sta_cpu * 100u >> 8));
    fb = st_panel(dt > 100u ? 0.1f : (float)dt * 0.001f);
    led = st_lights();
    dev_lights();
    for (i = 0; i < 27u; i++) sta_led(14u + i, led[14u + i]);
    for (i = 0; i < 14u; i++) sta_led(BTN[i], led[i]);
    sta_blit(fb);
    dev_shown();
}

/* ---- the audio interrupt ---- */
static void app_audio_half(void) {}
static void sta_midi_in(void) { mi_r = mi_w; RING_PUBLISH(); midi_in_overflow = 0; }   /* (not listened to yet) */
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
#include "ota.c"
#include "ota_hw.c"
static void app_boot_storage(void)                      /* only what an interrupted update left */
{
    uint32_t f = irq_save(), jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok) ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }
#include "main.c"
