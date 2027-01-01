/* The panel and the pages, in Tessera's grammar (its MANUAL, "The panel at a glance").
 *   A button opens its group on the page last used there; again, the next one, and after the last the first. SELECT turns the group's pages and stops at the
 *   ends. ALGORITHM is the player, on every page. PRESETS is the plant: the player's, or on SEQ's pages the mother, the seedling or the kept one.
 *     HOME  the four players: SELECT the tempo, OCT- OCT+ the octave
 *     EDIT  PLNT TONE, the player's sound     ENV  ENV     LFO  LFO     FX  ECHO VERB     SEL  SCAL     ARP  OPEN: open pollination
 *     SEQ   CROS TRAY KEPT OWN GRFT, breeding          GLO  MIX LAND OUT SCEN
 *   OCT+ tapped goes in: sows, keeps, plays. Held, it is help (help.c). OCT- goes back. REC composts. SAVE tapped keeps the garden (save.c). SAVE + OCT-: undo; SAVE + FX: redo. SAVE + REC: tap the tempo. SAVE + GLO: day, night. SAVE + OCT+: the colours. On SCEN, SAVE + a white key keeps a scene.
 *   HOME goes home when it is let go. Held, it is the settings (menu.c): Tessera's list.
 * Buttons by their bit: 0 FX, 1 SEL, 2 ENV, 3 LFO, 4 EDIT, 5 GLO, 6 HOME, 7 SAVE, 8 ARP, 9 SEQ, 10 PLAY, 11 REC, 12 OCT-, 13 OCT+.
 * On the plant's own knobs 50 is as it grew, and nothing there is inherited. */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU };
static const struct { const char *title, *tab; u8 group; } PAGE[PAGES] = {
    {"HOME", "HOME", B_HOME}, {"PLANT", "PLNT", B_EDIT}, {"TONE", "TONE", B_EDIT}, {"ENV", "ENV", B_ENV}, {"LFO", "LFO", B_LFO}, {"SCALE", "SCALE", B_SEL},
    {"OPEN", "OPEN", B_ARP}, {"CROSS", "CROS", B_SEQ}, {"TRAY", "TRAY", B_SEQ}, {"KEPT", "KEPT", B_SEQ}, {"OWN PHRASE", "OWN", B_SEQ}, {"GRAFT", "GRFT", B_SEQ}, {"MIX", "MIX", B_GLO}, {"LANDSCAPE", "LAND", B_GLO}, {"OUT", "OUT", B_GLO}, {"SCENES", "SCEN", B_GLO}, {"ECHO", "ECHO", B_FX}, {"REVERB", "RVRB", B_FX}};
