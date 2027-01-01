/* Achuma: plants that are phrases, bred by crossing. Portable C11 as Tessera's family wants it: no libm, no malloc,
 * no double, no 64-bit division. GPL-3.0-only.
 *
 * A plant has two copies of every gene, one from its mother and one from its father. A RIB is one beat of four
 * AREOLES (sixteenths) and is inherited whole, so a parent's motif survives a cross. Where the two copies differ the
 * dominant one is heard; the other is carried, and can come back in the grandchildren. Sound genes blend instead. */
typedef unsigned char u8; typedef unsigned int u32; typedef signed char i8;
#ifndef EXPORT                                               /* the FM-1's app (app/app.c) has its own of these */
#define EXPORT(n) __attribute__((export_name(#n)))
#define AC_POOL                                              /* a large buffer, in the FM-1's large memory */
#define AC_HOT                                               /* sound, run from its fast memory */
#define AC_LOCK()                                            /* between these the sound's interrupt waits: there the panel and the sound run side by side */
#define AC_FREE()
#define AC_SEND(st, a, b) sent_midi(st, a, b)
#define AC_BLOCK 2048
#endif
enum { RIBS = 9, RIB_MIN = 4, AREOLES = 4, SOUND = 10, PLANTS = 128, PLAYERS = 4, VOICES = 14, BLOCK = AC_BLOCK };
/* An areole: bits 0-3 degree + 4, bits 4-5 spine (0 none = a rest, 3 long = loud), bit 6 mutated in this generation */
/* crest, by its bits: CREST and MONST show when both copies have them; VARIE is the mother's to give, and sits in the first copy only */
enum { CREST = 1, MONST = 2, VARIE = 4, GRAFTED = 8 };
/* A GRAFT is a scion's genes, whole, and with them the rhythm of the rootstock it stands on, in bits that a plant never used, so it is no longer and an older build finds the scion: GRAFTED in the first
 * copy's crest, over it (bits 4-6) the rootstock's ribs - 4, and bit 7 of an areole its spine there, the low bit in the first copy, the high one in the second. No gamete takes them: its seedlings are the scion's */
typedef struct { u8 ribs, crest, dom[RIBS], step[RIBS][AREOLES], sdom, sound[SOUND]; } hap_t;      /* 58 bytes */
typedef struct { hap_t h[2]; } plant_t;
enum { S_RATIO, S_INDEX, S_IDEC, S_DECAY, S_ATT, S_FB, S_BODY, S_OCT, S_ACC, S_ECHO };
enum { R_FLUTE = 7, R_STRING, RATIOS };       /* S_RATIO: below these the FM's ratio; these two are engines of their own. It is inherited whole, never blended. An older build plays them as FM */
typedef struct { u8 ribs, crest, carries, from[RIBS], step[RIBS][AREOLES], sound[SOUND], sfrom, kind; unsigned short pale; u8 alt[SOUND], graft; } look_t;      /* kind: the three that show; pale: a variegated plant's ribs of the other sound, alt */

#ifdef __wasm__
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = (u8)c; return d; }
#elif !defined ACHUMA_FM1
void *memcpy(void *, const void *, __SIZE_TYPE__); void *memset(void *, int, __SIZE_TYPE__);
#endif
static plant_t plants[PLANTS]; static look_t look;
static u32 rng = 1;
static u32 rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int chance(int pct) { return (int)(rnd() >> 8) % 100 < pct; }

/* ---- founders: two motifs for each copy, laid along the ribs and moved by degrees ---- */
#define X 99
typedef struct { u8 ribs, crest2, sound[SOUND]; i8 cell[4][4]; u8 spine[4][4]; const char *form[2]; i8 move[2][8]; u8 wild[6]; } founder_t;      /* wild: of a hundred plants, how many have 4, 5 .. 9 ribs (Theo, 2026-12-27) */
static const founder_t F[] = {                               /* the four on the bench are each one plant of its species, with an everyday rib count */
 /* pachanoi: balanced */
 {6,1,{1,62,75,115,2,20,75,1,70,90},{{0,X,X,3},{2,X,4,X},{0,X,2,X},{X,3,X,0}},{{3,0,0,2},{2,0,1,0},{2,0,2,0},{0,2,0,1}},{"01001010","23322323"},{{0,0,-1,0,2,0,0,0},{0,0,1,0,0,-1,0,0}},{0,27,41,22,7,3}},
 /* scopulicola: sparse and round */
 {5,0,{R_FLUTE,24,130,205,9,0,125,1,30,160},{{0,X,X,X},{X,X,3,X},{4,X,X,X},{X,X,X,1}},{{3,0,0,0},{0,0,2,0},{2,0,0,0},{0,0,0,2}},{"01010010","23232232"},{{0,0,2,0,-1,0,0,0},{0,0,-2,0,0,0,0,0}},{6,40,37,17,0,0}},
 /* bridgesii: long leaps and long spines */
 {5,3,{R_STRING,135,65,155,0,60,20,2,170,120},{{0,X,X,9},{X,X,7,X},{5,X,X,0},{X,8,X,X}},{{3,0,0,3},{0,0,3,0},{3,0,0,2},{0,3,0,0}},{"01001010","23232232"},{{0,0,-1,1,0,0,-1,0},{0,0,0,1,-2,0,0,0}},{8,46,46,0,0,0}},
 /* peruvianus: dense and bold */
 {8,2,{1,148,60,80,0,110,100,0,120,50},{{0,0,X,3},{0,X,4,3},{0,2,3,X},{X,0,5,4}},{{3,1,0,2},{3,0,2,1},{3,2,2,0},{0,2,3,1}},{"01010011","23232323"},{{0,0,0,2,0,0,-1,0},{0,0,0,0,2,0,-1,0}},{0,0,22,36,29,13}},
};
EXPORT(founders) int founders(void) { return (int)(sizeof F / sizeof F[0]); }
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

/* A species' tune: seed 0 is the one written above. Any other is new, but in its character: the same rhythms, ribs and sound, its notes drawn from
 * the degrees that the species uses, a home note on the first beat */
