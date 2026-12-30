/* The settings, drawn: HOME held. Part of achuma.c's unit; the knobs and buttons in it are in ui.c (menu_enc, menu_btn). Tessera's list (its ui_menu.c):
 * what is set once and left alone. KNOB 1, SELECT or PRESETS a row, KNOB 2 its value, OCT+ the next value or in, OCT- back.
 * To add a row: an M_ in ui.c, its line in ROW (help.c), its value in row_value, what it does in row_set. */
#ifndef AC_BUILD
#define AC_BUILD "IN THE BROWSER"
#endif
#include "about.h"
static const char *note_(int n) { static char b[8]; tn_ = 0; ts_(KEYN[n % 12]); tv_(n / 12 - 1); for (int i = 0; i <= tn_; i++) b[i] = tb[i]; return b; }
static const char *row_value(int i)
{
    static const char *const LIT[7] = {"OFF", "LOW", "MID", "HIGH", "LOW+KEYS", "MID+KEYS", "HIGH+KEYS"}, *const OFF_[5] = {"NEVER", "5 MIN", "15 MIN", "30 MIN", "60 MIN"}, *const BAT[5] = {"LOW", "1 BAR", "2 BARS", "3 BARS", "USB"}, *const CK[5] = {"OFF", "OUT 1", "OUT 2", "OUT 3", "OUT 4"}, *const IN_N[INS] = {"OFF", "CLOCK", "KEY", "RESET"};
    switch (i) {
    case M_COLOR: return look_name();
    case M_GROUND: return day_ ? "DAY" : "NIGHT";
    case M_ACCEL: return accel_ ? "ON" : "OFF";
    case M_LIGHTS: return LIT[lights_ % 7];
    case M_DARK: return OFF_[dark_ % 5];
    case M_IDLE: return idle_ ? "LANDSCAPE" : "OFF";
    case M_POWER: return power_ < 0 ? "-" : BAT[power_ % 5];
    case M_HOST: return host_on ? "ON" : host_wants ? "..." : "OFF";
    case M_CLOCK: return clk_out ? "ON" : "OFF";
    case M_KEYS: return key_in ? "ON" : "OFF";
    case M_KEYCH: return key_ch ? num_(3, "CH", key_ch) : "ALL";
    case M_CWCLK: return CK[cw_clk % 5];
    case M_GLIDE: return cw_glide ? num_(3, "", cw_glide) : "OFF";
    case M_ZERO: return note_(cw_zero);
    case M_IN1: case M_IN2: return IN_N[cw_in[i - M_IN1] % INS];
    default: return ">";
    }
}
static void menu_head(const char *l) { rect(0, 9, SW, 1, INK_G); if (say_t > 0.f) inv(2, 1, say_, INK_W); else text(1, 1, l, INK_G); }
static void mid_(int y, const char *s, int c) { text(60 - (len(s) * 6 - 1) / 2, y, s, c); }
/* crow's four outputs, who has each: under the second list. A dim dash: nobody; an exclamation mark: more than one */
static void crow_outs(void)
{
    for (int o = 0; o < 4; o++) {
        int n = 0, who_ = 0; for (int p = 0; p < PLAYERS; p++) if (out_[p] == O_CROW && S.on[p]) { int c = chan_[p]; if (c >= CR_TRIG ? c - CR_TRIG == o : (c & 1) == o >> 1) { n++; who_ = p + 1; } }
        int ck = cw_clk == o + 1, x = 3 + 30 * o; static char d_[4][8]; tn_ = 0; tv_(o + 1); ts_(":"); if (n + ck > 1) ts_("!!"); else if (ck) ts_("CK"); else if (n) { ts_("P"); tv_(who_); } else ts_("-");
        for (int i = 0; i <= tn_; i++) d_[o][i] = tb[i]; text(x, 100, d_[o], n + ck > 1 ? INK_W : INK_G | (n || ck ? 0 : D75));
    }
}
static void bar_(int high, int first, int vis, int n)                    /* where in a list: a bar at its right */
{
    const int h = high * vis / n; for (int i = 11; i < 11 + high; i += 2) dot(118, i, INK_G | D45); rect(118, 11 + (high - h) * first / (n - vis), 2, h, INK_G | D75);
}
static void faders_page(void)                                            /* the links, eight in sight: a CC, what it sets, where the fader is */
{
    int top = lim(fd_at - 4, 0, FD_N - 8); menu_head("FADERS");
    for (int i = 0; i < 8; i++) {
        const int k = top + i, y = 12 + 11 * i, on = k == fd_at, v = fd_v[k]; const char *c;
        if (on) rect(0, y - 1, 116, 9, INK_W);
        text(2, y, fd_cc[k] == FD_NONE ? "-" : num_(0, "", fd_cc[k]), on ? INK_BG : INK_G); text(23, y, fd_name(fd_to[k]), on ? INK_BG : INK_G | (fd_to[k] ? 0 : D75));
        if (v) { c = num_(1, "", v - 1); text(115 - len(c) * 6, y, c, on ? INK_BG : INK_G | D75); }
    }
    bar_(87, top, 8, FD_N);
    text(2, 100, "FROM", INK_G | D75); text(32, 100, fd_whose(), INK_G | D75); if (fd_last() >= 0) { const char *c = num_(2, "CC", fd_last()); text(119 - len(c) * 6, 100, c, INK_G); }
    rect(0, 109, SW, 1, INK_G); text(3, 112, "SAVE + FADER: LEARN", INK_G | D75);
}
static void menu_list(void)                                              /* all of it at once. What a row is for: OCT+ held (help.c) */
{
    const int two = menu_ == ME_WIRES, a = two ? ROW2 : 0, n = two ? ROWS - ROW2 : ROW2;
    menu_head(two ? "MIDI + CROW" : "SETTINGS");
    const int vis = two ? 7 : 9, more = n > vis, wide = more ? 116 : SW, first = lim(row_ - a - vis / 2, 0, more ? n - vis : 0);      /* eleven dots apart, as Tessera's: the list moves with the row */
    for (int i = 0; i < vis && first + i < n; i++) {
        const int r = a + first + i, y = 12 + 11 * i, on = r == row_; const char *v = row_value(r);
        if (on) rect(0, y - 1, wide, 9, INK_W);
        text(2, y, ROW[r].name, on ? INK_BG : INK_G); text(wide - 1 - len(v) * 6, y, v, on ? INK_BG : INK_G | D75);
    }
    if (more) bar_(two ? 85 : 97, first, vis, n);
    if (two) { for (int x = 0; x < SW; x += 2) dot(x, 96, INK_G | D45); crow_outs(); }
    rect(0, 109, SW, 1, INK_G); text(3, 112, row_ == M_HOST && host_on ? host_words() : menu_new ? "HOLD OCT+ FOR HELP" : row_ == M_HOST ? "NOT KEPT" : row_ == M_POWER ? "" : "TAP SAVE TO KEEP", INK_G | D75);
}
/* COLOR: every look as a swatch, as Tessera's sheet: GARDEN's two, the one inks a box each, the sets four stripes; the one on is framed, its name under them.
 * By day only those that differ on paper */
