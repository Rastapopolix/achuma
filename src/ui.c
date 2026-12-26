/* The panel and the pages. SELECT turns the pages; KNOB 1-4 set what a page shows; SEL does its one act.
 *   PLNT  PRESETS the plant, ALGORITHM the player          LEVEL TONE DECAY ECHO: 50 is as it grew, and nothing here is inherited
 *   CROS  PRESETS the mother, ALGORITHM the father         MOTH FATH MUT SOW, SEL sows; a white key holds one of the mother's beats
 *   TRAY  PRESETS or a white key hears one                 KNOB 2 grows it from its mother, SEL keeps it, REC composts it
 *   LAND  the stand, ALGORITHM open pollination            BPM KEY SCALE ECHO, shown while one turns
 * Buttons by their bit: 1 SEL, 4 EDIT, 5 GLO, 6 HOME, 7 SAVE, 9 SEQ, 10 PLAY, 11 REC, 12 OCT-, 13 OCT+. SAVE + OCT-: undo. SAVE + GLO: day, night. */
enum { FOUND = 4, KEEP = 24, KEPT0 = FOUND, SLOTS = KEPT0 + KEEP, TRAY0 = 100, MOM = 108, GROWN = 109, WILD0 = 110, SPARE = 114, UNDOS = 6, WHOLE = 9 };      /* MOM: the tray's mother; WILD0: a player's seedling from open pollination */
enum { T_NONE, T_NEW, T_KEPT, T_GONE };
typedef struct { plant_t kept[KEEP], tray[8], mom, wild[PLAYERS]; unsigned short held; u8 wgen[PLAYERS], home[PLAYERS], self, num[KEEP], gen[KEEP], ts[8], tm, tf, tgen, mum, dad, cur, count, nextn, tslot[8], slot[PLAYERS], on[PLAYERS]; } bed_t;
static bed_t S, U[UNDOS]; static int un, page_, who, bpm = 96, mut = 20, echo = 80, hot = -1, save_, day_, grow_ = WHOLE, open_, turn_, mark_; static float hot_t, now_t, boot_t, say_t; static u32 stir_ = 1; static const char *say_ = "";
static const u8 WHITE8[9] = {0, 2, 4, 6, 7, 9, 11, 12, 14};
static const char *const LONG_[4] = {"PACHANOI", "SCOPULICOLA", "BRIDGESII", "PERUVIANUS"}, *const SHORT_[4] = {"PACH", "SCOP", "BRDG", "PERU"};
static const char *const KEYN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, *const SCN[5] = {"MIN5", "DOR", "MIN", "MAJ5", "PHRY"};

static char nb[4][8];
static const char *num_(int i, const char *pre, int v) { char *o = nb[i]; int n = 0; while (*pre) o[n++] = *pre++; if (v > 99) o[n++] = (char)('0' + v / 100); if (v > 9) o[n++] = (char)('0' + v / 10 % 10); o[n++] = (char)('0' + v % 10); o[n] = 0; return o; }
static const char *name4(int i, int s) { return s < FOUND ? SHORT_[s] : num_(i, "N", S.num[s - KEPT0]); }
static int gen_of(int s) { return s < FOUND ? 0 : s >= WILD0 ? S.wgen[s - WILD0] : S.gen[s - KEPT0]; }
static int exists(int s) { return s < FOUND || (s < SLOTS && S.num[s - KEPT0]); }
static int nudge(int s, int d) { for (int k = 1; k <= SLOTS; k++) { int q = s + d * k; if (q < 0 || q >= SLOTS) return s; if (exists(q)) return q; } return s; }
static void told(const char *s) { say_ = s; say_t = 1.6f; }
static void kin(int s)                                                  /* what is rare about a plant, said when it is chosen */
{
    static const char *const W[8] = {"", "CRESTED", "MONSTROSE", "CREST, MONSTROSE", "VARIEGATED", "CRESTED, VARIEGATED", "MONSTR, VARIEGATED", "CREST MONSTR VARIEG"};
    look_t l; express(&plants[s], &l); if (l.kind) told(W[l.kind & 7]); else say_t = 0.f;
}
static char tb[24]; static int tn_;                                    /* a message put together */
static void ts_(const char *s) { while (*s) tb[tn_++] = *s++; tb[tn_] = 0; }
static void tv_(int v) { if (v > 9) tb[tn_++] = (char)('0' + v / 10); tb[tn_++] = (char)('0' + v % 10); tb[tn_] = 0; }
static void forget(int i) { for (un--; i < un; i++) { U[i] = U[i + 1]; __asm__ volatile(""); } }       /* (the asm: or clang makes it a memmove, which there isn't one of) */
static void keepu(void) { if (un == UNDOS) forget(0); U[un++] = S; }