enum { FOUND = 4, KEEP = 24, KEPT0 = FOUND, SLOTS = KEPT0 + KEEP, TRAY0 = 100, MOM = 108, GROWN = 109, WILD0 = 110, SPARE = 114, OWN0 = 115, GRAFT0 = 116, UNDOS = 12, WHOLE = 9, SCENES = 8, SC_MOST = 64 };      /* MOM: the tray's mother; WILD0: a player's seedling from open pollination; OWN0: the phrase being made on OWN; GRAFT0: the graft on GRFT (achuma.c knows both numbers) */
enum { T_NONE, T_NEW, T_KEPT, T_GONE };
/* what the knobs set: gathered from the engine before a step is kept, and put back by undo */
typedef struct { u8 trim[PLAYERS][TRIMS]; signed char oct[PLAYERS]; u8 bpm, mut, echo, fdbk, late, key, scale, open, out[PLAYERS], chan[PLAYERS], clk, kin, fam, user[2], lfo[PLAYERS][LFOS], room[PLAYERS], rv[3], gap[PLAYERS], dev[PLAYERS], swing, when; } set_t;
typedef struct { set_t set; plant_t kept[KEEP], tray[8], mom, wild[PLAYERS]; unsigned short held; u8 wgen[PLAYERS], home[PLAYERS], self, num[KEEP], gen[KEEP], ts[8], tm, tf, tgen, mum, dad, cur, count, nextn, tslot[8], slot[PLAYERS], on[PLAYERS], own[RIBS][AREOLES], obeats, obody, scl[SCENES], scnow, sc[SCENES * SC_MOST], stock, scion; } bed_t;      /* own: an areole each, as in a plant; sc: the scenes one after another, scl how long each is, scnow the one chosen, + 1; stock, scion: GRFT's two */
static bed_t S; static AC_POOL bed_t U[UNDOS]; static int un, rd, page_, who, bpm = 96, mut = 20, echo = 80, hot = -1, save_, day_, grow_ = WHOLE, open_, turn_, mark_, kc_, fdbk = 55, late_i = 2, rv[3]; static u8 last_[14]; static int octu_, help_, kept_steps, un_key; static float octu_t, un_t; static float hot_t, now_t, boot_t, say_t; static u32 stir_ = 1; static const char *say_ = "";
static const u8 WHITE8[9] = {0, 2, 4, 6, 7, 9, 11, 12, 14};
static const char *const LONG_[4] = {"PACHANOI", "SCOPULICOLA", "BRIDGESII", "PERUVIANUS"}, *const SHORT_[4] = {"PACH", "SCOP", "BRDG", "PERU"};
static const char *const KEYN[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
enum { M_COLOR, M_GROUND, M_ACCEL, M_LIGHTS, M_DARK, M_IDLE, M_POWER, M_WIRES, M_FADERS, M_MON, M_ABOUT, M_HOST, M_CLOCK, M_KEYS, M_KEYCH, M_CWCLK, M_GLIDE, M_ZERO, M_IN1, M_IN2, ROWS, ROW2 = M_HOST };      /* ROW2: the second list's first, MIDI + CROW */
enum { ME_LIST = 1, ME_WORDS, ME_CODE, ME_MARK, ME_WIRES, ME_MON, ME_USB, ME_COLS, ME_FADERS };      /* menu_ */
static u8 accel_ = 1, lights_ = 2, dark_, idle_; static int power_ = -1, spin_ = 1, rest_; static float still_;      /* the FM-1's own: knobs speed up; how bright; the screen off after; LANDSCAPE when left alone. power_: 0-3 bars, 4 on USB */
static int look_; enum { LOOKS_ = 14 };                                   /* the colours (look.c): 0, GARDEN */
static int menu_, row_, menu_new, home_, load_ = -1; static float home_t;  /* the settings: 0 shut, else an ME_: the list, ABOUT's three, MIDI + CROW, MONITOR. menu_new: nothing changed since it opened. load_: the host's, in % */
static int fam_;                                                         /* SCALE: the family its knob goes through */

static char nb[4][8];
static const char *num_(int i, const char *pre, int v) { char *o = nb[i]; int n = 0; while (*pre) o[n++] = *pre++; if (v > 99) o[n++] = (char)('0' + v / 100); if (v > 9) o[n++] = (char)('0' + v / 10 % 10); o[n++] = (char)('0' + v % 10); o[n] = 0; return o; }
static const char *name4(int i, int s) { return s < FOUND ? SHORT_[s] : num_(i, "N", S.num[s - KEPT0]); }
static int gen_of(int s) { return s < FOUND ? 0 : s >= WILD0 ? S.wgen[s - WILD0] : S.gen[s - KEPT0]; }
static int exists(int s) { return s < FOUND || (s < SLOTS && S.num[s - KEPT0]); }
static int nudge(int s, int d) { for (int k = 1; k <= SLOTS; k++) { int q = s + d * k; if (q < 0 || q >= SLOTS) return s; if (exists(q)) return q; } return s; }
#include "host.c"
/* what a fader sets (faders.c): of a player, then of them all. FIXED: only add to the end */
enum { TO_OFF, TO_PL, TO_KINDS = 12, TO_ECHO = TO_PL + 4 * TO_KINDS, TO_FDBK, TO_TIME, TO_SIZE, TO_VTONE, TO_VERB, TO_MUT, TO_BPM, TO_KEY, TO_SWING, FD_TOP };      /* TO_PL: four players of each kind, the T_s (0-8), then the reverb send, the LFO's rate, its depth */
static const u8 FD_0[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};              /* a 16n: LEVEL, TONE, DECAY and ECHO SEND, four players each */
static const char *fd_name(int to); static void fd_set(int to, int v);
#include "faders.c"
EXPORT(cc_in) void cc_in(int from, int cc, int v) { fd_heard(from, cc, v); }        /* the host's: a CC, from the computer (0), a device on the hub (its port, 1-4) or the TRS jack (FD_TRS) */
static u8 fd_knob;                                                       /* what a knob set last, for a fader to learn */
#ifndef ACHUMA_FM1
/* for the tests: n devices, a crow, or why there are none */
EXPORT(usb_try) void usb_try(int n, int crow, int why) { static const char *const N[4] = {"EP-40 RIDDIM", "DIGITONE", "OXI ONE", ""}; static const char *const M[4] = {"EP-40", "DIGITONE", "OXI ONE", "MIDI"}; for (int i = 0; i < HOST_PORTS; i++) host_port(i, i < n ? M[i] : ""); for (int i = 0; i < n; i++) host_dev(i, N[i & 3]); crow_is(crow, 1); host_is(n, crow, why); }
#endif
static void about_step(int s)
{
    if (menu_ == ME_USB) menu_ = s > 0 ? ME_CODE : ME_WORDS; else if (host_on && menu_ == (s > 0 ? ME_WORDS : ME_CODE)) menu_ = ME_USB; else menu_ = lim(menu_ + s, ME_WORDS, ME_MARK);
    hw_.top = 0;
}      /* (the USB page only while the port is a host) */
static void told(const char *s) { static char b[20]; int n = 0; while (s[n] && n < 15) { b[n] = s[n]; n++; } b[n] = 0; say_ = b; say_t = 1.6f; }          /* (its own copy; fifteen letters fit beside the dots) */
static void kin(int s)                                                  /* what is rare about a plant, said when it is chosen */
{
    static const char *const W[8] = {"", "CRESTED", "MONSTROSE", "CREST+MONSTROSE", "VARIEGATED", "CREST+VARIEG", "MONSTR+VARIEG", "CREST+MNST+VAR"};
    look_t l; express(&plants[s], &l); if (l.kind) told(W[l.kind & 7]); else say_t = 0.f;
}
static char tb[24]; static int tn_;                                    /* a message put together */
static void ts_(const char *s) { while (*s) tb[tn_++] = *s++; tb[tn_] = 0; }
static void tv_(int v) { if (v > 9) tb[tn_++] = (char)('0' + v / 10); tb[tn_++] = (char)('0' + v % 10); tb[tn_] = 0; }
static void forget(int i) { rd = 0; for (un--; i < un; i++) { U[i] = U[i + 1]; __asm__ volatile(""); } }       /* (the asm: or clang makes it a memmove, which there isn't one of) */
static void gather(void)
{
    set_t *q = &S.set; for (int p = 0; p < PLAYERS; p++) { for (int k = 0; k < TRIMS; k++) q->trim[p][k] = pl[p].trim[k]; for (int k = 0; k < LFOS; k++) q->lfo[p][k] = lfo[p][k]; q->room[p] = room[p]; q->gap[p] = gap[p]; q->oct[p] = (signed char)pl[p].oct; }
    for (int k = 0; k < 3; k++) q->rv[k] = (u8)rv[k]; q->bpm = (u8)bpm; q->swing = (u8)swing; q->mut = (u8)mut; q->echo = (u8)echo; q->fdbk = (u8)fdbk; q->late = (u8)late_i; q->key = (u8)key; q->scale = (u8)scale; q->open = (u8)open_;
    for (int p = 0; p < PLAYERS; p++) { q->out[p] = out_[p]; q->chan[p] = chan_[p]; q->dev[p] = dev_[p]; } q->clk = clk_out; q->kin = key_in; q->fam = (u8)fam_; q->user[0] = (u8)user; q->user[1] = (u8)(user >> 8); q->when = when_;
}
static void push(const bed_t *b) { rd = 0; if (un == UNDOS) forget(0); U[un++] = *b; kept_steps++; un_key = 0; }
static void keepu(void) { gather(); push(&S); }

/* A phrase of your own, as a plant: both copies the same, so every child has it, and it breeds true with itself. The body is one of the four species' (Theo: four, no more): its
 * sound and its skin. It shows on about half of a child's beats, against a species. Past its last beat it starts again, for a child with more ribs */
static int own_any(void) { int n = 0; for (int r = 0; r < S.obeats; r++) for (int a = 0; a < AREOLES; a++) n |= S.own[r][a] >> 4; return n; }
static void own_grow(void)
{
    plant_t *p = &plants[OWN0]; u32 h = 0x51u + S.obody; memset(p, 0, sizeof *p); if (!S.obeats) return;
    for (int r = 0; r < RIBS; r++) { for (int a = 0; a < AREOLES; a++) { p->h[0].step[r][a] = S.own[r % S.obeats][a]; h = mix_(h * 31u + p->h[0].step[r][a]); } p->h[0].dom[r] = (u8)(75u + h % 110u); }
    p->h[0].ribs = S.obeats; p->h[0].sdom = 125; memcpy(p->h[0].sound, F[S.obody].sound, SOUND); p->h[1] = p->h[0];
}
static void put(void)                                                   /* the bed's plants to where the engine reads them */
{
    for (int i = 0; i < KEEP; i++) plants[KEPT0 + i] = S.kept[i];
    for (int i = 0; i < 8; i++) plants[TRAY0 + i] = S.tray[i];
    plants[MOM] = S.mom; for (int p = 0; p < PLAYERS; p++) plants[WILD0 + p] = S.wild[p];
    own_grow(); if (exists(S.stock) && exists(S.scion)) rooted(S.stock, S.scion, GRAFT0);
}
static int shown(void) { return graft(MOM, TRAY0 + S.cur, grow_, GROWN) > grow_ ? GROWN : TRAY0 + S.cur; }          /* the chosen seedling, as far as it is grown */
static int nth(int k) { for (int i = 0; i < KEEP; i++) if (S.num[i] && !k--) return KEPT0 + i; return 0; }                  /* the kept plants in their order; 0: no more */
static void sound(void)                                                 /* what each player should hold now, at the next beat */
{
    for (int p = 0; p < PLAYERS; p++) {
        int s = S.slot[p]; if (page_ == PG_TRAY && p == who && S.ts[S.cur] != T_NONE) s = shown();
        if (page_ == PG_KEPT && p == who && S.count) { kc_ = lim(kc_, 0, S.count - 1); s = nth(kc_); }
        if (page_ == PG_OWN && p == who) { if (!own_any()) { AC_LOCK(); pl[p].on = pl[p].next = 0; AC_FREE(); continue; } s = OWN0; }      /* (nothing in it yet: the others play on) */
        if (page_ == PG_GRAFT && p == who && S.stock != S.scion) s = GRAFT0;
        if (!S.on[p] && s == S.slot[p]) pl[p].on = pl[p].next = 0; else play_soon(p, s);
    }
}
static u32 stir(void) { stir_ = stir_ * 1664525u + 1013904223u + (u32)(now_t * 1000.f); return stir_ >> 3 | 1u; }
static void sow(void)
{
    if (S.mum == S.dad && S.mum >= FOUND) { told("NEEDS ANOTHER"); return; }
    keepu(); int a = gen_of(S.mum), b = gen_of(S.dad); S.tgen = (u8)lim((a > b ? a : b) + 1, 1, 99); S.tm = S.mum; S.tf = S.dad;
    S.mom = plants[MOM] = plants[S.mum]; grow_ = WHOLE;
    for (int k = 0; k < 8; k++) {
        for (int go_ = 0, twin = 1; twin && go_ < 8; go_++) {            /* a twin of one already in the tray is sown again; after eight goes it may stay, so a line can still breed true */
            cross(S.mum, S.dad, TRAY0 + k, stir(), mut); for (int r = 0, t = 0; r < RIBS; r++) if (S.held >> r & 1) t = hold(S.mum, r, TRAY0 + k, t);
            twin = 0; for (int j = 0; j < k; j++) twin |= alike(TRAY0 + k, TRAY0 + j);
        }
        S.tray[k] = plants[TRAY0 + k]; S.ts[k] = T_NEW; S.tslot[k] = 0;
    }
    S.cur = 0; page_ = last_[B_SEQ] = PG_TRAY; sound(); kin(TRAY0);
}
static int fits_(int plants_, int scenes_), sc_at(int i);                 /* scene.c */
static int bench(const plant_t *p, int gen)                             /* a plant to the kept ones, and to the player */
{
    int i = 0; while (i < KEEP && S.num[i]) i++;
    if (i == KEEP) { told("FULL: 24 KEPT"); return 0; }
    if (!fits_(S.count + 1, sc_at(SCENES))) { told("FULL OF SCENES"); return 0; }
    plant_t k = *p; keepu(); S.kept[i] = k; S.num[i] = S.nextn; S.nextn = (u8)(S.nextn % 99 + 1); S.gen[i] = (u8)gen; S.count++; S.slot[who] = (u8)(KEPT0 + i); S.on[who] = 1; put();
    tn_ = 0; ts_("KEPT, NO. "); tv_(S.num[i]); told(tb); return 1;
}
static void keep(void)
{
    if (page_ == PG_OPEN) { if (!S.on[who] || S.slot[who] < WILD0) told("NOTHING TO KEEP"); else if (bench(&S.wild[who], S.wgen[who])) sound(); return; }
    if (page_ == PG_OWN) { if (!own_any()) told("NOTHING TO KEEP"); else if (bench(&plants[OWN0], 0)) sound(); return; }
    if (page_ == PG_GRAFT) { if (S.stock == S.scion) told("NEEDS ANOTHER"); else if (bench(&plants[GRAFT0], gen_of(S.scion))) sound(); return; }
    if (S.ts[S.cur] == T_KEPT) { told("KEPT ALREADY"); return; }
    if (S.ts[S.cur] == T_NONE) { told("SOW FIRST"); return; }
    if (bench(&S.tray[S.cur], S.tgen)) { S.ts[S.cur] = T_KEPT; if (grow_ != WHOLE) { grow_ = WHOLE; sound(); } }      /* (kept whole, so heard whole) */
}
static int home(int p) { return exists(S.home[p]) ? S.home[p] : 0; }        /* what a player had before open pollination */
static int own_at, own_loud = 2;                                         /* the step chosen on OWN, and how many spines the next note has */
static void own_step(int s, int d) { S.own[s >> 2][s & 3] = (u8)d; own_grow(); sound(); }
static void compost(void)
{
    if (page_ == PG_TRAY) {
        if (S.ts[S.cur] != T_NEW) return;
        keepu(); S.ts[S.cur] = T_GONE; for (int k = 1; k < 8; k++) if (S.ts[(S.cur + k) & 7] == T_NEW) { S.cur = (u8)((S.cur + k) & 7); break; } sound(); told("COMPOSTED"); return;
    }
    if (page_ == PG_OPEN) { if (S.on[who] && S.slot[who] >= WILD0) { keepu(); S.slot[who] = (u8)home(who); sound(); told("COMPOSTED"); } return; }
    if (page_ == PG_OWN) { if (own_any()) { keepu(); memset(S.own, 0, sizeof S.own); own_at = 0; own_grow(); sound(); told("COMPOSTED"); } return; }
    if (page_ != PG_KEPT || !S.count) return;
    int s = nth(kc_);
    keepu(); S.num[s - KEPT0] = 0; S.count--; for (int p = 0; p < PLAYERS; p++) if (S.slot[p] == s) S.slot[p] = 0; if (S.mum == s) { S.mum = S.dad == 2 ? 0 : 2; S.held = 0; } if (S.dad == s) S.dad = S.mum == 1 ? 0 : 1; if (S.stock == s) S.stock = S.scion ? 0 : 3; if (S.scion == s) S.scion = S.stock == 2 ? 1 : 2; put(); sound(); told("COMPOSTED");
}
static u32 opens(void);
static const u8 LATE[5] = {1, 2, 3, 4, 6};
static void scatter(void)
{
    const set_t *q = &S.set; for (int p = 0; p < PLAYERS; p++) { for (int k = 0; k < TRIMS; k++) pl[p].trim[k] = q->trim[p][k]; for (int k = 0; k < LFOS; k++) lfo[p][k] = q->lfo[p][k]; room[p] = q->room[p]; gap[p] = q->gap[p]; pl[p].oct = q->oct[p]; out_[p] = q->out[p]; chan_[p] = q->chan[p]; dev_[p] = q->dev[p]; }
    for (int k = 0; k < 3; k++) rv[k] = q->rv[k]; verb_set(rv[0], rv[1], rv[2]); clk_out = q->clk; key_in = q->kin; bpm = q->bpm; tempo((float)bpm); swing = q->swing; mut = q->mut; echo = q->echo; echo_ = (float)echo * .01f; fdbk = q->fdbk; fdbk_ = (float)fdbk * .0095f; late_i = q->late; late_ = LATE[late_i]; key = q->key; scale = q->scale; fam_ = q->fam; user = (unsigned short)(q->user[0] | q->user[1] << 8); when_ = q->when;
    if (open_ != q->open) { open_ = q->open; mark_ = open_ ? (int)opens() : 0; }
}
/* a step taken back changes places with what there was, so U holds both: un steps to undo, then rd to redo, till something else changes */
static void swap_(void *a, void *b, unsigned long n) { unsigned char *x = a, *y = b; while (n--) { const unsigned char t = *x; *x++ = *y; *y++ = t; } }
static void sc_drop(void);                                               /* scene.c: one on its way isn't coming */
static void step_to_(int i, const char *s) { gather(); swap_(&S, &U[i], sizeof S); U[i].self = S.self; S.self = 0; un_key = 0; put(); scatter(); sound(); told(s); }
static void undo(void) { sc_drop(); if (!un) { told("NOTHING TO UNDO"); return; } un--; rd++; step_to_(un, "UNDONE"); }
static void redo(void) { sc_drop(); if (!rd) { told("NOTHING TO REDO"); return; } un++; rd--; step_to_(un - 1, "REDONE"); }

/* new tunes for the four species: the host asks for them at every power-on, after boot and before save_open. A garden brings back those it was playing */
static u32 tune_[FOUND];
static int sc_plays(int i);
static int plays_(int i) { int on = (S.held && S.mum == i) || sc_plays(i); for (int p = 0; p < PLAYERS; p++) on |= S.on[p] && (S.slot[p] == i || (S.slot[p] >= WILD0 && S.home[p] == i)); return on; }
EXPORT(new_tunes) void new_tunes(u32 seed)
{
    for (int i = 0; i < FOUND; i++) for (int go_ = 0, n = 0; n < 3 && go_ < 16; go_++) {           /* (one with fewer than three notes is drawn again) */
        look_t l; u32 had = 0; seed = mix_(seed + 0x9E3779B9u); tune_[i] = seed ? seed : 1u; found(i, i, tune_[i]); express(&plants[i], &l); n = 0;
        for (int k = 0; k < l.ribs * AREOLES; k++) { int v = l.step[k >> 2][k & 3]; if (v >> 4 & 3 && !(had >> (v & 15) & 1)) { had |= 1u << (v & 15); n++; } }
    }
    rooted(S.stock, S.scion, GRAFT0); stir_ ^= seed; sound();
}
#include "save.c"
#include "scene.c"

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
    if ((page_ != PG_TRAY && page_ != PG_OWN && page_ != PG_GRAFT) || p != who) play_soon(p, WILD0 + p);
    if (page_ == PG_OPEN || page_ == PG_HOME || page_ == PG_LAND) { tn_ = 0; ts_("P"); tv_(p + 1); ts_(" BRED WITH P"); tv_(q + 1); told(tb); }
}
static u32 opens(void) { return (step + 3u) / (32u << open_); }          /* it turns over once the last beat before the bar has begun, so the seedling comes in on the bar */
static void open_check(void) { if (!run || !open_) return; int q = (int)opens(); if (q > mark_) pollinate(); mark_ = q; }