static void new_tune(founder_t *f, char form[2][9])
{
    static const char SHAPE_[6][9] = {"01001010", "01010011", "00100101", "01101001", "00010010", "01011010"};
    int all[16], n = 0; for (int i = 0; i < 16; i++) if (f->cell[i >> 2][i & 3] != X && f->spine[i >> 2][i & 3]) all[n++] = f->cell[i >> 2][i & 3];
    for (int k = 0; k < 4; k++) {
        int was = -9; for (int a = 0; a < AREOLES; a++) if (f->spine[k][a]) { int d = all[(int)(rnd() >> 8) % n]; if (d == was) d = all[(int)(rnd() >> 8) % n]; if (chance(30)) d = lim(d + (rnd() >> 9 & 1 ? 1 : -1), 0, 9); f->cell[k][a] = (i8)d; was = d; }
        if (chance(40)) {                                                /* a note comes a step sooner or later, but never the first beat's */
            int a = 1 + (int)(rnd() >> 8) % 2, s = f->spine[k][a], d = f->cell[k][a]; f->spine[k][a] = f->spine[k][a + 1]; f->cell[k][a] = f->cell[k][a + 1]; f->spine[k][a + 1] = (u8)s; f->cell[k][a + 1] = (i8)d;
        }
    }
    f->cell[0][0] = 0;
    for (int c = 0; c < 2; c++) {
        int a = c ? 2 : 0, b = c ? 3 : 1 + (int)(rnd() >> 8) % 3; const char *s = SHAPE_[(int)(rnd() >> 8) % 6]; for (int r = 0; r < 8; r++) form[c][r] = (char)('0' + (s[r] == '1' ? b : a));
        f->form[c] = form[c]; for (int r = 0; r < 8; r++) f->move[c][r] = (i8)(r && chance(35) ? (rnd() >> 9 & 1 ? 1 : -1) * (1 + chance(35)) : 0);
    }
}
static void found(int i, int dst, u32 seed)
{
    founder_t own = F[i]; const founder_t *f = &own; char form[2][9]; plant_t *p = &plants[dst];
    if (seed) { rng = seed ^ 0x9E3779B9u * (u32)(i + 3); if (!rng) rng = 1; for (int k = 0; k < 8; k++) rnd(); new_tune(&own, form); }
    rng = 0x9E3779B9u * (u32)(i + 3);                          /* which copy shows on each rib, and what it carries hidden: always the same */
    for (int c = 0; c < 2; c++) {
        hap_t *h = &p->h[c];
        h->ribs = f->ribs; rnd();
        h->crest = c ? f->crest2 : 0;
        for (int r = 0; r < 8; r++) {
            int k = f->form[c][r] - '0';
            h->dom[r] = (u8)((c ? 20 : 110) + (int)(rnd() >> 8) % 110);   /* the first copy usually shows: the species' own tune */
            for (int a = 0; a < AREOLES; a++) {
                int s = f->spine[k][a], d = f->cell[k][a] == X ? 0 : f->cell[k][a] + f->move[c][r];
                h->step[r][a] = (u8)((s << 4) | lim(d + 4, 0, 15));
            }
        }
        h->dom[8] = h->dom[0]; for (int a = 0; a < AREOLES; a++) h->step[8][a] = h->step[0][a];          /* a ninth rib comes home to the first */
        h->sdom = (u8)(c ? 80 : 170);
        for (int g = 0; g < SOUND; g++) {
            int v = f->sound[g];
            if (c && g != S_RATIO && g != S_OCT) v = lim(v + (int)(rnd() >> 8) % 61 - 30, 0, 255);
            if (c && g == S_RATIO) { int q = (int)(rnd() >> 8) % 7; if (v < R_FLUTE) v = q; }         /* (a flute or a string is one in both copies) */
            h->sound[g] = (u8)v;
        }
    }
}

EXPORT(founder) void founder(int i, int dst) { found(i, dst, 0); }