static void put(void)                                                   /* the bed's plants to where the engine reads them */
{
    for (int i = 0; i < KEEP; i++) plants[KEPT0 + i] = S.kept[i];
    for (int i = 0; i < 8; i++) plants[TRAY0 + i] = S.tray[i];
    plants[MOM] = S.mom; for (int p = 0; p < PLAYERS; p++) plants[WILD0 + p] = S.wild[p];
}
static int shown(void) { return graft(MOM, TRAY0 + S.cur, grow_, GROWN) > grow_ ? GROWN : TRAY0 + S.cur; }          /* the chosen seedling, as far as it is grown */
static void sound(void)                                                 /* what each player should hold now, at the next beat */
{
    for (int p = 0; p < PLAYERS; p++) {
        int s = S.slot[p]; if (page_ == PG_TRAY && p == who && S.ts[S.cur] != T_NONE) s = shown();
        if (!S.on[p] && s < TRAY0) pl[p].on = pl[p].next = 0; else play_soon(p, s);
    }
}
static u32 stir(void) { stir_ = stir_ * 1664525u + 1013904223u + (u32)(now_t * 1000.f); return stir_ >> 3 | 1u; }
static void sow(void)
{
    if (S.mum == S.dad && S.mum >= FOUND) { told("IT NEEDS ANOTHER"); return; }
    keepu(); int a = gen_of(S.mum), b = gen_of(S.dad); S.tgen = (u8)lim((a > b ? a : b) + 1, 1, 99); S.tm = S.mum; S.tf = S.dad;
    S.mom = plants[MOM] = plants[S.mum]; grow_ = WHOLE;
    for (int k = 0; k < 8; k++) {
        for (int go_ = 0, twin = 1; twin && go_ < 8; go_++) {            /* a twin of one already in the tray is sown again; after eight goes it may stay, so a line can still breed true */
            cross(S.mum, S.dad, TRAY0 + k, stir(), mut); for (int r = 0, t = 0; r < RIBS; r++) if (S.held >> r & 1) t = hold(S.mum, r, TRAY0 + k, t);
            twin = 0; for (int j = 0; j < k; j++) twin |= alike(TRAY0 + k, TRAY0 + j);
        }
        S.tray[k] = plants[TRAY0 + k]; S.ts[k] = T_NEW; S.tslot[k] = 0;
    }
    S.cur = 0; page_ = PG_TRAY; sound(); kin(TRAY0);
}
static int bench(const plant_t *p, int gen)                             /* a plant to the kept ones, and to the player */
{
    int i = 0; while (i < KEEP && S.num[i]) i++;
    if (i == KEEP) { told("NO ROOM: 24 KEPT"); return 0; }
    plant_t k = *p; keepu(); S.kept[i] = k; S.num[i] = S.nextn; S.nextn = (u8)(S.nextn % 99 + 1); S.gen[i] = (u8)gen; S.count++; S.slot[who] = (u8)(KEPT0 + i); S.on[who] = 1; put();
    tn_ = 0; ts_("KEPT, NO. "); tv_(S.num[i]); told(tb); return 1;
}
static void keep(void)
{
    if (page_ == PG_PLANT) { if (bench(&S.wild[who], S.wgen[who])) sound(); return; }
    if (S.ts[S.cur] == T_KEPT) { told("KEPT ALREADY"); return; }
    if (S.ts[S.cur] == T_NONE) { told("SOW FIRST"); return; }
    if (bench(&S.tray[S.cur], S.tgen)) { S.ts[S.cur] = T_KEPT; if (grow_ != WHOLE) { grow_ = WHOLE; sound(); } }      /* (kept whole, so heard whole) */
}
static int home(int p) { return exists(S.home[p]) ? S.home[p] : 0; }        /* what a player had before open pollination */
static void compost(void)
{
    if (page_ == PG_TRAY) {
        if (S.ts[S.cur] != T_NEW) return;
        keepu(); S.ts[S.cur] = T_GONE; for (int k = 1; k < 8; k++) if (S.ts[(S.cur + k) & 7] == T_NEW) { S.cur = (u8)((S.cur + k) & 7); break; } sound(); told("COMPOSTED"); return;
    }
    int s = S.slot[who]; if (page_ == PG_PLANT && s >= WILD0) { keepu(); S.slot[who] = (u8)home(who); sound(); told("COMPOSTED"); return; }
    if (page_ != PG_PLANT || s < KEPT0) { if (page_ == PG_PLANT) told("A SPECIES STAYS"); return; }
    keepu(); S.num[s - KEPT0] = 0; S.count--; for (int p = 0; p < PLAYERS; p++) if (S.slot[p] == s) S.slot[p] = 0; if (S.mum == s) { S.mum = S.dad == 2 ? 0 : 2; S.held = 0; } if (S.dad == s) S.dad = S.mum == 1 ? 0 : 1; sound(); told("COMPOSTED");
}
static void undo(void) { if (!un) { told("NOTHING TO UNDO"); return; } S = U[--un]; S.self = 0; put(); sound(); told("UNDONE"); }

