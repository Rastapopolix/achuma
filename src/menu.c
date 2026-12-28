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
    {"MIDI CLOCK OUT", "CLOCK, START AND STOP BY USB. NOT WHILE IT FOLLOWS ANOTHER CLOCK."},
    {"MIDI SETS KEY", "A NOTE COMING IN SETS THE KEY ALL FOUR PLAYERS PLAY IN."},
    {"ABOUT", "WHO MADE IT, WHICH BUILD THIS IS, AND THE MANUAL FOR YOUR PHONE."}};
static const char *row_value(int i) { return i == M_COLOR ? look_name() : i == M_GROUND ? day_ ? "DAY" : "NIGHT" : i == M_CLOCK ? clk_out ? "ON" : "OFF" : i == M_KEYS ? key_in ? "ON" : "OFF" : ">"; }
static void menu_head(const char *l) { rect(0, 9, SW, 1, INK_G); if (say_t > 0.f) inv(2, 1, say_, INK_W); else text(1, 1, l, INK_G); }
static void mid_(int y, const char *s, int c) { text(60 - (len(s) * 6 - 1) / 2, y, s, c); }
static void menu_list(void)
{
    static char w[4][20]; menu_head("SETTINGS");
    for (int i = 0; i < ROWS; i++) {
        const char *v = row_value(i); int y = 12 + 11 * i, on = i == row_, x = 118 - len(v) * 6;
        if (on) rect(0, y, SW, 10, INK_W);
        text(2, y + 2, ROW[i].name, on ? INK_BG : INK_G); text(x, y + 2, v, on ? INK_BG : INK_G | D75);
    }
    for (int x = 0; x < SW; x += 2) dot(x, 67, INK_G | D45);
    words_(ROW[row_].says, w, 4, 71); rect(0, 109, SW, 1, INK_G); text(3, 112, "TAP SAVE TO KEEP", INK_G | D75);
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
static void menu_page(void) { if (menu_ == 1) menu_list(); else if (menu_ == 2) about_mark(); else if (menu_ == 3) about_words(); else about_code(); }