/* A gamete: one copy of each gene, the parent's two copies crossing over between ribs (neighbours tend to stay together) */
static void gamete(const plant_t *p, hap_t *o, int mut)
{
    int c = (int)(rnd() >> 9) & 1;
    o->ribs = p->h[c].ribs;
    for (int r = 0; r < RIBS; r++) {
        if (chance(28)) c ^= 1;
        o->dom[r] = p->h[c].dom[r];
        for (int a = 0; a < AREOLES; a++) {
            int s = p->h[c].step[r][a] & 0x3F;
            if (chance(mut) && chance(30)) {
                int d = s & 15, v = s >> 4;
                switch ((rnd() >> 9) & 3) {
                case 0: d = lim(d + ((rnd() >> 9) & 1 ? 1 : -1), 0, 15); if (!v) v = 1; break;
                case 1: v = v ? 0 : 2; break;                                      /* a spine lost, or a new one */
                case 2: v = lim(v + 1, 1, 3); break;
                default: d = lim(d + ((rnd() >> 9) & 1 ? 2 : -2), 0, 15); if (!v) v = 1; break;
                }
                s = (v << 4) | d | 0x40;
            }
            o->step[r][a] = (u8)s;
        }
    }
    c = (int)(rnd() >> 9) & 1;
    o->crest = p->h[c].crest & CREST; if (chance(mut) && chance(3)) o->crest = 1;
    if (chance(mut) && chance(20)) o->ribs = (u8)lim(o->ribs + ((rnd() >> 9) & 1 ? 1 : -1), RIB_MIN, RIBS);
    o->sdom = p->h[c].sdom;
    for (int g = 0; g < SOUND; g++) {
        if (chance(35)) c ^= 1;
        if (g == S_RATIO || g == S_OCT) { o->sound[g] = p->h[c].sound[g]; continue; }
        int v = p->h[c].sound[g]; if (chance(mut)) v += (int)(rnd() >> 8) % 81 - 40;
        o->sound[g] = (u8)lim(v, 0, 255);
    }
}
/* a species is many plants: how many ribs this one has */
static int wild(int i) { int q = (int)(rnd() >> 8) % 100, r = 0; while (r < RIBS - RIB_MIN && q >= F[i].wild[r]) q -= F[i].wild[r++]; return RIB_MIN + r; }
static u8 wild_ribs(int i, int d) { int r = wild(i), q = lim(r + d, RIB_MIN, RIBS); return (u8)(F[i].wild[q - RIB_MIN] ? q : r); }        /* d: a mutation, kept only inside the species' range */
EXPORT(cross) void cross(int mother, int father, int dst, u32 seed, int mut)
{
    plant_t k; rng = seed ? seed : 1; for (int i = 0; i < 8; i++) rnd();
    gamete(&plants[mother], &k.h[0], mut); gamete(&plants[father], &k.h[1], mut);
    if (k.h[0].sdom == k.h[1].sdom) { u8 *d = &k.h[(rnd() >> 9) & 1].sdom; if (*d < 255) (*d)++; else k.h[0].sdom--; }  /* a tie: a coin toss, kept */
    /* A species as a parent is any plant of its kind, not only the one on the bench, so its rib count is drawn from what the species has. Both
     * parents of one species: its seedlings are that species, and have its whole range */
    int nf = (int)(sizeof F / sizeof F[0]), a = mother < nf ? k.h[0].ribs - F[mother].ribs : 0, b = father < nf ? k.h[1].ribs - F[father].ribs : 0;         /* (a and b: what mutation did) */
    if (mother < nf) k.h[0].ribs = wild_ribs(mother, a);
    if (father < nf) k.h[1].ribs = father == mother ? k.h[0].ribs : wild_ribs(father, b);
    /* drawn last, so that what is drawn above never moves */
    for (int i = 0; i < 2; i++) { const plant_t *p = &plants[i ? father : mother]; k.h[i].crest |= p->h[(rnd() >> 9) & 1].crest & MONST; if (chance(mut) && chance(3)) k.h[i].crest |= MONST; }
    int coin = (int)(rnd() >> 9) & 1; if (((plants[mother].h[0].crest & VARIE) && coin) || (chance(mut) && chance(10))) k.h[0].crest |= VARIE;     /* half of a variegated mother's seedlings; a father gives none */
    /* rare finds (Theo): from parents that only carry it, one in three that would show it does, about 1 in 12 in all; the others lose one copy and carry
     * it on. A parent that shows it passes it on in full */
    for (int b = CREST; b <= MONST; b++) if ((k.h[0].crest & k.h[1].crest & b) && !(plants[mother].h[0].crest & plants[mother].h[1].crest & b) && !(plants[father].h[0].crest & plants[father].h[1].crest & b) && !chance(33)) k.h[(rnd() >> 9) & 1].crest &= (u8)~b;
    plants[dst] = k;
}
static void genes_(const plant_t *p, look_t *l)              /* a plant by its own genes. A graft's are the scion's */
{
    const hap_t *m = &p->h[0], *f = &p->h[1];
    u32 odd = 0; for (int r = 0; r < RIBS; r++) odd ^= (u32)m->dom[r] * 3u ^ (u32)f->dom[r] * 5u; odd ^= odd >> 4; odd ^= odd >> 2; odd ^= odd >> 1;
    l->ribs = (u8)((m->ribs + f->ribs + (odd & 1)) >> 1);                     /* between the two; a half goes up or down by its genes, so neither end is favoured */
    l->kind = (u8)((m->crest & f->crest & (CREST | MONST)) | (m->crest & VARIE)); l->crest = l->kind & CREST; l->carries = (m->crest ^ f->crest) & 1;                    /* crested: both copies needed */
    for (int r = 0; r < RIBS; r++) {
        int w = f->dom[r] > m->dom[r]; l->from[r] = (u8)w;
        for (int a = 0; a < AREOLES; a++) l->step[r][a] = p->h[w].step[r][a] & 0x7F;
    }
    int w = f->sdom > m->sdom; l->sfrom = (u8)w;
    for (int g = 0; g < SOUND; g++)
        l->sound[g] = g == S_RATIO || g == S_OCT ? p->h[w].sound[g] : (u8)((m->sound[g] * (w ? 2 : 3) + f->sound[g] * (w ? 3 : 2)) / 5);
    l->pale = 0; for (int g = 0; g < SOUND; g++) l->alt[g] = l->sound[g];
    if (l->kind & VARIE) {                                                                   /* two tissues in one plant: each rib keeps its parent's sound, unblended */
        for (int r = 0; r < l->ribs; r++) if (l->from[r] != w) l->pale |= (unsigned short)(1 << r);
        if (!l->pale || l->pale == (1 << l->ribs) - 1) l->pale = (unsigned short)(0x15A & ((1 << l->ribs) - 1));
        if (l->kind & CREST) l->pale = (unsigned short)(((1 << l->ribs) - 1) & ~((1 << ((l->ribs + 1) >> 1)) - 1));      /* crested: the seam parts them, one side pale */
        for (int g = 0; g < SOUND; g++) { l->sound[g] = p->h[w].sound[g]; l->alt[g] = p->h[1 - w].sound[g]; }
    }
    int any = 0; for (int r = 0; r < l->ribs; r++) for (int a = 0; a < AREOLES; a++) any |= l->step[r][a] & 0x30;
    if (!any) l->step[0][0] = 0x24;                                                          /* never a silent plant */
    l->graft = 0;
}
static void express(const plant_t *p, look_t *l)             /* a plant as it is heard: a graft has the scion's sound, and its pitches in order, going round, on the rootstock's rhythm */
{
    genes_(p, l); if (!(p->h[0].crest & GRAFTED)) return;
    u8 deg[RIBS * AREOLES], from[RIBS]; const int was = l->ribs, pale = l->pale; int n = 0, k = 0;
    for (int r = 0; r < was; r++) { from[r] = l->from[r]; for (int a = 0; a < AREOLES; a++) if (l->step[r][a] & 0x30) deg[n++] = l->step[r][a] & 15; }
    l->graft = 1; l->ribs = (u8)lim(RIB_MIN + (p->h[0].crest >> 4 & 7), RIB_MIN, RIBS); l->pale = 0;
    for (int r = 0; r < RIBS; r++) { const int q = r % was; l->from[r] = from[q]; if (r < l->ribs && pale >> q & 1) l->pale |= (unsigned short)(1 << r); }
    for (int r = 0; r < RIBS; r++) for (int a = 0; a < AREOLES; a++) { const int v = r < l->ribs ? p->h[0].step[r][a] >> 7 | (p->h[1].step[r][a] >> 7) << 1 : 0; l->step[r][a] = v ? (u8)(v << 4 | deg[k++ % n]) : 4; }
    if (!k) l->step[0][0] = (u8)(0x20 | deg[0]);
}
static plant_t scion_(const plant_t *p) { plant_t k = *p; k.h[0].crest &= CREST | MONST | VARIE; for (int c = 0; c < 2; c++) for (int r = 0; r < RIBS; r++) for (int a = 0; a < AREOLES; a++) k.h[c].step[r][a] &= 0x7F; return k; }      /* what it was before it was grafted */
EXPORT(rooted) void rooted(int stock, int scion, int dst)    /* scion on that rootstock (GRAFT). (graft(), below, is GROW's) */
{
    look_t l; express(&plants[stock], &l); plant_t k = scion_(&plants[scion]); k.h[0].crest |= (u8)(GRAFTED | (l.ribs - RIB_MIN) << 4);
    for (int r = 0; r < l.ribs; r++) for (int a = 0; a < AREOLES; a++) { const int v = l.step[r][a] >> 4 & 3; k.h[0].step[r][a] |= (u8)((v & 1) << 7); k.h[1].step[r][a] |= (u8)((v >> 1) << 7); }
    plants[dst] = k;
}
/* do two plants play the same phrase? The same beats, and nothing rare that one has and the other doesn't. Their tone may differ */
EXPORT(alike) int alike(int i, int j)
{
    look_t a, b; express(&plants[i], &a); express(&plants[j], &b); if (a.ribs != b.ribs || a.kind != b.kind) return 0;
    for (int r = 0; r < a.ribs; r++) for (int k = 0; k < AREOLES; k++) { int x = a.step[r][k] & 0x3F, y = b.step[r][k] & 0x3F; if (x != y && (x | y) >> 4) return 0; }
    return 1;
}
/* A rib held for a seedling: the mother's rib as she plays it, unmutated, and dominant enough to be heard. It goes to its own beat, or, where the seedling
 * has fewer, to the last one not in `taken`. Answers with the beats now taken */
EXPORT(hold) int hold(int mother, int r, int dst, int taken)
{
    look_t m, c; genes_(&plants[mother], &m); express(&plants[dst], &c); hap_t *h = plants[dst].h; int to = r;
    if (to >= c.ribs) for (to = c.ribs - 1; to > 0 && taken >> to & 1; to--) {}
    for (int a = 0; a < AREOLES; a++) h[0].step[to][a] = m.step[r][a] & 0x3F;
    if (h[0].dom[to] < h[1].dom[to]) h[0].dom[to] = h[1].dom[to];                             /* (a tie is the mother's) */
    int n = c.ribs; for (int i = 0; i < 16 && (express(&plants[dst], &c), c.ribs != n); i++) { if (h[0].dom[to] < 255) h[0].dom[to]++; else h[1].dom[to]--; }      /* (its genes also round a half rib up or down: leave that as it was) */
    return taken | 1 << to;
}
/* How a seedling came to be: at k beats grown the first k are its own and the rest still the mother's, each with its own plant's sound. 0: the mother;
 * as many as the longer of the two has: the seedling. In between it is an ordinary plant, neither crested nor monstrose. Answers with that many */