EXPORT(boot) void boot(float r, u32 seed)
{
    init(r); stir_ = seed | 1u; for (int i = 0; i < FOUND; i++) { tune_[i] = 0; founder(i, i); } memset(&S, 0, sizeof S); fd_boot(); fd_knob = 0; sc_st = 0; when_ = 0; sc_from = 0; sc_ask = 0.f; memset(&pt_, 0, sizeof pt_); un = rd = 0; grow_ = WHOLE; menu_ = row_ = home_ = look_ = 0; open_ = turn_ = mark_ = octu_ = help_ = un_key = 0; for (int p = 0; p < PLAYERS; p++) { memset(pl[p].trim, 0, TRIMS); pl[p].oct = 0; out_[p] = 0; dev_[p] = 0; chan_[p] = (u8)p; room[p] = gap[p] = 0; lfo[p][L_RATE] = 4; lfo[p][L_DEPTH] = lfo[p][L_SHAPE] = lfo[p][L_DEST] = 0; } rv[0] = 50; rv[1] = 60; rv[2] = 60; verb_set(50, 60, 60); clk_out = key_in = key_ch = 0; cw_clk = cw_in[0] = cw_in[1] = cw_glide = 0; cw_zero = 48; accel_ = 1; idle_ = 0; lights_ = 2; dark_ = 0; still_ = 0.f; rest_ = 0; host_wants = 0; seen_in = seen_out = 0; crow_boot(); S.mum = 2; S.dad = 1; S.nextn = 1; S.obeats = 4; S.stock = 0; S.scion = 2; rooted(0, 2, GRAFT0); own_at = 0; own_loud = 2; own_hit = 0; own_skip = 0; own_grow(); S.on[0] = 1; for (int p = 0; p < PLAYERS; p++) S.slot[p] = (u8)p; key = 2; scale = fam_ = 0; user = 0xAB5; swing = 0; tempo((float)bpm); boot_t = 0.f; page_ = PG_HOME; memset(last_, 0, sizeof last_); kc_ = 0; sound();
}
static int trim_of(int p, int k) { return pl[p].trim[k] ? pl[p].trim[k] - 1 : 50; }
static void trim(int p, int k, int d) { pl[p].trim[k] = (u8)(lim(trim_of(p, k) + d, 0, 100) + 1); if (pl[p].on) { if (pl[p].next) play_soon(p, pl[p].next - 1); else load(p, pl[p].slot); } }
static void mother(int d) { int o = S.mum; S.mum = (u8)nudge(S.mum, d); if (S.mum != o) S.held = 0; }
static void touch_(void) { if (boot_t < 9.f) boot_t = 9.f; still_ = 0.f; }
static int woke_(void) { int a = rest_; rest_ = 0; return a; }          /* LANDSCAPE had come up by itself: a knob or a page's button only takes it away */
static void page_to(int p) { page_ = p; last_[PAGE[p].group] = (u8)p; hot = -1; hot_t = say_t = 0.f; sound(); }
static void group(int b)                                                 /* a group's button */
{
    int first = 0; while (first < PAGES && PAGE[first].group != b) first++;
    if (PAGE[page_].group != b) page_to(last_[b] ? last_[b] : first); else page_to(page_ + 1 < PAGES && PAGE[page_ + 1].group == b ? page_ + 1 : first);
}
static void bpm_(int d) { if (ext_) { told("FOLLOWS A CLOCK"); return; } bpm = lim(bpm + d, 40, 200); tempo((float)bpm); }
static void plant_(int s)                                                /* PRESETS: the player's plant. Below the first one: off, but for the first player */
{
    if (!S.on[who]) { if (s > 0) S.on[who] = 1; } else if (s < 0 && !S.slot[who] && who) S.on[who] = 0; else S.slot[who] = (u8)nudge(S.slot[who] >= WILD0 ? home(who) : S.slot[who], s);
    sound(); if (S.on[who]) kin(S.slot[who]);
}
static void seedling(int to) { if (S.ts[0]) { to = lim(to, 0, 7); if (to != S.cur) grow_ = WHOLE; S.cur = (u8)to; sound();     /* (another one: whole again, so each looks and sounds like itself) */
    kin(TRAY0 + S.cur); } }
static void kept_(int k) { if (S.count) { kc_ = lim(k, 0, S.count - 1); sound(); kin(nth(kc_)); } }
static int grown(int *of) { *of = graft(MOM, TRAY0 + S.cur, 0, SPARE); return grow_ > *of ? *of : grow_; }          /* GROW: how many beats, of how many */
/* what a page's four knobs set of the plant: a T_ each, or -1 */
static const signed char KNOBS[4][4] = {{T_LEVEL, T_TONE, T_DECAY, T_ECHO}, {T_LEVEL, T_TONE, T_DECAY, T_ECHO}, {T_TONE, T_EDGE, T_BODY, T_ACC}, {T_ATT, T_DECAY, T_FADE, -1}};
static void graft_(int k, int s) { u8 *q = k ? &S.scion : &S.stock; const int o = *q; *q = (u8)nudge(o, s); if (*q == o) return; rooted(S.stock, S.scion, GRAFT0); sound(); kin(*q); }      /* GRFT: another rootstock, or another scion */
static void scale_to(int s, int f)                                       /* the next scale of a family that way, in ORDER; 0: the first of it, if this one isn't in it */
{
    int at = 0, i; while (ORDER[at] != scale) at++;
    if (!s && (!f || SC[scale].fam == f)) return;
    for (i = s ? at + s : 0; i >= 0 && i < SCALES; i += s ? s : 1) if (!f || SC[ORDER[i]].fam == f) { scale = ORDER[i]; return; }
}
static void say_out(void) { if (!host_on) return; char b[20], *d = b; if (out_[who] == O_BOTH) d = hw_put(d, "FM-1 +", 6), *d++ = ' '; else d = hw_put(d, "TO", 2), *d++ = ' '; hw_put(d, dev_[who] ? host_to(dev_[who]) : out_[who] == O_BOTH ? "ALL" : "ALL DEVICES", 11); told(b); }
/* the faders (faders.c): what each number is called and sets */
static const char *fd_name(int to)
{
    static const char *const K_[TO_KINDS] = {"LEVEL", "TONE", "DECAY", "ECHO", "ATTACK", "FADE", "EDGE", "BODY", "ACCENT", "REVERB", "LFO RATE", "LFO DEEP"}, *const G_[FD_TOP - TO_ECHO] = {"ECHO LEVEL", "FEEDBACK", "ECHO TIME", "RVRB SIZE", "RVRB TONE", "RVRB LEVEL", "MUTATION", "BPM", "KEY", "SWING"};
    static char b[12]; if (to < TO_PL || to >= FD_TOP) return "OFF"; if (to >= TO_ECHO) return G_[to - TO_ECHO];
    b[0] = 'P'; b[1] = (char)('1' + ((to - TO_PL) & 3)); b[2] = ' '; hw_put(b + 3, K_[(to - TO_PL) >> 2], 8); return b;
}
static void fd_put(int to, int v)
{
    const int pc = (v * 100 + 63) / 127, p = (to - TO_PL) & 3, k = (to - TO_PL) >> 2;
    if (to < TO_PL || to >= FD_TOP) return;
    if (to < TO_ECHO) { if (k < TRIMS) trim(p, k, pc - trim_of(p, k)); else if (k == TRIMS) room[p] = (u8)pc; else if (k == TRIMS + 1) lfo[p][L_RATE] = (u8)(v * RATES / 128); else lfo[p][L_DEPTH] = (u8)pc; return; }
    switch (to) {
    case TO_ECHO: echo = pc; echo_ = (float)echo * .01f; break;
    case TO_FDBK: fdbk = pc; fdbk_ = (float)fdbk * .0095f; break;
    case TO_TIME: late_i = v * 5 / 128; late_ = LATE[late_i]; break;
    case TO_SIZE: case TO_VTONE: case TO_VERB: rv[to - TO_SIZE] = pc; verb_set(rv[0], rv[1], rv[2]); break;
    case TO_MUT: mut = pc; break;
    case TO_BPM: if (!ext_) { bpm = 40 + (v * 160 + 63) / 127; tempo((float)bpm); } break;
    case TO_SWING: swing = v * 26 / 128; break;
    default: key = v * 12 / 128; break;
    }
}
static int fd_of(int k)                                                  /* a knob of this page, as one of those; 0 none */
{
    static const u8 EC[4] = {0, TO_ECHO, TO_FDBK, TO_TIME}, LA[4] = {TO_BPM, TO_KEY, 0, TO_ECHO};
    switch (page_) {
    case PG_HOME: case PG_PLANT: case PG_TONE: case PG_ENV: return KNOBS[page_][k] < 0 ? 0 : TO_PL + 4 * KNOBS[page_][k] + who;
    case PG_MIX: return TO_PL + k;
    case PG_ECHO: return k ? EC[k] : TO_PL + 4 * T_ECHO + who;
    case PG_VERB: return k ? TO_SIZE + k - 1 : TO_PL + 4 * TRIMS + who;
    case PG_LFO: return k < 2 ? TO_PL + 4 * (TRIMS + 1 + k) + who : 0;
    case PG_SCALE: return k == 3 ? TO_SWING : k ? 0 : TO_KEY;
    case PG_OPEN: return k == 1 ? TO_MUT : 0;
    case PG_CROSS: return k == 2 ? TO_MUT : 0;
    case PG_LAND: return LA[k];
    default: return 0;
    }
}
static void own_knob(int k, int s)
{
    const int n = S.obeats * AREOLES; u8 *q = &S.own[own_at >> 2][own_at & 3];
    if (!k) own_at = lim(own_at + s, 0, n - 1);
    else if (k == 1) { const int v = lim((*q >> 4) + s, 0, 3); if (v) own_loud = v; if (v != *q >> 4) own_step(own_at, v << 4 | (*q ? *q & 15 : 4)); }      /* (a rest keeps its note, for when it comes back) */
    else if (k == 2) { S.obeats = (u8)lim(S.obeats + s, RIB_MIN, RIBS); own_at = lim(own_at, 0, S.obeats * AREOLES - 1); own_grow(); sound(); }
    else { S.obody = (u8)lim(S.obody + s, 0, FOUND - 1); own_grow(); sound(); }
}
/* A key on OWN. The degree it is, counted from the lowest KEY note on the keys, moved by octaves to what a plant can hold; a key outside the scale is the note below it.
 * Stopped, it goes on the step chosen, and on to the next. Playing, on the sixteenth nearest to now */
