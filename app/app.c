/* SPDX-License-Identifier: GPL-3.0-only
 * Achuma: the FM-1 firmware's unity build, on Tessera's platform (Theo Dainis; Felucca's, by Leo Kuroshita, under it):
 *   python3 tessera/tools/build.py --app .
 * After Ferric's app.c. The platform keeps the boot, USB and TRS MIDI, the audio interrupt and the USB host and the update entry; this file defines
 * the app_* hooks and hands the panel, the screen and the sound to src/achuma.c, the same code as the browser's.
 * The garden (src/save.c) is kept in one flash sector, AC_SECTOR, written only while stopped. MIDI: src/midi.c. */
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
/* the garden's flash sector, and with it what the flash driver may write. Before the HAL, whose files are compiled with this. Never anything in the
 * app area [0x4000, 0x93000): the bootloader checks all of it. Reel's main and Tessera MIDI's slot D copy live in this sector too, so what is
 * there is looked at first, and never written over without the player's yes (save.c, SV_OTHER) */
#define AC_SECTOR 0xF9000u
#define FL_RANGE_OK(off, n) (FL_STORE_OK(off, n) || FL_IN(off, n, FL_OTA_LO, FL_OTA_HI) || FL_IN(off, n, AC_SECTOR, AC_SECTOR + 0x1000u))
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
/* F0 7D 'A' 'C' ..: the garden's backup (aca_sysex); 'T' 'P': the travelling phrase (src/travel.c). Collected here (the USB interrupt), handled in the main loop, one at a time */
static uint8_t aca_sx[80], aca_sx_at, aca_sx_on;
static volatile uint8_t aca_sx_n;                       /* a whole message waits: its length (0: none) */
static void app_sysex_byte(uint8_t b)
{
    if (b >= 0xF8u) return;                             /* (realtime, anywhere) */
    if (b == 0xF0u) { aca_sx_on = !aca_sx_n; aca_sx_at = 0; return; }
    if (!aca_sx_on) return;
    if (b == 0xF7u) {
        aca_sx_on = 0;
        if (aca_sx_at > 3u && aca_sx[0] == 0x7Du && ((aca_sx[1] == 'A' && aca_sx[2] == 'C') || (aca_sx[1] == 'T' && aca_sx[2] == 'P'))) { RING_PUBLISH(); aca_sx_n = aca_sx_at; }
    } else if (b & 0x80u || aca_sx_at >= sizeof aca_sx) aca_sx_on = 0;
    else aca_sx[aca_sx_at++] = b;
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

/* ---- Achuma ---- */
#define ACHUMA_FM1 1
#define EXPORT(n) static
#define AC_POOL __attribute__((section(".pool")))
#define AC_HOT __attribute__((noinline, section(".audio_text"), aligned(16)))
#define AC_LOCK() const uint32_t lock_ = irq_save()
#define AC_FREE() irq_restore(lock_)
#define AC_BLOCK 128
#define AC_SEND(st, a, b) midi_out_event(((st) >= 0xF8 ? 15u : (uint32_t)(st) >> 4) | (uh.on ? (uint32_t)ac_to_ << 4 : 0u) | (uint32_t)(st) << 8 | (uint32_t)(a) << 16 | (uint32_t)(b) << 24)      /* (USB; from the audio, as it wants) */
static int uh_diag_line(uint32_t i, char *b);            /* usb_host.c */
#define HOST_SCAN(i, b) uh_diag_line((uint32_t)(i), b)
#include "ac_names.h"                                   /* its short names, apart from the platform's */
#define AC_BUILD MELODEE_VERSION
#define UI_MS() fm1_ms
#include "../src/achuma.c"
#include "ac_names_end.h"
static int crow_wants(void) { return ac_crow_wants_(); }
static uint32_t crow_take(uint8_t *b, uint32_t max) { return ac_crow_take_(b, max); }
static void crow_in(const uint8_t *b, uint32_t n) { ac_crow_in_(b, n); }
#define DEV_LIGHTS ac_lights_
#define DEV_DARK ac_dark_
#define DEV_POWER(l) ac_power_is(l)
#include "device.c"
typedef char aca_block_fits[(uint32_t)CTL <= (uint32_t)AC_BLOCK ? 1 : -1];

static uint32_t aca_master = 1024u;
static volatile uint8_t aca_hush;                       /* 1: the garden is being put in place, and the sound keeps off it */
static void aca_garden(void);                           /* the sector, the backup (after the flash driver) */
static int aca_open(void);
static uint16_t aca_ink[128];                            /* what each byte of the screen is now, for the panel */
static void aca_inks(void)
{
    static uint32_t rev;
    const uint32_t now = ac_colours_rev();
    const uint8_t *c = ac_colours();
    uint32_t i;
    if (now == rev) return;
    rev = now;
    for (i = 0; i < 128u; i++, c += 3) aca_ink[i] = swap16((uint16_t)((c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3));
}
static void app_boot_settings(void) { ux.bg = 0; ux.theme = ux.text = ux.ink = 0x67F0u; }
static void app_boot_clock(uint32_t mhz) { (void)mhz; }
static void app_boot_splash(void) { lcd_fill(0, 0, 240, 240, 0); }
extern uint8_t _resource_start[], _resource_end[];      /* the platform's free memory (app.ld): 139 KB at least, for the echo and the reverb */
static void app_boot_state(void)
{
    uint32_t i, h = 2166136261u ^ fm1_ticks();
    if ((uint32_t)(_resource_end - _resource_start) < ac_WET * sizeof(short)) return;   /* (never: the linker promises more) */
    ac_ring = (short *)(void *)_resource_start;
    for (i = 0; i < ac_WET / 2u; i++) h = (h ^ ((const uint32_t *)(const void *)_resource_start)[i]) * 16777619u, h ^= h >> 15;   /* chance: what the memory woke up with, and the time */
    memset(ac_ring, 0, ac_WET * sizeof(short));
    ac_boot(44100.0f, h);
    ac_new_tunes(h ^ fm1_ticks());
    (void)aca_open();
}
static void app_boot_cores(void) {}
static void app_boot_start(void) {}
static void app_boot_shown(void) {}
static void app_loop_start(uint32_t ms) { (void)ms; }
/* the ports 1-4 of src/host.c, as Soft Wax's sw_devs: a device is put back at the port it had, by its VID:PID (kept as a byte, ac_pt_.id); a new one keeps the port it got */
static uint8_t aca_hash(uint32_t id) { const uint32_t h = (id * 2654435761u) >> 24; return (uint8_t)(h ? h : 1u); }
static void aca_ports(void)
{
    uint32_t p, q, s;
    for (p = 0; p < UH_DEVS; p++) {
        char b[9];
        uint8_t h;
        s = uh.on ? uh_port_slot(p) : UH_DEVS;
        ac_host_port((int)p, "");
        if (s == UH_DEVS || !uh_mid[p]) continue;
        h = aca_hash(uh_mid[p]);
        if (h != ac_pt_.id[p]) {
            for (q = 0; q < UH_DEVS && !(q != p && ac_pt_.id[q] == h); q++) {}
            if (q < UH_DEVS && !(uh_mid[q] && uh_port_slot(q) != UH_DEVS && aca_hash(uh_mid[q]) == ac_pt_.id[q])) { uh_port_swap(p, q); return; }   /* (the rest at the next look) */
            ac_pt_.id[p] = h;
        }
        if (uh_d[s].cdc) continue;                      /* (crow: not MIDI) */
        b[0] = 0;
        if (uh_d[s].name[0]) (void)uh_name8(b, uh_d[s].name);
        ac_host_port((int)p, b[0] ? b : "MIDI");
    }
}
/* what the host found, for the screen (src/host.c): each MIDI device by name, a crow, or why there is nothing */
static void aca_usb(void)
{
    static const uint8_t WHY[16] = {[UH_R_HUB] = 1, [UH_R_NOMIDI] = 2, [UH_R_LOW] = 3, [UH_R_RESET] = 4, [UH_R_ENABLE] = 4, [UH_R_DESC] = 4, [UH_R_ADDR] = 4, [UH_R_CFG] = 4, [UH_R_SETCFG] = 4, [UH_R_HUBFAIL] = 4, [UH_R_DEEP] = 4};
    uint32_t s, p, why = 0;
    int n = 0;
    if (uh.on) {
        for (s = 0; s < UH_DEVS; s++) if (uh_d[s].addr && !uh_d[s].cdc) ac_host_dev(n++, uh_d[s].name);
        why = WHY[uh_dg.root & 15u];
        if (why == 4u && uh.tries < UH_ROOT_TRIES) why = 0; /* (it is asked again) */
        for (s = 0; s < UH_HUBS; s++) for (p = 0; p < uh_dg.ports[s]; p++) if (WHY[uh_dg.res[s][p] & 15u] > why) why = WHY[uh_dg.res[s][p] & 15u];
    }
    ac_host_is(n, uh_crow != 0, (int)why);
}
static void app_usb_host(void) { aca_ports(); uh.want = ac_host_asks(); uh.msg = 0; ac_crow_is(uh_crow != 0, uh.on); aca_usb(); }
static void app_usb_retried(uint32_t ms) { (void)ms; }
static void app_usb_audio_switched(void) {}
static void app_master(uint32_t k10) { aca_master = k10; pn.master = (uint16_t)k10; }
static uint32_t app_uboot_buttons(void) { return 3u; }  /* OCT- and OCT+ held 5 s */
static void app_uboot_countdown(uint32_t left) { (void)left; }
static void app_uboot_screen(const char *what, uint32_t wake)
{
    (void)wake;
    lcd_fill(0, 0, 240, 240, T_BG);
    draw_text_box(0, 110, 240, &AF_M, what, T_THEME, 1);
}
static void app_service(uint32_t ms) { (void)ms; aca_garden(); }
static void app_service_after(uint32_t ms) { (void)ms; }
static void app_quiet(void) { ac_go(0); }               /* (an update begins) */
static void app_redraw(void) { gfx_forget(); }

/* the screen: 120 x 120 bytes to two strips of 240 x 120, 2 x 2 each */
static void aca_blit(const uint8_t *fb)
{
    const uint16_t *pal = aca_ink;
    uint32_t x, y, s;
    aca_inks();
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
    uint32_t i, press, down, keys, btns, up, dt;
    const uint8_t *fb, *led;
    /* the matrix ids of B_FX .. B_OCTU, and of SELECT, ALGORITHM, PRESETS, KNOB 1 .. 4 (panel_link.c PN_BTN_DEF, PN_ENC_DEF) */
    static const uint8_t BTN[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t ENC[7] = {0, 1, 6, 2, 3, 4, 5};
    if (dev_frame()) return;                            /* the screen is dark, or waking */
    press = fm1_input_edges(0); down = fm1_input_note_edges(); keys = fm1_in.notes; btns = fm1_in.buttons;
    /* a press is the edge the platform kept; a release, a key that was down and is not (a tap between two frames: both) */
    for (i = 0; i < 27u; i++) if (down >> i & 1u) ac_key_((int)i, 1);
    up = (keys_were | down) & ~keys; keys_were = keys;
    for (i = 0; i < 27u; i++) if (up >> i & 1u) ac_key_((int)i, 0);
    if (press >> BTN[7] & 1u) ac_btn(7, 1);             /* SAVE before what is pressed with it */
    for (i = 0; i < 14u; i++) if (i != 7u && press >> BTN[i] & 1u) ac_btn((int)i, 1);
    up = (btns_were | press) & ~btns; btns_were = btns;
    for (i = 0; i < 14u; i++) if (up >> BTN[i] & 1u) ac_btn((int)i, 0);
    for (i = 0; i < 7u; i++) { int32_t d = fm1_enc_take(ENC[i]); if (d) { ac_spin(dev_spin(i, d)); ac_enc((int)i, d); } }
    dt = m - shown;
    if (dt < 33u) return;
    shown = m;
    ac_load_is((int)(aca_cpu * 100u >> 8));
    fb = ac_draw(dt > 100u ? 0.1f : (float)dt * 0.001f);
    led = ac_lights();
    dev_lights();
    for (i = 0; i < 27u; i++) aca_led(14u + i, led[14u + i]);
    for (i = 0; i < 14u; i++) aca_led(BTN[i], led[i]);
    aca_blit(fb);
    dev_shown();
}

/* ---- the audio interrupt ---- */
static void app_audio_half(void) {}
static void aca_midi_in(void)                           /* clock, Start, Continue, Stop and notes: USB or TRS */
{
    uint32_t left = 64u;
    if (midi_in_overflow) { mi_r = mi_w; RING_PUBLISH(); midi_in_overflow = 0; }
    while (mi_r != mi_w && left--) {
        const uint32_t at = mi_r % MQ, q = midi_in_q[at], st = q >> 8 & 0xFFu, t = midi_in_time[at];
        if (midi_render_timed && (int32_t)(t - midi_render_time) > 0) break;   /* (a later block's) */
        mi_r++;
        if (st >= 0xF0u && st != 0xFEu && !dev_clock(st, midi_in_source[at] == 2u ? 9u : uh.on ? 2u + (midi_in_q[at] >> 4 & 7u) : 1u, fm1_ms)) { RING_PUBLISH(); continue; }   /* (another clock is followed) */
        if (st == 0xF8u) ac_clock_in(t, (float)FM1_TICKS_PER_US * 1000000.0f);
        else if (st == 0xFAu || st == 0xFBu) ac_start_in(st == 0xFBu);
        else if (st == 0xFCu) ac_stop_in();
        else if (st == 0xF2u) ac_song_at((int)(q >> 16 & 0x7Fu) | (int)(q >> 24 & 0x7Fu) << 7);
        if ((st & 0xF0u) == 0xB0u) ac_cc_in(midi_in_source[at] == 2u ? ac_FD_TRS : uh.on ? (int)(q >> 4 & 7u) : 0, (int)(q >> 16 & 0x7Fu), (int)(q >> 24 & 0x7Fu));
        if (st != 0xF8u && st < 0xFEu && st >= 0x80u) ac_heard((int)st, (int)(q >> 16 & 0x7Fu), (int)(q >> 24 & 0x7Fu));
        RING_PUBLISH();
    }
}
static void app_audio_block(int32_t *out, uint32_t n, uint32_t t_out)
{
    const float vol = (float)aca_master * (32767.0f / 1024.0f);
    static float left[2];
    const float *o;
    uint32_t i;
    (void)t_out;
    if (!ac_ring || aca_hush) { memset(out, 0, n * 8u); return; }
    aca_midi_in();
    o = ac_mix((int)n);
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
    aca_cpu = q8 > aca_cpu ? q8 : aca_cpu - ((aca_cpu - q8) >> 6);
    return q8;
}
#include "audio.c"
#include "fm1_flash.h"
#include "storage_hw.c"
static uint8_t flash_ok;
static int aca_put(const uint8_t *im)                   /* the image into the sector, read back; 1: right. The sound stops for the erase (0.05 - 0.3 s) */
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
        rc = FL_FAR(fl_erase4k_ram)(AC_SECTOR, &took);
        irq_restore(f);
        if (rc || fl_write(AC_SECTOR, im, ac_SAVE_N)) continue;
        for (i = 0; i < (uint32_t)ac_SAVE_N; i += sizeof b) {
            if (st_read(AC_SECTOR + i, b, sizeof b)) break;
            for (j = 0; j < sizeof b && b[j] == im[i + j]; j++) {}
            if (j < sizeof b) break;
        }
        if (i >= (uint32_t)ac_SAVE_N) return 1;
    }
    return 0;
}
static int aca_open(void) { return ac_save_open(flash_ok && !st_read(AC_SECTOR, ac_sv_im, ac_SAVE_N)); }

/* ---- the backup (the install page; any SysEx tool): F0 7D 'A' 'C' cmd .. F7, after Reel's (presets.c) ----
 * The page asks, the FM-1 answers, one message at a time; a chunk's number and a count are two bytes, the high seven bits first:
 *   01             the garden, please  -> 10 nh nl (n chunks follow; 0: nothing saved yet), then 11 ih il data each
 *   02 ih il data  chunk i of one to restore  -> 12 ih il
 *   03 [1]         written, if it is whole and sound -> 13 r (0 written, and playing from now on; 1 not whole or not sound, nothing written;
 *                  2 the flash refused it; 3 no flash; 4 another firmware's data is there: 03 01 writes over it)
 * A chunk: 56 bytes, packed 7 bits a byte, the lowest first: 64 bytes. A backup file is the restore's own messages */
#define AC_BK 56u
#define AC_BK_N 69u
typedef char aca_bk_fits[AC_BK * AC_BK_N >= ac_SAVE_N && AC_BK * (AC_BK_N - 1u) < ac_SAVE_N ? 1 : -1];
static uint8_t aca_bk[AC_BK * AC_BK_N] __attribute__((section(".pool"))), aca_got[(AC_BK_N + 7u) / 8u];
static uint32_t aca_bk_out = AC_BK_N;                    /* the next chunk to send (AC_BK_N: none) */
static void aca_send(uint32_t cmd, const uint8_t *d, uint32_t n)
{
    uint8_t m[80];
    uint32_t i, k = 5;
    m[0] = 0xF0; m[1] = 0x7D; m[2] = 'A'; m[3] = 'C'; m[4] = (uint8_t)cmd;
    for (i = 0; i < n && k < sizeof m - 1u; i++) m[k++] = d[i] & 0x7Fu;
    m[k++] = 0xF7;
    (void)ota_wire_send(m, k);
}
static int aca_sound(const uint8_t *im)                 /* is it a garden, whole? (through the engine's own look, in its buffer) */
{
    if (im[0] != 'A' || im[1] != 'C' || im[2] != 'H' || im[3] != '1') return 0;
    return ac_r32_(im + 4) == ac_crc_(im, ac_SAVE_N);
}
static uint32_t aca_restore(int over)
{
    uint32_t i;
    if (!flash_ok) return 3;
    for (i = 0; i < AC_BK_N; i++) if (!(aca_got[i >> 3] >> (i & 7u) & 1u)) return 1;
    if (!aca_sound(aca_bk)) return 1;
    if (ac_sv_host == ac_SV_OTHER && !over) return 4;
    ac_go(0);
    if (!aca_put(aca_bk)) return 2;
    aca_hush = 1; RING_PUBLISH();
    ac_boot(44100.0f, fm1_ticks());                     /* from the power-on's picture, with the new garden */
    ac_new_tunes(fm1_ticks());
    (void)aca_open();
    RING_PUBLISH(); aca_hush = 0;
    return 0;
}
static void aca_garden(void)                            /* each turn of the main loop */
{
    uint32_t n = aca_sx_n, i, acc = 0, nb = 0, k = 0;
    if (ac_save_due()) ac_save_done(aca_put(ac_sv_im));
    if (n) {
        const uint8_t *m = aca_sx + 3;                  /* (after 7D 'A' 'C') */
        if (aca_sx[1] == 'T') ac_travel_in(m, (int)(n - 3u));
        else if (m[0] == 0x01u) {
            uint8_t r[2] = {0, 0};
            memset(aca_bk, 0, sizeof aca_bk);
            aca_bk_out = AC_BK_N;
            if (flash_ok && !st_read(AC_SECTOR, aca_bk, ac_SAVE_N) && aca_sound(aca_bk)) { r[1] = AC_BK_N; aca_bk_out = 0; }
            aca_send(0x10u, r, 2);
        } else if (m[0] == 0x02u && n == 3u + 3u + 64u && !m[1] && m[2] < AC_BK_N) {
            uint8_t a[2];
            const uint32_t c = m[2];
            if (!c) memset(aca_got, 0, sizeof aca_got);
            aca_bk_out = AC_BK_N;                       /* (a backup going out stops) */
            for (i = 0; i < 64u && k < AC_BK; i++) {
                acc |= (uint32_t)(m[3 + i] & 0x7Fu) << nb; nb += 7u;
                if (nb >= 8u) { aca_bk[c * AC_BK + k++] = (uint8_t)acc; acc >>= 8; nb -= 8u; }
            }
            aca_got[c >> 3] |= (uint8_t)(1u << (c & 7u));
            a[0] = 0; a[1] = (uint8_t)c;
            aca_send(0x12u, a, 2);
        } else if (m[0] == 0x03u) {
            uint8_t r = (uint8_t)aca_restore(n > 4u && m[1] == 1u);
            if (r != 4u) memset(aca_got, 0, sizeof aca_got);
            aca_send(0x13u, &r, 1);
        }
        RING_PUBLISH();
        aca_sx_n = 0;
    }
    if (so_w - so_r + 27u <= SXQ) { uint8_t t[80]; const int k_ = ac_travel_next(t); if (k_) (void)ota_wire_send(t, (uint32_t)k_); }      /* a phrase, a message a turn */
    while (aca_bk_out < AC_BK_N && so_w - so_r + 24u <= SXQ) {   /* 24 packets a chunk: as there is room, never waiting */
        uint8_t d[2u + 64u];
        acc = nb = 0; k = 2;
        d[0] = 0; d[1] = (uint8_t)aca_bk_out;
        for (i = 0; i < AC_BK; i++) {
            acc |= (uint32_t)aca_bk[aca_bk_out * AC_BK + i] << nb; nb += 8u;
            while (nb >= 7u) { d[k++] = (uint8_t)(acc & 0x7Fu); acc >>= 7; nb -= 7u; }
        }
        aca_send(0x11u, d, k); aca_bk_out++;
    }
}
#include "ota.c"
#include "ota_hw.c"
static void app_boot_storage(void)                      /* only what an interrupted update left; the garden: aca_open, after ac_boot */
{
    uint32_t f = irq_save(), jid = FL_FAR(fl_jedec_ram)();
    flash_ok = jid == 0x856014u || jid == 0xB36014u;
    irq_restore(f);
    if (flash_ok) ota_boot_cleanup();
}
static int app_flash_ok(void) { return flash_ok; }
#include "main.c"