/* Open pollination: every so many bars one player, turn about, goes over to a seedling of its own plant and another that is playing. Off until asked for, and it
 * keeps nothing: SEL on PLNT does. Undo has its last two, so it never pushes out more than that of what you did yourself */
static void pollinate(void)
{
    int f[PLAYERS], n = 0, p = turn_, m; for (int i = 0; i < PLAYERS && !S.on[p]; i++) p = (p + 1) % PLAYERS;
    m = S.slot[p]; if (!S.on[p]) return;
    for (int q = 0; q < PLAYERS; q++) if (q != p && S.on[q] && (S.slot[q] != m || m < FOUND)) f[n++] = q;
    if (!n) return;
    int q = f[(stir() >> 9) % (u32)n], g = gen_of(m) > gen_of(S.slot[q]) ? gen_of(m) : gen_of(S.slot[q]), own = 0, old = -1;
    for (int i = 0; i < un; i++) if (U[i].self) { own++; if (old < 0) old = i; }
    if (own > 1) forget(old);
    S.self = 1; keepu(); S.self = 0;
    for (int k = 0; k < 8; k++) { cross(m, S.slot[q], SPARE, stir(), mut); if (!alike(SPARE, m)) break; }
    if (m < WILD0) S.home[p] = (u8)m;
    S.wild[p] = plants[WILD0 + p] = plants[SPARE]; S.wgen[p] = (u8)lim(g + 1, 1, 99); S.slot[p] = (u8)(WILD0 + p); turn_ = (p + 1) % PLAYERS;
    if (page_ != PG_TRAY || p != who) play_soon(p, WILD0 + p);
    if (page_ == PG_PLANT || page_ == PG_LAND) { tn_ = 0; ts_("P"); tv_(p + 1); ts_(" CROSSED WITH P"); tv_(q + 1); told(tb); }
}
static u32 opens(void) { return (step + 3u) / (32u << open_); }          /* it turns over once the last beat before the bar has begun, so the seedling comes in on the bar */
static void open_check(void) { if (!run || !open_) return; int q = (int)opens(); if (q > mark_) pollinate(); mark_ = q; }