EXPORT(graft) int graft(int mother, int child, int k, int dst)
{
    look_t m, c; express(&plants[mother], &m); express(&plants[child], &c); int t = m.ribs > c.ribs ? m.ribs : c.ribs, own = k < c.ribs ? k : c.ribs;
    if (k <= 0 || k >= t) { plants[dst] = plants[k <= 0 ? mother : child]; return t; }
    int n = k > c.ribs ? m.ribs - (k - c.ribs) : m.ribs > k ? m.ribs : k; plant_t g; memset(&g, 0, sizeof g);          /* (the length changes a beat at a time too) */
    g.h[0].ribs = g.h[1].ribs = (u8)n; g.h[0].sdom = 1; if (own < n) g.h[0].crest = VARIE;                          /* two tissues, as a variegated plant has */
    for (int r = 0; r < RIBS; r++) { int w = r >= own; g.h[w].dom[r] = 1; for (int a = 0; a < AREOLES; a++) g.h[w].step[r][a] = (w ? m.step[r][a] : c.step[r][a]) & 0x3F; }
    for (int i = 0; i < SOUND; i++) { g.h[0].sound[i] = c.sound[i]; g.h[1].sound[i] = own < n ? m.sound[i] : c.sound[i]; }
    plants[dst] = g; return t;
}
EXPORT(see) u8 *see(int i) { express(&plants[i], &look); return (u8 *)&look; }
EXPORT(plant) u8 *plant(int i) { return (u8 *)&plants[i]; }
EXPORT(plant_size) int plant_size(void) { return (int)sizeof(plant_t); }
/* A code from outside can hold anything: bring every gene into range before it is used */
EXPORT(tidy) void tidy(int i)
{
    const int g = plants[i].h[0].crest & GRAFTED && (plants[i].h[0].crest >> 4 & 7) <= RIBS - RIB_MIN;
    for (int c = 0; c < 2; c++) { hap_t *h = &plants[i].h[c]; h->ribs = (u8)lim(h->ribs, RIB_MIN, RIBS); h->crest &= c ? 3 : g ? 0x7F : 7; if (h->sound[S_RATIO] >= RATIOS) h->sound[S_RATIO] %= 7; h->sound[S_OCT] &= 3;
        for (int r = 0; r < RIBS; r++) for (int a = 0; a < AREOLES; a++) if (!g) h->step[r][a] &= 0x7F; }
}

/* ---- the sound: two operators and a body, one shared pool of voices ---- */
#define TAB 1024
static float sine[TAB + 1], semi[128], rate = 44100.f, out[BLOCK * 4];   /* left, right, echo send, reverb send */
typedef struct { u32 pc, pm, pb, ic, im, ib; float amp, da, att, dat, ix, dix, fb, last, body, pan, send, l, r, e, w, yl, yr; int on, p, eng; u32 vb; float lo, bp, sw, chf, hold, a0, len, damp, back, was, ap, left; int at; } voice_t;      /* from eng: the flute's and the string's own */
static AC_POOL short str_[VOICES][1024];                                   /* a string for each voice, 1 as STR; what the rounding leaves goes to the next dot */
#define STR 20000.f
static u32 nz_ = 0x2545F491u;
static inline __attribute__((always_inline)) float hiss(void) { nz_ ^= nz_ << 13; nz_ ^= nz_ >> 17; nz_ ^= nz_ << 5; return (float)(int)nz_ * (1.f / 2147483648.f); }      /* l, r, e, w: how much of it goes left, right, into the echo and into the reverb, gliding to where the LFO has it */
static voice_t v[VOICES]; static int nextv; static float pop_[2];         /* pop_: where a note cut short left off, let down to nothing */
enum { T_LEVEL, T_TONE, T_DECAY, T_ECHO, T_ATT, T_FADE, T_EDGE, T_BODY, T_ACC, TRIMS };
static struct { int slot, on, next, oct; u8 trim[TRIMS]; look_t l, n; } pl[PLAYERS];        /* trim: 50 as it grew; next: a slot + 1, and n what it will play: the sound never reads the plants themselves */
/* SWING: every other sixteenth late, 0 to 25 percent of the two (shown 50 to 75). Only the notes: the steps, the clocks out, the LFOs and the echo stay even. Not while
 * crow's input is the clock: its pulses play as they come */
static int swing; static u8 off_; static u32 off_at; static float off_in;       /* off_: the notes of step off_at wait off_in samples more */
static int run, key, scale; static u32 step; static float left_, spb = 6615.f;
/* an LFO a player, in time: a turn is 1 << rate sixteenths, 16 bars at most, from the first beat. SINE TRIANGLE RAMP SQUARE RANDOM, -1 to 1, by its depth; a
 * dest is a sound's, and moves what is ringing. Only LEVEL and DECAY also reach the notes that go out (note) */
enum { L_RATE, L_DEPTH, L_SHAPE, L_DEST, LFOS, RATES = 9, SHAPES = 5, LD_TONE = 0, LD_EDGE, LD_DECAY, LD_LEVEL, LD_ECHO, LD_PAN, LD_PITCH, DESTS };
static u8 gap[PLAYERS];                                                  /* beats a player waits after its phrase, 0 to 8, before it comes round again */
static u8 room[PLAYERS];                                                 /* how much of a player goes into the reverb, 0 to 100 */
static u8 lfo[PLAYERS][LFOS]; static u32 lfo_p;                           /* lfo_p: where they are, in sixteenths << 16 */
/* the scales: Tessera's of twelve notes (its scales.h), a bit a semitone above the key; then USER, set on the keys. A scale's number is saved: it stays,
 * and a new one goes after USER. ORDER is how a knob goes through them, Tessera's */
enum { USER_ = 23, SCALES, F_ALL = 0, F_WEST, F_JAPAN, F_USER, FAMS };
static const struct { unsigned short notes; u8 fam; const char *tab, *name; } SC[SCALES] = {
    {0x4A9, F_WEST, "MIN5", "MINOR PENTATONIC"}, {0x6AD, F_WEST, "DOR", "DORIAN"}, {0x5AD, F_WEST, "MIN", "NATURAL MINOR"}, {0x295, F_WEST, "MAJ5", "MAJOR PENTATONIC"}, {0x5AB, F_WEST, "PHRY", "PHRYGIAN"},
    {0xFFF, F_WEST, "CHR", "CHROMATIC"}, {0xAB5, F_WEST, "MAJ", "MAJOR"}, {0x6B5, F_WEST, "MIX", "MIXOLYDIAN"}, {0x9AD, F_WEST, "HARM", "HARMONIC MINOR"}, {0xAD5, F_WEST, "LYD", "LYDIAN"},
    {0x56B, F_WEST, "LOC", "LOCRIAN"}, {0xAAD, F_WEST, "MEL", "MELODIC MINOR"}, {0x4E9, F_WEST, "BLUE", "BLUES"}, {0x555, F_WEST, "WHOL", "WHOLE TONE"}, {0x6DB, F_WEST, "H-W", "HALF-WHOLE DIM."},
    {0xB6D, F_WEST, "W-H", "WHOLE-HALF DIM."}, {0x1A3, F_JAPAN, "IN", "IN (MIYAKO-BUSHI)"}, {0x2A5, F_JAPAN, "YO", "YO"}, {0x18D, F_JAPAN, "HIRA", "HIRAJOSHI"}, {0x463, F_JAPAN, "IWAT", "IWATO"},
    {0x28D, F_JAPAN, "KUMO", "KUMOI"}, {0x8B1, F_JAPAN, "RYUK", "RYUKYU"}, {0x4A9, F_JAPAN, "MINY", "MIN'YO"}, {0, F_USER, "USER", "YOUR OWN"}};
static const u8 ORDER[SCALES] = {5, 6, 2, 1, 7, 3, 0, 8, 4, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, USER_};
static unsigned short user = 0xAB5;                                      /* USER's notes, the key always among them; MAJ until it is changed */
static u32 notes_(void) { int s = *(volatile int *)&scale; return s == USER_ ? user | 1u : SC[s].notes; }        /* (read once: a knob may turn while the sound asks) */
static const float RATIO[7] = {.5f, 1.f, 1.f, 2.f, 3.f, 3.5f, 5.f};