static void own_key(int k)
{
    const u32 m = notes_(); int n = 0, d = 0, x = k - (key + 7) % 12, o = 0; for (int i = 0; i < 12; i++) n += (int)(m >> i & 1u);
    while (x < 0) { x += 12; o--; } while (x > 11) { x -= 12; o++; } while (!(m >> x & 1u)) x--; for (int i = 0; i < x; i++) d += (int)(m >> i & 1u);
    d += o * n; const int lo = n < 4 ? -n : -4, hi = n < 5 && 3 * n < 12 ? 3 * n - 1 : 11; while (d > hi) d -= n; while (d < lo) d += n;
    look_t l; ready(who, OWN0, &l); const int len_ = S.obeats * AREOLES;
    AC_LOCK(); const int live = run; const u32 st = step, at = live && st ? left_ < spb * .5f ? st : st - 1u : 0u; memcpy(own_g, l.sound, SOUND); own_hit = 1 | who << 1 | own_loud << 3 | (d + 4) << 5; own_skip = live ? at + 1u : 0u; AC_FREE();
    if (live) own_at = (int)(at % (u32)len_);
    own_step(own_at, own_loud << 4 | (d + 4)); if (!live) own_at = (own_at + 1) % len_;
}
static void enc_(int e, int d)
{
    int s = d > 0 ? 1 : -1, k = e - 3;
    if (e == 0) { if (page_ == PG_HOME) bpm_(d); else { int q = page_ + s; if (q > 0 && q < PAGES && PAGE[q].group == PAGE[page_].group) page_to(q); } return; }
    if (e == 1) { who = lim(who + s, 0, PLAYERS - 1); sound(); if (page_ == PG_SCALE) { tn_ = 0; ts_("PLAYER "); tv_(who + 1); told(tb); } return; }        /* (no dots there) */
    if (e == 2) { if (page_ == PG_CROSS) mother(s); else if (page_ == PG_TRAY) seedling(S.cur + s); else if (page_ == PG_KEPT) kept_(kc_ + s); else if (page_ == PG_OWN) own_knob(3, s); else if (page_ == PG_GRAFT) graft_(1, s); else plant_(s); return; }
    if (k < 0 || k > 3) return;
    d *= spin_;
    hot = k; hot_t = 1.6f; { const int t = fd_of(k); if (t) fd_knob = (u8)t; }
    switch (page_) {
    case PG_HOME: case PG_PLANT: case PG_TONE: case PG_ENV: if (KNOBS[page_][k] >= 0) trim(who, KNOBS[page_][k], d); else gap[who] = (u8)lim(gap[who] + s, 0, 8); break;
    case PG_MIX: trim(k, T_LEVEL, d); break;
    case PG_ECHO: if (!k) trim(who, T_ECHO, d); else if (k == 1) { echo = lim(echo + d, 0, 100); echo_ = (float)echo * .01f; } else if (k == 2) { fdbk = lim(fdbk + d, 0, 100); fdbk_ = (float)fdbk * .0095f; } else { late_i = lim(late_i + s, 0, 4); late_ = LATE[late_i]; } break;
    case PG_VERB: if (!k) room[who] = (u8)lim(room[who] + d, 0, 100); else { rv[k - 1] = lim(rv[k - 1] + d, 0, 100); verb_set(rv[0], rv[1], rv[2]); } break;
    case PG_SCALE: if (!k) key = lim(key + s, 0, 11); else if (k == 1) { fam_ = lim(fam_ + s, 0, FAMS - 1); scale_to(0, fam_); } else if (k == 2) scale_to(s, fam_); else swing = lim(swing + s, 0, 25); break;
    case PG_OPEN:
        if (!k) { int n = 0; for (int p = 0; p < PLAYERS; p++) n += S.on[p]; open_ = lim(open_ + s, 0, 3); mark_ = open_ ? (int)opens() : 0; if (open_ && n < 2) told("NEEDS 2 PLAYING"); }
        else if (k == 1) mut = lim(mut + d, 0, 100);
        break;
    case PG_CROSS: if (!k) mother(s); else if (k == 1) S.dad = (u8)nudge(S.dad, s); else if (k == 2) mut = lim(mut + d, 0, 100); else if (s > 0) sow(); break;
    case PG_TRAY: if (!k) seedling(S.cur + s); else if (k == 1 && S.ts[0]) { int t, g = grown(&t); g = lim(g + s, 0, t); grow_ = g == t ? WHOLE : g; sound(); } break;      /* GROW: a beat a click, from its mother to the seedling */
    case PG_KEPT: if (!k) kept_(kc_ + s); break;
    case PG_OWN: own_knob(k, s); break;
    case PG_GRAFT: if (k < 2) graft_(k, s); break;
    case PG_SCENE: if (!k) when_ = (u8)lim(when_ + s, 0, 3); else if (k == 3) sc_clear(s); break;
    case PG_MIDI:
        if (!k) {                                                        /* BOTH and MIDI are all of the devices, then each one there by its name */
            const int to = out_[who] == O_BOTH || out_[who] == O_MIDI ? host_step(dev_[who], s) : -1; if (to >= 0) { dev_[who] = (u8)to; say_out(); break; }
            int o = lim(out_[who] + s, 0, OUTS - 1); if (o != out_[who]) dev_[who] = (u8)(s < 0 && (o == O_BOTH || o == O_MIDI) ? host_end() : 0); if (uses_crow(o) != uses_crow(out_[who]) || uses_crow(o)) if (o != out_[who]) chan_[who] = (u8)(o == O_CROW ? who & 1 : uses_crow(o) ? 0 : who); out_[who] = (u8)o; if (uses_crow(o) && !crow_here) told("NO CROW YET"); if (o == O_BOTH || o == O_MIDI) say_out(); }
        else if (k == 1) chan_[who] = (u8)lim(chan_[who] + s, 0, CH_TOP[out_[who]]);
        break;
    case PG_LFO: { static const u8 TOP[LFOS] = {RATES - 1, 100, SHAPES - 1, DESTS - 1}; lfo[who][k] = (u8)lim(lfo[who][k] + (k == L_DEPTH ? d : s), 0, TOP[k]); break; }
    default: if (!k) bpm_(d); else if (k == 1) key = lim(key + s, 0, 11); else if (k == 2) { scale_to(s, 0); fam_ = 0; } else { echo = lim(echo + d, 0, 100); echo_ = (float)echo * .01f; }
    }
}
/* a knob's turn is one step of undo, however many clicks, till it rests a second and a half or another is turned. Only what changed something counts, and
 * choosing a seedling or a player changes nothing */
