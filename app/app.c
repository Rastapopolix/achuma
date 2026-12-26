/* SPDX-License-Identifier: GPL-3.0-only
 * Achuma: the FM-1 firmware's unity build, on Tessera's platform (Theo Dainis; Felucca's, by Leo Kuroshita, under it):
 *   python3 tessera/tools/build.py --app .
 * After Ferric's app.c. The platform keeps the boot, USB and TRS MIDI, the audio interrupt and the update entry; this file defines
 * the app_* hooks and hands the panel, the screen and the sound to src/achuma.c, the same code as the browser's.
 * Nothing is written to flash: the plants are gone at power-off (this version). MIDI in is not heard yet. */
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
#define MELODEE_ID "FM-1_224"                           /* "ACH" on a phone's keys */
#endif
#ifndef MELODEE_VERSION
#define MELODEE_VERSION "v0.1-dev"
#endif
#define APP_USB_BCD 0x0A01                       /* (its own: Soft Wax 0x0409, Reel 0x0501, Rinse 0x0601, Insular 0x0701, Carpincho 0x0801, Ferric 0x0901) */
#define APP_USB_STR2 {24, 3, 'A', 0, 'c', 0, 'h', 0, 'u', 0, 'm', 0, 'a', 0, ' ', 0, 'F', 0, 'M', 0, '-', 0, '1', 0}
#define APP_USB_STR3 {20, 3, 'A', 0, 'c', 0, 'h', 0, 'u', 0, 'm', 0, 'a', 0, ' ', 0, 'I', 0, 'n', 0}
#define APP_USB_STR4 {22, 3, 'A', 0, 'c', 0, 'h', 0, 'u', 0, 'm', 0, 'a', 0, ' ', 0, 'O', 0, 'u', 0, 't', 0}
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
static void app_sysex_byte(uint8_t b) { (void)b; }      /* (a web editor's, later) */
static int app_sysex_short(const uint8_t *m, uint32_t n) { (void)m; (void)n; return 0; }
static void hexs(char *b, uint32_t v)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) b[i] = "0123456789ABCDEF"[(v >> (28u - 4u * i)) & 15u];
    b[8] = 0;
}
static void scr_wake_now(void) {}
static void crash_where(char *b, uint32_t audio, uint32_t stage, uint32_t page, uint32_t ms)
{
    (void)stage; (void)page; (void)ms;
    str_cpy(b, audio ? "IN AUDIO" : "MAIN LOOP", 10);
}

/* ---- Achuma ---- */
#define ACHUMA_FM1 1
#define EXPORT(n) static
#define AC_POOL __attribute__((section(".pool")))
#define AC_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#define AC_LOCK() const uint32_t lock_ = irq_save()
#define AC_FREE() irq_restore(lock_)
#define AC_BLOCK 128
#include "ac_names.h"                                   /* its short names, apart from the platform's */
#include "../src/achuma.c"
#include "ac_names_end.h"
typedef char aca_block_fits[(uint32_t)CTL <= (uint32_t)AC_BLOCK ? 1 : -1];

static uint32_t aca_master = 1024u;
static uint16_t aca_ink[2][64];                         /* night, day: an ink (bits 0-2) at a strength (3-5), as the page's */
static void aca_inks(void)
{
    static const uint8_t INK[2][6][3] = {{{0, 0, 0}, {96, 255, 128}, {255, 208, 32}, {136, 192, 255}, {255, 88, 176}, {240, 240, 240}},
                                         {{236, 232, 220}, {16, 84, 34}, {100, 60, 8}, {30, 50, 140}, {140, 16, 46}, {34, 34, 34}}};
    static const uint8_t SHADE[2][5] = {{100, 75, 60, 45, 30}, {100, 85, 65, 50, 35}};
    uint32_t d, i, k;
    for (d = 0; d < 2u; d++)
        for (i = 0; i < 64u; i++) {
            const uint32_t q = i & 7u, s = SHADE[d][(i >> 3) < 5u ? i >> 3 : 4u];
            uint32_t c[3];
            for (k = 0; k < 3u; k++) c[k] = (INK[d][q < 6u ? q : 0][k] * s + INK[d][0][k] * (100u - s) + 50u) / 100u;
            aca_ink[d][i] = swap16((uint16_t)((c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3));
        }
}
static void app_boot_settings(void) { ux.bg = 0; ux.theme = ux.text = ux.ink = 0x67F0u; aca_inks(); }
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void) { lcd_fill(0, 0, 240, 240, 0); }
extern uint8_t _resource_start[], _resource_end[];      /* the platform's free memory (app.ld): 139 KB at least, for the echo */
static void app_boot_state(void)
{
    if ((uint32_t)(_resource_end - _resource_start) < ac_RING * sizeof(short)) return;   /* (never: the linker promises more) */
    ac_ring = (short *)(void *)_resource_start;
    memset(ac_ring, 0, ac_RING * sizeof(short));
    ac_boot(44100.0f, fm1_ticks());
}
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}
static void app_loop_start(uint32_t ms) { (void)ms; }
static void app_usb_host(void) {}
static void app_usb_retried(uint32_t ms) { (void)ms; }
static void app_usb_audio_switched(void) {}
static void app_battery(int32_t b) { (void)b; }
static void app_power(uint8_t a, uint8_t c, uint8_t e) { (void)a; (void)c; (void)e; }
static void app_master(uint32_t k10) { aca_master = k10; pn.master = (uint16_t)k10; }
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
static void app_quiet(void) { ac_go(0); }               /* (an update begins) */
static void app_redraw(void) { gfx_forget(); }

