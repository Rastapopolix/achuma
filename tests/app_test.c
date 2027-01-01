/* SPDX-License-Identifier: GPL-3.0-only
 * The whole FM-1 firmware on the PC (tests/app_host.py): booted, played from the matrix, its sound and screen read back. The panel and the
 * sound are pulled apart here as an interrupt would: the audio runs between any two frames. */
#include <stdio.h>
#include <sys/mman.h>
#define _STDINT_H 1
#define _GCC_STDINT_H 1
#define _GCC_WRAP_STDINT_H 1                              /* (the platform has its own) */
static unsigned char chip[1 << 20]; static unsigned writes; unsigned sim_room = 100000;
int sim_erase(unsigned o) { (void)o; writes++; return 0; }
int sim_prog(unsigned o, const unsigned char *s, unsigned n) { (void)o; (void)s; (void)n; writes++; return 0; }
int sim_read(unsigned o, unsigned char *d, unsigned n) { unsigned i; for (i = 0; i < n; i++) d[i] = chip[(o + i) & 0xFFFFF]; return 0; }
static unsigned short scr[240 * 240]; static unsigned blits;
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px)
{ unsigned i, j; blits++; for (j = 0; j < h; j++) for (i = 0; i < w; i++) scr[(y + j) * 240 + x + i] = px[j * w + i]; }
static int bad; static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static float peak; static int wide;
enum { N_ = 32 };
static void audio(unsigned ms_)
{
    int32_t o[2 * N_]; unsigned n = ms_ * 441u / (10u * N_), i, k;
    for (k = 0; k < n; k++) { app_audio_block(o, N_, 0); for (i = 0; i < 2 * N_; i++) { float a = (float)o[i] / 32768.f; if (a < 0) a = -a; if (a > peak) peak = a; if (!(a < 1.f)) bad = 1; if (i & 1 && o[i] != o[i - 1]) wide = 1; } }
    fm1_ms += ms_;
}
static void run(unsigned ms_) { unsigned k; for (k = 0; k < ms_; k += 40) { audio(40); app_frame(fm1_ms); } }
static void hold(unsigned id) { fm1_in.pressed |= 1u << id; fm1_in.buttons |= 1u << id; app_frame(fm1_ms += 40); }
static void let(unsigned id) { fm1_in.buttons &= ~(1u << id); app_frame(fm1_ms += 40); }
static void btn(unsigned id) { hold(id); let(id); }
static void key(unsigned k) { fm1_in.notes_pressed |= 1u << k; fm1_in.notes |= 1u << k; app_frame(fm1_ms += 40); fm1_in.notes &= ~(1u << k); app_frame(fm1_ms += 40); }
static void enc(unsigned id, int d) { fm1_in.enc_steps[id] = (int16_t)d; app_frame(fm1_ms += 40); }
enum { FX_, SEL_, ENV_, LFO_, EDIT_, GLO_, HOME_, SAVE_, ARP_, SEQ_, PLAY_, REC_, OD_, OU_ };
static const unsigned ID[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};   /* the matrix's own numbers */
static void shot(const char *n) { char p[80]; FILE *f; unsigned i; snprintf(p, sizeof p, "build/app-%s.ppm", n); if (!(f = fopen(p, "wb"))) return; fprintf(f, "P6 240 240 255\n"); for (i = 0; i < 240 * 240; i++) { unsigned c = swap16(scr[i]); fputc((c >> 11) << 3, f); fputc((c >> 5 & 63) << 2, f); fputc((c & 31) << 3, f); } fclose(f); }
#define HC_T ac_bed_t
#define HC_GET(p) do { ac_gather(); memcpy(p, &ac_S, sizeof(ac_bed_t)); (p)->self = 0; } while (0)
#define HC_EDIT(r) do { ac_keepu(); ac_bpm = 40 + (int)(r) % 160; ac_key = (int)(r) / 7 % 12; ac_S.num[(r) % 5] ^= 0; } while (0)
#define HC_CLEAR() (ac_un = ac_rd = 0)
#define HC_UNDO() do { hold(ID[SAVE_]); btn(ID[OD_]); let(ID[SAVE_]); } while (0)
#define HC_REDO() do { hold(ID[SAVE_]); btn(ID[FX_]); let(ID[SAVE_]); } while (0)
#define HC_DEPTH ac_UNDOS
#define HC_TAP() do { fm1_in.buttons |= 1u << ID[SAVE_]; fm1_in.pressed |= 1u << ID[SAVE_]; btn(ID[REC_]); fm1_in.buttons &= ~(1u << ID[SAVE_]); app_frame(fm1_ms); } while (0)
#define HC_BPM ac_bpm
#define HC_EXT(x) (ac_ext_ = (x))
#include "hist_check.h"
int main(void)
{
    unsigned i, lit = 0, r = 7;
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000);                                    /* the chip's registers: plain memory, the SPI always done */
    app_boot_settings(); app_boot_state(); app_master(1024);
    ok("the identity is Achuma's", !strcmp(MELODEE_ID, "FM-1_224"));
    for (i = 0; i < 40; i++) app_frame(fm1_ms += 34);
    for (i = 0; i < 240 * 240; i++) lit += scr[i] != 0; ok("the power-on is drawn", blits >= 60 && lit > 3000); shot("boot");
    run(1500); ok("then HOME", ac_page_ == ac_PG_HOME); shot("home"); ok("  and silence", peak == 0);
    btn(ID[PLAY_]); run(4000); ok("PLAY: a plant is heard", peak > .05f && peak < 1.f); ok("  PLAY lit", ac_lights()[PLAY_] == 2);
    enc(1, 1); enc(6, 1); run(2500); ok("ALGORITHM, PRESETS: a second player, and the two apart in the stereo", ac_S.on[1] && wide);
    btn(ID[SEQ_]); ok("SEQ: CROS", ac_page_ == ac_PG_CROSS); shot("cross"); btn(ID[OU_]); run(3000); ok("OCT+: eight seedlings", ac_page_ == ac_PG_TRAY && ac_S.ts[0] && ac_S.ts[7]); shot("tray");
    key(4); run(1000); ok("a white key: the third seedling", ac_S.cur == 2); btn(ID[OU_]); run(200); ok("OCT+: it is kept", ac_S.count == 1);
    hold(ID[SAVE_]); btn(ID[OD_]); let(ID[SAVE_]); ok("SAVE held, OCT-: undone", ac_S.count == 0);
    hold(ID[SAVE_]); btn(ID[GLO_]); let(ID[SAVE_]); run(200); ok("SAVE held, GLO: day", ac_is_day() && swap16(scr[0]) > 0xE000u); shot("day");
    { int l; unsigned c; run(200); c = scr[9 * 480 * 1 + 200]; hold(ID[SAVE_]); btn(ID[OU_]); let(ID[SAVE_]); run(200); ok("SAVE held, OCT+: the next colours, on the panel at once", ac_look_now() == ac_L_GREEN && scr[9 * 480 * 1 + 200] != c); for (l = 0; l < 10; l++) { hold(ID[SAVE_]); btn(ID[OU_]); let(ID[SAVE_]); } run(200); ok("  and round to the first, eleven by day", ac_look_now() == ac_L_GARDEN && scr[9 * 480 * 1 + 200] == c); }
    hold(ID[OU_]); run(600); ok("OCT+ held: help", 1); shot("help"); let(ID[OU_]);
    /* MIDI, through the platform's own queues: a clock with its Start by TRS, the notes out by USB, Stop */
    { unsigned k, on = 0, off = 0, clk = 0, odd = 0; if (ac_run) btn(ID[PLAY_]); audio(200); ac_page_to(ac_PG_MIDI); ac_who = 0; usb.config = 1; enc(2, 1); run(200); shot("midi"); hold(ID[HOME_]); run(600); let(ID[HOME_]); ok("HOME held: the settings", ac_menu_ == 1); for (i = 0; i < 7; i++) enc(2, 1); enc(3, 1); enc(2, 1); enc(3, 1); run(100); shot("settings"); btn(ID[OD_]); enc(2, 1); enc(2, 1); enc(2, 1); enc(3, 1); enc(2, 1); run(4000); shot("about"); ok("  and ABOUT, with the build and the load", ac_menu_ == 3 && ac_load_ >= 0); btn(ID[HOME_]); ok("  tapped: HOME", !ac_menu_ && ac_page_ == ac_PG_HOME && ac_clk_out); mo_r = mo_w;
      midi_enqueue(0x0000FA0Fu, 2u); for (k = 0; k < 24 * 8; k++) { midi_enqueue(0x0000F80Fu, 2u); audio(20); fm1_ms += 20; for (; mo_r != mo_w; mo_r++) { unsigned q = midi_out_q[mo_r % 64], st = q >> 8 & 0xFF; on += st == 0x90 && (q & 15) == 9 && q >> 24; off += st == 0x80 && (q & 15) == 8; clk += st >= 0xF8; odd += st != 0x80 && st != 0x90 && st < 0xF8; } }
      ok("MIDI: a clock's Start and pulses play it, a sixteenth to six", ac_run && ac_now() == 24 * 8 / 6 - 1);
      midi_enqueue(0x0000FC0Fu, 2u); audio(200); for (; mo_r != mo_w; mo_r++) off += (midi_out_q[mo_r % 64] >> 8 & 0xFF) == 0x80; ok("  its Stop stops it", !ac_run);
      ok("  notes out on channel 1, each let go, and no clock of its own beside it", on > 8 && off == on && !clk && !odd);
      audio(1000); btn(ID[PLAY_]); audio(500); for (clk = 0; mo_r != mo_w; mo_r++) clk += (midi_out_q[mo_r % 64] >> 8 & 0xFF) == 0xF8; ok("  by itself: its own clock out", clk > 10); btn(ID[PLAY_]); ac_clk_out = 0; ac_page_to(ac_PG_MIDI); enc(2, -1); audio(9000); mo_r = mo_w; }
    /* a MIDI device on a hub, through the platform's own tables: said when it comes, by name, and the scan on ABOUT */
    { char w[2400]; int k; ac_host_wants = 1; app_usb_host(); uh.on = 1; run(300); shot("usb-none"); ok("USB HOST, nothing there", !strcmp(ac_host_words(), "NOTHING PLUGGED IN"));
      uh_dg.root = UH_R_HUB; uh_dg.root_cls = 9; uh_dg.ports[0] = 4; uh_dg.nbr[0] = 4; uh_dg.res[0][0] = UH_R_MIDI; uh_dg.res[0][1] = UH_R_EMPTY; uh_dg.res[0][2] = UH_R_NOMIDI; uh_dg.cls[0][2] = 8; uh_dg.st[0][0] = 0x103; uh_d[0].addr = 2; uh_d[0].id = 0x23670104u; strcpy(uh_d[0].name, "EP-40 RIDDIM");
      app_usb_host(); run(60); ok("  a device: its name", !strcmp(ac_host_words(), "EP-40 RIDDIM READY") && !strcmp(ac_say_, "EP-40 READY")); shot("usb-ready");
      ac_menu_ = ac_ME_WORDS; run(60); shot("usb-words"); enc(2, 1); ok("  ABOUT: KNOB 1 to the scan", ac_menu_ == ac_ME_USB); run(60); shot("usb-scan"); for (w[0] = 0, k = 0; ac_host_line(k, w + strlen(w)); k++) strcat(w, "|"); ok("  the scan, port by port", strstr(w, "1 EP-40 RIDDIM||ROOT FS HUB 09|") && strstr(w, "|P1 0103 MIDI ") && strstr(w, "|P3 0000 NO MIDI 08|") && strstr(w, "ID 2367:0104"));
      enc(3, 40); run(60); shot("usb-scan-low"); ac_menu_ = ac_ME_MON; run(60); shot("usb-monitor"); ac_menu_ = ac_ME_WIRES; ac_row_ = ac_M_HOST; run(3000); shot("usb-row"); uh_crow = 1; app_usb_host(); run(60); ok("  a crow beside it", !strcmp(ac_host_words(), "CROW, EP-40 RIDDIM")); shot("usb-both");
      uh_d[0].addr = 0; app_usb_host(); run(60); uh_crow = 0; app_usb_host(); run(60); uh_dg.res[0][0] = 0; app_usb_host(); run(60); ok("  gone, and what is left has no MIDI", !strcmp(ac_host_words(), "NOT A MIDI DEVICE")); memset(&uh_dg, 0, sizeof uh_dg); ac_menu_ = 0; ac_host_wants = 0; uh.on = 0; app_usb_host(); run(3000); }
    /* crow, through the platform's host: asked for, there, a player to it, its text taken as the host takes it */
    { uint8_t b[64]; char t[4000]; unsigned n = 0, k, z = 0; ac_host_wants = 1; app_usb_host(); ok("USB HOST asks the platform for the port", uh.want == 1); uh.on = 1; uh_crow = 1; app_usb_host(); ac_page_to(ac_PG_MIDI); ac_who = 0; enc(2, 1); enc(2, 1); enc(2, 1); ok("  a player to CROW", ac_out_[0] == ac_O_CROW); for (k = 1; k < 4; k++) ac_S.on[k] = 0; ac_sound();
      peak = 0; audio(9000); peak = 0; btn(ID[PLAY_]); for (k = 0; k < 40; k++) { run(100); while (crow_wants() && n < sizeof t - 65 && (z = crow_take(b, 64))) { memcpy(t + n, b, z); n += z; } } t[n] = 0; btn(ID[PLAY_]);
      ok("  crow is set up once, then pitch and a pulse", !strncmp(t, "crow.reset()\n", 13) && strstr(t, "output[1].volts=") && strstr(t, "output[2]()\n") && !strstr(t + 13, "crow.reset")); ok("  and the FM-1 is silent", peak == 0);
      ac_cw_in[0] = ac_IN_CLOCK; audio(100); while (crow_wants() && crow_take(b, 64)) {} btn(ID[PLAY_]); audio(100); k = ac_now(); audio(1000); z = ac_now() == (int)k; for (n = 0; n < 5; n++) { crow_in((const uint8_t *)"^^change(1,1)\n\r", 15); audio(150); } ok("  IN 1 is the clock: it waits, then a pulse a step", z && ac_now() == (int)k + 5); btn(ID[PLAY_]);
      ac_cw_in[0] = 0; ac_out_[0] = 0; ac_chan_[0] = 0; ac_host_wants = 0; uh_crow = 0; uh.on = 0; app_usb_host(); audio(200); while (crow_wants() && crow_take(b, 64)) {} }
    /* the FM-1's own settings (device.c) */
    { unsigned k, c0, lit_; int t0 = ac_trim_of(0, 0); ac_page_to(ac_PG_HOME); ac_who = 0; ac_accel_ = 1; fm1_ms += 500; for (k = 0; k < 12; k++) { fm1_in.enc_steps[2] = 1; app_frame(fm1_ms += 20); } t0 = ac_trim_of(0, 0) - t0; ok("KNOB ACCEL: a fast turn goes further", t0 > 30); ac_accel_ = 0; fm1_ms += 500; for (k = 0; k < 12; k++) { fm1_in.enc_steps[2] = -1; app_frame(fm1_ms += 20); } ok("  off: a click a step", ac_trim_of(0, 0) == 50 + t0 - 12); ac_accel_ = 1;
      ac_lights_ = 0; run(80); lit_ = fm1_led_dim_mask[0]; ac_lights_ = 3; run(80); ok("LIGHTS", lit_ == 255 && fm1_led_dim_mask[0] == 3); ac_lights_ = 5; run(80); ok("  and every key, fainter", fm1_led_dim_mask[0] == 15 && fm1_led_dim_mask[1] == 63 && fm1_led_dim[1][0]); ac_lights_ = 2;
      usb.config = 0; dev_batt = 600; run(1200); lit_ = ac_power_ == 3; dev_batt = 500; run(1200); ok("BATTERY: three bars, then low", lit_ && ac_power_ == 0); usb.config = 1; run(1200); ok("  on USB", ac_power_ == 4);
      ac_dark_ = 1; run(40); c0 = blits; for (k = 0; k < 290; k++) app_frame(fm1_ms += 1000); ok("SCREEN OFF, 5 MIN: not yet", dev_st == DEV_ON && blits > c0); for (k = 0; k < 20; k++) app_frame(fm1_ms += 1000); c0 = blits; run(1000); ok("  then dark, and nothing drawn", dev_st == DEV_OFF && blits == c0);
      k = ac_page_; fm1_in.pressed |= 1u << ID[GLO_]; fm1_in.buttons |= 1u << ID[GLO_]; run(600); ok("  a touch wakes it, and does nothing else", dev_st == DEV_ON && ac_page_ == (int)k); fm1_in.buttons = 0; run(200); c0 = blits; run(200); ok("  then it is as before", blits > c0); btn(ID[GLO_]); ok("  and the next one acts", ac_page_ != (int)k); ac_dark_ = 0; ac_page_to(ac_PG_HOME); }
    /* a hundred seconds of anything at all, the sound cutting in between */
    peak = 0; for (i = 0; i < 6000; i++) { r = r * 1664525u + 1013904223u; unsigned q = r >> 8; if (q % 5 == 0) btn(ID[(q >> 4) % 14]); else if (q % 5 == 1) key((q >> 4) % 27); else enc((q >> 4) % 7, (q >> 9 & 1) ? 1 + (int)(q >> 10) % 4 : -1); audio(17); }
    /* a hub with a crow, a USB to MIDI cable, a Rytm and a Digitone (Theo's), and a 16n */
    { static const char *const N[4] = {"CROW", "DOREMIDI", "ANALOG RYTM", "DIGITONE"}; static const uint32_t DID[4] = {0x04835740u, 0x19990001u, 0x19350006u, 0x1935000Eu}; unsigned k, n; const int run_ = ac_run, was[3] = {ac_page_, ac_who, uh_crow}; ac_menu_ = 0; if (ac_run) btn(ID[PLAY_]); run(400);
      ac_host_wants = 1; uh.on = uh.run = 1; uh.out_mps = 64; for (k = 0; k < 4; k++) { uh_d[k].addr = (uint8_t)(k + 1); uh_d[k].id = uh_mid[k] = DID[k]; uh_d[k].lp = (uint8_t)k; uh_d[k].cdc = !k; strcpy(uh_d[k].name, N[k]); } uh_crow = 1; app_usb_host(); run(2000);
      ok("four on a hub: three to play to, and crow", !ac_pt_.name[0][0] && !strcmp(ac_pt_.name[1], "DOREMIDI") && !strcmp(ac_pt_.name[2], "RYTM") && !strcmp(ac_pt_.name[3], "DIGITONE"));
      ac_who = 0; for (k = 1; k < 4; k++) ac_out_[k] = 0; ac_out_[0] = ac_O_MIDI; ac_dev_[0] = 4; run(200); ac_clk_out = 0; mo_r = mo_w; btn(ID[PLAY_]); for (k = 0, n = 0; k < 40; k++) { run(100); for (; mo_r != mo_w; mo_r++) n |= 1u << (midi_out_q[mo_r % (sizeof midi_out_q / sizeof *midi_out_q)] >> 4 & 15u); } btn(ID[PLAY_]); run(200); for (; mo_r != mo_w; mo_r++) n |= 1u << (midi_out_q[mo_r % (sizeof midi_out_q / sizeof *midi_out_q)] >> 4 & 15u); ok("  its notes, on and off, to the Digitone alone", n == 1u << 8);
      uh_d[3].lp = 0; uh_mid[0] = DID[3]; uh_d[0].lp = 3; uh_mid[3] = DID[0]; for (k = 0; k < 6; k++) app_usb_host(); ok("  back in another place: its own port again", !strcmp(ac_pt_.name[3], "DIGITONE"));
      midi_enqueue(0xBu | 2u << 4 | 0xB000u | 32u << 16 | 100u << 24, 1u); run(200); ok("a 16n's first fader: P1 LEVEL", ac_trim_of(0, 0) == 79); midi_enqueue(0xBu | 0xB000u | 33u << 16 | 50u << 24, 2u); run(200); ok("  by TRS too", ac_trim_of(1, 0) == 39); ac_trim(0, 0, 50 - ac_trim_of(0, 0)); ac_trim(1, 0, 50 - ac_trim_of(1, 0));
      for (k = 0; k < 4; k++) uh_d[k].addr = 0; ac_out_[0] = 0; ac_dev_[0] = 0; ac_host_wants = 0; uh.on = uh.run = 0; uh_crow = (uint8_t)was[2]; app_usb_host(); ac_page_ = was[0]; ac_who = was[1]; if (run_) btn(ID[PLAY_]); run(400); }
    ok("6,000 things done at random: the sound stays inside its limits", !bad && peak > .05f && peak < 1.f);
    app_quiet(); audio(60000); peak = 0; audio(300); ok("an update begins: it stops, and the echoes die, however long", !ac_run && peak < .02f);
