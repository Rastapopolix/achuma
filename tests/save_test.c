/* SPDX-License-Identifier: GPL-3.0-only
 * The garden's saving, through the firmware's own main loop and flash driver on a simulated chip (tests/app_host.py). Each power-on is a fresh
 * process; the chip is shared memory. */
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
extern int fork(void); extern void _exit(int);
static struct { unsigned char nor[0x100000], file[8000]; int cut, ops, erases, bad, nfile; unsigned char img[3840]; } *C;      /* cut: the power goes at this operation */
unsigned sim_room = 100000; static unsigned sr = 1;
static unsigned rnd_(void) { sr ^= sr << 13; sr ^= sr >> 17; sr ^= sr << 5; return sr; }
static int dead_(void) { return C->cut && ++C->ops >= C->cut; }
int sim_erase(unsigned off) { int d = dead_(); unsigned i; if (off != 0xF9000u) C->bad++; for (i = 0; i < 4096; i++) C->nor[off + i] = d ? (unsigned char)(C->nor[off + i] | rnd_()) : 0xFF; C->erases++; if (d) _exit(99); return 0; }
int sim_prog(unsigned off, const unsigned char *p, unsigned n) { int d = dead_(); unsigned i; if (off < 0xF9000u || off + n > 0xF9F00u) C->bad++; for (i = 0; i < (d ? n / 2 : n); i++) C->nor[off + i] &= p[i]; if (d) _exit(99); return 0; }
int sim_read(unsigned off, unsigned char *p, unsigned n) { unsigned i; for (i = 0; i < n; i++) p[i] = C->nor[off + i]; return 0; }
static unsigned short scr[240 * 240];
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px) { unsigned i, j; for (j = 0; j < h; j++) for (i = 0; i < w; i++) scr[(y + j) * 240 + x + i] = px[j * w + i]; }
static void shot(const char *n) { char p[80]; FILE *f; unsigned i; snprintf(p, sizeof p, "build/app-%s.ppm", n); if (!(f = fopen(p, "wb"))) return; fprintf(f, "P6 240 240 255\n"); for (i = 0; i < 240 * 240; i++) { unsigned c = swap16(scr[i]); fputc((c >> 11) << 3, f); fputc((c >> 5 & 63) << 2, f); fputc((c & 31) << 3, f); } fclose(f); }