static inline __attribute__((always_inline)) float sn(u32 p) { u32 i = p >> 22; float f = (float)((p >> 6) & 0xFFFF) * (1.f / 65536.f); return sine[i] + (sine[i + 1] - sine[i]) * f; }
EXPORT(init) void init(float sr)
{
    rate = sr; float s = 0.f, c = 1.f; const float w = 6.2831853f / (TAB * 16.f);               /* a rotation, small steps */
    for (int i = 0; i <= TAB * 16; i++) { if (!(i & 15)) sine[i >> 4] = s; s += c * w; c -= s * w; }
    float f = 8.1757989f; for (int i = 0; i < 128; i++) { semi[i] = f; f *= 1.0594631f; }
}
static float lfo_wave(int sh, u32 cyc, u32 ph, int p)                   /* ph: the turn, all 32 bits of it */
{
    float t = (float)(ph >> 8) * (1.f / 16777216.f);
    if (!sh) return sn(ph);
    if (sh == 1) return t < .25f ? 4.f * t : t < .75f ? 2.f - 4.f * t : 4.f * t - 4.f;
    if (sh == 2) return 2.f * t - 1.f;
    if (sh == 3) return ph >> 31 ? -1.f : 1.f;
    cyc = (cyc + 1u) * 0x9E3779B1u + (u32)p * 0x2C1B3C6Du; cyc ^= cyc >> 15; cyc *= 0x2C1B3C6Du; cyc ^= cyc >> 13; return (float)(cyc >> 8 & 0xFFFFu) * (1.f / 32767.5f) - 1.f;
}
static float lfo_now(int p) { const u8 *q = lfo[p]; int k = q[L_RATE]; return q[L_DEPTH] ? lfo_wave(q[L_SHAPE], lfo_p >> (16 + k), lfo_p << (16 - k), p) * (float)q[L_DEPTH] * .01f : 0.f; }
static float lfo_gain(int p, float l) { return 1.f - ((float)lfo[p][L_DEPTH] * .01f - l) * .5f; }          /* LEVEL: never louder than its knob */
static void send_note(int p, int nt, int vel, float secs); static void crow_step(void); static int by_crow(void); static void midi_block(int n); static void pulses_out(float gone); static volatile int ext_; static int sent_, due_; static u8 as_out[PLAYERS];      /* midi.c */
EXPORT(tempo) void tempo(float bpm) { if (!ext_) spb = rate * 15.f / bpm; }          /* (a clock in has the tempo) */
EXPORT(tune) void tune(int k, int s) { key = k; scale = lim(s, 0, SCALES - 1); }
static void ready_(int slot, const u8 *tr, look_t *l)            /* a plant as a player plays it, its knobs over what was bred */
{
    static const u8 G[TRIMS] = {0, S_INDEX, S_DECAY, S_ECHO, S_ATT, S_IDEC, S_FB, S_BODY, S_ACC}; express(&plants[slot], l);
    for (int k = 1; k < TRIMS; k++) if (tr[k]) { int d = (tr[k] - 51) * 5 / 2; l->sound[G[k]] = (u8)lim(l->sound[G[k]] + d, 0, 255); l->alt[G[k]] = (u8)lim(l->alt[G[k]] + d, 0, 255); }     /* (kept as value + 1; 0: never set) */
}
static void ready(int p, int slot, look_t *l) { ready_(slot, pl[p].trim, l); }
static void load(int p, int slot) { look_t l; ready(p, slot, &l); AC_LOCK(); pl[p].l = l; pl[p].slot = slot; pl[p].next = 0; AC_FREE(); }
EXPORT(play) void play(int p, int slot, int on) { if (on) load(p, slot); pl[p].slot = slot; pl[p].on = on; }
static void play_soon(int p, int slot) { if (run && pl[p].on) { look_t l; ready(p, slot, &l); AC_LOCK(); pl[p].n = l; pl[p].next = slot + 1; AC_FREE(); } else { load(p, slot); pl[p].on = 1; } }
EXPORT(go) void go(int on) { AC_LOCK(); run = on; if (on) { step = 0; left_ = 0.f; off_ = 0; } AC_FREE(); }
EXPORT(now) int now(void) { return step ? (int)(step - 1) : -1; }

static int pitch(int deg, int oct)
{
    u32 m = notes_(); int n = 0, o = 0, i = 0; for (int k = 0; k < 12; k++) n += (int)(m >> k & 1u);
    while (deg < 0) { deg += n; o--; } while (deg >= n) { deg -= n; o++; }
    if (n < 5) o = lim(o, -1, 2);                                        /* a USER scale of a few notes: no wider than five would be */
    while (!(m >> i & 1u) || deg--) i++;
    return lim(36 + key + 12 * (o + oct) + i, 0, 127);
}
/* the rib that sounds at a step. A monstrose plant has lost its order: after the first, its ribs come differently each time round */
static int rib_at(const look_t *l, u32 at)
{
    u32 n = l->ribs, k = at / AREOLES % n, h = at / (n * AREOLES) * 0x9E3779B1u + 0x2C1B3C6Du; if (!(l->kind & MONST) || l->graft || !k) return (int)k;      /* (a graft keeps its rootstock's order) */
    u8 o[RIBS]; for (u32 i = 0; i < n; i++) o[i] = (u8)i;
    for (u32 i = n - 1; i > 1; i--) { h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; u32 j = 1 + (h >> 8) % i; u8 t = o[i]; o[i] = o[j]; o[j] = t; }
    return o[k];
}
#ifdef ACHUMA_FM1
#define AWAY(o) ((o) >= 2)
#else
#define AWAY(o) ((o) == 2)
#endif
/* The flute: a closed pipe, so its odd overtones, and breath: noise through a band at its pitch, most as the note is blown. It holds, then lets go.
 * The knobs: TONE its overtones, EDGE the breath, BODY a second pipe a little sharp, ATTACK, DECAY how long it holds, FADE how long the blow is heard.
 * The string: a pluck the length of one turn, going round and losing its top each time (Karplus and Strong, 1983). TONE how bright it is plucked, EDGE a buzz,
 * BODY its wooden box, DECAY how long it rings, FADE how slowly it darkens */
