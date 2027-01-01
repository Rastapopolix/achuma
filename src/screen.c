/* The screen: 120 x 120 dots, a byte each: an ink (bits 0-2) and how strong it is (bits 3-5). The host has the colours, so night and
 * day are the same drawing (look.c says which). Part of achuma.c's unit. No libm: angles come from the sine table, in turns. */
#include "font.h"
/* the ground; the words and lines; a flower's eye; (not used); its bud; what is chosen or sounds; its green; the sun. With bit 6, plants: P1 to P4's,
 * nobody's, and in one ink one that plays */
enum { SW = 120, INK_BG = 0, INK_G, INK_M, INK_X = 4, INK_W, INK_L, INK_S, D75 = 8, D60 = 16, D45 = 24, D30 = 32, INK_P = 64, INK_NO = 68, INK_NOW };
enum { PG_HOME, PG_PLANT, PG_TONE, PG_ENV, PG_LFO, PG_SCALE, PG_OPEN, PG_CROSS, PG_TRAY, PG_KEPT, PG_OWN, PG_GRAFT, PG_MIX, PG_LAND, PG_MIDI, PG_SCENE, PG_ECHO, PG_VERB, PAGES };
static u8 fb[SW * SW];
static float trn(float t) { t -= (float)(int)t; if (t < 0.f) t += 1.f; return sine[(int)(t * (float)TAB)]; }      /* sine of t turns */
static float cosn(float t) { return trn(t + .25f); }
static float root(float x) { if (x <= 0.f) return 0.f; float r = x > .25f ? x : .25f; for (int i = 0; i < 6; i++) r = .5f * (r + x / r); return r; }
static int rnd0(float v) { return v < 0.f ? -(int)(.5f - v) : (int)(v + .5f); }
static void dot(int x, int y, int c) { if (x >= 0 && y >= 0 && x < SW && y < SW) fb[y * SW + x] = (u8)c; }
static void rect(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dot(x + i, y + j, c); }
static void ray(float x, float y, float dx, float dy, float len, int c) { int n = (int)(len + 1.f); for (int i = 0; i <= n; i++) { float k = len * (float)i / (float)n; dot(rnd0(x + dx * k), rnd0(y + dy * k), c); } }
static struct { u8 x, y, n, c; const char *s; } tx_[64]; static int txn; static char pool[512]; static int pooln;     /* what was written, for lint() */
static int text(int x, int y, const char *s, int c)
{
    if (*s && txn < 64) { int k = 0; tx_[txn].s = pool + pooln; while (s[k] && pooln < 511) pool[pooln++] = s[k++]; if (pooln < 511) pool[pooln++] = 0; tx_[txn].x = (u8)x; tx_[txn].y = (u8)y; tx_[txn].n = (u8)k; tx_[txn++].c = (u8)c; }
    for (; *s; s++, x += 6) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[*s - 32][r] >> (4 - k) & 1) dot(x + k, y + r, c);
    return x;
}
static int len(const char *s) { int n = 0; while (s[n]) n++; return n; }

/* A plant from above, in one ink: its shape says what it is, and each part of the shape is something you hear.
 *   ribs        beats in the phrase                    spines' length  that rib's own parent: dull, middling or bright, in three clear steps
 *   size        how low it sings                       spines' number  the rib's loudest note: 1 to 3
 *   fullness    how round the sound is                 dots            the sixteenths, from the rim in: a dim one is a rest
 * In the tray a plant is only its outline, its spines and what sounds: more than that looked like snowflakes.
 * Every rib has spines (Theo, 2026-12-27). at: the step that sounds, or -1. */
