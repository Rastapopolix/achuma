/* The garden, kept: a tap of SAVE. Part of achuma.c's unit. The kept plants, the four players, the scenes and every knob, as one image of SAVE_N bytes; the
 * tray, the undo steps and the page are not in it. The host (app/app.c: a flash sector; the browser: its own storage) reads the image in
 * before save_open, and writes it out when save_due says so: only while stopped, as the FM-1's sound stops for it.
 *   0 "ACH1"   4 the CRC-32 of all of it, this field as 0   8 a count of saves   12 parts: a tag, 0, a length (u16), then that many bytes; tag 0 ends it
 *   1 SET     a player's trims (how many first), the octaves + 2, tempo, mutation, echo, feedback, time, key, scale, open; the USER scale's notes (u16)
 *   2 PLAYERS slots, on, home, generations, the player, mother, father, held beats (u16), the next number, day, colours
 *   3 KEPT    place, number, generation (0: a phrase of your own, 1 to an older build), the plant: as many as fit the length      4 WILD  a player, its seedling
 *   5 MIDI    a player's way out, its channel; then the clock out, the keys in
 *   6 CROW    its clock's output, IN 1, IN 2, glide, the note at 0 V; the channel that sets the key      7 FM-1  knob accel, lights, screen off, idle
 *   8 LFO     a player's rate, depth, shape, destination      9 REVERB  a player's send; then size, tone, level     10 TUNES a species and its tune's seed (u32), for those that play; none (an older garden): the tunes they were written with
 *  11 REST    the beats a player waits after its phrase     12 PORTS  which device is at each of the four (pt_.id), then each player's, 0 all of them     13 FADERS  whose CCs, then the links (faders.c)
 *  14 SCENES  WHEN, how long each of the eight is, then their bits (scene.c). They share what the kept plants leave: 24 of those leave 247 bytes, about 27 a scene
 * A graft is a plant like any other here: what it remembers of its rootstock is in bits a plant had to spare (achuma.c), so it takes no more room, and an older build plays the scion.
 * FIXED: a part only grows at its end, and an unknown tag is skipped, so an older build reads what it knows. */