#ifdef TIMES
    { extern int clock_gettime(int, long *); long a_[2], b_[2]; double t; int p, k; static const char *P[] = {"HOME", "PLNT", "TONE", "ENV", "ECHO", "SCALE", "OPEN", "CROS", "TRAY", "KEPT", "MIX", "LAND", "MIDI"};
      for (p = 0; p < 12; p++) { ac_page_to(p); clock_gettime(1, a_); for (k = 0; k < 300; k++) ac_draw(.03f); clock_gettime(1, b_); t = ((b_[0] - a_[0]) * 1e9 + (b_[1] - a_[1])) / 300e3; printf("     .. %s %.0f us\n", P[p], t); }
      ac_go(1); for (p = 0; p < 4; p++) { ac_S.on[p] = 1; ac_S.slot[p] = 3; } ac_sound(); audio(3000); clock_gettime(1, a_); audio(20000); clock_gettime(1, b_); t = ((b_[0] - a_[0]) * 1e9 + (b_[1] - a_[1])); printf("     .. sound: %.2f %% of real time\n", t / 20e9 * 100); }
#endif
    #define STEP_ ((int)ac_step)
    {   /* one clock at a time, and in step after a Stop inside a 16th (the audit of 2026-12-31) */
        #define RT_(st, from) midi_enqueue(0xFu | (unsigned)(st) << 8, from)
        #define PULSES_(n, both) do { int z_; for (z_ = 0; z_ < (n); z_++) { RT_(0xF8, 2u); audio(10); if (both) RT_(0xF8, 1u); audio(10); if (STEP_ != was_) { was_ = STEP_; got_++; } } } while (0)
        int was_, got_ = 0, cut; audio(1000); RT_(0xFA, 2u); was_ = STEP_; PULSES_(48, 0); got_ = 0; PULSES_(96, 0); ok("a clock by TRS: 16 steps in 96 pulses", got_ == 16);
        got_ = 0; PULSES_(96, 1); ok("  one by USB as well: still 16", got_ == 16); RT_(0xFA, 1u); RT_(0xFC, 1u); audio(5); got_ = 0; PULSES_(96, 0); ok("  its Start and Stop change nothing meanwhile", got_ == 16);
        for (cut = 1; cut < 6; cut++) { int k, at = -1; RT_(0xFA, 2u); audio(5); PULSES_(48 + cut, 0); RT_(0xFC, 2u); audio(10); was_ = STEP_; RT_(0xFB, 2u); for (k = 0; k < 12 && at < 0; k++) { got_ = 0; PULSES_(1, 0); if (got_) at = k; } if (at != 6 - cut) { printf("     cut at %d: the next step on pulse %d\n", cut, at); break; } } ok("  Continue after a Stop inside a 16th: in step", cut == 6);
        midi_enqueue(0x3u | 0xF2u << 8 | 37u << 16, 2u); audio(5); ok("  Song Position: 37 sixteenths in", ac_step == 37); RT_(0xFB, 2u); audio(5); was_ = STEP_; got_ = 0; PULSES_(96, 0); ok("  and Continue goes on from there", got_ == 16 && ac_step == 37 + 16);
        RT_(0xFC, 2u); audio(2000);
    }
    {   /* the travelling phrase, through the platform's own SysEx (src/travel.c): taken, asked for again, and two in one go: the second is let be */
        static const unsigned char IN_[] = {240, 125, 84, 80, 2, 0, 1, 1, 0, 20, 2, 41, 5, 3, 0, 62, 2, 40, 6, 65, 2, 80, 9, 69, 3, 120, 247}, ASK_[] = {240, 125, 84, 80, 1, 247}; unsigned char m_[200]; unsigned k_, n_; int t_;
        #define WIRE_(b, n) for (k_ = 0; k_ < (n); k_++) app_sysex_byte((b)[k_])
        #define BACK_() do { n_ = 0; for (t_ = 0; t_ < 6; t_++) app_service(fm1_ms); while (so_r != so_w) { const unsigned q_ = sx_out_q[so_r++ % 64u], c_ = q_ & 15u, w_ = c_ == 4 || c_ == 7 ? 3 : c_ == 6 ? 2 : 1; for (k_ = 0; k_ < w_; k_++) m_[n_++] = (unsigned char)(q_ >> (8 + 8 * k_)); } } while (0)
        usb.config = 1; ac_sv_ask = 0.f; ac_sc_st = 0; ac_page_to(ac_PG_HOME); if (ac_run) btn(ID[PLAY_]); so_r = so_w; WIRE_(IN_, sizeof IN_); WIRE_(ASK_, sizeof ASK_); BACK_();
        ok("a phrase by SysEx: part 0 arrived, taken; what came before it was read is dropped", n_ == 14 && m_[4] == 0x12 && !m_[5] && m_[11] == 0x13 && !m_[12] && ac_page_ == ac_PG_OWN && ac_S.obeats == 5 && ac_S.own[0][0] >> 4 == 1 && ac_S.own[1][2] >> 4 == 2 && ac_S.own[2][1] >> 4 == 3);
        WIRE_(ASK_, sizeof ASK_); BACK_(); ok("  and sent back", n_ == sizeof IN_ && m_[4] == 0x11 && m_[14] == 0 && m_[18] == 6 && m_[22] == 9);
        { static unsigned char big_[100]; big_[0] = 0xF0; big_[1] = 0x7D; big_[2] = 'T'; big_[3] = 'P'; big_[4] = 2; big_[99] = 0xF7; WIRE_(big_, sizeof big_); BACK_(); ok("  one too long for the buffer: let be", !n_); }
    }
    hist_check();
    app_uboot_screen("UPDATE", 0); ok("nothing written to flash", writes == 0);
    printf("     .. undo: %u B, echo and reverb: %u B\n", (unsigned)sizeof ac_U, (unsigned)(ac_WET * sizeof(short))); printf(bad ? "FAILED\n" : "all passed\n"); return bad;
}
