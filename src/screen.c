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

/* A plant from above. The beat runs from the rim in; the two outer areoles have spines, each as long as that rib's own parent is bright;
 * the core is dots only. at: the step that sounds, or -1. ink: all in one, or 0: each rib in
 * its parent's. */
static void draw_plant(int cx, int cy, float R, const plant_t *p, int at, int ink)
{
    look_t l; express(p, &l); int n = l.ribs, big = R > 25.f; float ux[RIBS], uy[RIBS], lut[33];
    float body = (float)lim(l.sound[S_BODY], 0, 125), dep = .64f + .0016f * body, soft = body * .008f;
    float tmax = trn(.5f / (float)n) / cosn(.5f / (float)n);
    for (int r = 0; r < n; r++) { float t = (float)r / (float)n; ux[r] = trn(t); uy[r] = -cosn(t); }
    for (int k = 0; k <= 32; k++) {                                      /* the rib's outline, by the tangent of the angle from its middle */
        float t = tmax * (float)k / 32.f, a = t / (1.f + .28f * t * t) * .1591549f, c = cosn(a * (float)n * .5f); if (c < 0.f) c = 0.f;
        lut[k] = R * (dep + (1.f - dep) * (c * (1.f - soft) + root(c) * soft));
    }
    int lit = at < 0 ? -1 : (at % (n * AREOLES)) >> 2, now_ = at < 0 ? -1 : at % (n * AREOLES), I = (int)R + 1;
#define INK(r) (ink ? ink : l.from[r] ? INK_F : INK_M)
    for (int y = -I; y <= I; y++) for (int x = -I; x <= I; x++) {
        float fx = (float)x, fy = (float)y, best = -1.f; int r = 0;
        for (int k = 0; k < n; k++) { float d = fx * ux[k] + fy * uy[k]; if (d > best) { best = d; r = k; } }
        float cr = fx * uy[r] - fy * ux[r]; if (cr < 0.f) cr = -cr;
        int k = best > 0.f ? (int)(cr / best / tmax * 32.f) : 0; if (k > 32) k = 32;
        float e = lut[k], q = fx * fx + fy * fy; if (q >= e * e) continue;
        int X_ = cx + x, Y_ = cy + y, c = INK(r);
        if (q > (e - 1.3f) * (e - 1.3f)) dot(X_, Y_, c);
        else if (r == lit && !((X_ + Y_) & 1)) dot(X_, Y_, c | D75);
        else if (!(X_ & 1) && !(Y_ & 1)) dot(X_, Y_, c | D30);
    }
    for (int r = 0; r < n; r++) for (int a = 0; a < AREOLES; a++) {
        int s = l.step[r][a], v_ = (s >> 4) & 3, hit = now_ == r * AREOLES + a && v_;
        float q = R * (.22f + .245f * (float)(3 - a)), x = (float)cx + ux[r] * q, y = (float)cy + uy[r] * q;
        int c = hit ? INK_W : (s & 0x40) && v_ ? INK_X : INK(r);
        if (!v_) { dot(rnd0(x), rnd0(y), c | D60); continue; }
        if (a < 2) {
            int num = 1 + (s & 15) * 5 / 12; float br = .1f + (float)p->h[l.from[r]].sound[S_INDEX] * .011f;
            float cap = big ? 14.f : 4.4f, L = (big ? 3.f + (float)v_ * 2.5f : 1.3f + (float)v_ * .9f) * br, fan = (float)num * .08f; if (L > cap) L = cap; if (fan > .41f) fan = .41f;
            for (int j = 0; j < num; j++) { float t = (float)r / (float)n + (num > 1 ? ((float)j / (float)(num - 1) - .5f) * fan : 0.f); if (L >= 1.2f) ray(x, y, trn(t), -cosn(t), L, c); }
        }
        if (hit || (big && a > 1)) { int z = hit ? 1 : 0; rect(rnd0(x) - z, rnd0(y) - z, 1 + 2 * z, 1 + 2 * z, c); }
        dot(rnd0(x), rnd0(y), c);
    }
#undef INK
}
