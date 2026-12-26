/* The screen: 120 x 120 dots, a byte each: an ink (bits 0-2) and how strong it is (bits 3-5). The host has the colours, so night and
 * day are the same drawing. Part of achuma.c's unit. No libm: angles come from the sine table, in turns. */
#include "font.h"
enum { SW = 120, INK_BG = 0, INK_G, INK_M, INK_F, INK_X, INK_W, D75 = 8, D60 = 16, D45 = 24, D30 = 32 };
enum { PG_PLANT, PG_CROSS, PG_TRAY, PG_LAND };
static u8 fb[SW * SW];
static float trn(float t) { t -= (float)(int)t; if (t < 0.f) t += 1.f; return sine[(int)(t * (float)TAB)]; }      /* sine of t turns */
static float cosn(float t) { return trn(t + .25f); }
static float root(float x) { if (x <= 0.f) return 0.f; float r = x > .25f ? x : .25f; for (int i = 0; i < 6; i++) r = .5f * (r + x / r); return r; }
static int rnd0(float v) { return v < 0.f ? -(int)(.5f - v) : (int)(v + .5f); }
static void dot(int x, int y, int c) { if (x >= 0 && y >= 0 && x < SW && y < SW) fb[y * SW + x] = (u8)c; }
static void rect(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dot(x + i, y + j, c); }
static void ray(float x, float y, float dx, float dy, float len, int c) { int n = (int)(len + 1.f); for (int i = 0; i <= n; i++) { float k = len * (float)i / (float)n; dot(rnd0(x + dx * k), rnd0(y + dy * k), c); } }
static struct { u8 x, y, n, c; const char *s; } tx_[48]; static int txn; static char pool[256]; static int pooln;     /* what was written, for lint() */
static int text(int x, int y, const char *s, int c)
{
    if (txn < 48) { int k = 0; tx_[txn].s = pool + pooln; while (s[k] && pooln < 255) pool[pooln++] = s[k++]; if (pooln < 255) pool[pooln++] = 0; tx_[txn].x = (u8)x; tx_[txn].y = (u8)y; tx_[txn].n = (u8)k; tx_[txn++].c = (u8)c; }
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
static float size_of(const look_t *l) { static const float Z[4] = {1.f, .92f, .82f, .74f}; return Z[l->sound[S_OCT] & 3]; }
static u32 mix_(u32 h) { h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; return h; }
static u8 shape_[96 * 96];                                               /* the plant being drawn: each dot's rib + 1, 0 outside */
/* CRESTED is drawn as the fan it is, wide and low with a winding ridge. MONSTROSE: ribs of any length, out of line. VARIEGATED: some
 * ribs pale and some dark, with flecks where they meet. */
static void draw_plant(int cx, int cy, float R, const plant_t *p, int at, int ink)
{
    look_t l; express(p, &l); int n = l.ribs, big = R > 25.f, small = R < 13.f, crest = l.kind & CREST, monst = l.kind & MONST, varie = l.kind & VARIE; { float z = size_of(&l); R *= small && (crest || monst) && z < .95f ? .95f : z; }
    float ux[RIBS], uy[RIBS], tn[RIBS], ln[RIBS], lut[33], sx = crest ? 1.08f : 1.f, sy = crest ? small ? .7f : .56f : 1.f;
    float body = (float)lim(l.sound[S_BODY], 0, 125), dep = .64f + .0016f * body, soft = body * .008f, tmax = trn(.5f / (float)n) / cosn(.5f / (float)n);
    u32 h = 0x41u; for (int r = 0; r < RIBS; r++) h = mix_(h * 31u + p->h[0].dom[r] + ((u32)p->h[1].dom[r] << 8));
    for (int r = 0; r < n; r++) {
        h = mix_(h + 0x9E3779B1u); float off = monst ? ((float)(h >> 8 & 255u) / 255.f - .5f) * .55f : 0.f; ln[r] = monst ? .62f + .4f * (float)(h >> 20 & 255u) / 255.f : 1.f; if (monst && small) ln[r] += .06f;
        tn[r] = ((float)r + off) / (float)n + 1.f; ux[r] = trn(tn[r]); uy[r] = -cosn(tn[r]);
    }
    for (int k = 0; k <= 32; k++) {                                      /* the rib's outline, by the tangent of the angle from its middle */
        float t = tmax * (float)k / 32.f, a = t / (1.f + .28f * t * t) * .1591549f, c = cosn(a * (float)n * .5f); if (c < 0.f) c = 0.f;
        lut[k] = dep + (1.f - dep) * (c * (1.f - soft) + root(c) * soft);
    }
    int lit = at < 0 ? -1 : rib_at(&l, (u32)at), a_ = at & 3, I = lim((int)(R * sx) + 2, 0, 46);
#define SHAPE(x, y) shape_[((y) + 47) * 96 + (x) + 47]
    for (int y = -I - 1; y <= I + 1; y++) for (int x = -I - 1; x <= I + 1; x++) {
        float fx = (float)x / sx, fy = (float)y / sy, best = -1.f; int r = 0; if (crest) fy += trn((float)x / R * .8f) * R * .1f;
        for (int k = 0; k < n; k++) { float d = fx * ux[k] + fy * uy[k]; if (d > best) { best = d; r = k; } }
        float cr = fx * uy[r] - fy * ux[r]; if (cr < 0.f) cr = -cr;
        int k = best > 0.f ? (int)(cr / best / tmax * 32.f) : 0; if (k > 32) k = 32;
        float e = lut[k] * R * ln[r]; if (monst && e < R * .52f) e = R * .52f;
        SHAPE(x, y) = fx * fx + fy * fy < e * e ? (u8)(r + 1) : 0;
    }
    for (int y = -I; y <= I; y++) for (int x = -I; x <= I; x++) {
        int r = SHAPE(x, y) - 1, X_ = cx + x, Y_ = cy + y, even = !((X_ + Y_) & 1); if (r < 0) continue;
        int pale = l.pale >> r & 1; if (varie && big && mix_((u32)((x + 64) >> 1) * 73u + (u32)((y + 64) >> 1) * 179u) % 9u == 0) pale ^= 1;
        if (!SHAPE(x - 1, y) || !SHAPE(x + 1, y) || !SHAPE(x, y - 1) || !SHAPE(x, y + 1)) dot(X_, Y_, ink);
        else if (r == lit && even) dot(X_, Y_, ink | D75);
        else if (varie) { if (!pale && even) dot(X_, Y_, ink | D60); }
        else if (!small && !(X_ & 1) && !(Y_ & 1)) dot(X_, Y_, ink | D30);
    }
#undef SHAPE
    if (crest) for (float x = -.62f; x <= .62f; x += .6f / R) dot(rnd0((float)cx + x * R * sx), rnd0((float)cy + trn(x * (small ? 1.6f : 2.2f)) * R * (small ? .2f : .12f)), ink);      /* the ridge it grows along */
    static const float LEN[2][3] = {{1.6f, 3.1f, 4.6f}, {4.f, 8.5f, 14.f}};
    for (int r = 0; r < n; r++) {
        int loud = 1; for (int a = 0; a < AREOLES; a++) { int v = l.step[r][a] >> 4 & 3; if (v > loud) loud = v; }
        if (small && loud > 1) loud--; if (small && (crest || monst)) loud = 1;                                   /* small: one spine or a pair */
        float e = R * (ln[r] < .52f ? .52f : ln[r]), q = e * .955f, L = LEN[big][spines(p, &l, r)] * (small && (crest || monst) ? .72f : 1.f), ox = ux[r] * sx, oy = uy[r] * sy;
        for (int j = 0; j < loud; j++) { float t = tn[r] + ((float)j - (float)(loud - 1) * .5f) * (small ? .15f : .115f); ray((float)cx + ox * q, (float)cy + oy * q, trn(t), -cosn(t), L, r == lit && !a_ && l.step[r][0] >> 4 & 3 ? INK_W : ink); }
        for (int a = 0; a < AREOLES; a++) {
            int v_ = l.step[r][a] >> 4 & 3, hit = r == lit && a == a_ && v_, c = hit ? INK_W : v_ ? ink : ink | D60, x, y; if (small && !hit) continue;
            q = e * (.22f + .245f * (float)(3 - a)); x = rnd0((float)cx + ox * q); y = rnd0((float)cy + oy * q);
            if (hit) rect(x - 1, y - 1, 3, 3, c); else dot(x, y, c);
        }
    }
    if (small && !crest) dot(cx, cy, ink);                               /* small: a bare core, one dot at its middle */
}