static float root(float x);
static void blow(voice_t *o, const u8 *g, float vel, float dec)
{
    float acc = 1.f - (float)g[S_ACC] * .0025f + vel * (float)g[S_ACC] * .005f;
    o->ix = (.05f + (float)g[S_INDEX] * .0022f) * acc; o->hold = dec * .6f * rate; o->da = 1.f - 1.f / (.07f * rate); o->amp *= .64f;
    o->dat = 1.f / ((.022f + (float)g[S_ATT] * .0012f) * rate); o->fb = .05f + (float)g[S_FB] * .0016f; o->chf = .55f * acc; o->dix = 1.f - 1.f / ((.025f + (float)g[S_IDEC] * .0004f) * rate);
    o->lo = o->bp = 0.f; o->sw = (float)o->ic * (6.2831853f / 4294967296.f); if (o->sw > .9f) o->sw = .9f; o->vb = 0;
}
static void pluck(voice_t *o, const u8 *g, float vel, float dec, float f, short *b)
{
    float turn = rate / f, br = (float)g[S_INDEX] * .0032f * (1.f - (float)g[S_ACC] * .0025f + vel * (float)g[S_ACC] * .005f), lp = 0.f, dc = 0.f, k; while (turn > 1000.f) turn *= .5f;
    br = br > 1.f ? 1.f : br; k = .12f + .8f * br; int n = (int)turn + 2, pos = 1 + (int)(turn * .19f);
    for (int i = 0; i < 2 * n; i++) { int q = i % n; lp += ((q < pos ? .81f : -.19f) + hiss() * (.06f + .3f * br) - lp) * k; if (i >= n) { b[q] = (short)(lp * STR); dc += lp; } }       /* plucked a fifth along, so a pulse that wide goes round; and the nail's own noise */
    dc *= STR / (float)n; for (int i = 0; i < n; i++) b[i] = (short)((float)b[i] - dc);
    float tau = .12f + dec * 1.4f; o->at = n; o->len = turn; o->damp = .5f - .0017f * (float)g[S_IDEC] * (.4f + .6f * br) - .05f * br; if (f > 400.f) o->damp *= 400.f / f * root(400.f / f); if (o->damp < .004f) o->damp = .004f;
    o->back = 1.f - turn / (tau * rate); o->was = o->ap = o->left = 0.f; o->a0 = o->amp * 1.5f; o->da = 1.f - 1.f / (tau * rate); o->dat = 1.f / ((.0008f + (float)g[S_ATT] * .0012f) * rate);
}
static void note(const u8 *g, int deg, int spine, int p, float soft)
{
    int nt = pitch(deg, 1 + g[S_OCT] + pl[p].oct), dc = g[S_DECAY]; float lf = lfo_now(p); if (lfo[p][L_DEST] == LD_DECAY) dc = lim(dc + (int)(lf * 125.f), 0, 255);
    float dec = .05f + (float)(dc * dc) * 3.0e-5f;
    if (as_out[p]) { if (as_out[p] != 3 || soft == 1.f) send_note(p, nt, (int)((float)(spine * 40) * soft * (pl[p].trim[0] ? (float)(pl[p].trim[0] - 1) * .02f : 1.f) * (lfo[p][L_DEST] == LD_LEVEL ? lfo_gain(p, lf) : 1.f)), dec); if (AWAY(as_out[p])) return; }     /* MIDI alone, or crow, which has one pitch: a chord's first (heard here too in the browser, which has none) */
    const float lv = pl[p].trim[0] ? (float)(pl[p].trim[0] - 1) * .02f : 1.f;
    if (lv <= 0.f) return;                                                  /* LEVEL at 0: nothing to hear, so no voice (a string at 0 made a NaN: amp / a0, both 0, and the FM-1 stayed silent) */
    int at = nextv; for (int k = 0; k < VOICES && v[at].on; k++) at = (at + 1) % VOICES;
    if (v[at].on) { for (int k = 0; k < VOICES; k++) if (v[k].amp < v[at].amp) at = k; pop_[0] += v[at].yl; pop_[1] += v[at].yr; }       /* none free: the quietest gives way */
    voice_t *o = &v[at]; nextv = (at + 1) % VOICES; o->yl = o->yr = 0.f;
    float f = semi[nt] / rate * 4294967296.f, vel = (float)spine * (1.f / 3.f) * soft;
    if (f > 1.6e9f) f = 1.6e9f;
    float fm = f * RATIO[g[S_RATIO] < R_FLUTE ? g[S_RATIO] : 1]; if (fm > 2.0e9f) fm = 2.0e9f;
    o->pc = o->pm = o->pb = 0; o->ic = (u32)f; o->im = (u32)fm; o->ib = (u32)(f * 1.0035f);
    float id = .02f + (float)(g[S_IDEC] * g[S_IDEC]) * 1.6e-5f;
    o->da = 1.f - 1.f / (dec * rate); o->dix = 1.f - 1.f / (id * rate);
    o->ix = (float)g[S_INDEX] * .013f * (1.f - (float)g[S_ACC] * .003f + vel * (float)g[S_ACC] * .006f) / (g[S_RATIO] > 3 ? 2.f : 1.f);
    o->amp = (.35f + .65f * vel) * vel * .5f * lv; o->att = 0.f; o->dat = 1.f / ((.001f + (float)g[S_ATT] * .0012f) * rate);
    o->fb = (float)g[S_FB] * .0022f; o->last = 0.f; o->body = (float)g[S_BODY] * .0035f;
    o->pan = p == 0 ? .5f : p == 1 ? .32f : p == 2 ? .68f : .5f; o->send = (float)g[S_ECHO] * .003f; o->l = -1.f; o->p = p;
    o->eng = g[S_RATIO] < R_FLUTE ? 0 : g[S_RATIO]; if (o->eng == R_FLUTE) blow(o, g, vel, dec); else if (o->eng) pluck(o, g, vel, dec, semi[nt], str_[at]);
    o->on = 1;
}
/* where in its phrase a player is at a step, counted as if it had never waited (so a monstrose plant's order goes on); -1: it waits.
 * A seedling being heard on TRAY (slots 100 to 109), or a phrase or a graft being made (115, 116), never waits, or choosing one could be met with silence */
static int phrase_at(int p, u32 at)
{
    const u32 ribs = pl[p].l.ribs, b = at >> 2, all = ribs + ((pl[p].slot >= 100 && pl[p].slot < 110) || pl[p].slot == 115 || pl[p].slot == 116 ? 0 : gap[p]), q = b % all; return q >= ribs ? -1 : (int)((b / all * ribs + q) << 2 | (at & 3));
}
/* a key of OWN PHRASE: heard at once, and made here, in the sound's own time. own_skip: the step it was put on, + 1, which that player doesn't sound again this time round */
static volatile int own_hit; static volatile u32 own_skip; static u8 own_g[SOUND];      /* own_hit: 0, or 1 | player << 1 | loudness << 3 | the note << 5 */
static void own_heard(void) { const int h = own_hit; if (!h) return; own_hit = 0; note(own_g, (h >> 5 & 15) - 4, h >> 3 & 3, h >> 1 & 3, 1.f); }
static void play_(u32 step)
{
    for (int p = 0; p < PLAYERS; p++) if (pl[p].on) {
        if (pl[p].next && !(step & 3)) { pl[p].l = pl[p].n; pl[p].slot = pl[p].next - 1; pl[p].next = 0; }
        const look_t *l = &pl[p].l; const int at = phrase_at(p, step); if (at < 0 || (own_skip == step + 1u && pl[p].slot == 115)) continue;
        int r = rib_at(l, (u32)at), s = l->step[r][step & 3], spine = (s >> 4) & 3;
        if (!spine) continue;
        const u8 *g = l->pale >> r & 1 ? l->alt : l->sound; int d = (s & 15) - 4; note(g, d, spine, p, 1.f);
        if (l->crest) { note(g, d + 2, spine, p, .7f); note(g, d + 4, spine, p, .55f); }            /* the tip fans out: a cluster */
    }
}
/* the next scene (scene.c), as the sound takes it: ready before the bar, and all of it traded at once for what was playing. sc_st: 0 none, 1 it waits for its bar, 2 it
 * has come in and the panel is yet to follow. when_: every 1, 2, 4 or 8 bars, counted from sc_from, where the last one came in */
