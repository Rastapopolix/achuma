/* The settings, drawn: HOME held. Part of achuma.c's unit; the knobs and buttons in it are in ui.c (menu_enc, menu_btn). Tessera's list (its ui_menu.c):
 * what is set once and left alone. KNOB 1, SELECT or PRESETS a row, KNOB 2 its value, OCT+ the next value or in, OCT- back.
 * To add a row: an M_ in ui.c, its line in ROW, its value in row_value, what it does in row_set. Under the list: what the row is. */
#ifndef AC_BUILD
#define AC_BUILD "IN THE BROWSER"
#endif
#include "about.h"
static const card_t ROW[ROWS] = {
    {"COLOR", "GARDEN, ONE INK, OR A COLOR A PLAYER. ALSO SAVE + OCT+."},
    {"DAY OR NIGHT", "DARK LINES ON PAPER, OR LIGHT ONES ON BLACK. ALSO SAVE + GLO."},
    {"KNOB ACCEL", "A FAST TURN GOES FURTHER, WHERE A KNOB HAS FAR TO GO."},
    {"LIGHTS", "THE KEYS AND BUTTONS THAT ARE NOT LIT."},
    {"SCREEN OFF", "AFTER THIS LONG UNTOUCHED. A TOUCH BRINGS IT BACK."},
    {"IDLE", "LANDSCAPE AFTER A MINUTE UNTOUCHED."},
    {"BATTERY", "OF THREE BARS. USB: IT IS NOT RUNNING ON IT."},
    {"MIDI + CROW", "THE CLOCKS, THE KEY, THE USB HOST, CROW."},
    {"MONITOR", "THE LAST THING IN AND OUT, BY MIDI AND CROW."},
    {"ABOUT", "WHO MADE IT, WHICH BUILD THIS IS, AND THE MANUAL FOR YOUR PHONE."},
    {"USB HOST", "THE USB PORT RUNS CROW OR MIDI GEAR. OFF AT EVERY POWER-ON."},
    {"MIDI CLOCK OUT", "CLOCK, START AND STOP. NOT WHILE IT FOLLOWS ANOTHER CLOCK."},
    {"MIDI SETS KEY", "A NOTE COMING IN SETS THE KEY ALL FOUR PLAYERS PLAY IN."},
    {"KEY CHANNEL", "WHERE MIDI SETS KEY LISTENS."},
    {"CROW CLOCK", "A PULSE A SIXTEENTH."},
    {"CROW GLIDE", "PITCH SLIDES, UP TO A SECOND."},
    {"CROW 0 VOLTS", "THE NOTE AT 0 V ON CROW'S OWN OUTPUTS."},
    {"CROW IN 1", "CLOCK: A PULSE A SIXTEENTH. KEY: ITS VOLTS. RESET: FROM THE TOP."},
    {"CROW IN 2", "CLOCK: A PULSE A SIXTEENTH. KEY: ITS VOLTS. RESET: FROM THE TOP."}};