static int differ(const bed_t *a, const bed_t *b) { const u8 *x = (const u8 *)a, *y = (const u8 *)b; for (unsigned i = 0; i < sizeof *a; i++) if (x[i] != y[i]) return 1; return 0; }
static void step_(int id, void (*f)(int, int), int a, int b)
{
    static bed_t was; gather(); was = S; int n = kept_steps; f(a, b); gather();
    if (n != kept_steps) return;                                         /* (it kept its own) */
    was.cur = S.cur; if (!differ(&was, &S)) return;
    if (id != un_key || un_t <= 0.f) { push(&was); un_key = id; }
    un_t = 1.5f;
}
static void fd_set(int to, int v) { step_(8192, fd_put, to, v); }        /* (all the faders are one step of undo) */
static void look_step(int s); static const char *look_name(void);
#include "tap.c"
#ifndef UI_MS
#define UI_MS() (u32)(now_t * 1000.f)
#endif
static void tap_tempo(void)                                              /* SAVE + REC. A run of taps is one step of undo, kept here and not by step_(), which calls btn_(): the FM-1's stack allows no ring of calls */
{
    const int v = ext_ ? 0 : tap_(UI_MS()); if (ext_) { told("FOLLOWS A CLOCK"); return; } if (v && lim(v, 40, 200) != bpm) { if (un_key != 8193 || un_t <= 0.f) { keepu(); un_key = 8193; } un_t = 2.5f; bpm = lim(v, 40, 200); tempo((float)bpm); }
    tn_ = 0; ts_("TAP"); if (v) { ts_(" "); tv_(bpm / 10); tv_(bpm % 10); } told(tb);
}
static int step_to(int v, int s, int n) { return s ? lim(v + s, 0, n - 1) : (v + 1) % n; }                    /* s 0: the next, and round */
static void row_set(int s)                                               /* a row's value: that way; 0: the next one, or in */
{
    menu_new = 0;
    switch (row_) {
    case M_COLOR: if (s || menu_ == ME_COLS) look_step(s ? s : 1); menu_ = ME_COLS; break;             /* the sheet of them (menu.c) */
    case M_GROUND: day_ = s ? s > 0 : !day_; break;
    case M_ACCEL: accel_ = (u8)step_to(accel_, s, 2); break;
    case M_LIGHTS: lights_ = (u8)step_to(lights_, s, 7); break;
    case M_DARK: dark_ = (u8)step_to(dark_, s, 5); break;
    case M_IDLE: idle_ = (u8)step_to(idle_, s, 2); break;
    case M_POWER: break;
    case M_WIRES: if (s >= 0) { menu_ = ME_WIRES; row_ = ROW2; } break;
    case M_FADERS: if (s >= 0) menu_ = ME_FADERS; break;
    case M_MON: if (s >= 0) menu_ = ME_MON; break;
    case M_ABOUT: if (s >= 0) { menu_ = ME_WORDS; } break;
    case M_HOST: host_wants = (u8)step_to(host_wants, s, 2); break;
    case M_CLOCK: clk_out = (u8)step_to(clk_out, s, 2); break;
    case M_KEYS: key_in = (u8)step_to(key_in, s, 2); break;
    case M_KEYCH: key_ch = (u8)step_to(key_ch, s, 17); break;
    case M_CWCLK: cw_clk = (u8)step_to(cw_clk, s, 5); break;
    case M_GLIDE: cw_glide = (u8)(s ? lim(cw_glide + s * 5, 0, 100) : cw_glide >= 100 ? 0 : cw_glide + 5); break;
    case M_ZERO: cw_zero = (u8)(s ? lim(cw_zero + s, 24, 84) : cw_zero >= 84 ? 24 : cw_zero + 12 > 84 ? 84 : cw_zero + 12); break;
    case M_IN1: cw_in[0] = (u8)step_to(cw_in[0], s, INS); break;
    default: cw_in[1] = (u8)step_to(cw_in[1], s, INS); break;
    }
}
static void menu_enc(int e, int d)
{
    int s = d > 0 ? 1 : -1; if (menu_ == ME_COLS && e != 4) { if (e == 0 || e == 2 || e == 3) menu_ = ME_LIST; else return; }       /* (on to the next row) */
    if (menu_ == ME_FADERS) { if (e == 0 || e == 2 || e == 3) fd_turn(0, s); else if (e > 3 && e < 7) fd_turn(e - 3, s); return; }
    int about = (menu_ >= ME_WORDS && menu_ <= ME_MARK) || menu_ == ME_USB; if (menu_ == ME_MON) return; if (menu_ == ME_USB && e == 4) { host_turn(s); return; }
    if (e == 0 || e == 2 || e == 3) { if (about) about_step(s); else if (menu_ == ME_WIRES) row_ = lim(row_ + s, ROW2, ROWS - 1); else row_ = lim(row_ + s, 0, ROW2 - 1); }
    else if (e == 4 && !about) row_set(s);
}
static void menu_shut(void) { menu_ = 0; hot_t = 0.f; }                   /* back to the page it was opened on */
static void menu_btn(int b)
{
    if (b == B_OCTU) { if (menu_ == ME_LIST || menu_ == ME_WIRES || menu_ == ME_COLS) row_set(0); else if (menu_ != ME_MON && menu_ != ME_FADERS) about_step(1); }
    else if (b == B_OCTD) { if (menu_ == ME_LIST) menu_shut(); else { row_ = menu_ == ME_WIRES ? M_WIRES : menu_ == ME_MON ? M_MON : menu_ == ME_FADERS ? M_FADERS : menu_ == ME_COLS ? M_COLOR : M_ABOUT; menu_ = ME_LIST; } }
}
static int let_be(void) { int a = sv_ask > 0.f; sv_ask = 0.f; return a; }          /* the question about another firmware's data: anything but SAVE leaves it, and does nothing else */
EXPORT(spin) void spin(int m) { spin_ = accel_ ? m : 1; }                /* the host's: the next turn is a fast one, m steps a click where a knob has far to go */
EXPORT(enc) void enc(int e, int d) { sc_sync(); touch_(); if (woke_() || let_be()) return; if (octu_) { help_ = 1 + e; return; } if (menu_) step_(4096 + row_, menu_enc, e, d); else step_(1 + e + 8 * page_ + 128 * who, enc_, e, d); }
static void octave(int d) { pl[who].oct = lim(pl[who].oct + d, -2, 2); told(pl[who].oct ? pl[who].oct < 0 ? "OCTAVE DOWN" : "OCTAVE UP" : "AS IT GREW"); }
static void enter(void)                                                  /* OCT+: into what is on the page */
{
    if (page_ == PG_HOME) octave(1); else if (page_ == PG_CROSS) sow(); else if (page_ == PG_TRAY || page_ == PG_OPEN || page_ == PG_OWN || page_ == PG_GRAFT) keep();
    else if (page_ == PG_KEPT && S.count) { keepu(); S.slot[who] = (u8)nth(kc_); S.on[who] = 1; sound(); tn_ = 0; ts_("P"); tv_(who + 1); ts_(" PLAYS IT"); told(tb); }
}
static void btn_(int b, int on);
EXPORT(btn) void btn(int b, int on)
{
    sc_sync(); if (on) { touch_(); if (woke_() && b != B_PLAY && b != B_SAVE) return; }
    if (on && b != B_SAVE && let_be()) return;
    if (b == B_OCTU && !save_) {                                         /* it goes in when let go, unless it was held for help */
        if (on) { octu_ = 1; help_ = 0; octu_t = 0.f; } else if (octu_) { int tap = !help_ && octu_t < .4f; octu_ = help_ = 0; if (tap) step_(0, btn_, b, 1); }
        return;
    }
    if (octu_) { if (on) help_ = 10 + b; return; }
    if (b == B_HOME && !save_) {                                         /* let go, HOME; held, the settings, or out of them (draw) */
        if (on) { home_ = 1; home_t = 0.f; } else if (home_) { home_ = 0; menu_ = 0; btn_(b, 1); }
        return;
    }
    if (on && b == B_OCTD && !save_) step_(0, btn_, b, 1); else btn_(b, on);
}
static void btn_(int b, int on)
{
    if (b == B_SAVE) { if (on) { save_ = 1; save_t = 0.f; } else { if (save_ == 1 && save_t < .8f) save_tap(); save_ = 0; } return; }
    if (!on) return;
    if (menu_ && !save_ && b != B_PLAY) { if (b > B_PLAY) { menu_btn(b); return; } menu_ = 0; }          /* (a page's button goes to its page) */
    if (save_) { save_ = 2; if (b == B_OCTD) undo(); else if (b == B_FX) redo(); else if (b == B_REC) tap_tempo(); else if (b == B_GLO) day_ ^= 1; else if (b == B_OCTU) { look_step(1); told(look_name()); } return; }          /* 2: held for something, so letting go says nothing */
    switch (b) {
    case B_PLAY: go(!run); break;
    case B_REC: compost(); break;
    case B_OCTU: enter(); break;
    case B_OCTD: if (page_ == PG_HOME) octave(-1); else if (page_ == PG_TRAY) page_to(PG_CROSS); else if (page_ == PG_OWN) own_at = lim(own_at - 1, 0, 35); break;
    default: if (b >= 0 && b < B_PLAY) group(b);
    }
}
static int white(int k) { for (int i = 0; i < RIBS; i++) if (WHITE8[i] == k) return i; return -1; }
static void keys_(int k, int on);
static int editing(void) { return page_ == PG_SCALE && scale == USER_; }  /* the keys are USER's notes, in and out */
EXPORT(key_) void key_(int k, int on) { sc_sync(); if (!on) return; touch_(); woke_(); if (let_be()) return; if (octu_) help_ = 8; else if (menu_) return; else if (page_ == PG_CROSS) step_(0, keys_, k, 1); else if (editing()) step_(2048 + k, keys_, k, 1); else if (page_ == PG_OWN) step_(8194, keys_, k, 1); else keys_(k, 1); }      /* (the keys are played: only a held beat, or a note of USER, is a step) */
static void keys_(int k, int on)
{
    (void)on; int w = white(k);
    if (page_ == PG_TRAY) { if (w >= 0 && w < 8 && S.ts[w]) { seedling(w); if (!run) go(1); } return; }
    if (page_ == PG_KEPT) { if (w >= 0 && w < 8 && (kc_ & ~7) + w < S.count) { kept_((kc_ & ~7) + w); if (!run) go(1); } return; }
    if (page_ == PG_OWN) { own_key(k); return; }
    if (page_ == PG_SCENE) { if (w >= 0 && w < SCENES) { if (save_) { save_ = 2; sc_keep(w); } else sc_go(w); } return; }          /* 2: letting SAVE go says nothing more */
    if (page_ == PG_CROSS) {                                             /* one of the mother's beats, for every seedling to have */
        look_t l; genes_(&plants[S.mum], &l); int n = 0; if (w < 0 || w >= l.ribs) return;
        for (int i = 0; i < RIBS; i++) n += S.held >> i & 1;
        if (n > 1 && !(S.held >> w & 1)) { told("TWO AT MOST"); return; }
        S.held ^= (unsigned short)(1 << w); tn_ = 0; ts_("BEAT "); tv_(w + 1); ts_(S.held >> w & 1 ? " HELD" : " LET GO"); told(tb); return;
    }
    if (editing()) {
        int b = (k + 5 + 12 - key) % 12; if (!b) { told("THE KEY STAYS"); return; }
        user ^= (unsigned short)(1u << b); tn_ = 0; ts_(KEYN[(k + 5) % 12]); ts_(user >> b & 1 ? " IN" : " OUT"); told(tb); return;
    }
    key = (k + 5) % 12; if (page_ == PG_SCALE) { hot = 0; hot_t = 1.6f; } else { tn_ = 0; ts_("KEY "); ts_(KEYN[key]); told(tb); }     /* key 0 is F */
}