static int spines(const plant_t *p, const look_t *l, int r) { int b = p->h[l->from[r]].sound[S_INDEX]; return b < 45 ? 0 : b < 115 ? 1 : 2; }
/* pure scopulicola: both copies as dull as they come. Its spines are sunk in the areoles; any cross of it has short ones that show (Theo) */
static int sunken(const plant_t *p) { return p->h[0].sound[S_INDEX] < 45 && p->h[1].sound[S_INDEX] < 45; }
static float size_of(const look_t *l) { static const float Z[4] = {1.f, .92f, .82f, .74f}; return Z[l->sound[S_OCT] & 3]; }
static u32 mix_(u32 h) { h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; return h; }
static u8 shape_[96 * 96];                                               /* the plant being drawn: each dot's rib + 1, 0 outside */
static const float LEN[2][3] = {{1.6f, 3.1f, 4.6f}, {4.2f, 8.5f, 14.f}};    /* spines: small, big; short, middling, long */
/* bridgesii's cluster: one long spine and short ones beside it. peruvianus' are all long, a brush */
static int lone(const plant_t *p, const look_t *l, int r) { return spines(p, l, r) == 2 && p->h[l->from[r]].sound[S_FB] <= 85; }
/* CRESTED, from above, after Theo's photographs: the growing point has become a seam, and the ribs are fingers lying out from it on both sides,
 * short ones wedged in between. Clockwise as ever: the first half of the beats go down the right, the rest up the left. Large, a rib is two
 * fingers. Variegated, the seam parts the dark side from the pale. */
static int held_;                                                       /* ribs to draw lit, by their bits: CROS's held ones */
static void draw_crest(int cx, int cy, float R, const plant_t *p, const look_t *l, int at, int ink)
{
    int n = l->ribs, big = R > 25.f, small = R < 13.f, per = small ? 1 : 2, right = (n + 1) >> 1, I = lim((int)R + 4, 0, 46), monst = l->kind & MONST, varie = l->kind & VARIE;
    float z = size_of(l), A, H, ln[RIBS]; if (small && z < .95f) z = .95f; R *= z; A = R * .96f; H = R * .98f;
    u32 h = 0x43u; for (int r = 0; r < RIBS; r++) h = mix_(h * 31u + p->h[0].dom[r] + ((u32)p->h[1].dom[r] << 8));
    float ph = (float)(h & 255u) / 255.f; for (int r = 0; r < RIBS; r++) { h = mix_(h + 0x9E3779B1u); ln[r] = monst ? .66f + .4f * (float)(h >> 8 & 255u) / 255.f : .93f + .09f * (float)(h >> 8 & 255u) / 255.f; }
    int lit = at < 0 ? -1 : rib_at(l, (u32)at), a_ = at & 3;
#define SHAPE(x, y) shape_[((y) + 47) * 96 + (x) + 47]
#define SEAM(y) (trn((float)(y) / H * .33f + ph) * R * .045f)
#define EDGE(v) root(1.f - .9f * (v) * (v))
#define ARCH(u) (1.f + .42f * (u) - .5f * (u) * (u))                      /* the end fingers rise from the seam and curl over */
    for (int y = -I - 1; y <= I + 1; y++) for (int x = -I - 1; x <= I + 1; x++) {
        float u = ((float)x - SEAM(y)) / A, v; int left = u < 0.f; if (left) u = -u;
        v = (float)y / (H * ARCH(u)); SHAPE(x, y) = 0; if (v <= -1.f || v >= 1.f) continue;
        int f = (left ? n - right : right) * per; float g = (v + 1.f) * .5f * (float)f; int k = (int)g; if (k >= f) k = f - 1; float m = g - (float)k;       /* k: the finger, from the top; m: across it */
        int r = left ? n - 1 - k / per : k / per; float c = cosn((m - .5f) * .5f), e = EDGE(v) * ln[r] * (small ? .86f + .14f * root(c) : .76f + .24f * root(c));
        if (!small && k & 1) e *= .95f;
        if (u < e) SHAPE(x, y) = (u8)(1 + (r << 3 | (k & 1) << 1 | (big && u < .3f && m > .5f)));
    }
    for (int y = -I; y <= I; y++) for (int x = -I; x <= I; x++) {
        int c = SHAPE(x, y), r = (c - 1) >> 3, X_ = cx + x, Y_ = cy + y, even = !((X_ + Y_) & 1), dn = SHAPE(x, y + 1); if (!c) continue;
        int pale = l->pale >> r & 1; if (varie && big && mix_((u32)((x + 64) >> 1) * 73u + (u32)((y + 64) >> 1) * 179u) % 11u == 0) pale ^= 1;
        if (!SHAPE(x - 1, y) || !SHAPE(x + 1, y) || !SHAPE(x, y - 1) || !dn) dot(X_, Y_, ink);
        else if (x == rnd0(SEAM(y))) dot(X_, Y_, small || (y & 3) != 3 ? ink : 0);
        else if (dn != c && (dn - 1) >> 3 == r) dot(X_, Y_, ink | D60);                      /* the grooves: between a rib's own fingers dimmer than between ribs */
        else if (dn != c) dot(X_, Y_, ink | (small ? D60 : D75));
        else if ((r == lit || held_ >> r & 1) && even) dot(X_, Y_, ink | D75);
        else if (varie) { if (!pale && even) dot(X_, Y_, ink | D60); }
        else if (!small && !(X_ & 1) && !(Y_ & 1)) dot(X_, Y_, ink | D30);
    }
#undef SHAPE
    for (int r = 0; r < n; r++) {
        int left = r >= right, f = (left ? n - right : right) * per, loud = 1; for (int a = 0; a < AREOLES; a++) { int v = l->step[r][a] >> 4 & 3; if (v > loud) loud = v; }
        float L = sunken(p) ? 0.f : LEN[big][spines(p, l, r)] * (small ? .7f : .75f);
        for (int a = 0; a < AREOLES; a++) {                               /* its areoles from the rim in, turn about on its two fingers */
            int k = (left ? n - 1 - r : r) * per + (small ? 0 : left ? 1 - (a & 1) : a & 1), v_ = l->step[r][a] >> 4 & 3, hit = r == lit && a == a_ && v_, c = hit ? INK_W : v_ ? ink : ink | D60;
            float v = ((float)k + .5f) / (float)f * 2.f - 1.f, e = EDGE(v) * ln[r] * (!small && k & 1 ? .95f : 1.f), u = e * (.96f - (small ? .2f : .24f) * (float)a), y = v * H * ARCH(u), x = (left ? -u : u) * A + SEAM(y);
            int X_ = rnd0((float)cx + x), Y_ = rnd0((float)cy + y);
            if (a < per) { float t = left ? .75f - v * .2f : .25f + v * .2f; int q = small || a ? 1 : loud; for (int j = 0; j < q; j++) { float w = t + ((float)j - (float)(q - 1) * .5f) * .1f; ray((float)X_, (float)Y_, trn(w), -cosn(w), L, hit ? INK_W : ink); } }
            if (hit) rect(X_ - 1, Y_ - 1, 3, 3, c); else if (!small) dot(X_, Y_, c);
        }
    }
#undef SEAM
#undef EDGE
#undef ARCH
}
/* The rest, after Theo's photographs of his own plants (2026-12-27): fat petals, a groove in every valley, all meeting at the growing point.
 * MONSTROSE: a swollen lump, ribs of any length and out of line, a crease across it. VARIEGATED: some ribs pale and some dark, with flecks where they meet. */