static const char *note_(int n) { static char b[8]; tn_ = 0; ts_(KEYN[n % 12]); tv_(n / 12 - 1); for (int i = 0; i <= tn_; i++) b[i] = tb[i]; return b; }
static const char *row_value(int i)
{
    static const char *const LIT[4] = {"OFF", "LOW", "MID", "HIGH"}, *const OFF_[5] = {"NEVER", "5 MIN", "15 MIN", "30 MIN", "60 MIN"}, *const BAT[5] = {"LOW", "1 BAR", "2 BARS", "3 BARS", "USB"}, *const CK[5] = {"OFF", "OUT 1", "OUT 2", "OUT 3", "OUT 4"}, *const IN_N[INS] = {"OFF", "CLOCK", "KEY", "RESET"};
    switch (i) {
    case M_COLOR: return look_name();
    case M_GROUND: return day_ ? "DAY" : "NIGHT";
    case M_ACCEL: return accel_ ? "ON" : "OFF";
    case M_LIGHTS: return LIT[lights_ & 3];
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
/* crow's four outputs, who has each: under the rows about crow. A dim dash: nobody; an exclamation mark: more than one */
static void crow_outs(void)
{
    for (int o = 0; o < 4; o++) {
        int n = 0, who_ = 0; for (int p = 0; p < PLAYERS; p++) if (out_[p] == O_CROW && S.on[p]) { int c = chan_[p]; if (c >= CR_TRIG ? c - CR_TRIG == o : (c & 1) == o >> 1) { n++; who_ = p + 1; } }
        int ck = cw_clk == o + 1, x = 3 + 30 * o; static char d_[4][8]; tn_ = 0; tv_(o + 1); ts_(":"); if (n + ck > 1) ts_("!!"); else if (ck) ts_("CK"); else if (n) { ts_("P"); tv_(who_); } else ts_("-");
        for (int i = 0; i <= tn_; i++) d_[o][i] = tb[i]; text(x, 99, d_[o], n + ck > 1 ? INK_W : INK_G | (n || ck ? 0 : D75));
    }
}
static void menu_list(void)
{
    static char w[4][20]; static int top[2]; enum { SEEN = 5 }; const int two = menu_ == ME_WIRES, a = two ? ROW2 : 0, n = two ? ROWS - ROW2 : ROW2, at = row_ - a; int *t = &top[two];
    menu_head(two ? "MIDI + CROW" : "SETTINGS"); if (say_t <= 0.f) { tn_ = 0; static char q[8]; tv_(at + 1); ts_("/"); tv_(n); for (int i = 0; i <= tn_; i++) q[i] = tb[i]; text(120 - tn_ * 6, 1, q, INK_G | D75); }
    if (*t > at) *t = at; if (*t < at - SEEN + 1) *t = at - SEEN + 1;
    for (int i = 0; i < SEEN && *t + i < n; i++) {
        const int r = a + *t + i, y = 11 + 11 * i, on = r == row_; const char *v = row_value(r);
        if (on) rect(0, y, SW, 10, INK_W);
        text(2, y + 2, ROW[r].name, on ? INK_BG : INK_G); text(118 - len(v) * 6, y + 2, v, on ? INK_BG : INK_G | D75);
    }
    for (int x = 0; x < SW; x += 2) dot(x, 67, INK_G | D45);
    if (row_ == M_HOST && host_on) words_(crow_here ? "CROW IS CONNECTED." : "NO CROW FOUND YET.", w, 4, 71); else words_(ROW[row_].says, w, 4, 71);
    if (row_ == M_CWCLK || row_ == M_GLIDE) crow_outs();
    rect(0, 109, SW, 1, INK_G); text(3, 112, row_ == M_HOST ? "NOT KEPT" : row_ == M_POWER ? "" : "TAP SAVE TO KEEP", INK_G | D75);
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
    text(3, 63, "CROW", INK_G | D75); { const char *q = !host_on ? "HOST IS OFF" : crow_here ? "CONNECTED" : "NOT FOUND"; text(118 - len(q) * 6, 63, q, crow_here ? INK_W : INK_G); }
    text(3, 75, "SENT", INK_G | D75); text(3, 84, *mon_out ? mon_out : "-", INK_G); text(33, 95, "", INK_G); text(3, 96, "IN", INK_G | D75); text(21, 96, *mon_in ? mon_in + (mon_in[0] == '^' ? 2 : 0) : "-", INK_G);
    rect(0, 109, SW, 1, INK_G); text(3, 112, "OCT-: BACK", INK_G | D75);
}
static void about_mark(void)
{
    static const u8 K[8] = {INK_BG, INK_L | D30, INK_L | D45, INK_L | D75, INK_L, INK_M, INK_X, INK_W};
    for (int i = 0; i < 7200; i++) { fb[2 * i] = K[MARK[i] >> 4 & 7]; fb[2 * i + 1] = K[MARK[i] & 7]; }
    if (about_t < 3.f) { rect(0, 109, SW, 11, INK_BG); mid_(112, "KNOB 1 > BUILD", INK_G); }
}
static void about_words(void)
{
    static const char *const BY[4] = {"BY THEO DAINIS", "ON TESSERA'S", "PLATFORM, FROM", "MELODEE, FELUCCA"};
    big(25, 14, "ACHUMA", 6); mid_(34, AC_BUILD, INK_G);
    if (load_ >= 0) { static char l[8]; const char *n = num_(0, "", lim(load_, 0, 999)); int k = 0; while (n[k]) { l[k] = n[k]; k++; } l[k++] = '%'; l[k] = 0; text(33, 45, "LOAD", INK_G | D75); text(63, 45, l, INK_G | D75); }
    for (int x = 0; x < SW; x += 2) dot(x, 56, INK_G | D45);
    for (int i = 0; i < 4; i++) mid_(61 + 10 * i, BY[i], i ? INK_G | D75 : INK_G);
    mid_(101, "GPL-3.0", INK_G | D75); mid_(112, "KNOB 1 > MANUAL", INK_G | D75);
}
static void about_code(void)                                             /* dark on light, day and night, or a phone may not read it */
{
    int on = day_ ? INK_W : INK_BG, off = day_ ? INK_BG : INK_W; rect(0, 0, SW, SW, off);
    for (int y = 0; y < QR_N; y++) for (int x = 0; x < QR_N; x++) if (QR[y] >> (QR_N - 1 - x) & 1u) rect(16 + 3 * x, 16 + 3 * y, 3, 3, on);
}
static void menu_page(void) { if (menu_ == ME_MARK) about_mark(); else if (menu_ == ME_WORDS) about_words(); else if (menu_ == ME_CODE) about_code(); else if (menu_ == ME_MON) monitor(); else menu_list(); }
