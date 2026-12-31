/* Scenes: eight of them, who plays what and how. Part of achuma.c's unit, after ui.c's bed and before save.c; what the sound does of it (sc_take, sc_due) is in
 * achuma.c. A scene has each player's plant by its place and its number, on or off, the octave, its knobs, its rest, reverb send and LFO; then the key, the scale and
 * the swing. The tempo, the echo and the reverb themselves, the outputs and open pollination stay as they are.
 *   The page makes the next one ready (sc_go), the sound trades it for what plays on the bar (sc_take), and the panel then follows (sc_sync), first thing in
 *   whatever it does, so S and the engine are never two scenes. sn_ has what was playing after the trade, for undo.
 *   Kept, a scene is a row of bits, written as short as it can be: a knob nobody turned takes one. FIXED: only add at the end; past its end a scene reads as 0.
 *   A plant that was composted since: its player has pachanoi, as when it is composted while it plays. Undo brings the plant back, and the scene with it. */
enum { SC_KEY = 8195, SC_BASE = 12 + 5 * 4 + 1 + PLAYERS * TRIMS + 15 + 25 + PLAYERS * WILD_N + 4 + 2 * PLAYERS + 2 + 4 + 6 + 4 + 4 + 4 + PLAYERS * LFOS + 4 + PLAYERS + 3 + 4 + FOUND * 5 + 4 + PLAYERS + 4 + HOST_PORTS + PLAYERS + 4 + FD_KEPT + 4 + 1 + SCENES };      /* SC_BASE: the image but for the kept plants and the scenes, at its longest (save.c) */
static scn_t sc_new; static int sc_to; static float sc_ask, sc_asked; static u8 sc_b[SC_MOST]; static int sc_bn, sc_bl;
static void bits_(int v, int n) { for (int i = 0; i < n; i++, sc_bn++) if (v >> i & 1) sc_b[sc_bn >> 3] |= (u8)(1 << (sc_bn & 7)); }
static int bits(int n) { int v = 0; for (int i = 0; i < n; i++, sc_bn++) if (sc_bn < sc_bl * 8) v |= (sc_b[sc_bn >> 3] >> (sc_bn & 7) & 1) << i; return v; }
static int sc_at(int i) { int n = 0; for (int k = 0; k < i; k++) n += S.scl[k]; return n; }
static int fits_(int plants_, int scenes_) { return SC_BASE + plants_ * KEPT_N + scenes_ <= SAVE_N; }          /* so many kept plants and scenes' bytes, in the one image */
static int sc_wild(void) { for (int p = 0; p < PLAYERS; p++) if (S.on[p] && S.slot[p] >= WILD0) return p + 1; return 0; }
static int sc_pack(void)                                                 /* what is there now, into sc_b: how many bytes */
{
    memset(sc_b, 0, sizeof sc_b); sc_bn = 0;
    for (int p = 0; p < PLAYERS; p++) {
        const int s = S.slot[p] >= WILD0 ? home(p) : S.slot[p]; const u8 *q = lfo[p]; int any = 0; bits_(S.on[p], 1); bits_(s, 5); if (s >= FOUND) bits_(S.num[s - KEPT0], 7);
        bits_(pl[p].oct + 2, 3); bits_(gap[p] > 0, 1); if (gap[p]) bits_(gap[p], 4); bits_(room[p] > 0, 1); if (room[p]) bits_(room[p], 7);
        const int l = q[L_RATE] != 4 || q[L_DEPTH] || q[L_SHAPE] || q[L_DEST]; bits_(l, 1); if (l) { bits_(q[L_RATE], 4); bits_(q[L_DEPTH], 7); bits_(q[L_SHAPE], 3); bits_(q[L_DEST], 3); }
        for (int k = 0; k < TRIMS; k++) any |= pl[p].trim[k]; bits_(any > 0, 1); if (any) for (int k = 0; k < TRIMS; k++) { bits_(pl[p].trim[k] > 0, 1); if (pl[p].trim[k]) bits_(pl[p].trim[k], 7); }
    }
    bits_(key, 4); bits_(scale, 5); if (scale == USER_) bits_(user, 12); bits_(swing > 0, 1); if (swing) bits_(swing, 5);
    return (sc_bn + 7) >> 3;
}
static void sc_open(int i, scn_t *q)                                     /* scene i. Every number is held to its range */
{
    const u8 *d = S.sc + sc_at(i); memset(q, 0, sizeof *q); sc_bl = S.scl[i]; sc_bn = 0; for (int k = 0; k < sc_bl; k++) sc_b[k] = d[k];
    for (int p = 0; p < PLAYERS; p++) {
        q->on[p] = (u8)bits(1); q->slot[p] = (u8)bits(5); if (q->slot[p] >= FOUND) q->num[p] = (u8)bits(7);
        q->oct[p] = (signed char)lim(bits(3) - 2, -2, 2); if (bits(1)) q->gap[p] = (u8)lim(bits(4), 0, 8); if (bits(1)) q->room[p] = (u8)lim(bits(7), 0, 100);
        q->lfo[p][L_RATE] = 4; if (bits(1)) { q->lfo[p][L_RATE] = (u8)lim(bits(4), 0, RATES - 1); q->lfo[p][L_DEPTH] = (u8)lim(bits(7), 0, 100); q->lfo[p][L_SHAPE] = (u8)lim(bits(3), 0, SHAPES - 1); q->lfo[p][L_DEST] = (u8)lim(bits(3), 0, DESTS - 1); }
        if (bits(1)) for (int k = 0; k < TRIMS; k++) if (bits(1)) q->trim[p][k] = (u8)lim(bits(7), 0, 101);
    }
    q->on[0] = 1; q->key = lim(bits(4), 0, 11); q->scale = lim(bits(5), 0, SCALES - 1); q->user = (unsigned short)(q->scale == USER_ ? bits(12) | 1 : user); if (bits(1)) q->swing = lim(bits(5), 0, 25);
}
static int sc_slot(const scn_t *q, int p) { const int s = q->slot[p]; return s < FOUND || (s < SLOTS && S.num[s - KEPT0] && S.num[s - KEPT0] == q->num[p]) ? s : 0; }
static int sc_plays(int i) { scn_t q; for (int k = 0; k < SCENES; k++) if (S.scl[k]) { sc_open(k, &q); for (int p = 0; p < PLAYERS; p++) if (q.on[p] && q.slot[p] == i) return 1; } return 0; }          /* does a scene have this species? Then its tune is kept */
static int sc_same(void)                                                 /* is it as the scene was kept? */
{
    if (!S.scnow || sc_wild()) return 0;
    const u8 *d = S.sc + sc_at(S.scnow - 1); const int n = sc_pack(); if (n != S.scl[S.scnow - 1]) return 0;
    for (int k = 0; k < n; k++) if (d[k] != sc_b[k]) return 0;
    return 1;
}
static void sc_sync(void)                                                /* the panel follows what the sound has taken; stopped, a scene comes at once */
{
    if (sc_st == 1) { AC_LOCK(); if (sc_st == 1 && !run) sc_take(0); AC_FREE(); }
    if (sc_st != 2) return;
    const scn_t *q = &sc_new;
    if (un_key != SC_KEY) {                                              /* one step of undo however many scenes come one after another, as long as nothing else is touched */
        set_t *o = &S.set; gather();
        for (int p = 0; p < PLAYERS; p++) { for (int k = 0; k < TRIMS; k++) o->trim[p][k] = sn_.trim[p][k]; for (int k = 0; k < LFOS; k++) o->lfo[p][k] = sn_.lfo[p][k]; o->room[p] = sn_.room[p]; o->gap[p] = sn_.gap[p]; o->oct[p] = sn_.oct[p]; }
        o->key = (u8)sn_.key; o->scale = (u8)sn_.scale; o->swing = (u8)sn_.swing; o->user[0] = (u8)sn_.user; o->user[1] = (u8)(sn_.user >> 8); push(&S); un_key = SC_KEY;
    }
    for (int p = 0; p < PLAYERS; p++) {                                  /* again, whole: a knob may have been half turned as it came in */
        for (int k = 0; k < TRIMS; k++) pl[p].trim[k] = q->trim[p][k]; for (int k = 0; k < LFOS; k++) lfo[p][k] = q->lfo[p][k]; room[p] = q->room[p]; gap[p] = q->gap[p]; pl[p].oct = q->oct[p];
        S.slot[p] = (u8)sc_slot(q, p); S.on[p] = q->on[p];
    }
    key = q->key; scale = q->scale; user = q->user; swing = q->swing; if (fam_ && SC[scale].fam != fam_) fam_ = 0;
    S.scnow = (u8)sc_to; sc_st = 0; sound(); gather(); tn_ = 0; ts_("SCENE "); tv_(sc_to); told(tb);
}
static void sc_drop(void) { AC_LOCK(); if (sc_st == 1) sc_st = 0; AC_FREE(); sc_sync(); }       /* (it may have come in just now: then the panel follows it first) */
static void sc_go(int i)                                                 /* scene i, on the next bar that WHEN has */
{
    if (!S.scl[i]) { told("NOTHING IN IT"); return; }
    sc_drop(); sc_ask = 0.f; sc_open(i, &sc_new); sc_to = i + 1; sn_ = sc_new;
    for (int p = 0; p < PLAYERS; p++) { sn_.slot[p] = (u8)sc_slot(&sc_new, p); ready_(sn_.slot[p], sc_new.trim[p], &sn_.l[p]); }
    AC_LOCK(); sc_st = 1; AC_FREE(); sc_sync();
}
static void save_quiet(void);
static void sc_put(int i, int n)                                         /* sc_b's n bytes as scene i (0: empty) */
{
    const int at = sc_at(i), was = S.scl[i], all = sc_at(SCENES), d = n - was;
    if (d > 0) for (int k = all - 1; k >= at + was; k--) { S.sc[k + d] = S.sc[k]; __asm__ volatile(""); } else if (d < 0) for (int k = at + was; k < all; k++) { S.sc[k + d] = S.sc[k]; __asm__ volatile(""); }      /* (the asm: as in forget) */
    for (int k = all + d; k < all; k++) S.sc[k] = 0;
    for (int k = 0; k < n; k++) S.sc[at + k] = sc_b[k];
    S.scl[i] = (u8)n;
}
static void sc_keep(int i)
{
    const int w = sc_wild(); tn_ = 0; if (w) { ts_("KEEP P"); tv_(w); ts_(" FIRST"); told(tb); return; }       /* a seedling of open pollination has no place yet */
    const int n = sc_pack(); if (!fits_(S.count, sc_at(SCENES) - S.scl[i] + n)) { told("NO ROOM LEFT"); return; }
    keepu(); sc_put(i, n); S.scnow = (u8)(i + 1); sc_ask = 0.f; save_quiet(); tn_ = 0; ts_("SCENE "); tv_(i + 1); ts_(" KEPT"); told(tb);
}
static void sc_clear(int s)                                              /* right asks, right again a moment later empties it */
{
    const int i = S.scnow; if (s < 0) { sc_ask = 0.f; return; } if (!i) { told("CHOOSE ONE FIRST"); return; }
    if (sc_ask <= 0.f) { sc_ask = 4.f; sc_asked = now_t; tn_ = 0; ts_("CLEAR "); tv_(i); ts_("? AGAIN"); told(tb); say_t = 4.f; return; }
    if (now_t - sc_asked < .3f) return;
    if (sc_to == i) sc_drop();
    keepu(); sc_put(i - 1, 0); S.scnow = 0; sc_ask = 0.f; save_quiet(); tn_ = 0; ts_("SCENE "); tv_(i); ts_(" CLEARED"); told(tb);
}