EXPORT(boot) void boot(float r, u32 seed)
{
    init(r); stir_ = seed | 1u; for (int i = 0; i < FOUND; i++) founder(i, i); memset(&S, 0, sizeof S); un = 0; grow_ = WHOLE; open_ = turn_ = mark_ = 0; S.mum = 2; S.dad = 1; S.nextn = 1; S.on[0] = 1; key = 2; scale = 0; tempo((float)bpm); boot_t = 0.f; page_ = PG_PLANT; sound();
}
static void trim(int k, int d) { int p = who, v = pl[p].trim[k] ? pl[p].trim[k] - 1 : 50; pl[p].trim[k] = (u8)(lim(v + d, 0, 100) + 1); if (pl[p].on && !pl[p].next) load(p, pl[p].slot); }
static void mother(int d) { int o = S.mum; S.mum = (u8)nudge(S.mum, d); if (S.mum != o) S.held = 0; }
static void touch_(void) { if (boot_t < 9.f) boot_t = 9.f; }
EXPORT(enc) void enc(int e, int d)
{
    touch_(); int s = d > 0 ? 1 : -1;
    if (e == 0) { page_ = lim(page_ + s, 0, 3); hot_t = 0.f; sound(); return; }
    if (e == 1) { if (page_ == PG_PLANT) { who = lim(who + s, 0, PLAYERS - 1); } else if (page_ == PG_CROSS) S.dad = (u8)nudge(S.dad, s);
        else if (page_ == PG_LAND) {
            int n = 0; for (int p = 0; p < PLAYERS; p++) n += S.on[p]; open_ = lim(open_ + s, 0, 3); mark_ = open_ ? (int)opens() : 0;
            if (open_ && n < 2) told("NEEDS TWO PLAYING"); else { tn_ = 0; ts_(open_ ? "OPEN: EVERY " : "OPEN: OFF"); if (open_) { tv_(2 << open_); ts_(" BARS"); } told(tb); }
        }
        return; }
    if (e == 2) {
        if (page_ == PG_PLANT) { if (!S.on[who]) { if (s > 0) S.on[who] = 1; } else if (s < 0 && !S.slot[who] && who) S.on[who] = 0; else S.slot[who] = (u8)nudge(S.slot[who] >= WILD0 ? home(who) : S.slot[who], s); sound(); kin(S.slot[who]); }     /* (below the first plant: off) */
        else if (page_ == PG_CROSS) mother(s); else if (page_ == PG_TRAY && S.ts[0]) { S.cur = (u8)lim(S.cur + s, 0, 7); sound(); kin(TRAY0 + S.cur); }
        return;
    }
    int k = e - 3; if (k < 0 || k > 3) return;
    if (page_ == PG_TRAY && k == 1 && S.ts[0]) {                          /* GROW: a beat a click, from its mother to the seedling */
        int t = graft(MOM, TRAY0 + S.cur, 0, SPARE), g = lim((grow_ > t ? t : grow_) + s, 0, t); grow_ = g == t ? WHOLE : g; sound();
        tn_ = 0; if (g == t) ts_("ALL GROWN"); else if (!g) ts_("ITS MOTHER"); else { tv_(g); ts_(" OF "); tv_(t); ts_(" BEATS GROWN"); } told(tb); return;
    }
    if (page_ == PG_TRAY) { if (!k && S.ts[0]) { S.cur = (u8)lim(S.cur + s, 0, 7); sound(); kin(TRAY0 + S.cur); } return; }
    hot = k; hot_t = 1.6f;
    if (page_ == PG_PLANT) trim(k, d);
    else if (page_ == PG_CROSS) { if (!k) mother(s); else if (k == 1) S.dad = (u8)nudge(S.dad, s); else if (k == 2) mut = lim(mut + d, 0, 100); else if (s > 0) sow(); }
    else if (!k) { bpm = lim(bpm + d, 40, 200); tempo((float)bpm); } else if (k == 1) key = lim(key + s, 0, 11); else if (k == 2) scale = lim(scale + s, 0, 4); else { echo = lim(echo + d, 0, 100); echo_ = (float)echo * .01f; }
}
EXPORT(btn) void btn(int b, int on)
{
    if (on) touch_();
    if (b == 7) { save_ = on; return; }
    if (!on) return;
    if (save_) { if (b == 12) undo(); else if (b == 5) day_ ^= 1; return; }
    switch (b) {
    case 1: if (page_ == PG_CROSS) sow(); else if (page_ == PG_TRAY || (page_ == PG_PLANT && S.on[who] && S.slot[who] >= WILD0)) keep(); else go(!run); break;
    case 4: page_ = PG_CROSS; sound(); break; case 5: page_ = PG_LAND; sound(); break; case 6: page_ = PG_PLANT; sound(); break; case 9: page_ = PG_TRAY; sound(); break;
    case 10: go(!run); break; case 11: compost(); break;
    case 12: pl[who].oct = lim(pl[who].oct - 1, -2, 2); told(pl[who].oct ? pl[who].oct < 0 ? "OCTAVE DOWN" : "OCTAVE UP" : "AS IT GREW"); break;
    case 13: pl[who].oct = lim(pl[who].oct + 1, -2, 2); told(pl[who].oct ? pl[who].oct < 0 ? "OCTAVE DOWN" : "OCTAVE UP" : "AS IT GREW"); break;
    default: break;
    }
}
EXPORT(key_) void key_(int k, int on)
{
    if (!on) return;
    touch_();
    if (page_ == PG_TRAY) { for (int i = 0; i < 8; i++) if (WHITE8[i] == k && S.ts[i]) { S.cur = (u8)i; sound(); kin(TRAY0 + i); if (!run) go(1); } return; }
    if (page_ == PG_CROSS) {                                             /* one of the mother's beats, for every seedling to have */
        look_t l; express(&plants[S.mum], &l); int r = 0, n = 0; while (r < RIBS && WHITE8[r] != k) r++;
        if (r >= l.ribs) return;
        for (int i = 0; i < RIBS; i++) n += S.held >> i & 1;
        if (n > 1 && !(S.held >> r & 1)) { told("TWO BEATS AT MOST"); return; }
        S.held ^= (unsigned short)(1 << r); tn_ = 0; ts_("BEAT "); tv_(r + 1); ts_(S.held >> r & 1 ? " HELD" : " LET GO"); told(tb); return;
    }
    key = (k + 5) % 12; hot = 1; if (page_ == PG_LAND) hot_t = 1.6f; else { static char m[8]; int n = 0; for (const char *c = "KEY "; *c; c++) m[n++] = *c; for (const char *c = KEYN[key]; *c; c++) m[n++] = *c; m[n] = 0; told(m); }     /* key 0 is F */
}