static void menu_cols(void)
{
    const int cur = day_ ? LOOK[look_].as : look_; int a = 0, b = 0; menu_head("COLOR");
    text(2, 13, "PLANTS", INK_G | D75); text(2, 38, "ONE INK", INK_G | D75); text(2, 63, "A COLOR A PLAYER", INK_G | D75);
    for (int l = 0; l < LOOKS; l++) {
        const u8 *of = day_ ? LOOK[l].d : LOOK[l].n; int x, y, w, n; if (day_ && LOOK[l].as != l) continue;
        if (l == L_GARDEN) { x = 3; y = 24; w = 12; n = 2; } else if (l < L_MOSAIC) { x = 3 + 13 * a++; y = 49; w = 10; n = 1; } else { x = 3 + 29 * b++; y = 74; w = 6; n = 4; }
        for (int i = 0; i < n; i++) rect(x + w * i, y, w, 9, SWATCH(l == L_GARDEN && i ? day_ ? C_CHAR : K_WHITE : of[i]));
        if (l == cur) { const int f = w * n + 4; rect(x - 2, y - 2, f, 1, INK_W); rect(x - 2, y + 10, f, 1, INK_W); rect(x - 2, y - 2, 1, 13, INK_W); rect(x + f - 3, y - 2, 1, 13, INK_W); }
    }
    { const char *s = look_name(); big(60 - (len(s) * 12 - 2) / 2, 91, s, 8); }
    rect(0, 109, SW, 1, INK_G); text(3, 112, "TAP SAVE TO KEEP", INK_G | D75);
}
static const char *midi_says(char *b, u32 m)                             /* "NOTE C4 100 CH1" */
{
    int st = (int)(m & 255u), a_ = (int)(m >> 8 & 127u), v_ = (int)(m >> 16 & 127u), k = st >> 4; if (!m) return "-"; tn_ = 0;
    if (st >= 0xF0) ts_(st == 0xFA ? "START" : st == 0xFB ? "CONTINUE" : st == 0xFC ? "STOP" : "SYSTEM");
    else {
        if (k == 9 && v_) { ts_(KEYN[a_ % 12]); if (a_ > 11) tv_(a_ / 12 - 1); ts_(" ON"); } else if (k == 9 || k == 8) { ts_(KEYN[a_ % 12]); if (a_ > 11) tv_(a_ / 12 - 1); ts_(" OFF"); } else ts_(k == 11 ? "CC" : k == 14 ? "BEND" : k == 12 ? "PROGRAM" : "PRESSURE");
        if (k == 11) { ts_(" "); if (a_ > 99) ts_("1"); tv_(a_ % 100); }
        ts_(" CH"); tv_((st & 15) + 1);
    }
    for (int i = 0; i <= tn_; i++) b[i] = tb[i]; return b;
}
static void monitor(void)                                                /* what is there, and the last thing each way */
{
    static char a_[24], b_[24]; menu_head("MONITOR");
    text(3, 14, "MIDI IN", INK_G | D75); text(3, 24, midi_says(a_, seen_in), INK_G); text(3, 37, "MIDI OUT", INK_G | D75); text(3, 47, midi_says(b_, seen_out), INK_G);
    for (int x = 0; x < SW; x += 2) dot(x, 58, INK_G | D45);
    { const char *q = host_on ? host_words() : "HOST IS OFF"; int n = len(q); if (n < 16) text(3, 63, "USB", INK_G | D75); text(118 - n * 6, 63, q, hw_.n || crow_here ? INK_W : INK_G); }
    text(3, 75, "SENT", INK_G | D75); text(3, 84, *mon_out ? mon_out : "-", INK_G); text(33, 95, "", INK_G); text(3, 96, "IN", INK_G | D75); text(21, 96, *mon_in ? mon_in + (mon_in[0] == '^' ? 2 : 0) : "-", INK_G);
    rect(0, 109, SW, 1, INK_G); text(3, 112, "OCT-: BACK", INK_G | D75);
}
/* the mark. While the garden plays, a band of its lines leaves the ox on every beat and moves out a line a sixteenth, the bar's first in pink */
enum { RINGS = 26 };
static u8 rg_[RINGS]; static int rg_on, rg_at; static float rg_t;       /* a line's band: 0 none, 1 a beat's, 2 and 3 a bar's two */
static void rings(void)
{
    int s = now(), go_ = 0; if (!rg_on) { memset(rg_, 0, sizeof rg_); rg_on = 1; rg_at = s; rg_t = now_t; }
    if (run) { go_ = s != rg_at; rg_t = now_t; } else if (now_t - rg_t > .12f) { rg_t = now_t; go_ = 1; }
    if (go_) { for (int k = RINGS - 1; k; k--) rg_[k] = rg_[k - 1]; rg_[0] = !run || s < 0 ? 0 : !(s & 15) ? 2 : (s & 15) == 1 ? 3 : !(s & 3); }
    rg_at = s;
}
static void about_mark(void)
{
    static const u8 K[8] = {INK_BG, INK_L | D30, INK_L | D45, INK_L | D75, INK_L, INK_M, INK_X, INK_W}; int any = 0; rings(); for (int k = 0; k < RINGS; k++) any |= rg_[k];
    const int beat = mono_() ? INK_L | D75 : INK_L, bar = mono_() ? INK_W : INK_X;
    for (int i = 0; i < 14400; i++) {
        int v = MARK[i] & 7, r = MARK[i] >> 3, b = r < RINGS ? rg_[r] : 0, c = any && r < RINGS && v == 2 ? K[1] : K[v];
        if (b) { if (v) c = b == 1 ? beat : bar; else if (b < 3) c = (b == 1 ? INK_L : mono_() ? INK_W : INK_X) | D45; }
        fb[i] = (u8)c;
    }
}
static void about_words(void)
{
    static const char *const BY[4] = {"BY THEO DAINIS", "ON TESSERA'S", "PLATFORM, FROM", "MELODEE, FELUCCA"};
    big(25, 14, "ACHUMA", 6); mid_(34, AC_BUILD, INK_G);
    if (load_ >= 0) { static char l[8]; const char *n = num_(0, "", lim(load_, 0, 999)); int k = 0; while (n[k]) { l[k] = n[k]; k++; } l[k++] = '%'; l[k] = 0; text(33, 45, "LOAD", INK_G | D75); text(63, 45, l, INK_G | D75); }
    for (int x = 0; x < SW; x += 2) dot(x, 56, INK_G | D45);
    for (int i = 0; i < 4; i++) mid_(61 + 10 * i, BY[i], i ? INK_G | D75 : INK_G);
    mid_(101, "GPL-3.0", INK_G | D75); mid_(112, host_on ? "KNOB 1 > USB HOST" : "KNOB 1 > MANUAL", INK_G | D75);
}
static void about_usb(void)                                              /* what is on the port, then the platform's scan of it: for when something is not found */
{
    static char l_[HOST_ROWS][25]; menu_head("USB HOST"); host_turn(0); int n = host_lines();
    for (int i = 0; i < HOST_ROWS && host_line(hw_.top + i, l_[i]); i++) text(1, 13 + 9 * i, l_[i], hw_.top + i < hw_.n + hw_.crow ? INK_W : INK_G);
    rect(0, 109, SW, 1, INK_G); mid_(112, n > HOST_ROWS ? "KNOB 2 SCROLLS" : "KNOB 1 > MANUAL", INK_G | D75);
}
static void about_code(void)                                             /* dark on light, day and night, or a phone may not read it */
{
    int on = day_ ? INK_W : INK_BG, off = day_ ? INK_BG : INK_W; rect(0, 0, SW, SW, off);
    for (int y = 0; y < QR_N; y++) for (int x = 0; x < QR_N; x++) if (QR[y] >> (QR_N - 1 - x) & 1u) rect(16 + 3 * x, 12 + 3 * y, 3, 3, on);
    mid_(112, "KNOB 1 > THE MARK", on);
}
static void menu_page(void) { if (menu_ == ME_MARK) about_mark(); else if (menu_ == ME_WORDS) about_words(); else if (menu_ == ME_USB) about_usb(); else if (menu_ == ME_CODE) about_code(); else if (menu_ == ME_MON) monitor(); else if (menu_ == ME_COLS) menu_cols(); else if (menu_ == ME_FADERS) faders_page(); else menu_list(); }