enum { SAVE_N = 3840, KEPT_N = 3 + sizeof(plant_t), WILD_N = 1 + sizeof(plant_t) };                      /* (a sector but its last 256 bytes: the update loader reads those) */
enum { SV_NONE, SV_OURS, SV_OTHER, SV_TORN };                            /* the host's place: none, empty or ours, another firmware's, ours but damaged */
typedef char save_fits[12 + 5 * 4 + 1 + PLAYERS * TRIMS + 15 + 25 + KEEP * KEPT_N + PLAYERS * WILD_N + 4 + 2 * PLAYERS + 2 + 4 + 6 + 4 + 4 + 4 + PLAYERS * LFOS + 4 + PLAYERS + 3 + 4 + FOUND * 5 + 4 + PLAYERS + 4 + HOST_PORTS + PLAYERS + 4 + FD_KEPT + 4 + 1 + SCENES + 200 <= SAVE_N ? 1 : -1];      /* (200: what the scenes have at the least) */
static AC_POOL u8 sv_im[SAVE_N]; static int sv_host, sv_due, sv_n; static float sv_ask, sv_quiet, save_t;
static u32 crc_(const u8 *p, int n) { u32 c = 0xFFFFFFFFu; for (int i = 0; i < n; i++) { c ^= i >= 4 && i < 8 ? 0u : p[i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u); } return ~c; }
static u32 r32_(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
static void w32_(u8 *p, u32 v) { for (int i = 0; i < 4; i++) p[i] = (u8)(v >> 8 * i); }
static void w_(int v) { sv_im[sv_n++] = (u8)v; }
static int part_(int tag) { w_(tag); w_(0); sv_n += 2; return sv_n; }
static void end_(int at) { sv_im[at - 2] = (u8)(sv_n - at); sv_im[at - 1] = (u8)((sv_n - at) >> 8); }
static void plant_out(const plant_t *p) { memcpy(sv_im + sv_n, p, sizeof *p); sv_n += (int)sizeof *p; }
static void garden_out(void)
{
    const set_t *q = &S.set; u32 count = r32_(sv_im) == 0x31484341u ? r32_(sv_im + 8) : 0u; int a; gather(); memset(sv_im, 0, SAVE_N);
    w32_(sv_im, 0x31484341u); w32_(sv_im + 8, count + 1u); sv_n = 12;
    a = part_(1); w_(TRIMS); for (int p = 0; p < PLAYERS; p++) for (int k = 0; k < TRIMS; k++) w_(q->trim[p][k]);
    for (int p = 0; p < PLAYERS; p++) w_(q->oct[p] + 2);
    w_(q->bpm); w_(q->mut); w_(q->echo); w_(q->fdbk); w_(q->late); w_(q->key); w_(q->scale); w_(q->open); w_(q->user[0]); w_(q->user[1]); w_(q->swing); end_(a);
    a = part_(2); for (int p = 0; p < PLAYERS; p++) { w_(S.slot[p]); w_(S.on[p]); w_(S.home[p]); w_(S.wgen[p]); } w_(who); w_(S.mum); w_(S.dad); w_(S.held); w_(S.held >> 8); w_(S.nextn); w_(day_); w_(look_); end_(a);
    a = part_(3); for (int i = 0; i < KEEP; i++) if (S.num[i]) { w_(i); w_(S.num[i]); w_(S.gen[i]); plant_out(&S.kept[i]); } end_(a);
    a = part_(4); for (int p = 0; p < PLAYERS; p++) if (S.slot[p] >= WILD0) { w_(p); plant_out(&S.wild[p]); } end_(a);
    a = part_(5); for (int p = 0; p < PLAYERS; p++) { w_(q->out[p]); w_(q->chan[p]); } w_(q->clk); w_(q->kin); end_(a);
    a = part_(6); w_(cw_clk); w_(cw_in[0]); w_(cw_in[1]); w_(cw_glide); w_(cw_zero); w_(key_ch); end_(a);
    a = part_(7); w_(accel_); w_(lights_); w_(dark_); w_(idle_); end_(a);
    a = part_(8); for (int p = 0; p < PLAYERS; p++) for (int k = 0; k < LFOS; k++) w_(q->lfo[p][k]); end_(a);
    a = part_(9); for (int p = 0; p < PLAYERS; p++) w_(q->room[p]); for (int k = 0; k < 3; k++) w_(q->rv[k]); end_(a);
    a = part_(10); for (int i = 0; i < FOUND; i++) if (plays_(i)) { w_(i); w32_(sv_im + sv_n, tune_[i]); sv_n += 4; } end_(a);
    a = part_(11); for (int p = 0; p < PLAYERS; p++) w_(q->gap[p]); end_(a);
    a = part_(12); for (int i = 0; i < HOST_PORTS; i++) w_(pt_.id[i]); for (int p = 0; p < PLAYERS; p++) w_(q->dev[p]); end_(a);
    a = part_(13); fd_out(sv_im + sv_n); sv_n += FD_KEPT; end_(a);
    if (sc_at(SCENES) || q->when) { a = part_(14); w_(q->when); for (int i = 0; i < SCENES; i++) w_(S.scl[i]); for (int i = 0; i < sc_at(SCENES); i++) w_(S.sc[i]); end_(a); }
    w32_(sv_im + 4, crc_(sv_im, SAVE_N));
}
static int garden_is(void)                                               /* what the image is: an SV_ */
{
    int blank = 1; for (int i = 1; i < SAVE_N; i++) if (sv_im[i] != sv_im[0]) { blank = 0; break; }
    if (blank && (sv_im[0] == 0xFF || !sv_im[0])) return SV_OURS;
    if (r32_(sv_im) != 0x31484341u) return SV_OTHER;
    return r32_(sv_im + 4) == crc_(sv_im, SAVE_N) ? SV_OURS : SV_TORN;
}
static void garden_in(void)                                              /* over a fresh start. Every number is held to its range: what it can't be, stays as it starts */
{
    set_t *q = &S.set; u32 tunes[FOUND] = {0, 0, 0, 0}; gather();
    for (int at = 12; at + 4 <= SAVE_N && sv_im[at]; ) {
        int tag = sv_im[at], n = sv_im[at + 2] | sv_im[at + 3] << 8; const u8 *d = sv_im + at + 4; at += 4 + n; if (at > SAVE_N) break;
        if (tag == 1 && n >= 1 + PLAYERS * d[0] + 12) {
            int t = d[0], more = n >= 1 + PLAYERS * t + 14, sw = n >= 1 + PLAYERS * t + 15; for (int p = 0; p < PLAYERS; p++) for (int k = 0; k < t && k < TRIMS; k++) q->trim[p][k] = (u8)lim(d[1 + p * t + k], 0, 101);
            d += 1 + PLAYERS * t; for (int p = 0; p < PLAYERS; p++) q->oct[p] = (signed char)lim(d[p] - 2, -2, 2);
            q->bpm = (u8)lim(d[4], 40, 200); q->mut = (u8)lim(d[5], 0, 100); q->echo = (u8)lim(d[6], 0, 100); q->fdbk = (u8)lim(d[7], 0, 100); q->late = (u8)lim(d[8], 0, 4); q->key = (u8)lim(d[9], 0, 11); q->scale = (u8)lim(d[10], 0, SCALES - 1); q->open = (u8)lim(d[11], 0, 3);
            if (more) { q->user[0] = d[12] | 1; q->user[1] = d[13] & 15; } if (sw) q->swing = (u8)lim(d[14], 0, 25);
        } else if (tag == 2 && n >= 23) {
            for (int p = 0; p < PLAYERS; p++) { S.slot[p] = d[4 * p]; S.on[p] = d[4 * p + 1] != 0; S.home[p] = d[4 * p + 2]; S.wgen[p] = (u8)lim(d[4 * p + 3], 0, 99); }
            who = lim(d[16], 0, PLAYERS - 1); S.mum = d[17]; S.dad = d[18]; S.held = (unsigned short)(d[19] | d[20] << 8); S.nextn = (u8)lim(d[21], 1, 99); day_ = d[22] & 1; if (n >= 24) look_ = lim(d[23], 0, LOOKS_ - 1);
        } else if (tag == 3) for (; n >= KEPT_N; n -= KEPT_N, d += KEPT_N) {
            if (d[0] >= KEEP || !d[1] || d[1] > 99 || S.num[d[0]]) continue;
            S.num[d[0]] = d[1]; S.gen[d[0]] = (u8)lim(d[2], 0, 99); memcpy(&S.kept[d[0]], d + 3, sizeof(plant_t)); S.count++;
        } else if (tag == 4) for (; n >= WILD_N; n -= WILD_N, d += WILD_N) if (d[0] < PLAYERS) memcpy(&S.wild[d[0]], d + 1, sizeof(plant_t));
        if (tag == 6 && n >= 6) { cw_clk = (u8)lim(d[0], 0, 4); cw_in[0] = (u8)lim(d[1], 0, INS - 1); cw_in[1] = (u8)lim(d[2], 0, INS - 1); cw_glide = (u8)lim(d[3], 0, 100); cw_zero = (u8)lim(d[4], 24, 84); key_ch = (u8)lim(d[5], 0, 16); }
        if (tag == 7 && n >= 4) { accel_ = d[0] & 1; lights_ = d[1] < 7 ? d[1] : 2; dark_ = (u8)lim(d[2], 0, 4); idle_ = d[3] & 1; }
        if (tag == 8 && n >= PLAYERS * LFOS) for (int p = 0; p < PLAYERS; p++) { q->lfo[p][L_RATE] = (u8)lim(d[4 * p], 0, RATES - 1); q->lfo[p][L_DEPTH] = (u8)lim(d[4 * p + 1], 0, 100); q->lfo[p][L_SHAPE] = (u8)lim(d[4 * p + 2], 0, SHAPES - 1); q->lfo[p][L_DEST] = (u8)lim(d[4 * p + 3], 0, DESTS - 1); }
        if (tag == 9 && n >= PLAYERS + 3) { for (int p = 0; p < PLAYERS; p++) q->room[p] = (u8)lim(d[p], 0, 100); for (int k = 0; k < 3; k++) q->rv[k] = (u8)lim(d[PLAYERS + k], 0, 100); }
        if (tag == 10) for (; n >= 5; n -= 5, d += 5) if (d[0] < FOUND) tunes[d[0]] = r32_(d + 1);
        if (tag == 12 && n >= HOST_PORTS + PLAYERS) { for (int i = 0; i < HOST_PORTS; i++) pt_.id[i] = d[i]; for (int p = 0; p < PLAYERS; p++) q->dev[p] = (u8)lim(d[HOST_PORTS + p], 0, HOST_PORTS); }
        if (tag == 13) fd_in(d, n);
        if (tag == 14 && n >= 1 + SCENES) { int all = 0, ok = 1; q->when = d[0] & 3; for (int i = 0; i < SCENES; i++) { all += d[1 + i]; ok &= d[1 + i] <= SC_MOST; } if (ok && n >= 1 + SCENES + all) { memcpy(S.scl, d + 1, SCENES); memcpy(S.sc, d + 1 + SCENES, (unsigned)all); } }
        if (tag == 11 && n >= PLAYERS) for (int p = 0; p < PLAYERS; p++) q->gap[p] = (u8)lim(d[p], 0, 8);
        if (tag == 5 && n >= 2 * PLAYERS + 2) { for (int p = 0; p < PLAYERS; p++) { q->out[p] = (u8)lim(d[2 * p], 0, OUTS - 1); q->chan[p] = (u8)lim(d[2 * p + 1], 0, CH_TOP[q->out[p]]); } q->clk = d[2 * PLAYERS] & 1; q->kin = d[2 * PLAYERS + 1] & 1; }
    }
    if (!fits_(S.count, sc_at(SCENES))) { memset(S.scl, 0, SCENES); memset(S.sc, 0, sizeof S.sc); }
    for (int p = 0; p < PLAYERS; p++) { if (!exists(S.slot[p]) && S.slot[p] != WILD0 + p) S.slot[p] = 0; if (!exists(S.home[p])) S.home[p] = 0; }
    S.on[0] = 1; if (!exists(S.mum)) { S.mum = 2; S.held = 0; } if (!exists(S.dad)) S.dad = 1;
    for (int i = 0; i < FOUND; i++) if (plays_(i)) { tune_[i] = tunes[i]; found(i, i, tune_[i]); }
    put(); for (int i = 0; i < KEEP; i++) { tidy(KEPT0 + i); S.kept[i] = plants[KEPT0 + i]; } for (int p = 0; p < PLAYERS; p++) { tidy(WILD0 + p); S.wild[p] = plants[WILD0 + p]; }
    scatter(); sound();
}
EXPORT(save_buf) u8 *save_buf(void) { return sv_im; }
/* the host has read its place into save_buf (has 0: it has none). After boot. Returns 1: a garden was there */
EXPORT(save_open) int save_open(int has)
{
    sv_due = 0; sv_ask = 0.f; sv_host = has ? garden_is() : SV_NONE;
    if (sv_host == SV_TORN) { told("SAVE DAMAGED"); say_t = 5.f; }
    if (sv_host != SV_OURS || r32_(sv_im) != 0x31484341u) return 0;
    garden_in(); return 1;
}
EXPORT(save_due) int save_due(void) { return sv_due && !run && sv_quiet >= 1.5f; }       /* the image is to be written now */
EXPORT(save_done) void save_done(int ok) { sv_due = 0; if (ok) sv_host = SV_OURS; told(ok ? "SAVED" : "NOT SAVED"); }
static void save_tap(void)                                               /* what is there now is what is kept, even if it waits for a stop */
{
    if (sv_host == SV_NONE) { told("CAN'T SAVE HERE"); return; }
    if (sv_host == SV_OTHER && sv_ask <= 0.f) { sv_ask = 15.f; return; }
    sv_ask = 0.f; garden_out(); sv_due = 1; sv_quiet = run ? 0.f : 2.f; told(run ? "SAVES ON STOP" : "SAVING");
}
static void save_quiet(void)                                             /* a scene kept or cleared is saved as by a tap, but says so itself */
{
    if (sv_host == SV_NONE) return;
    save_tap();
}