#define SXQ 64u                                            /* usb.c's */
static int fails; static void ok(const char *n, int v) { if (!v) { fails = 1; printf("FAIL %s\n", n); } }
static int died; static int broke;
#define BOOT(...) do { int st_, p_; fflush(stdout); C->ops = 0; if (!(p_ = fork())) { power_on(); __VA_ARGS__; fflush(stdout); _exit(fails); } waitpid(p_, &st_, 0); died = WIFEXITED(st_) && WEXITSTATUS(st_) == 99; if (!died && !(WIFEXITED(st_) && !WEXITSTATUS(st_))) { broke = 1; printf("  (line %d: %x)\n", __LINE__, st_); } } while (0)
static void frame(void) { int o[64]; int k; for (k = 0; k < 55; k++) app_audio_block(o, 32, 0); fm1_ms += 40; app_service(fm1_ms); app_frame(fm1_ms); }
static void wait_(int ms_) { for (; ms_ > 0; ms_ -= 40) frame(); }
static void power_on(void) { fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); app_master(1024); usb.config = 1; wait_(3000); }
enum { GLO_ = 5, HOME_ = 6, SAVE_ = 7, SEQ_ = 9, PLAY_ = 10, OD_ = 12, OU_ = 13 };
static const unsigned ID[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
static void hold(int b) { fm1_in.pressed |= 1u << ID[b]; fm1_in.buttons |= 1u << ID[b]; frame(); }
static void let(int b) { fm1_in.buttons &= ~(1u << ID[b]); frame(); }
static void tap(int b) { hold(b); let(b); }
static void enc(int id, int d) { fm1_in.enc_steps[id] = (short)d; frame(); }
static int says(const char *s) { return ac_say_t > 0 && !strcmp(ac_say_, s); }
/* a garden bred by hand: n kept, a second and a third player on, knobs turned, day */
static void grow(int n)
{
    int i; tap(SEQ_); for (i = 0; i < n; i++) { enc(6, i & 1 ? 1 : -1); tap(OU_); tap(OU_); ac_page_to(ac_PG_CROSS); }
    enc(1, 1); tap(HOME_); enc(6, 1); enc(6, 1); enc(2, 7); enc(3, -9); enc(1, 1); enc(6, 1); enc(0, 11); ac_page_to(ac_PG_MIDI); enc(2, 1); enc(3, 6); tap(HOME_); hold(HOME_); wait_(600); let(HOME_); enc(3, -1); for (i = 0; i < 7; i++) enc(2, 1); enc(3, 1); enc(2, 1); enc(3, 1); enc(2, 1); enc(3, 1); enc(2, 1); enc(2, 1); enc(3, 1); enc(2, 1); enc(3, 1); tap(HOME_); hold(SAVE_); tap(GLO_); let(SAVE_); tap(OU_); wait_(200);
}
static void look(unsigned char *to) { unsigned i; static unsigned char keep_[3840]; memcpy(keep_, ac_sv_im, 3840); ac_garden_out(); memcpy(to, ac_sv_im, 3840); for (i = 4; i < 12; i++) to[i] = 0; memcpy(ac_sv_im, keep_, 3840); }          /* (but its count and its CRC) */
static int same(void) { static unsigned char b[3840]; look(b); return !memcmp(b, C->img, 3840); }
static void other(void) { unsigned i; for (i = 0; i < 4096; i++) C->nor[0xF9000 + i] = i < 3840 ? (unsigned char)(i * 7 + 1) : 0xFF; memcpy(C->nor + 0xF9000, "RLP1", 4); }
static void blank(void) { unsigned i; for (i = 0; i < 4096; i++) C->nor[0xF9000 + i] = 0xFF; }
/* the page's side of the wire */
static void to_fm1(const unsigned char *m, int n) { int i; for (i = 0; i < n; i++) app_sysex_byte(m[i]); }
static int from_fm1(unsigned char *m) /* one whole message out of the USB queue, or 0 */
{
    static int at; int k;
    while (so_r != so_w) { unsigned q = sx_out_q[so_r++ % SXQ]; int cin = q & 15, n = cin == 4 || cin == 7 ? 3 : cin == 6 ? 2 : 1; for (k = 0; k < n; k++) m[at++] = (unsigned char)(q >> (8 + 8 * k)); if (cin != 4) { k = at; at = 0; return k; } }
    return 0;
}
static int answer(unsigned char *m, int cmd) { int i, n; for (i = 0; i < 40; i++) { if ((n = from_fm1(m)) && m[4] == cmd) return n; if (!n) app_service(fm1_ms); } return 0; }
static int restore(int over) /* what the page does with a file: its answer */
{
    unsigned char m[100], e[7] = {0xF0, 0x7D, 'A', 'C', 3, 1, 0xF7}; int at = 0, n;
    while (at < C->nfile) { n = C->file[at + 4] == 2 ? 72 : 6; if (C->file[at + 4] == 3) break; to_fm1(C->file + at, n); if (!answer(m, 0x12)) return -1; at += n; }
    if (over) to_fm1(e, 7); else { e[5] = 0xF7; to_fm1(e, 6); }
    return answer(m, 0x13) ? m[5] : -1;
}
int main(void)
{
    int k, n, lost = 0; (void)n;
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000); C = mmap(0, sizeof *C, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0); memset(C->nor, 0xFF, sizeof C->nor);

    BOOT(ok("an empty chip: nothing kept, and nothing written", !ac_S.count && !C->erases); grow(3); ok("three kept", ac_S.count == 3 && ac_S.on[1] && ac_day_); look(C->img); C->erases = 0; hold(SAVE_); let(SAVE_); wait_(200); ok("SAVE, stopped: written at once, and it says so", C->erases == 1 && says("SAVED")); shot("saved"));
    BOOT(ok("power off and on: the same garden", same() && ac_S.count == 3); ok("  by day, as it was, in its colours", ac_is_day() && ac_look_now() == ac_L_NEON); tap(PLAY_); wait_(2000); tap(PLAY_); hold(SAVE_); tap(OD_); let(SAVE_); ok("  undo starts afresh", says("NOTHING TO UNDO")); shot("back"));
    BOOT(C->erases = 0; tap(PLAY_); enc(3, 5); tap(SAVE_); ok("SAVE while playing: it waits", says("SAVES ON STOP")); look(C->img); wait_(4000); enc(3, 20); wait_(400); ok("  and writes nothing", !C->erases); tap(PLAY_); wait_(800); ok("  nor just after the stop", !C->erases); wait_(1500); ok("  then it does", C->erases == 1 && says("SAVED")));
    BOOT(ok("what was saved is what there was when SAVE was pressed", same()));
    BOOT(C->erases = 0; hold(SAVE_); wait_(1500); let(SAVE_); wait_(200); hold(SAVE_); tap(OD_); let(SAVE_); wait_(200); hold(SAVE_); tap(GLO_); let(SAVE_); wait_(2000); ok("held long, or with a button: no save", !C->erases));

    other(); C->erases = 0;
    BOOT(ok("another firmware's data: a fresh garden", !ac_S.count); grow(2); look(C->img); n = ac_page_; tap(SAVE_); wait_(200); shot("replace"); ok("  SAVE asks first", ac_sv_ask > 0 && !C->erases); tap(SEQ_); ok("  another button leaves it, and does nothing else", ac_sv_ask <= 0 && ac_page_ == n); wait_(2000); ok("  nothing written", !C->erases && C->nor[0xF9000] == 'R');
         tap(SAVE_); wait_(17000); ok("  left alone it goes away", ac_sv_ask <= 0 && !C->erases); tap(SAVE_); tap(SAVE_); wait_(200); ok("  SAVE twice: replaced", C->erases == 1 && says("SAVED")));
    BOOT(ok("  and there at the next power-on", same()); ok("  its MIDI too", ac_clk_out && ac_key_in && ac_out_[2] == 1 && ac_chan_[2] == 3); ok("  and what crow was set to", ac_cw_clk == 1 && ac_cw_glide == 5));

    for (k = 1; k < 40; k++) { /* the power goes at each operation of a save over a good garden */
        blank(); C->cut = 0; BOOT(grow(1); tap(SAVE_); wait_(200); look(C->img));
        C->cut = k; BOOT(enc(3, 9); tap(SAVE_); wait_(200)); C->cut = 0; if (!died) break;
        BOOT(if (same()) ok("  after a cut: a garden that is whole is the right one", ac_S.count == 1); else ok("  or a fresh start, never half of one", !ac_S.count);
             tap(PLAY_); wait_(500); tap(PLAY_); wait_(2000); grow(1); tap(SAVE_); tap(SAVE_); wait_(200); ok("  and it can save again", says("SAVED")); look(C->img));
        BOOT(ok("  which is there next time", same())); lost++;
    }
    ok("the power cut at every step of a save: it always starts, and saves again", k > 5 && k < 40);

    blank(); BOOT(grow(2); tap(SAVE_); wait_(200)); C->nor[0xF9000 + 700] ^= 4;
    BOOT(ok("a damaged garden: it says so, and starts afresh", ac_sv_host == ac_SV_TORN && !ac_S.count && !strcmp(ac_say_, "SAVE DAMAGED")); tap(SAVE_); wait_(200); ok("  and can save", says("SAVED")));

    blank(); BOOT(grow(24); ok("a full garden", ac_S.count == 24); tap(12); enc(1, -9); tap(8); enc(2, 1); tap(PLAY_); wait_(30000); wait_(30000); ok("  with seedlings playing", ac_S.slot[0] >= ac_WILD0 || ac_S.slot[1] >= ac_WILD0); tap(PLAY_); wait_(2000); look(C->img); tap(SAVE_); wait_(200); ok("  saved", says("SAVED")));
    BOOT(ok("  is all there", same() && ac_S.count == 24));
    BOOT(unsigned char m[100], a[6] = {0xF0, 0x7D, 'A', 'C', 1, 0xF7}; int c, i, got; to_fm1(a, 6); got = answer(m, 0x10); ok("backup: 69 parts", got && m[6] == 69); C->nfile = 0; for (c = 0; c < 69; c++) { got = answer(m, 0x11); if (got != 72 || m[6] != c) { ok("backup: every part, in order", 0); break; } m[4] = 2; for (i = 0; i < 72; i++) C->file[C->nfile++] = m[i]; } a[4] = 3; for (i = 0; i < 6; i++) C->file[C->nfile++] = a[i]);
    blank(); BOOT(ok("restore onto an empty FM-1", !restore(0)); wait_(3000); ok("  and it plays that garden at once", same()); tap(PLAY_); wait_(1000));
    BOOT(ok("  and at the next power-on", same()));
    other(); C->erases = 0; BOOT(ok("restore over another firmware's: refused", restore(0) == 4 && !C->erases); ok("  until it is told to", !restore(1) && C->erases == 1));
    C->file[72 * 9 + 30] ^= 1; C->erases = 0; BOOT(ok("a damaged file: refused, nothing written", restore(1) == 1 && !C->erases); C->nfile = 72 * 40; ok("half a file: too", restore(1) == 1 && !C->erases));
    blank(); BOOT(unsigned char m[100], a[6] = {0xF0, 0x7D, 'A', 'C', 1, 0xF7}; to_fm1(a, 6); ok("nothing saved: a backup says so", answer(m, 0x10) && !m[6]));
    ok("nothing ever written outside its own sector", !C->bad);
    printf(fails || broke ? "FAILED\n" : "the garden's saving: all passed (%d power cuts)\n", lost); return fails || broke;
}