/* ---- drawing ---- */
static void inv(int x, int y, const char *s, int c) { rect(x - 1, y - 1, len(s) * 6 + 1, 9, c); text(x, y, s, INK_BG); }
static void ring_(int cx, int cy, int at, int c)                          /* at: 0..100 */
{
    for (int a = 0; a < 64; a++) dot(rnd0((float)cx + 7.f * cosn((float)a / 64.f)), rnd0((float)cy + 7.f * trn((float)a / 64.f)), c);
    float t = .375f + .0075f * (float)at; ray((float)cx, (float)cy, cosn(t), trn(t), 7.f, c);
}
static void label(int cx, int y, const char *l, int h) { text(cx - (len(l) * 6 - 1) / 2, y, l, h ? INK_W : INK_G | D75); }
static void dial(int i, const char *l, const char *v, int at) { int cx = 15 + i * 30, h = hot == i && hot_t > 0.f, x = cx - (len(v) * 6 - 1) / 2; label(cx, 12, l, h); ring_(cx, 28, at, h ? INK_W : INK_G); if (h) inv(x, 39, v, INK_W); else text(x, 39, v, INK_G); }
static void list(int i, const char *l, const char *v)
{
    int cx = 15 + i * 30, h = hot == i && hot_t > 0.f, n = len(v) * 6 - 1; label(cx, 12, l, h);
    rect(cx - 13, 21, 27, 15, h ? INK_W : INK_G); if (!h) rect(cx - 12, 22, 25, 13, INK_BG);
    text(cx - n / 2, 25, v, h ? INK_BG : INK_G);
}
static void corner(int i, const char *l)                                /* a ring page's four: the name outside, the value beside while it turns */
{
    int right = i & 1, low = i > 1, x = right ? 110 : 9, y = low ? 92 : 27, h = hot == i && hot_t > 0.f, v = pl[who].trim[i] ? pl[who].trim[i] - 1 : 50, n = len(l) * 6 - 1;
    text(right ? 119 - n : 1, low ? 101 : 11, l, h ? INK_W : INK_G | D75); ring_(x, y, v, h ? INK_W : INK_G);
    if (h) { const char *q = num_(i, "", v); inv(right ? 100 - len(q) * 6 : 20, y - 3, q, INK_W); }
}
static void frame(const char *l, const char *r)
{
    static const char *const T[4] = {"PLNT", "CROS", "TRAY", "LAND"};
    text(1, 1, l, INK_G); if (*r) text(120 - len(r) * 6, 1, r, INK_G | D75); rect(0, 9, SW, 1, INK_G); rect(0, 109, SW, 1, INK_G);
    if (say_t > 0.f) { text(2, 112, say_, INK_W); return; }
    for (int k = 0, x = 2; k < 4; k++, x += 29) { if (k == page_) inv(x, 112, T[k], INK_G); else text(x, 112, T[k], INK_G | D75); }
}
static int beat_of(void) { return run && step ? (int)(step - 1) : -1; }
static void plant_page(void)
{
    int s = S.slot[who]; char h[12]; int n = 0; const char *nm = s < FOUND ? LONG_[s] : s >= WILD0 ? "SEEDLING" : h;
    if (s >= FOUND && s < WILD0) { for (const char *c = "NO. "; *c; c++) h[n++] = *c; int v = S.num[s - KEPT0]; if (v > 9) h[n++] = (char)('0' + v / 10); h[n++] = (char)('0' + v % 10); h[n] = 0; }
    static const char *const P_[4] = {"P1", "P2", "P3", "P4"}; frame(S.on[who] ? nm : "OFF", P_[who]);
    if (S.on[who]) draw_plant(60, 59, 29.f, &plants[pl[who].on ? pl[who].slot : s], pl[who].on ? beat_of() : -1, INK_G); else text(24, 56, "TURN PRESETS", INK_G | D75);
    corner(0, "LEVEL"); corner(1, "TONE"); corner(2, "DECAY"); corner(3, "ECHO");
}
static void cross_page(void)
{
    frame("CROSS", ""); list(0, "MOTH", name4(0, S.mum)); list(1, "FATH", name4(1, S.dad)); dial(2, "MUT", num_(2, "", mut), mut); list(3, "SOW", "GO");
    for (int x = 0; x < SW; x += 2) dot(x, 50, INK_G | D45);
    held_ = S.held; draw_plant(30, 80, 18.f, &plants[S.mum], -1, INK_G); held_ = 0; draw_plant(90, 80, 18.f, &plants[S.dad], -1, INK_G);
    for (int k = -3; k <= 3; k++) { dot(60 + k, 80 + k, INK_G); dot(60 + k, 80 - k, INK_G); }
}
static void tray_page(void)
{
    static const char *const N8[8] = {"1", "2", "3", "4", "5", "6", "7", "8"}; char r[10]; int n = 0; if (S.count > 9) r[n++] = (char)('0' + S.count / 10); r[n++] = (char)('0' + S.count % 10); for (const char *c = " KEPT"; *c; c++) r[n++] = *c; r[n] = 0; frame("TRAY", r);
    if (!S.ts[0]) { text(18, 50, "NOTHING SOWN.", INK_G); text(18, 62, "CROS, THEN SEL", INK_G | D75); return; }
    for (int k = 0; k < 8; k++) {
        int x = 15 + 30 * (k & 3), y = 28 + 47 * (k >> 2), on = k == S.cur;
        if (S.ts[k] == T_GONE) text(x - 2, y - 3, "-", INK_G | D75); else draw_plant(x, y, 10.f, &plants[on ? shown() : TRAY0 + k], on ? beat_of() : -1, INK_G);
        if (on) inv(x - 2, y + 18, N8[k], INK_W); else text(x - 2, y + 18, N8[k], INK_G | (S.ts[k] == T_KEPT ? 0 : D75));
        if (S.ts[k] == T_KEPT) rect(x - 4, y + 27, 9, 1, INK_G);                                                            /* kept: underlined, not by shade alone */
    }
}
static int place(int s) { look_t l; express(&plants[s], &l); return l.kind & CREST ? 46 : 19; }          /* how wide a plant's place is */
static int shut_;                                                       /* by day the flowers are shut */
static void stand(float grow, float bloom, int all, int dim)            /* the founders until something is kept, then the last six kept */
{
    int id[6], n = 0, wild_ = 0; for (int q = 0; q < PLAYERS; q++) wild_ |= S.on[q] && S.slot[q] >= WILD0; if ((!S.count && !wild_) || all) for (n = 0; n < 4; n++) { static const u8 O_[4] = {2, 0, 1, 3}; id[n] = O_[n]; }
    else {                                                               /* those that play, then the newest, as many as have room; oldest on the left */
        int room = 118, wd; u8 in[KEEP], w4[PLAYERS] = {0, 0, 0, 0}; memset(in, 0, sizeof in);
        for (int q = 0; q < PLAYERS; q++) if (S.on[q] && S.slot[q] >= WILD0 && (wd = place(WILD0 + q)) <= room) { w4[q] = 1; room -= wd; n++; }      /* seedlings of open pollination, on the right */
        for (int pass = 0; pass < 2; pass++) for (int i = KEEP - 1; i >= 0; i--) {
            int s_ = KEPT0 + i, on = 0; if (!S.num[i] || in[i] || n == 6) continue;
            for (int q = 0; q < PLAYERS; q++) on |= S.on[q] && S.slot[q] == s_;
            if ((pass || on) && (wd = place(s_)) <= room) { in[i] = 1; room -= wd; n++; }
        }
        n = 0; for (int i = 0; i < KEEP; i++) if (in[i]) id[n++] = KEPT0 + i;
        for (int q = 0; q < PLAYERS; q++) if (w4[q]) id[n++] = WILD0 + q;
    }
    /* the four species' own flowers: which plant, side, how far down, how: 3 facing us, 2 turned away, 1 a bud */
    static const signed char FF[8][4] = {{0, 1, 9, 3}, {0, -1, 21, 1}, {1, -1, 20, 2}, {1, 1, 7, 1}, {2, 1, 30, 2}, {2, -1, 8, 1}, {3, 1, 17, 3}, {3, -1, 7, 1}};
    int fl[18][6], nf = 0;
    int all_w = 0, at_ = 0, gy = ground(all ? 0 : 10); for (int k = 0; k < n; k++) all_w += place(id[k]);
    for (int k = 0; k < n; k++) {
        static const u8 FX[4] = {43, 74, 16, 103}, FB[4] = {24, 20, 17, 23}, FH[4] = {58, 46, 64, 52}, FW[4] = {13, 19, 8, 12};      /* the four species, as in the mock-up */
        const plant_t *p = &plants[id[k]]; look_t l; express(p, &l); int fo = id[k] < FOUND, wd = place(id[k]), mid = at_ + wd / 2; at_ += wd;
        int x = fo ? FX[id[k]] : 60 + (mid - all_w / 2) * 112 / (all_w < 76 ? 76 : all_w), b = gy - 4 + (fo ? FB[id[k]] : 17 + k * 7 % 9), w = fo ? FW[id[k]] : 6 + lim(l.sound[S_BODY], 0, 125) / 10, h = fo ? FH[id[k]] : l.kind & CREST ? 38 + l.ribs : 10 + l.ribs * 7;
        float f = grow * 2.2f - 1.2f * (float)k / (float)(n > 4 ? n - 1 : 3); f = f < 0.f ? 0.f : f > 1.f ? 1.f : f; f = 1.f - (1.f - f) * (1.f - f) * (1.f - f);
        column(x, b, h, w, p, f, dim);
        int on = 0; for (int q = 0; q < PLAYERS; q++) on |= run && pl[q].on && pl[q].slot == id[k];
        if (bloom > 0.f && !(l.kind & CREST) && (all == 2 || (all == 1 ? k == 1 : on))) {
            /* a kept plant's come from its number, so they stay where they are: one open for sure, then perhaps another and a bud */
            u32 z = fo ? 0 : (u32)(id[k] >= WILD0 ? 100 + id[k] + 4 * S.wgen[id[k] - WILD0] : S.num[id[k] - KEPT0]) * 2654435761u; z ^= z >> 15; int m = fo ? 8 : 1 + (int)(z >> 4) % 3, sd = z & 1 ? 1 : -1;
            for (int j = 0; j < m; j++) {
                int s_ = j & 1 ? -sd : sd, dn = 7 + (int)(z >> (8 + 4 * j)) % 8 + j * 9, how = j == 0 ? 3 - (int)(z >> 6 & 1) : j == 1 ? 1 + (int)(z >> 7 & 1) : 1;
                if (fo) { if (FF[j][0] != id[k] || (all == 1 && j)) continue; s_ = FF[j][1]; dn = FF[j][2]; how = FF[j][3]; }
                if (dn > h - 14) { if (j) continue; dn = h > 20 ? 8 : 4; }
                for (int t = 0; t < 4; t++) {                            /* clear of the others: else the other side, then lower */
                    int x0 = x + s_ * (w / 2), y0 = b - h + dn, fx = lim(x0 + s_ * 5, 4, 110), fy = y0 - 3, ok = (fx - x0) * s_ > 0;
                    for (int q = 0; q < nf; q++) { int dx = fl[q][2] - fx, dy = fl[q][3] - fy, r = how > 1 && fl[q][4] > 1 ? 17 : how > 1 || fl[q][4] > 1 ? 12 : 7; if (dx * dx + dy * dy < r * r) ok = 0; }
                    if (ok || (!j && t == 3)) { fl[nf][0] = x0; fl[nf][1] = y0; fl[nf][2] = fx; fl[nf][3] = fy; fl[nf][4] = how; fl[nf++][5] = s_; break; }
                    if (fo || t & 1) dn += 8; if (!fo) s_ = -s_;
                }
            }
        }
    }
    for (int how = 1; how < 4; how++) for (int k = 0; k < nf; k++) if (fl[k][4] == how) {                  /* in front of every plant: buds, then flowers */
        if (shut_) {                                                    /* shut: one that was open is the longest, and has a neighbour */
            int s_ = fl[k][5], x0 = fl[k][0], y0 = fl[k][1];
            if (how == 3) closed(x0, y0 - 5, s_, 13, 1.f, bloom);
            closed(x0, y0, s_, how == 1 ? 9 : how == 2 ? 13 : 16, how == 1 ? .6f : how == 2 ? .3f : 0.f, bloom);
        } else if (how == 1) bud(fl[k][0], fl[k][1], fl[k][5], bloom); else flower(fl[k][0], fl[k][1], fl[k][2], fl[k][3], how == 2 ? bloom * .88f : bloom, how == 2 ? .05f : .02f, how == 2 ? fl[k][5] : 0);
    }
}
static void land_page(void)
{
    float sky = (float)(step % 256u) / 256.f; static const char *const R[2] = {"NIGHT", "DAY"};
    land_back(run ? sky : .72f, run ? 12 : 30, day_, 10, 0, (int)(now_t * 2.f)); shut_ = day_; stand(1.f, 1.f, 0, 0); static const char *const O_[4] = {"LANDSCAPE", "OPEN, 4 BARS", "OPEN, 8 BARS", "OPEN, 16 BARS"}; frame(O_[open_], R[day_]);
    if (hot_t > 0.f) { rect(0, 10, SW, 40, 0); dial(0, "BPM", num_(0, "", bpm), (bpm - 40) * 100 / 160); list(1, "KEY", KEYN[key]); list(2, "SCALE", SCN[scale]); dial(3, "ECHO", num_(3, "", echo), echo); for (int x = 0; x < SW; x += 2) dot(x, 50, INK_G | D45); }
}
static void big(int x, int y, const char *s, int n) { for (int i = 0; s[i] && i < n; i++, x += 12) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[s[i] - 32][r] >> (4 - k) & 1) rect(x + 2 * k, y + 2 * r, 2, 2, INK_G); }
static float ramp(float a, float b) { float t = (boot_t - a) / (b - a); return t < 0.f ? 0.f : t > 1.f ? 1.f : t; }
/* the power-on, 2.2 s: the stand grows as the moon rises, a flower opens, the name */
static void boot_page(void) { land_back(.15f + .6f * ramp(0.f, 1.5f), (int)(30.f * ramp(0.f, .5f)), day_, 0, 0, 0); shut_ = day_; stand(ramp(0.f, 1.2f), ramp(1.2f, 1.6f), 1, 0); if (boot_t > 1.3f) big(25, 102, "ACHUMA", (int)(ramp(1.3f, 1.65f) * 6.01f)); }
static void clear_(void) { memset(fb, 0, sizeof fb); txn = pooln = 0; }
EXPORT(draw) u8 *draw(float dt)
{
    now_t += dt; if (hot_t > 0.f) hot_t -= dt; if (say_t > 0.f) say_t -= dt; clear_(); open_check();
    if (boot_t < 2.2f) { boot_t += dt; boot_page(); return fb; }
    if (page_ == PG_PLANT) plant_page(); else if (page_ == PG_CROSS) cross_page(); else if (page_ == PG_TRAY) tray_page(); else land_page();
    return fb;
}
/* the install page's picture: how much is written, 0..1; failed: it fades and stops; at 1 all four flower (bloom 0..1) */
EXPORT(install) u8 *install(float done, float bloom, int failed, int day) { clear_(); land_back(.05f + .85f * done, failed ? 0 : 30, day, 0, failed ? D45 : 0, 0); shut_ = day; stand(.12f + .88f * done, bloom, 2, failed ? D45 : 0); return fb; }
EXPORT(is_day) int is_day(void) { return day_; }
EXPORT(set_day) void set_day(int d) { day_ = d; }
EXPORT(page_now) int page_now(void) { return page_; }
EXPORT(lights) u8 *lights(void)                                          /* 14 buttons, then 27 keys: 0 off, 1 dim, 2 lit */
{
    static u8 L[41]; memset(L, 0, sizeof L); L[1] = L[7] = L[12] = L[13] = 1; L[6] = page_ == PG_PLANT ? 2 : 1; L[4] = page_ == PG_CROSS ? 2 : 1; L[9] = page_ == PG_TRAY ? 2 : 1; L[5] = page_ == PG_LAND ? 2 : 1; L[10] = run ? 2 : 1; L[11] = page_ < 1 || page_ == PG_TRAY; if (save_) L[7] = 2;
    if (page_ == PG_TRAY) for (int i = 0; i < 8; i++) L[14 + WHITE8[i]] = i == S.cur && S.ts[i] ? 2 : S.ts[i] == T_NEW || S.ts[i] == T_KEPT;
    else if (page_ == PG_CROSS) { look_t l; express(&plants[S.mum], &l); for (int r = 0; r < l.ribs; r++) L[14 + WHITE8[r]] = S.held >> r & 1 ? 2 : 1; }
    else for (int k = 0; k < 27; k++) if ((k + 5) % 12 == key) L[14 + k] = 2;
    return L;
}
/* what is wrong with the words on the screen: off it, touching, or drawn over. 0 is right. Bits: 1 off, 2 touching, 4 drawn over */
EXPORT(lint) int lint(void)
{
    int bad = 0;
    for (int i = 0; i < txn; i++) {
        int x = tx_[i].x, y = tx_[i].y, w = tx_[i].n * 6 - 1, bg = tx_[i].c == INK_BG ? -1 : 0; if (x + w > SW || y + 7 > SW) bad |= 1;
        for (int j = i + 1; j < txn; j++) if (x - 1 <= tx_[j].x + tx_[j].n * 6 - 2 && tx_[j].x - 1 <= x + w - 1 && y - 1 <= tx_[j].y + 6 && tx_[j].y - 1 <= y + 6) bad |= 2;
        for (int r = 0; r < 7; r++) for (int q = 0; q < w; q++) { int on = q % 6 < 5 && (FONT[tx_[i].s[q / 6] - 32][r] >> (4 - q % 6) & 1), v_ = x + q < SW && y + r < SW ? fb[(y + r) * SW + x + q] : 0; if (on ? v_ != tx_[i].c : bg ? !v_ : v_) bad |= 4; }
    }
    return bad;
}
EXPORT(lint_text) const char *lint_text(void) { return pool; }