/* GRAFTED, from above: the scion stands in the middle of the rootstock, whose cut shoulder shows round it, a lobe a rib */
static float on_stock(int cx, int cy, float R, int n, int ink)      /* how large the scion is on it */
{
    const float z = R < 13.f ? .74f : .78f; const int all = (int)(R * 7.f); for (int i = 0; i < all; i++) { const float t = (float)i / (float)all, a = trn(t * (float)n * .5f), k = R * (.9f + .13f * (a < 0.f ? -a : a)); dot(rnd0((float)cx + trn(t) * k), rnd0((float)cy - cosn(t) * k), ink | (R < 13.f ? D60 : D45)); }
    if (R > 13.f) for (int r = 0; r < n; r++) { const float t = ((float)r + .5f) / (float)n; ray((float)cx + trn(t) * R * z * 1.04f, (float)cy - cosn(t) * R * z * 1.04f, trn(t), -cosn(t), R * .1f, ink | D45); }
    return R * z;
}
static float sway_;                                                      /* a part of a turn: the LFO page's plant */
static void draw_plant(int cx, int cy, float R, const plant_t *p, int at, int ink)
{
    look_t l; express(p, &l); if (l.graft) R = on_stock(cx + rnd0(sway_ * 60.f), cy, R, l.ribs, ink); if (l.kind & CREST) { cx += rnd0(sway_ * 60.f); draw_crest(cx, cy, R, p, &l, at, ink); return; }
    int n = l.ribs, big = R > 25.f, small = R < 13.f, monst = l.kind & MONST, varie = l.kind & VARIE; { float z = size_of(&l); R *= small && monst && z < .95f ? .95f : z; }
    float ux[RIBS], uy[RIBS], tn[RIBS], ln[RIBS], lut[33];
    float body = (float)lim(l.sound[S_BODY], 0, 125), point = body < 95.f ? 0.f : (body - 95.f) / 30.f, dep = monst ? .88f : .6f + .0016f * body - .05f * point, tmax = trn(.5f / (float)n) / cosn(.5f / (float)n);
    u32 h = 0x41u; for (int r = 0; r < RIBS; r++) h = mix_(h * 31u + p->h[0].dom[r] + ((u32)p->h[1].dom[r] << 8));
    for (int r = 0; r < n; r++) {
        h = mix_(h + 0x9E3779B1u); float off = monst ? ((float)(h >> 8 & 255u) / 255.f - .5f) * .55f : 0.f; ln[r] = monst ? .7f + .32f * (float)(h >> 20 & 255u) / 255.f : 1.f; if (monst && small) ln[r] += .06f;
        tn[r] = ((float)r + off + (n == 4 ? .5f : 0.f)) / (float)n + 1.f + sway_;                        /* four ribs sit square, a cushion */ ux[r] = trn(tn[r]); uy[r] = -cosn(tn[r]);
    }
    for (int k = 0; k <= 32; k++) {                                      /* the rib's outline, by the tangent of the angle from its middle */
        float t = tmax * (float)k / 32.f, a = t / (1.f + .28f * t * t) * .1591549f, c = cosn(a * (float)n * .5f); if (c < 0.f) c = 0.f;
        lut[k] = dep + (1.f - dep) * (root(c) * (1.f - point) + (1.f - (float)k / 32.f) * point);      /* a round petal with a sharp valley, or, roundest in sound, the pointed star of scopulicola */
    }
    int lit = at < 0 ? -1 : rib_at(&l, (u32)at), a_ = at & 3, I = lim((int)R + 2, 0, 46);
#define SHAPE(x, y) shape_[((y) + 47) * 96 + (x) + 47]
    for (int y = -I - 1; y <= I + 1; y++) for (int x = -I - 1; x <= I + 1; x++) {
        float fx = (float)x, fy = (float)y, best = -1.f; int r = 0;
        for (int k = 0; k < n; k++) { float d = fx * ux[k] + fy * uy[k]; if (d > best) { best = d; r = k; } }
        float cr = fx * uy[r] - fy * ux[r]; int nb = cr < 0.f ? (r + 1) % n : (r + n - 1) % n; if (cr < 0.f) cr = -cr;
        int k = best > 0.f ? (int)(cr / best / tmax * 32.f) : 0; if (k > 32) k = 32;
        float e = lut[k] * R * (ln[r] + (ln[nb] - ln[r]) * (float)k / 64.f);                       /* (neighbours of two lengths meet halfway) */
        if (monst && e < R * .7f) e = R * .7f;
        SHAPE(x, y) = fx * fx + fy * fy < e * e ? (u8)(r + 1) : 0;
    }
    for (int y = -I; y <= I; y++) for (int x = -I; x <= I; x++) {
        int c = SHAPE(x, y), r = c - 1, X_ = cx + x, Y_ = cy + y, even = !((X_ + Y_) & 1); if (r < 0) continue;
        int pale = l.pale >> r & 1; if (varie && big && mix_((u32)((x + 64) >> 1) * 73u + (u32)((y + 64) >> 1) * 179u) % 9u == 0) pale ^= 1; if (big && x * x + y * y < (int)(R * R * .1f)) pale = 0;             /* (the new growth in the middle is green) */
        if (!SHAPE(x - 1, y) || !SHAPE(x + 1, y) || !SHAPE(x, y - 1) || !SHAPE(x, y + 1)) dot(X_, Y_, ink);
        else if ((r == lit || held_ >> r & 1) && even) dot(X_, Y_, ink | D75);
        else if (!small && (SHAPE(x + 1, y) != c || SHAPE(x, y + 1) != c) && (!monst || x * x + y * y > (int)(R * R * .42f))) dot(X_, Y_, ink | D75);      /* the grooves, a star from the growing point; monstrose, only near the rim */
        else if (varie && !pale && even) dot(X_, Y_, ink | D60);
        /* the blue bloom of peruvianus, fainter on bridgesii, on the older skin towards the rim: how rough the sound is (its feedback) */
        else if (big && !varie && l.sound[S_FB] > 45 && x * x + y * y > (int)(R * R * .2f) && !(X_ & 1) && !(Y_ & 1) && (l.sound[S_FB] > 80 || !((X_ + Y_) & 3))) dot(X_, Y_, ink | D45);
    }
#undef SHAPE
    if (monst) { float sl = ((float)(h & 255u) / 255.f - .5f) * .3f; for (float x = -.56f; x <= .56f; x += .5f / R) dot(rnd0((float)cx + x * R), rnd0((float)cy + (x * sl - cosn(x * .45f) * .1f + (x > -.14f && x < .14f ? .05f * cosn(x * 1.78f) : 0.f)) * R), ink); }      /* and a crease across it, like lips */
    for (int r = 0; r < n; r++) {
        int loud = 1; for (int a = 0; a < AREOLES; a++) { int v = l.step[r][a] >> 4 & 3; if (v > loud) loud = v; }
        if (small && loud > 1) loud--; if (small && monst) loud = 1;                                   /* small: one spine or a pair */
        float e = R * (ln[r] < .7f ? .7f : ln[r]), q = e * .955f, L = LEN[big][spines(p, &l, r)] * (small && monst ? .72f : 1.f), ox = ux[r], oy = uy[r];
        int one = lone(p, &l, r), mid = loud == 3;
        if (sunken(p)) {                                                 /* a pit just inside the rim, no more */
            float d = q - (small ? 2.f : 3.f); int x = rnd0((float)cx + ox * d), y = rnd0((float)cy + oy * d), c = r == lit && !a_ && l.step[r][0] >> 4 & 3 ? INK_W : ink;
            if (small) dot(x, y, c); else { dot(x - 1, y, c); dot(x + 1, y, c); dot(x, y - 1, c); dot(x, y + 1, c); dot(x, y, 0); }
        } else for (int j = 0; j < loud; j++) { float t = tn[r] + ((float)j - (one && loud == 2 ? .15f : (float)(loud - 1) * .5f)) * (small ? .15f : .115f), len = one && j != mid ? L * .45f : L; ray((float)cx + ox * q, (float)cy + oy * q, trn(t), -cosn(t), len, r == lit && !a_ && l.step[r][0] >> 4 & 3 ? INK_W : ink); }
        if (big && !monst && spines(p, &l, r) == 1) for (float k = -1.f; k <= 1.f; k += .03f) {      /* pachanoi's shoulder: a notch above the areole, on every rib with its middling spines */
            float t = tn[r] + k * .5f / (float)n, d = e * (.4f + .2f * cosn(k * .25f)); dot(rnd0((float)cx + trn(t) * d), rnd0((float)cy - cosn(t) * d), ink | D75);
        }
        for (int a = 0; a < AREOLES; a++) {
            int v_ = l.step[r][a] >> 4 & 3, hit = r == lit && a == a_ && v_, c = hit ? INK_W : v_ ? ink : ink | D60, x, y; if (small && !hit) continue;
            q = e * (.22f + .245f * (float)(3 - a)); x = rnd0((float)cx + ox * q); y = rnd0((float)cy + oy * q);
            if (!a && sunken(p)) { if (hit && small) rect(x - 1, y - 1, 3, 3, c); } else if (hit) rect(x - 1, y - 1, 3, 3, c); else { dot(x, y, c); if (!a && !small) { dot(x - 1, y, ink); dot(x + 1, y, ink); dot(x, y - 1, ink); dot(x, y + 1, ink); } }      /* (the areole its spines stand in) */
        }
    }
    if (small && !monst) dot(cx, cy, ink);
}