typedef struct { u8 trim[PLAYERS][TRIMS], slot[PLAYERS], num[PLAYERS], on[PLAYERS], gap[PLAYERS], room[PLAYERS], lfo[PLAYERS][LFOS]; signed char oct[PLAYERS]; int key, scale, swing; unsigned short user; look_t l[PLAYERS]; } scn_t;
static scn_t sn_; static volatile int sc_st; static u8 when_; static u32 sc_from;
static void sc_take(u32 at)
{
    for (int p = 0; p < PLAYERS; p++) {
        u8 t; for (int k = 0; k < TRIMS; k++) { t = pl[p].trim[k]; pl[p].trim[k] = sn_.trim[p][k]; sn_.trim[p][k] = t; } for (int k = 0; k < LFOS; k++) { t = lfo[p][k]; lfo[p][k] = sn_.lfo[p][k]; sn_.lfo[p][k] = t; }
        t = room[p]; room[p] = sn_.room[p]; sn_.room[p] = t; t = gap[p]; gap[p] = sn_.gap[p]; sn_.gap[p] = t; const int o = pl[p].oct; pl[p].oct = sn_.oct[p]; sn_.oct[p] = (signed char)o;
        pl[p].l = sn_.l[p]; pl[p].slot = sn_.slot[p]; pl[p].on = sn_.on[p]; pl[p].next = 0;
    }
    int t = key; key = sn_.key; sn_.key = t; t = scale; scale = sn_.scale; sn_.scale = t; t = swing; swing = sn_.swing; sn_.swing = t; const unsigned short u = user; user = sn_.user; sn_.user = u;
    sc_from = at; sc_st = 2;
}
static int sc_due(void) { if (step < sc_from) sc_from = 0; return sc_st == 1 && !((step - sc_from) & ((16u << when_) - 1u)); }
static void tick(void)
{
    const int late = (step & 1) && swing && !by_crow();
    lfo_p = step << 16; if (off_) { off_ = 0; play_(off_at); }
    if (sc_due()) sc_take(step);
    if (late) { off_ = 1; off_at = step; off_in = spb * (float)swing * .02f; } else play_(step);
    step++; crow_step();
}
EXPORT(render) AC_HOT float *render(int n)
{
    for (int i = 0; i < n * 4; i++) out[i] = 0.f;
    midi_block(n);
    own_heard();
    if (due_) { due_ = 0; if (run) { pulses_out(spb); sent_ = 0; tick(); left_ = spb; } }                       /* a clock in: its pulse says when */
    for (int i = 0; i < n; ) {
        const int own = run && !ext_ && !by_crow();
        if (own && left_ <= 0.f) { pulses_out(spb); sent_ = 0; tick(); left_ += spb; }
        if (run && off_ && off_in <= 0.f) { off_ = 0; play_(off_at); }
        int m = n - i; if (own && (float)m > left_) { m = (int)left_; if (m < 1) m = 1; }
        if (run && off_ && (float)m > off_in) { m = (int)off_in; if (m < 1) m = 1; }
        if (m > 64) m = 64;                                              /* (the LFOs are read this often) */
        { float in = 1.f - left_ / spb; if (!run) lfo_p += (u32)((float)m / spb * 65536.f); else if (step) lfo_p = ((step - 1) << 16) + (u32)((in < 0.f ? 0.f : in > .9999f ? .9999f : in) * 65536.f); }
        float now[PLAYERS]; for (int p = 0; p < PLAYERS; p++) now[p] = lfo_now(p);
        if (pop_[0] != 0.f || pop_[1] != 0.f) for (int c = 0; c < 2; c++) { float y = pop_[c]; for (int j = i; j < i + m; j++) { y *= .97f; out[c * n + j] += y; } pop_[c] = y < 1.0e-6f && y > -1.0e-6f ? 0.f : y; }
        for (int k = 0; k < VOICES; k++) if (v[k].on) {
            voice_t *o = &v[k]; const float lf = now[o->p]; const int to = lfo[o->p][L_DEST];
            float gain = 1.f, pan = o->pan, send = o->send, ixk = 1.f, fb = o->fb, pk = 1.f;
            switch (to) {
            case LD_TONE: ixk = lf > 0.f ? 1.f + 2.f * lf : 1.f + .95f * lf; break;
            case LD_EDGE: fb += lf * .275f; if (fb < 0.f) fb = 0.f; break;
            case LD_LEVEL: gain = lfo_gain(o->p, lf); break;
            case LD_ECHO: send += lf * .375f; if (send < 0.f) send = 0.f; break;
            case LD_PAN: pan += lf * .5f; pan = pan < 0.f ? 0.f : pan > 1.f ? 1.f : pan; break;
            case LD_PITCH: pk = 1.f + lf * .0595f; break;                /* a semitone each way */
            default: break;
            }
            const float tl = gain * (1.f - pan), tr = gain * pan, te = gain * send, tw = gain * (float)room[o->p] * .0025f, per = 1.f / (float)m; if (o->l < 0.f) { o->l = tl; o->r = tr; o->e = te; o->w = tw; }
            const float dl = (tl - o->l) * per, dr = (tr - o->r) * per, de = (te - o->e) * per, dw = (tw - o->w) * per; float L = o->l, R = o->r, E = o->e, W = o->w, s = 0.f;
            const u32 ic = lf != 0.f ? (u32)((float)o->ic * pk) : o->ic, im = lf != 0.f ? (u32)((float)o->im * pk) : o->im, ib = lf != 0.f ? (u32)((float)o->ib * pk) : o->ib;
            if (o->eng == R_FLUTE) {
                const float far = o->vb > 0x40000000u ? 1.f : 0.f, wob = 1.f + sn(o->vb * 8u) * .0035f * far; const u32 dv = (u32)(5.1f / 8.f / rate * 4294967296.f);
                const u32 fc = (u32)((float)ic * wob), fb2 = (u32)((float)ib * wob); const float h3 = fc < 0x20000000u ? o->ix * ixk : 0.f, h5 = fc < 0x12000000u ? h3 * h3 * .8f : 0.f, c = o->sw;
                for (int j = i; j < i + m; j++) {
                    const float h = hiss(); o->lo += c * o->bp; o->bp += c * (h - o->lo - .16f * o->bp);
                    s = sn(o->pc) + sn(o->pc * 3u) * (h3 + o->chf * .3f) + sn(o->pc * 5u) * h5 + sn(o->pb) * o->body * .7f + (o->bp + h * .1f) * (fb + o->chf);
                    o->pc += fc; o->pb += fb2; if (o->vb < 0xF0000000u) o->vb += dv; else o->vb -= 0x20000000u; o->chf *= o->dix;
                    if (o->att < 1.f) { o->att += o->dat; if (o->att > 1.f) o->att = 1.f; } else if (o->hold > 0.f) o->hold -= 1.f; else o->amp *= o->da;
                    s *= o->amp * o->att; L += dl; R += dr; E += de; W += dw; out[j] += s * L; out[n + j] += s * R; out[2 * n + j] += s * E; out[3 * n + j] += s * W;
                }
            } else if (o->eng) {
                short *b = str_[k]; float dm = o->damp / ixk; dm = dm > .5f ? .5f : dm; float far = o->len / pk - dm; if (far > 1021.f) far = 1021.f;
                const int back = (int)(far - .3f); const float bit = far - (float)back, co = (1.f - bit) / (1.f + bit);      /* (what is left of a dot, by an all-pass: it takes nothing off the top) */
                for (int j = i; j < i + m; j++) {
                    const float x0 = (float)b[(o->at - back) & 1023] * (1.f / STR), x = co * (x0 - o->ap) + (float)b[(o->at - back - 1) & 1023] * (1.f / STR); float y = (x + (o->was - x) * dm) * o->back; o->was = x; o->ap = x; { float q = y * STR + o->left; q = q > 32000.f ? 32000.f : q < -32000.f ? -32000.f : q; const short w = (short)q; o->left = q - (float)w; b[o->at++ & 1023] = w; }
                    y *= 1.f + 2.5f * fb * (y < 0.f ? -y : y); y += sn(o->pb) * o->body * .5f * o->amp / o->a0; o->pb += ib;
                    if (o->att < 1.f) { o->att += o->dat; if (o->att > 1.f) o->att = 1.f; } o->amp *= o->da;
                    s = y * o->a0 * o->att; L += dl; R += dr; E += de; W += dw; out[j] += s * L; out[n + j] += s * R; out[2 * n + j] += s * E; out[3 * n + j] += s * W;
                }
            } else for (int j = i; j < i + m; j++) {
                float mo = sn(o->pm + (u32)(int)(o->last * fb * 6.0e8f)); o->last = mo;
                s = sn(o->pc + ((u32)(int)(mo * o->ix * ixk * 2.67e6f) << 8)); s += sn(o->pb) * o->body;
                o->pc += ic; o->pm += im; o->pb += ib;
                if (o->att < 1.f) { o->att += o->dat; if (o->att > 1.f) o->att = 1.f; } else o->amp *= o->da;
                o->ix *= o->dix; s *= o->amp * o->att;
                L += dl; R += dr; E += de; W += dw; out[j] += s * L; out[n + j] += s * R; out[2 * n + j] += s * E; out[3 * n + j] += s * W;
            }
            o->l = tl; o->r = tr; o->e = te; o->w = tw; o->yl = s * L; o->yr = s * R;
            if (o->amp < 1.0e-4f) o->on = 0;
        }
        i += m; if (run) { off_in -= (float)m; left_ -= (float)m; if (left_ < -spb) left_ = -spb; pulses_out(spb - left_); }
    }
    return out;
}

