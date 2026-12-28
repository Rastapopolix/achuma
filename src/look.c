/* The colours: GARDEN (green cacti, the rest white), Tessera's nine mono inks (one ink for everything), and its four MOSAIC sets (a colour a player). Part of
 * achuma.c's unit. The drawing knows none of them: it writes inks by what they are for (screen.c), and colours() says what each is now, in any strength.
 * The colours are Tessera's (tools/gen_ui_palettes.py), on paper its LIGHT_INKS. By day some inks are the same, and it shows one of each, as it does.
 * Colour says nothing alone: in one ink a playing plant dims, so that its lit beat stands out, and a flower is shades of the ink. */
enum { L_GARDEN, L_GREEN, L_YELLOW, L_WHITE, L_BLUE, L_RED, L_ORANGE, L_PINK, L_HOT, L_LILAC, L_MOSAIC, L_SUNSET, L_OCEAN, L_NEON, LOOKS };
enum { K_WHITE, K_GREEN, K_YELLOW, K_BLUE, K_RED, K_ORANGE, K_PINK, K_HOT, K_LILAC, K_TURQ, K_CYAN, K_MAGENTA, K_LIME, K_AMBER, K_N };
static const u8 NIGHT_[K_N][3] = {{240,240,240}, {96,255,128}, {255,208,32}, {136,192,255}, {255,112,100}, {255,144,40}, {255,176,216}, {255,88,176}, {192,150,255}, {64,224,208}, {0,230,255}, {255,90,230}, {180,255,0}, {255,140,0}};
enum { C_CHAR, C_SEPIA, C_FOREST, C_NAVY, C_CRIMSON, C_PLUM, C_TEAL, C_BLACK, C_N };
static const u8 PAPER_[C_N][3] = {{34,34,34}, {100,60,8}, {16,84,34}, {30,50,140}, {140,16,46}, {100,40,130}, {0,80,84}, {0,0,0}};
/* one ink: night, day, and by day the look that stands for it. A set: P1 to P4 at night, then by day; peruvianus, P4's to start with, has the blue, as it grows */
static const struct { const char *name; u8 n[4], d[4], as; } LOOK[LOOKS] = {
    {"GARDEN", {K_GREEN}, {C_FOREST}, L_GARDEN}, {"GREEN", {K_GREEN}, {C_FOREST}, L_GREEN}, {"YELLOW", {K_YELLOW}, {C_SEPIA}, L_YELLOW}, {"WHITE", {K_WHITE}, {C_BLACK}, L_WHITE},
    {"BLUE", {K_BLUE}, {C_NAVY}, L_BLUE}, {"RED", {K_RED}, {C_CRIMSON}, L_PINK}, {"ORANGE", {K_ORANGE}, {C_SEPIA}, L_YELLOW}, {"PINK", {K_PINK}, {C_CRIMSON}, L_PINK},
    {"HOT PINK", {K_HOT}, {C_CRIMSON}, L_PINK}, {"LILAC", {K_LILAC}, {C_PLUM}, L_LILAC},
    {"MOSAIC", {K_GREEN, K_YELLOW, K_HOT, K_BLUE}, {C_FOREST, C_SEPIA, C_CRIMSON, C_NAVY}, L_MOSAIC}, {"SUNSET", {K_YELLOW, K_ORANGE, K_HOT, K_LILAC}, {C_CHAR, C_SEPIA, C_CRIMSON, C_PLUM}, L_SUNSET},
    {"OCEAN", {K_GREEN, K_TURQ, K_LILAC, K_BLUE}, {C_FOREST, C_TEAL, C_PLUM, C_NAVY}, L_OCEAN}, {"NEON", {K_LIME, K_AMBER, K_MAGENTA, K_CYAN}, {C_FOREST, C_SEPIA, C_PLUM, C_TEAL}, L_NEON}};
static int col_day, col_who = -1;                                 /* on the screen now: paper, and whose page it is in a set (-1: all four's). look_ (ui.c) is the look */
static int mosaic(void) { return look_ >= L_MOSAIC; }
static int mono_(void) { return look_ > L_GARDEN && look_ < L_MOSAIC; }
static int plant_ink(int p, int plays) { return mono_() && plays ? INK_NOW : INK_P + p; }     /* a plant of player p's */
static int label_ink(int p) { return mosaic() ? INK_P + p : INK_G; }      /* what is a player's, beside its plant */
static const char *look_name(void) { int l = day_ ? LOOK[look_].as : look_; return day_ && l == L_WHITE ? "BLACK" : LOOK[l].name; }
static void look_step(int s) { if (day_) look_ = LOOK[look_].as; do look_ = (look_ + LOOKS + s) % LOOKS; while (day_ && LOOK[look_].as != look_); }
typedef char looks_fit[LOOKS == LOOKS_ ? 1 : -1];
#define SWATCH(c) (40 + (c))
static u8 cols_[128 * 3]; static int col_was = -1; static u32 col_rev;
/* red, green, blue of every byte the screen may hold. After draw() or install(); col_rev goes up when they change */
EXPORT(colours) const u8 *colours(void)
{
    static const u8 S_[2][8] = {{100, 75, 60, 45, 30, 30, 30, 30}, {100, 85, 65, 50, 35, 35, 35, 35}}; int sheet = menu_ == ME_COLS, is = look_ | col_day << 4 | (col_who + 1) << 5 | sheet << 8; if (is == col_was) return cols_;
    const u8 (*K)[3] = col_day ? PAPER_ : NIGHT_, *of = col_day ? LOOK[look_].d : LOOK[look_].n, *bg = col_day ? (const u8 *)"\354\350\334" : (const u8 *)"\0\0\0";
    int white = col_day ? C_CHAR : K_WHITE, green = col_day ? C_FOREST : K_GREEN, yellow = col_day ? C_SEPIA : K_YELLOW, pink = col_day ? C_CRIMSON : K_HOT;
    for (int v = 0; v < 128; v++) {
        int k = v & 71, c = of[0], much = 100;
        if (mono_()) { if (k == INK_M) much = 45; else if (k == INK_X) much = 60; else if (k == INK_NOW) much = 65; }
        else if (k == INK_G) c = mosaic() && col_who >= 0 ? of[col_who] : white;
        else if (k == INK_W) c = white; else if (k == INK_M || k == INK_S) c = yellow; else if (k == INK_X) c = pink; else if (k == INK_L) c = green;
        else if (k >= INK_P && mosaic()) { if (k < INK_P + PLAYERS) c = of[k - INK_P]; else { c = white; much = 60; } }
        much = k == INK_BG ? 0 : much * S_[col_day][v >> 3 & 7];
        for (int i = 0; i < 3; i++) cols_[3 * v + i] = (u8)((K[c][i] * much + bg[i] * (10000 - much) + 5000) / 10000);
    }
    if (sheet) for (int c = 0; c < (col_day ? C_N : K_N); c++) memcpy(cols_ + 3 * SWATCH(c), K[c], 3);      /* the sheet of colours shows them all at once, in strengths nothing else uses */
    col_was = is; col_rev++; return cols_;
}
EXPORT(colours_rev) u32 colours_rev(void) { colours(); return col_rev; }
EXPORT(look_now) int look_now(void) { return look_; }
EXPORT(set_look) void set_look(int l) { look_ = lim(l, 0, LOOKS - 1); }