/* the screen: 120 x 120 bytes to two strips of 240 x 120, 2 x 2 each */
static void aca_blit(const uint8_t *fb)
{
    const uint16_t *pal = aca_ink[ac_is_day() ? 1 : 0];
    uint32_t x, y, s;
    for (s = 0; s < 2u; s++) {
        cv_begin(240, 120, 0);
        for (y = 0; y < 60u; y++) {
            const uint8_t *src = fb + (s * 60u + y) * 120u;
            uint16_t *d = cv_px + y * 480u;
            for (x = 0; x < 120u; x++) d[2u * x] = d[2u * x + 1u] = d[240u + 2u * x] = d[241u + 2u * x] = pal[src[x] & 63u];
        }
        cv_blit(0, s * 120u);
    }
}
static void aca_led(uint32_t id, uint32_t v)            /* 0 off, 1 dim, 2 lit */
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
static volatile uint32_t aca_cpu;
static void app_frame(uint32_t m)
{
    static uint32_t shown, keys_were, btns_were;
    uint32_t i, press = fm1_input_edges(0), down = fm1_input_note_edges(), keys = fm1_in.notes, btns = fm1_in.buttons, up, dt;
    const uint8_t *fb, *led;
    /* the matrix ids of B_FX .. B_OCTU, and of SELECT, ALGORITHM, PRESETS, KNOB 1 .. 4 (panel_link.c PN_BTN_DEF, PN_ENC_DEF) */
    static const uint8_t BTN[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t ENC[7] = {0, 1, 6, 2, 3, 4, 5};
    /* a press is the edge the platform kept; a release, a key that was down and is not (a tap between two frames: both) */
    for (i = 0; i < 27u; i++) if (down >> i & 1u) ac_key_((int)i, 1);
    up = (keys_were | down) & ~keys; keys_were = keys;
    for (i = 0; i < 27u; i++) if (up >> i & 1u) ac_key_((int)i, 0);
    if (press >> BTN[7] & 1u) ac_btn(7, 1);             /* SAVE before what is pressed with it */
    for (i = 0; i < 14u; i++) if (i != 7u && press >> BTN[i] & 1u) ac_btn((int)i, 1);
    up = (btns_were | press) & ~btns; btns_were = btns;
    for (i = 0; i < 14u; i++) if (up >> BTN[i] & 1u) ac_btn((int)i, 0);
    for (i = 0; i < 7u; i++) { int32_t d = fm1_enc_take(ENC[i]); if (d) ac_enc((int)i, d); }
    dt = m - shown;
    if (dt < 33u) return;
    shown = m;
    fb = ac_draw(dt > 100u ? 0.1f : (float)dt * 0.001f);
    led = ac_lights();
    fm1_led_dim_mask[0] = 15u;
    for (i = 0; i < 27u; i++) aca_led(14u + i, led[14u + i]);
    for (i = 0; i < 14u; i++) aca_led(BTN[i], led[i]);
    aca_blit(fb);
}

/* ---- the audio interrupt ---- */
static void app_audio_half(void) {}
static void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    const float vol = (float)aca_master * (32767.0f / 1024.0f);
    const float *o;
    uint32_t i;
    (void)t_out;
    mi_r = mi_w; RING_PUBLISH(); midi_in_overflow = 0;  /* (no MIDI in yet: what came is let go) */
    if (!ac_ring) { memset(out, 0, n * 8u); return; }
    o = ac_mix((int)n);
    for (i = 0; i < n; i++) {
        out[2u * i] = (int32_t)(o[i] * vol);
        out[2u * i + 1u] = (int32_t)(o[n + i] * vol);
    }
}
static const int32_t *app_audio_stems(void) { return 0; }
static uint32_t app_audio_usb_q12(void) { return 4096u; }
static void app_audio_post(int32_t *out, uint32_t n) { (void)out; (void)n; }
static uint32_t app_audio_done(uint32_t all)
{
    uint32_t q8 = all / FM1_TICKS_PER_US * 256u / (HALF_FRAMES * 1000000u / 44100u);
    aca_cpu = q8 > aca_cpu ? q8 : aca_cpu - ((aca_cpu - q8) >> 6);
    return q8;
}
#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
#include "ota.c"
#include "ota_hw.c"
static void app_boot_storage(void)                      /* only what an interrupted update left; no settings */
{
    uint32_t f = irq_save(), jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok) ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }
#include "main.c"