/* the echo, a dotted eighth late unless set, and the reverb, Carpincho's: four lines that feed each other. 16-bit, so they fit the FM-1's audio arena. After
 * render(): out's first two parts, both added */
enum { RING = 50000, VERB = 4096, WET = RING + 4 * VERB };
#ifdef ACHUMA_FM1
static short *ring;                                          /* the app gives it its memory, WET of them, cleared, before the sound starts */
#else
static short ring[WET];
#endif
static int rp; static float lp_, echo_ = .8f, fdbk_ = .52f; static int late_ = 3;          /* late_: in sixteenths */
static u32 vp_; static float vd_[4], rv_len = .75f, rv_to = .75f, rv_fb = .85f, rv_damp = .4f, rv_in = 1.f, rv_out = .5f;      /* the lines' tops taken off; how long they are, of the most, and where that is going; feedback; damping; what goes in, less for a longer one, so SIZE isn't loudness; level */
static void verb_set(int size, int tone_, int level) { float z = (float)size * .01f, t = (float)tone_ * .01f; rv_to = .5f + .5f * z; rv_fb = .5f + .47f * (1.f - (1.f - z) * (1.f - z)); rv_damp = .06f + .84f * t * t; rv_in = 1.6f - 1.15f * z; rv_out = (float)level * .01f; }
static inline __attribute__((always_inline)) short s16_(float v) { v *= 24000.f; return (short)(v > 32767.f ? 32767.f : v < -32767.f ? -32767.f : v); }
/* The loudest moments of several players together come to twice what one makes. A limiter turns those down as a whole, in the 32 samples before
 * they arrive, and comes back over a fifth of a second: nothing of the wave is bent, as a shaper would. What little passes it is rounded off above .85 */
enum { AHEAD = 32 };
static float ah_[2][AHEAD], pk_; static int ap_;
EXPORT(mix) AC_HOT float *mix(int n)
{
    static const float LEN_[4] = {1801.f, 2399.f, 3109.f, 4051.f}; u32 ln_[4]; short *vb = ring + RING; const float fb = rv_fb, damp = rv_damp, into = rv_in, lev = rv_out;
    render(n); int d = (int)(spb * (float)late_); while (d > RING - 1) d >>= 1;                /* (too long for the memory: half, so it stays in time) */
    { float to = rv_to - rv_len, most = (float)n * 4.0e-6f; rv_len += to > most ? most : to < -most ? -most : to; }          /* (it grows and shrinks slowly: a jump would click) */
    for (int k = 0; k < 4; k++) ln_[k] = (u32)(LEN_[k] * rv_len);
    for (int i = 0; i < n; i++) {
        int q = rp - d; if (q < 0) q += RING;
        lp_ += ((float)ring[q] * (1.f / 16383.f) - lp_) * .29f;
        float w = out[2 * n + i] + lp_ * fdbk_; w = w > 1.99f ? 1.99f : w < -1.99f ? -1.99f : w;           /* (room for four) */
        ring[rp] = (short)(w * 16383.f); if (++rp == RING) rp = 0;
        for (int k = 0; k < 4; k++) vd_[k] += damp * ((float)vb[k * VERB + (int)((vp_ - ln_[k]) & (VERB - 1u))] * (1.f / 24000.f) - vd_[k]);
        const float h = (vd_[0] + vd_[1] + vd_[2] + vd_[3]) * .5f, in = out[3 * n + i] * into, wet[2] = {(vd_[0] + vd_[1]) * lev, (vd_[0] + vd_[2]) * lev};      /* (a line in common: it stays whole in mono) */
        for (int k = 0; k < 4; k++) vb[k * VERB + (int)(vp_ & (VERB - 1u))] = s16_(in + (vd_[k] - h) * fb);
        vp_++;
        const float a = out[i] + lp_ * echo_ + wet[0], b = out[n + i] + lp_ * echo_ + wet[1], aa = a < 0.f ? -a : a, ab = b < 0.f ? -b : b, top = aa > ab ? aa : ab;
        pk_ += (top - pk_) * (top > pk_ ? .15f : 1.1e-4f); const float g = pk_ > .8f ? .8f / pk_ : 1.f, was[2] = {ah_[0][ap_], ah_[1][ap_]}; ah_[0][ap_] = a; ah_[1][ap_] = b; if (++ap_ == AHEAD) ap_ = 0;
        for (int c = 0; c < 2; c++) { float y = was[c] * g; if (y > .85f) y = .85f + (y - .85f) / (1.f + (y - .85f) * 7.f); else if (y < -.85f) y = -.85f + (y + .85f) / (1.f - (y + .85f) * 7.f); out[c * n + i] = y; }   /* (never past 1) */
    }
    for (int k = 0; k < 4; k++) if (vd_[k] < 1.0e-9f && vd_[k] > -1.0e-9f) vd_[k] = 0.f;      /* (to silence, not to the smallest of numbers, which are slow) */
    if (lp_ < 1.0e-9f && lp_ > -1.0e-9f) lp_ = 0.f; if (pk_ < 1.0e-9f) pk_ = 0.f;
    return out;
}

#ifndef ACHUMA_FM1
static u32 wire_[256]; static u32 wired_;                    /* what went out, for whoever asks: status, a, b, from the lowest byte */
static void sent_midi(int st, int a, int b) { wire_[wired_++ & 255u] = (u32)st | (u32)a << 8 | (u32)b << 16; }
EXPORT(wire) u32 *wire(void) { return wire_; }
EXPORT(wired) u32 wired(void) { return wired_; }
#endif
#include "crow.c"
#include "midi.c"

#include "screen.c"
#include "land.c"
#include "ui.c"