/* ---- drawing ---- */
#include "look.c"
static void inv(int x, int y, const char *s, int c) { rect(x - 1, y - 1, len(s) * 6 + 1, 9, c); text(x, y, s, INK_BG); }
static void ring_(int cx, int cy, int at, int c)                          /* at: 0..100 */
{
    for (int a = 0; a < 64; a++) dot(rnd0((float)cx + 7.f * cosn((float)a / 64.f)), rnd0((float)cy + 7.f * trn((float)a / 64.f)), c);
    float t = .375f + .0075f * (float)at; ray((float)cx, (float)cy, cosn(t), trn(t), 7.f, c);
}
static void label(int cx, int y, const char *l, int h) { text(cx - (len(l) * 6 - 1) / 2, y, l, h ? INK_W : INK_G | D75); }
#include "row.h"
static const char *row_l[4]; static int row_n[4]; static char row_box[4], row_v[4][8];       /* the row as it is told: how wide each word is, whether it is a box, the word. row_draw() draws the boxes once all are known */
static void row_put(int i, const char *v, int n, int box) { int k = 0; for (; v[k] && k < 7; k++) row_v[i][k] = v[k]; row_v[i][k] = 0; row_n[i] = n; row_box[i] = (char)box; }
static int dy_;                                                          /* HOME's knobs are at the foot: this much lower */
static void dial_(int i, const char *l, int at, int says)
{
    const char *v = num_(i, "", says); int cx = 15 + i * 30, h = hot == i && hot_t > 0.f, x = cx - (len(v) * 6 - 1) / 2; if (!dy_) row_put(i, "", 15, 0); label(cx, 12 + dy_, l, h); ring_(cx, 28 + dy_, at, h ? INK_W : INK_G);
    if (h) inv(x, 39 + dy_, v, INK_W); else text(x, 39 + dy_, v, INK_G);
}
static void dial(int i, const char *l, int at) { dial_(i, l, at, at); }
static void list(int i, const char *l, const char *v)
{
    row_l[i] = l; row_put(i, v, len(v) * 6 - 1, 1);
}
static void row_draw(void)
{
    int x[4], w[4]; row_fit(row_n, row_box, x, w);
    for (int i = 0; i < 4; i++) {
        const int h = hot == i && hot_t > 0.f; if (row_n[i] > 0 && row_box[i]) { label(15 + i * 30, 12, row_l[i], h); rect(x[i], 21, w[i], 15, h ? INK_W : INK_G); if (!h) rect(x[i] + 1, 22, w[i] - 2, 13, INK_BG); text(x[i] + (w[i] - row_n[i]) / 2, 25, row_v[i], h ? INK_BG : INK_G); }
        row_n[i] = 0;
    }
}
static void hint(int y, const char *s) { row_draw(); text(61, y, s, INK_G | D75); }  /* in the place of two knobs: what the buttons do here */
static void dots_(void) { row_draw(); for (int x = 0; x < SW; x += 2) dot(x, 50, INK_G | D45); }
static void corner(int i, const char *l)                                /* a ring page's four: the name outside, the value beside while it turns */
{
    int right = i & 1, low = i > 1, x = right ? 110 : 9, y = low ? 92 : 27, h = hot == i && hot_t > 0.f, v = trim_of(who, KNOBS[PG_PLANT][i]), n = len(l) * 6 - 1;
    text(right ? 119 - n : 1, low ? 101 : 11, l, h ? INK_W : INK_G | D75); ring_(x, y, v, h ? INK_W : INK_G);
    if (h) { const char *q = num_(i, "", v); inv(right ? 100 - len(q) * 6 : 20, y - 3, q, INK_W); }
}
static void frame(const char *l)                                         /* the header, and the group's pages as tabs: Tessera's mo_head and mo_foot */
{
    int g = PAGE[page_].group, a = page_, n = 0; while (a && PAGE[a - 1].group == g) a--;
    while (a + n < PAGES && PAGE[a + n].group == g) n++;
    rect(0, 9, SW, 1, INK_G);
    if (page_ != PG_SCALE) for (int p = 0; p < PLAYERS; p++) for (int y = -2; y <= 2; y++)        /* who is chosen; SCALE is all four's */
        for (int x = -2; x <= 2; x++) { int q = x * x + y * y; if (q < 6 && (p == who || q > 2)) dot(99 + 6 * p + x, 4 + y, label_ink(p)); }
    if (say_t > 0.f) inv(2, 1, say_, INK_W);
    else {
        text(1, 1, l, INK_G);
        if (n > 1) { tn_ = 0; static char at[8]; tv_(page_ - a + 1); ts_("/"); tv_(n); for (int i = 0; i <= tn_; i++) at[i] = tb[i]; text(95 - tn_ * 6, 1, at, INK_G | D75); }
    }
    if (page_ == PG_HOME) return;
    rect(0, 109, SW, 1, INK_G);
    int w = 1, first = 0, last, x, x0, x1; for (int i = 0; i < n; i++) w += len(PAGE[a + i].tab) * 6 + 4;
    int fit = w - 5 <= 119; x0 = fit ? 1 : 5; x1 = fit ? 119 : 113;
    for (;; first++) { x = x0; for (int i = first; i <= page_ - a; i++) x += len(PAGE[a + i].tab) * 6 + 4; if (first >= page_ - a || x - 5 <= x1) break; }          /* the first tab: the page's own fits after it */
    for (x = x0, last = first; last < n; last++) {
        const char *t = PAGE[a + last].tab; if (x + len(t) * 6 - 1 > x1) break;
        if (a + last == page_) inv(x + 1, 112, t, INK_G); else text(x + 1, 112, t, INK_G | D75);
        x += len(t) * 6 + 4;
    }
    for (int i = 0; i < 3; i++) { if (first) rect(i, 115 - i, 1, 1 + 2 * i, INK_G | D75); if (last < n) rect(119 - i, 115 - i, 1, 1 + 2 * i, INK_G | D75); }          /* more that way */
}
static int beat_of(int p) { return run && step && pl[p].on ? phrase_at(p, step - 1) : -1; }
static const char *name_(int s) { static char h[12]; if (s < FOUND) return LONG_[s]; if (s >= WILD0) return "SEEDLING"; tn_ = 0; ts_("NO. "); tv_(S.num[s - KEPT0]); for (int i = 0; i <= tn_; i++) h[i] = tb[i]; return h; }
static void player(int p, int cy, float R)                               /* one of the four, in its own column */
{
    if (S.on[p]) draw_plant(15 + 30 * p, cy, R, &plants[pl[p].on ? pl[p].slot : S.slot[p]], pl[p].on ? beat_of(p) : -1, plant_ink(p, run && pl[p].on)); else text(7 + 30 * p, cy - 3, "OFF", INK_G | D75);
}
static const char *const P_[4] = {"P1", "P2", "P3", "P4"};
static void home_page(void)
{
    static char b_[4][8]; frame("");
    if (say_t <= 0.f) {
        for (int i = 0; i < 4; i++) rect(1 + i, 1 + i, 1, 7 - 2 * i, INK_G | (run ? 0 : D45)); text(8, 1, num_(0, "", bpm), INK_G);
        const char *n = S.on[who] ? name_(S.slot[who]) : "OFF"; text(95 - len(n) * 6, 1, n, INK_G | D75);
    }
    for (int p = 0; p < PLAYERS; p++) {
        int x = 30 * p, o = pl[p].oct, s = S.slot[p]; if (p == who) { rect(x, 10, 1, 62, INK_G); rect(x + 29, 10, 1, 62, INK_G); rect(x, 71, 30, 1, INK_G); }
        const char *n = !S.on[p] ? "" : s >= WILD0 ? "SEED" : s < FOUND ? SHORT_[s] : 0; if (!n) { tn_ = 0; ts_("N"); tv_(S.num[s - KEPT0]); for (int i = 0; i <= tn_; i++) b_[p][i] = tb[i]; n = b_[p]; }
        text(x + 15 - (len(n) * 6 - 1) / 2, 13, n, label_ink(p)); player(p, 40, 10.f);
        inv(x + 4, 61, P_[p], label_ink(p) | (S.on[p] ? 0 : D45)); if (o) { static const char *const O_[5] = {"-2", "-1", "", "+1", "+2"}; text(x + 17, 61, O_[o + 2], label_ink(p)); }
    }
    for (int x = 0; x < SW; x += 2) dot(x, 74, INK_G | D45);
    static const char *const L_[4] = {"LEVEL", "TONE", "DECAY", "ECHO"}; dy_ = 66; for (int k = 0; k < 4; k++) dial(k, L_[k], trim_of(who, KNOBS[0][k])); dy_ = 0;
}
static const char *voice_name(int r) { return r == R_FLUTE ? "FLUTE" : r == R_STRING ? "STRING" : "FM"; }
static const char *range_name(int o) { return o < 1 ? "LOW" : o > 1 ? "HIGH" : "MID"; }        /* the plant's own octave and OCT's */
static void amid(int y, const char *t) { int w = len(t) * 6 - 1, x = 60 - w / 2; rect(x - 2, y - 1, w + 4, 9, INK_BG); text(x, y, t, INK_G | D75); }
static void plant_page(void)
{
    int s = S.slot[who]; frame(S.on[who] ? name_(s) : "OFF");
    if (S.on[who]) draw_plant(60, 59, 29.f, &plants[pl[who].on ? pl[who].slot : s], pl[who].on ? beat_of(who) : -1, plant_ink(who, run && pl[who].on)); else text(24, 56, "TURN PRESETS", INK_G | D75);
    corner(0, "LEVEL"); corner(1, "TONE"); corner(2, "DECAY"); corner(3, "ECHO");
    if (S.on[who]) { look_t l; express(&plants[s], &l); amid(11, range_name(l.sound[S_OCT] + pl[who].oct)); amid(101, voice_name(l.sound[S_RATIO])); }
}
static void line_(int x, int y, int *was, int c) { int a = *was < 0 ? y : *was, b = y; if (a > b) { int t = a; a = b; b = t; } rect(x, a, 1, b - a + 1, c); *was = y; }
static void tone_page(void)                                              /* two turns of its wave, as a note starts */
{
    static const char *const L_[4] = {"TONE", "EDGE", "BODY", "ACCNT"}; frame("TONE"); for (int k = 0; k < 4; k++) dial(k, L_[k], trim_of(who, KNOBS[PG_TONE][k])); dots_();
    const u8 *g = pl[who].l.sound; float ix = (float)g[S_INDEX] * .013f / (g[S_RATIO] > 3 ? 2.f : 1.f), fb_ = (float)g[S_FB] * .0022f, bd = (float)g[S_BODY] * .0035f, last = 0.f, low = -.19f; int was = -1, eng = g[S_RATIO] < R_FLUTE ? 0 : g[S_RATIO]; u32 pc = 0, pm = 0, st = 0xFFFFFFFFu / 224u;
    for (int x = 0; x < 112; x++) for (int j = 0; j < 4; j++) {
        last = sn(pm + (u32)(int)(last * fb_ * 6.0e8f)); float y = (sn(pc + ((u32)(int)(last * ix * 2.67e6f) << 8)) + sn(pc) * bd) / (1.f + bd);
        if (eng == R_FLUTE) { float h = .05f + (float)g[S_INDEX] * .0022f; y = (sn(pc) + sn(pc * 3u) * h + sn(pc * 5u) * h * h * .8f + sn(pc) * bd * .7f + ((float)(mix_((u32)(x * 4 + j) + 7u) >> 24) * (1.f / 128.f) - 1.f) * (float)g[S_FB] * .0012f) / (1.2f + bd * .7f); }
        else if (eng) { low += ((pc < 0x30A3D70Au ? .81f : -.19f) - low) * (.02f + (float)g[S_INDEX] * .0016f); y = low * (1.f + 2.5f * fb_ * (low < 0.f ? -low : low)) * .8f; }
        pc += st; pm += (u32)((float)st * RATIO[eng ? 1 : g[S_RATIO]]); if (j == 3) line_(4 + x, 80 - rnd0(y * 23.f), &was, INK_G);
    }
}
static void env_page(void)                                               /* a second and a half: how loud, and, dimmer, how bright */
{
    static const char *const L_[3] = {"ATK", "DECAY", "FADE"}; frame("ENV"); for (int k = 0; k < 3; k++) dial(k, L_[k], trim_of(who, KNOBS[PG_ENV][k])); list(3, "REST", gap[who] ? num_(3, "", gap[who]) : "OFF"); dots_();
    const u8 *g = pl[who].l.sound; float at = .001f + (float)g[S_ATT] * .0012f, dec = .05f + (float)(g[S_DECAY] * g[S_DECAY]) * 3.0e-5f, id = .02f + (float)(g[S_IDEC] * g[S_IDEC]) * 1.6e-5f, a = 1.f, b = 1.f; const float dt = 1.5f / 112.f; int w0 = 104, w1 = 104;
    for (int x = 0; x < 112; x++) { float t = (float)x * dt, up = t < at ? t / at : 1.f; line_(4 + x, 104 - rnd0(b * up * 46.f), &w1, INK_G | D45); line_(4 + x, 104 - rnd0(a * up * 46.f), &w0, INK_G); if (t >= at) a -= a * (dt / (dec + dt)); b -= b * (dt / (id + dt)); }
}
static void echo_page(void)                                              /* a note and its echoes over two bars */
{
    static const char *const T_[5] = {"1/16", "1/8", "3/16", "1/4", "3/8"}; frame("ECHO"); dial(0, "SEND", trim_of(who, T_ECHO)); dial(1, "LEVEL", echo); dial(2, "FDBK", fdbk); list(3, "TIME", T_[late_i]); dots_();
    float h = 46.f * lim((int)pl[who].l.sound[S_ECHO], 0, 255) * .0039f * echo_; rect(6, 58, 2, 46, INK_G); for (int i = 0; i <= 32; i += 4) rect(6 + i * 3, 105, i & 15 ? 1 : 2, i & 15 ? 1 : 3, INK_G | D60);
    for (int t = LATE[late_i]; t <= 35 && h >= .5f; t += LATE[late_i], h *= fdbk_) { int y = rnd0(h); rect(6 + t * 3, 104 - y, 2, y, INK_G | D75); }
}
static void verb_page(void)                                              /* a note and what the room makes of it, over six seconds */
{
    frame("REVERB"); dial(0, "SEND", room[who]); dial(1, "SIZE", rv[0]); dial(2, "TONE", rv[1]); dial(3, "LEVEL", rv[2]); dots_();
    if (!room[who]) { text(18, 72, "SEND IS 0: OFF", INK_G | D75); return; }
    float h = 46.f * (float)room[who] * .01f * (.25f + .75f * rv_out), k = 1.f - (1.f - rv_fb) * .97f / rv_to; if (!rv[2]) h = 0.f;      /* (a twentieth of a second a column, about once round the lines) */
    rect(6, 58, 2, 46, INK_G); for (int i = 0; i <= 6; i++) rect(6 + i * 18, 105, 1, i ? 1 : 3, INK_G | D60);
    for (int x = 10; x < 116 && h >= .5f; x += 2) { int y = rnd0(h); for (int j = 0; j < y; j++) dot(x, 103 - j, INK_G | (j > y * rv[1] / 100 ? D45 : D75)); for (int j = 0; j < 2; j++) h *= k; }
}
static void scale_page(void)                                             /* an octave from the key: what is in the scale is full */
{
    static const char *const FAM_[FAMS] = {"ALL", "WEST", "JPN", "USER"}; const char *n = SC[scale].name, *h = scale == USER_ ? "KEYS: NOTES IN, OUT" : "KEYS: THE KEY";
    frame("SCALE"); list(0, "KEY", KEYN[key]); list(1, "FAM", FAM_[fam_]); list(2, "SCALE", SC[scale].tab); dots_(); dial_(3, "SWNG", swing * 4, 50 + swing);
    text(60 - (len(n) * 6 - 1) / 2, 54, n, INK_G); text(60 - (len(h) * 6 - 1) / 2, 100, h, INK_G | D75);
    for (int i = 0; i < 12; i++) { int in = (int)(notes_() >> i & 1u), q = in ? 29 : 10, c = i ? INK_G : INK_W; rect(6 + 9 * i, 95 - q, 8, q, in ? c : INK_G | D45); if (!in) rect(7 + 9 * i, 96 - q, 6, q - 2, INK_BG); }
}
static void lfo_page(void)                                               /* two of its turns, where it is, and the plant that sways with it */
{
    static const char *const R_[RATES] = {"1/16", "1/8", "1/4", "1/2", "1B", "2B", "4B", "8B", "16B"}, *const E_[RATES] = {"1/16", "1/8", "1/4", "1/2", "BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS"};
    static const char *const SH_[SHAPES] = {"SINE", "TRI", "RAMP", "SQR", "RAND"}, *const D_[DESTS] = {"TONE", "EDGE", "DCAY", "LEVL", "ECHO", "PAN", "PTCH"}, *const DL_[DESTS] = {"TONE", "EDGE", "DECAY", "LEVEL", "ECHO", "PAN", "PITCH"}; static char w_[24];
    const u8 *q = lfo[who]; const int k = q[L_RATE], h = q[L_DEPTH], to = q[L_DEST]; const u32 at = lfo_p, cyc = at >> (16 + k) & ~1u; int was = -1;
    frame("LFO"); list(0, "RATE", R_[k]); dial(1, "DEPTH", h); list(2, "WAVE", SH_[q[L_SHAPE]]); list(3, "DEST", D_[to]); dots_();
    for (int x = 0; x < 80; x += 2) dot(4 + x, 74, INK_G | D45);
    for (int x = 0; x < 80; x++) { u32 ph = (u32)(x % 40) * 107374182u; line_(4 + x, 74 - rnd0(lfo_wave(q[L_SHAPE], cyc + (u32)(x / 40), ph, who) * (float)h * .18f), &was, h ? INK_G : INK_G | D45); }
    if (h) { int x = 4 + 40 * (int)(at >> (16 + k) & 1u) + (int)((at << (16 - k)) / 107374183u); rect(x - 1, 73 - rnd0(lfo_now(who) * 18.f), 3, 3, INK_W); }
    if (S.on[who]) { sway_ = lfo_now(who) * .05f; draw_plant(103, 74, 10.f, &plants[pl[who].on ? pl[who].slot : S.slot[who]], pl[who].on ? beat_of(who) : -1, plant_ink(who, run && pl[who].on)); sway_ = 0.f; }
    tn_ = 0; if (!h) ts_("DEPTH IS 0: OFF"); else if (AWAY(as_out[who]) && to != LD_LEVEL && to != LD_DECAY) ts_("OUT: LEVEL, DECAY"); else { ts_(DL_[to]); ts_(", EACH "); ts_(E_[k]); }
    for (int i = 0; i <= tn_; i++) w_[i] = tb[i]; text(60 - (tn_ * 6 - 1) / 2, 98, w_, INK_G | D75);
}
static void four(void) { for (int p = 0; p < PLAYERS; p++) { player(p, 74, 10.f); if (p == who) inv(10 + 30 * p, 96, P_[p], INK_W); else text(10 + 30 * p, 96, P_[p], label_ink(p) | (S.on[p] ? 0 : D45)); } }
static void open_page(void)
{
    static const char *const B_[4] = {"OFF", "4", "8", "16"}; frame("OPEN"); list(0, "BARS", B_[open_]); dial(1, "MUT", mut); int w = S.on[who] && S.slot[who] >= WILD0;
    if (w) { hint(14, "OCT+ KEEPS"); hint(27, "REC DROPS"); hint(38, "THIS ONE"); } else { hint(14, "PLAYERS"); hint(25, "BREED ON"); hint(36, "THEIR OWN"); }
    dots_(); four();
}
static const char *way(char *b, int o, int c)                            /* a player's channel, output or voice, for the way out it has */
{
    static const char *const C_[8] = {"1+2", "3+4", "1+2E", "3+4E", "TR1", "TR2", "TR3", "TR4"}; if (o == O_FM1) return "-"; if (o == O_CROW) return C_[c & 7];
    if (uses_crow(o)) { if (!c) return "ANY"; } else c++;
    tn_ = 0; if (!uses_crow(o)) ts_("CH"); else ts_("V"); tv_(c); for (int i = 0; i <= tn_; i++) b[i] = tb[i]; return b;
}
static const char *out_name(int p, const char *n) { static char b[PLAYERS][5]; if (!dev_[p] || (out_[p] != O_BOTH && out_[p] != O_MIDI)) return n; hw_put(b[p], host_to4(dev_[p]), 4); return b[p]; }
static void midi_page(void)                                              /* the chosen player's way out, and its channel there */
{
    static const char *const O_[OUTS] = {"FM-1", "BOTH", "MIDI", "CROW", "JF", "W/"}, *const L_[OUTS] = {"CHAN", "CHAN", "CHAN", "OUTS", "VOICE", "VOICE"}; static char c_[5][8]; int o_ = out_[who];
    frame("OUT"); list(0, o_ == O_BOTH && dev_[who] ? "+FM1" : "OUT", out_name(who, O_[o_])); list(1, L_[o_], uses_crow(o_) ? way(c_[4], o_, chan_[who]) : num_(0, "", chan_[who] + 1)); hint(14, "MORE:"); hint(25, "HOLD HOME"); hint(36, "MIDI+CROW"); dots_();
    for (int p = 0; p < PLAYERS; p++) {
        int x = 4 + 30 * p, c = label_ink(p) | (S.on[p] ? 0 : D60); if (p == who) inv(x, 57, P_[p], INK_W); else text(x, 57, P_[p], c);
        text(x, 69, out_name(p, O_[out_[p]]), c); text(x, 80, way(c_[p], out_[p], chan_[p]), c);
    }
    int need = 0; for (int p = 0; p < PLAYERS; p++) need |= uses_crow(out_[p]);
    text(4, 97, need && !host_on ? "USB HOST IS OFF" : need && !crow_here ? "NO CROW FOUND" : by_crow() ? "CROW IS THE CLOCK" : ext_ ? "FOLLOWS A CLOCK IN" : clk_out ? "SENDS ITS CLOCK" : "NO CLOCK IN OR OUT", (need && !crow_here) || ext_ ? INK_W : INK_G | D75);
}
static const char *const N9[10] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
static void scene_page(void)                                             /* the eight: the four plants of each as columns, a rib taller a beat; its number and key. Filled: the one chosen, with a dot once it is no longer as it was kept */
{
    static const char *const W_[4] = {"1 BAR", "2 BARS", "4 BARS", "8 BARS"}; static char n_[SCENES][6]; const int same = sc_same(), on = (int)(now_t * 6.f) & 1;
    frame("SCENES"); list(0, "WHEN", W_[when_ & 3]); list(3, "CLR", S.scnow ? N9[S.scnow] : "-"); dots_();
    if (!sc_at(SCENES)) { text(12, 60, "HOLD SAVE, PRESS", INK_G); text(12, 72, "A WHITE KEY.", INK_G); text(12, 88, "IT KEEPS A SCENE.", INK_G | D75); return; }
    for (int i = 0; i < SCENES; i++) {
        const int x = 1 + 30 * (i & 3), y = 72 + 29 * (i >> 2), now = S.scnow == i + 1, to = sc_st && sc_to == i + 1; scn_t q;
        if (!S.scl[i]) { text(x + 1, y, N9[i + 1], INK_G | D45); continue; }
        sc_open(i, &q); for (int p = 0; p < PLAYERS; p++) {
            const int s = sc_slot(&q, p), cx = x + 1 + 6 * p; look_t l; if (!q.on[p]) { rect(cx + 1, y - 4, 3, 1, INK_G | D45); continue; }
            express(&plants[s], &l); const int h = l.ribs * 2 - 1, c = label_ink(p); rect(cx + 1, y - 3 - h, 3, 1, c); rect(cx, y - 2 - h, 5, h - 1, c); if (!(l.kind & CREST)) for (int j = 1; j < h - 2; j += 2) dot(cx + 2, y - 2 - h + j, 0);
        }
        tn_ = 0; tv_(i + 1); ts_(" "); ts_(KEYN[q.key]); for (int k = 0; k <= tn_; k++) n_[i][k] = tb[k];
        if (now ? !(sc_ask > 0.f && on) : to && on) inv(x + 1, y, n_[i], INK_W); else text(x + 1, y, n_[i], INK_G);
        if (now && !same) rect(x + 25, y + 2, 3, 3, INK_W);
    }
}
static void mix_page(void) { frame("MIX"); for (int p = 0; p < PLAYERS; p++) dial(p, P_[p], trim_of(p, T_LEVEL)); dots_(); four(); }
static void cross_page(void)
{
    frame("CROSS"); list(0, "MOTH", name4(0, S.mum)); list(1, "FATH", name4(1, S.dad)); dial(2, "MUT", mut); list(3, "SOW", "OCT+"); dots_();
    const plant_t m = scion_(&plants[S.mum]), f = scion_(&plants[S.dad]);      /* (what they pass on: of a graft, the scion alone) */
    held_ = S.held; draw_plant(30, 80, 18.f, &m, -1, plant_ink(who, 0)); held_ = 0; draw_plant(90, 80, 18.f, &f, -1, plant_ink(who, 0));
    for (int k = -3; k <= 3; k++) { dot(60 + k, 80 + k, INK_G); dot(60 + k, 80 - k, INK_G); }
}
static void eight(int k, int s, const char *n, int on, int line, int gone) /* one of eight on a page: its number at its left foot */
{
    int x = 17 + 30 * (k & 3), y = 65 + 29 * (k >> 2), w = len(n) * 6 - 1, nx = 30 * (k & 3) + 1;
    if (gone) text(x - 2, y - 3, "-", INK_G | D75); else draw_plant(x, y, 8.5f, &plants[s], on ? beat_of(who) : -1, plant_ink(who, on && run));
    rect(nx - 1, y + 4, w + 2, 10, INK_BG); if (on) inv(nx, y + 6, n, INK_W); else text(nx, y + 6, n, INK_G | (line ? 0 : D75)); if (line) rect(nx, y + 14, w, 1, INK_G);
}
static void tray_page(void)
{
    static char gr[8]; frame("TRAY");
    if (!S.ts[0]) { text(18, 60, "NOTHING SOWN.", INK_G); text(18, 74, "CROS, THEN OCT+", INK_G | D75); return; }
    int t, g = grown(&t); tn_ = 0; if (g == t) ts_("ALL"); else if (!g) ts_("NONE"); else { tv_(g); ts_("/"); tv_(t); } for (int i = 0; i <= tn_; i++) gr[i] = tb[i];
    list(0, "SEED", N9[S.cur + 1]); list(1, "GROW", gr); hint(18, "OCT+ KEEPS"); hint(29, "REC DROPS"); dots_();
    for (int k = 0; k < 8; k++) eight(k, k == S.cur && S.ts[k] != T_GONE ? shown() : TRAY0 + k, N9[k + 1], k == S.cur, S.ts[k] == T_KEPT, S.ts[k] == T_GONE);
}
static void own_page(void)                                                /* the plant it is so far, and its notes: a column a step, the chosen one marked */
{
    static const char *const L_[4] = {"OFF", "1", "2", "3"}; static char s_[4]; const int n = S.obeats * AREOLES, w = 72 / n, any = own_any(), at = run ? beat_of(who) : -1;
    s_[0] = (char)('1' + (own_at >> 2)); s_[1] = '.'; s_[2] = (char)('1' + (own_at & 3)); s_[3] = 0;
    frame("OWN"); list(0, "STEP", s_); list(1, "LOUD", L_[S.own[own_at >> 2][own_at & 3] >> 4]); list(2, "BEATS", N9[S.obeats]); list(3, "BODY", SHORT_[S.obody]); dots_();
    if (!any) { text(18, 60, "PLAY THE KEYS.", INK_G); text(18, 74, "STOPPED: BY STEP", INK_G | D75); text(18, 86, "PLAYING: IN TIME", INK_G | D75); }
    else {
        draw_plant(21, 78, 18.f, &plants[OWN0], at >= 0 ? at : own_at, plant_ink(who, run));
        for (int i = 0; i < n; i++) { const int v = S.own[i >> 2][i & 3], x = 45 + i * w; if (v >> 4) rect(x, 99 - 3 * (v & 15) - (v >> 4), w > 2 ? w - 1 : 2, 1 + (v >> 4), i == at ? INK_W : INK_G); }
    }
    for (int i = 0; i < n; i++) if (!(i & 3)) rect(45 + i * w, 101, 1, 2, INK_G | D60);
    rect(45 + own_at * w, 104, w, 2, INK_W);
}
static void graft_page(void)                                             /* the rootstock, the scion, and what they make */
{
    frame("GRAFT"); list(0, "ROOT", name4(0, S.stock)); list(1, "SCION", name4(1, S.scion)); hint(22, "OCT+ KEEPS"); hint(33, "THE GRAFT"); dots_();
    draw_plant(17, 67, 9.f, &plants[S.scion], -1, INK_G); draw_plant(17, 92, 12.f, &plants[S.stock], -1, INK_G | D75);      /* the scion over its rootstock */
    rect(38, 80, 10, 1, INK_G); for (int k = 1; k < 4; k++) { dot(48 - k, 80 - k, INK_G); dot(48 - k, 80 + k, INK_G); }
    if (S.stock == S.scion) { text(56, 74, "CHOOSE TWO", INK_G); text(56, 85, "PLANTS", INK_G); return; }
    draw_plant(84, 79, 21.f, &plants[GRAFT0], pl[who].on && pl[who].slot == GRAFT0 ? beat_of(who) : -1, plant_ink(who, run));
}
static void kept_page(void)
{
    static char n_[8][4]; frame("KEPT"); if (!S.count) { text(18, 60, "NOTHING KEPT YET", INK_G); text(18, 74, "TRAY, THEN OCT+", INK_G | D75); return; }
    kc_ = lim(kc_, 0, S.count - 1); int a = kc_ & ~7; list(0, "PLANT", num_(0, "", S.num[nth(kc_) - KEPT0])); { static char g_[8]; tn_ = 0; ts_("GEN "); tv_(gen_of(nth(kc_))); for (int i = 0; i <= tn_; i++) g_[i] = tb[i]; hint(14, plants[nth(kc_)].h[0].crest & GRAFTED ? "A GRAFT" : gen_of(nth(kc_)) ? g_ : "YOUR OWN"); } hint(27, "OCT+ PLAYS"); hint(38, "REC DROPS"); dots_();
    for (int k = 0; k < 8 && a + k < S.count; k++) { int s = nth(a + k), pl_ = 0; tn_ = 0; tv_(S.num[s - KEPT0]); for (int i = 0; i <= tn_; i++) n_[k][i] = tb[i]; for (int p = 0; p < PLAYERS; p++) pl_ |= S.on[p] && S.slot[p] == s; eight(k, s, n_[k], a + k == kc_, pl_, 0); }      /* underlined: a player has it */
}
#include "help.c"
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
        stem_ = fo ? INK_P + id[k] : INK_NO; if (!all) for (int q = PLAYERS - 1; q >= 0; q--) if (S.on[q] && S.slot[q] == id[k]) stem_ = INK_P + q;       /* whose it is; a species nobody has, its own */
        column(x, b, h, w, p, f, dim);
        int on = 0; for (int q = 0; q < PLAYERS; q++) on |= run && pl[q].on && pl[q].slot == id[k];
        if (bloom > 0.f && !(l.kind & CREST) && (all == 2 || (all == 1 ? k == 1 : on))) {
            /* a kept plant's come from its number, so they stay where they are: one open for sure, then perhaps another and a bud */
            u32 z = fo ? 0 : (u32)(id[k] >= WILD0 ? 100 + id[k] + 4 * S.wgen[id[k] - WILD0] : S.num[id[k] - KEPT0]) * 2654435761u; z ^= z >> 15; int m = fo ? 8 : 1 + (int)(z >> 4) % 3, sd = z & 1 ? 1 : -1;
            for (int j = 0; j < m; j++) {
                int s_ = j & 1 ? -sd : sd, dn = 7 + (int)(z >> ((8 + 4 * j) & 31)) % 8 + j * 9, how = j == 0 ? 3 - (int)(z >> 6 & 1) : j == 1 ? 1 + (int)(z >> 7 & 1) : 1;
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
    float sky = (float)(step % 256u) / 256.f;
    land_back(run ? sky : .72f, run ? 12 : 30, day_, 10, 0, (int)(now_t * 2.f), run ? (int)(step / 256u % 8u) : 0); shut_ = day_; stand(1.f, 1.f, 0, 0); frame("LANDSCAPE");
    if (hot_t > 0.f) { rect(0, 10, SW, 40, 0); list(0, "BPM", num_(0, "", bpm)); list(1, "KEY", KEYN[key]); list(2, "SCALE", SC[scale].tab); dial(3, "ECHO", echo); dots_(); }
}
static void big(int x, int y, const char *s, int n) { for (int i = 0; s[i] && i < n; i++, x += 12) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[s[i] - 32][r] >> (4 - k) & 1) rect(x + 2 * k, y + 2 * r, 2, 2, INK_G); }
static float ramp(float a, float b) { float t = (boot_t - a) / (b - a); return t < 0.f ? 0.f : t > 1.f ? 1.f : t; }
/* the power-on, 2.2 s: the stand grows as the moon rises, a flower opens, the name */
static void boot_page(void) { land_back(.15f + .6f * ramp(0.f, 1.5f), (int)(30.f * ramp(0.f, .5f)), day_, 0, 0, 0, 0); shut_ = day_; stand(ramp(0.f, 1.2f), ramp(1.2f, 1.6f), 1, 0); if (boot_t > 1.3f) big(25, 102, "ACHUMA", (int)(ramp(1.3f, 1.65f) * 6.01f)); }
#include "menu.c"
static void clear_(void) { memset(fb, 0, sizeof fb); memset(pool, 0, sizeof pool); txn = pooln = 0; }
EXPORT(draw) u8 *draw(float dt)
{
    sc_sync(); if (host_on) hw_.crow = crow_here;
    { const char *q = host_news(host_on); if (q) told(q); } if (menu_ == ME_USB && !host_on) menu_ = ME_WORDS;
    { const int f = fd_frame(save_, menu_ == ME_FADERS, fd_knob); if (f != FD_NOTHING) { told(fd_say); if (f != FD_MOVED) save_ = 2; } }
    now_t += dt; if (hot_t > 0.f) hot_t -= dt; if (say_t > 0.f) say_t -= dt; if (un_t > 0.f) un_t -= dt; if (sc_ask > 0.f) sc_ask -= dt; if (octu_) octu_t += dt; if (save_) save_t += dt; if (home_ && (home_t += dt) >= .4f) { home_ = 0; if (menu_) menu_shut(); else { menu_ = 1; row_ = 0; menu_new = 1; } } if (sv_ask > 0.f) sv_ask -= dt; sv_quiet = run ? 0.f : sv_quiet + dt; if (menu_ != ME_MARK) rg_on = 0; clear_(); col_day = day_; col_who = -1; if (ext_) bpm = lim(rnd0(rate * 15.f / spb), 40, 200); open_check();
    if (boot_t < 2.2f) { boot_t += dt; boot_page(); return fb; }
    if (sv_ask > 0.f) { card_page(H_ASK, "SAVE", "SAVE: REPLACE IT"); return fb; }
    if (octu_ && (help_ || octu_t >= .4f)) { help_page(help_); return fb; }
    if (menu_) { still_ = 0.f; menu_page(); return fb; }
    still_ += dt; if (idle_ && still_ >= 60.f && !save_ && page_ != PG_LAND) { still_ = 60.f; rest_ = 1; land_page(); return fb; }
    static void (*const DRAW[PAGES])(void) = {home_page, plant_page, tone_page, env_page, lfo_page, scale_page, open_page, cross_page, tray_page, kept_page, own_page, graft_page, mix_page, land_page, midi_page, scene_page, echo_page, verb_page}; if (page_ != PG_ECHO && page_ != PG_SCALE && page_ != PG_OPEN && page_ != PG_MIX && page_ != PG_SCENE && page_ != PG_LAND) col_who = who; DRAW[page_]();
    return fb;
}
/* the install page's picture: how much is written, 0..1; failed: it fades and stops; at 1 all four flower (bloom 0..1) */
EXPORT(install) u8 *install(float done, float bloom, int failed, int day) { clear_(); col_day = day; col_who = -1; land_back(.05f + .85f * done, failed ? 0 : 30, day, 0, failed ? D45 : 0, 0, 0); shut_ = day; stand(.12f + .88f * done, bloom, 2, failed ? D45 : 0); return fb; }
EXPORT(is_day) int is_day(void) { return day_; }
EXPORT(set_day) void set_day(int d) { day_ = d; }
EXPORT(page_now) int page_now(void) { return page_; }
EXPORT(menu_now) int menu_now(void) { return menu_; }
EXPORT(power_is) void power_is(int l) { if (!l && power_ > 0) told("BATTERY LOW"); power_ = l; }      /* the host says: 0-3 bars, 4 on USB, -1 not known */
EXPORT(load_is) void load_is(int pc) { load_ = pc; }                      /* the host says how hard it is working, for ABOUT */
EXPORT(lights) u8 *lights(void)                                          /* 14 buttons, then 27 keys: 0 off, 1 dim, 2 lit */
{
    static u8 L[41]; memset(L, 0, sizeof L); int wild_ = S.on[who] && S.slot[who] >= WILD0, w8 = page_ == PG_TRAY ? S.ts[0] ? 8 : 0 : page_ == PG_KEPT ? lim(S.count - (kc_ & ~7), 0, 8) : 0;
    for (int p = 0; p < PAGES; p++) L[PAGE[p].group] = 1; L[PAGE[page_].group] = 2; L[B_SAVE] = save_ ? 2 : 1; L[B_PLAY] = run ? 2 : 1;                    /* lit where a press does something */
    if (menu_) { L[PAGE[page_].group] = 1; L[B_HOME] = 2; L[B_OCTD] = 1; L[B_OCTU] = menu_ != ME_CODE && menu_ != ME_MON; return L; }
    L[B_REC] = L[B_OCTU] = (page_ == PG_TRAY && S.ts[0]) || (page_ == PG_KEPT && S.count) || (page_ == PG_OPEN && wild_) || (page_ == PG_OWN && own_any()); L[B_OCTU] |= (page_ == PG_GRAFT && S.stock != S.scion) || page_ == PG_HOME || page_ == PG_CROSS; L[B_OCTD] = page_ == PG_HOME || page_ == PG_TRAY || (page_ == PG_OWN && own_at) || save_;
    if (page_ == PG_TRAY || page_ == PG_KEPT) for (int i = 0; i < w8; i++) L[14 + WHITE8[i]] = i == (page_ == PG_TRAY ? S.cur : kc_ & 7) ? 2 : page_ == PG_KEPT || S.ts[i] != T_GONE;
    else if (page_ == PG_SCENE) for (int i = 0; i < SCENES; i++) L[14 + WHITE8[i]] = sc_st && sc_to == i + 1 ? (int)(now_t * 6.f) & 1 ? 2 : 0 : S.scnow == i + 1 ? 2 : S.scl[i] > 0;
    else if (page_ == PG_CROSS) { look_t l; genes_(&plants[S.mum], &l); for (int r = 0; r < l.ribs; r++) L[14 + WHITE8[r]] = S.held >> r & 1 ? 2 : 1; }
    else for (int k = 0; k < 27; k++) { int b = (k + 5 + 12 - key) % 12; if (!b) L[14 + k] = 2; else if (editing()) L[14 + k] = user >> b & 1; else if (page_ == PG_OWN) L[14 + k] = (u8)(notes_() >> b & 1u); }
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
#include "phrase.c"
