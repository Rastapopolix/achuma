/* The landscape. The moon, the stars and the foothills are Tessera's LANDSCAPE, number for number (firmware/src/ui_land.c, by way of Carpincho's
 * land.c); the plants stand in front. What moves says something: the moon, or by day the sun, crosses once in sixteen bars, stars come
 * out when nothing plays, and a flower is open on each plant that plays. */
static const i8 LAND_SIN[64] = {0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
    0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12};
enum { LAND_SEED = 0x41434855, HOR = 84 };                               /* one place, always the same: ACHU */
static int land_sin(int a) { u32 u = (u32)a & 255u, i = u >> 2, f = u & 3u; return (LAND_SIN[i] * (int)(4u - f) + LAND_SIN[(i + 1u) & 63u] * (int)f) / 4; }
static int land_hill(int x)
{
    u32 h = (LAND_SEED ^ 0x9E3779B1u) * 0x2C1B3C6Du; h ^= h >> 15;
    int hh = (2 + (int)(h >> 16 & 3u) + (land_sin(x * (2 + (int)(h & 3u)) + (int)(h >> 5 & 255u)) + land_sin(x * (5 + (int)(h >> 2 & 7u)) + (int)(h >> 5 & 255u) * 3) / 2) * (5 + (int)(h >> 13 & 3u) * 2)) >> 7;
    hh = hh + 7 < 3 ? 3 : hh + 7; return hh > 15 ? 15 : hh;              /* (its kind with a whole range of hills) */
}
static int land_top(int x) { return HOR - land_hill(x); }
/* behind the hills, the Andes: a range of steep peaks with snow on the high ones (Theo: the plants in their habitat, at night) */
static int peak(int x)
{
    static const u8 PX[16] = {0, 7, 13, 22, 31, 36, 42, 50, 59, 67, 74, 85, 93, 98, 107, 120}, PH[16] = {21, 29, 23, 31, 45, 37, 41, 27, 19, 27, 23, 37, 50, 43, 33, 22};
    int k = 0; while (k < 14 && x >= PX[k + 1]) k++;
    return PH[k] + (PH[k + 1] - PH[k]) * (x - PX[k]) / (PX[k + 1] - PX[k]) + (int)(mix_((u32)x * 73u + 5u) % 3u) - 1;
}
static int sky_top(int x) { int a = land_top(x), b = HOR - peak(x); return a < b ? a : b; }
static void andes(int dim)
{
    int faint = INK_G | D30, snow = INK_G | (dim ? dim : D45);
    for (int x = 0; x < SW; x++) {
        int h = peak(x), y0 = HOR - h, up = peak(x < SW - 2 ? x + 2 : SW - 1) >= peak(x > 1 ? x - 2 : 0), low = land_top(x), cap = h > 30 ? (h - 30) / 2 + 1 + (int)(mix_((u32)(x >> 1) * 31u) % 4u) : 0;
        for (int y = y0; y < low; y++) {
            int d = y - y0; dot(x, y, 0);
            if (d < cap) { if (up || ((x ^ y) & 1)) dot(x, y, d ? up ? snow : faint : snow); }      /* snow, bright on the side the moon is */
            else if (!d) dot(x, y, INK_G | D45);
            else if (!up && !(x & 1) && (y & 3) == (x & 2)) dot(x, y, INK_G | D30);                     /* the far side in shade */
        }
    }
}
static void land_disc(int cx, int cy, int r, int c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r && (unsigned)(cx + x) < SW && cy + y < sky_top(cx + x)) dot(cx + x, cy + y, c); }
/* sky: 0..1, how far the moon is across. stars: how many. day: a sun, no stars. dim: added to every ink (a failed install) */
static void land_back(float sky, int stars, int day, int top, int dim, int tw)
{
    u32 s = LAND_SEED; int mx = 8 + (int)(sky * 103.f), my = top + 24 - (int)(18.f * trn(sky * .5f)), g = INK_G | dim, d = INK_G | D45;
    for (int i = 0; i < 25 && !day; i++) {
        s = s * 1103515245u + 12345u; int x = 2 + (int)((s >> 8) % 116u), y = top + 2 + (int)((s >> 20) % (u32)(HOR - top - 14));
        if (i < stars && y < sky_top(x) - 1 && (x - mx) * (x - mx) + (y - my) * (y - my) > 81) dot(x, y, s >> 30 && ((s >> 23 ^ (u32)tw) & 7u) ? g : d);
    }
    /* the Southern Cross, as it stands over the Andes: its four stars are the four players, large while they play */
    if (!day && stars > 5) for (int p = 0; p < PLAYERS; p++) {
        static const u8 CX_[PLAYERS] = {31, 28, 22, 37}, CY_[PLAYERS] = {4, 20, 13, 10}; int x = CX_[p], y = top + CY_[p]; if ((x - mx) * (x - mx) + (y - my) * (y - my) <= 100) continue;
        dot(x, y, g); if (run && pl[p].on && top) { dot(x - 1, y, g); dot(x + 1, y, g); dot(x, y - 1, g); dot(x, y + 1, g); }
    }
    if (day) { land_disc(mx, my, 4, g); land_disc(mx, my, 3, 0); for (int i = 0; i < 8; i++) { int x = mx + 7 * land_sin(i * 32 + 64) / 127, y = my + 7 * land_sin(i * 32) / 127; if (y >= top && x >= 0 && x < SW && y < sky_top(x)) dot(x, y, g); } }
    else { land_disc(mx, my, 5, g); land_disc(mx + 3, my - 2, 4, 0); }
    andes(dim);
    for (int x = 0; x < SW; x++) {
        int y0 = land_top(x), l = x ? land_top(x - 1) : y0, r = x < SW - 1 ? land_top(x + 1) : y0, e = l > r ? l : r;
        for (int y = y0; y < e && y < HOR; y++) dot(x, y, d);
        dot(x, y0, d); for (int y = y0 + 1 + ((x ^ y0) & 1); y < HOR; y += 2) dot(x, y, d);
        dot(x, HOR, g); for (int y = HOR + 2; y < 109 + (top ? 0 : 11); y++) if ((x * 7 + y * 13) % 29 == 0) dot(x, y, d);      /* the soil */
    }
}
/* a plant from the side: as wide as its sound is full, its spines as long as it is bright, a club when it is roundest. grow: 0..1 */
/* a crested plant from the side, after Theo's photographs: a ribbed trunk that flares into fans at different heights, each with a scalloped
 * rim and its ribs spreading up from the trunk. frond_: one fan, from (ox, oy), aimed at t turns, half as wide as sp */
static void frond_(float ox, float oy, float t, float sp, float len, int fingers, int varie, int dim)
{
    int g = INK_G | dim, d = INK_G | (dim ? dim : D60), m = fingers * 10; float px = 0.f, py = 0.f;
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k <= m; k++) {
        float q = (float)k / 10.f, c = trn((q - (float)(int)q) * .5f), u = (float)k / (float)m * 2.f - 1.f, a = t + sp * u + 1.f, e = len * (.72f + .28f * root(1.f - u * u * .96f)) - (c < .45f ? 1.2f : 0.f), x = trn(a), y = -cosn(a);
        if (!pass) { ray(ox, oy, x, y, e, 0); ray(ox + .5f, oy, x, y, e, 0); ray(ox, oy + .5f, x, y, e, 0); continue; }
        if (k % 10 == 0 && k && k < m) ray(ox + x * len * .4f, oy + y * len * .4f, x, y, e - len * .4f - 1.f, d);
        if (varie && k % 10 == 5) for (float f = len * .5f; f < e - 2.f; f += 1.f) dot(rnd0(ox + x * f), rnd0(oy + y * f), d);
        x = ox + x * e; y = oy + y * e; if (k) { float n = root((x - px) * (x - px) + (y - py) * (y - py)); if (n > .1f) ray(px, py, (x - px) / n, (y - py) / n, n, g); } else ray(ox, oy, x - ox > 0.f ? trn(a) : trn(a), -cosn(a), e, g);
        if (k == m) ray(ox, oy, trn(a), -cosn(a), e, g);
        px = x; py = y;
    }
}
static void crest_(int cx, int base, int h, int w, const plant_t *p, const look_t *l, int dim)
{
    u32 k = mix_((u32)p->h[0].dom[1] * 31u + p->h[1].dom[2] + 7u); int v = l->kind & VARIE, s = k & 1 ? 1 : -1; float H = (float)h, ox = (float)cx, oy = (float)base - H * .36f, r = (float)(k >> 8 & 255u) / 255.f;
    frond_(ox + (float)s * 1.f, oy, (float)s * (.145f + .02f * r), .078f, H * .5f, 6, v, dim);
    frond_(ox - (float)s * 1.f, oy + H * .05f, (float)-s * (.16f + .02f * r), .07f, H * .44f, 5, 0, dim);
    frond_(ox, oy, (float)s * (.012f - .03f * r), .085f, H * .64f, 6, v && s > 0, dim);
    int hw = w / 2 + 1, top = (int)oy - 3;                                 /* the trunk, in front of where they join */
    for (int y = top; y <= base; y++) {
        int f = y < top + 5 ? (top + 5 - y) / 2 : 0, q = hw + f; rect(cx - q, y, 2 * q + 1, 1, 0);
        if (y > top + 1) { dot(cx - q, y, INK_G | dim); dot(cx + q, y, INK_G | dim); }
        for (int x = -q + 2; x <= q - 2; x += hw > 4 ? 3 : 2) dot(cx + x, y, INK_G | (dim ? dim : D60));
    }
    for (int x = -hw; x <= hw; x++) dot(cx + x, base + ((x < 0 ? -x : x) < hw - 1 ? 1 : 0), INK_G | dim);
    int L = sunken(p) ? 0 : 1 + spines(p, l, 0); for (int y = base - 3; y > top + 5; y -= 6) for (int e = -1; e <= 1; e += 2) for (int x = 1; x <= L; x++) dot(cx + e * (hw + x), y - x / 2, INK_G | dim);
}
/* a monstrose plant from the side: fat segments stacked on one another, two at the top */
static void blob_(float cx, float cy, float rx, float ry, int g)
{
    for (int y = -(int)ry - 1; y <= (int)ry + 1; y++) for (int x = -(int)rx - 1; x <= (int)rx + 1; x++) { float u = (float)x / rx, v = (float)y / ry; if (u * u + v * v < 1.f) dot(rnd0(cx) + x, rnd0(cy) + y, 0); }
    for (int k = 0; k < 40; k++) dot(rnd0(cx) + rnd0(rx * cosn((float)k / 40.f)), rnd0(cy) + rnd0(ry * trn((float)k / 40.f)), g);
}
static void stack_(int cx, int base, int h, float hw, const plant_t *p, const look_t *l, int L, int dim)
{
    u32 k = mix_((u32)p->h[0].dom[1] * 31u + p->h[1].dom[2] + 7u); int g = INK_G | dim, d = INK_G | (dim ? dim : D60), s = k & 1 ? 1 : -1; float r = hw + 1.2f, x = (float)cx;
    float len_[4] = {.36f, .3f, .27f, .24f}, up = 0.f;                    /* a long one, then shorter, the last two side by side */
    for (int i = 0; i < 4; i++) {
        float ry = (float)h * len_[i] * .56f, at = (float)base - up - ry + 1.f, bx = x, br = r;
        if (i == 1) bx += (float)s * 1.2f; if (i == 2) { bx += (float)s * r * .95f; br *= .85f; } if (i == 3) { bx -= (float)s * r * .9f; br *= .85f; at += ry * .7f; }
        if (!i) at += ry * .35f;
        blob_(bx, at, br, ry, g);
        if (!i) { int f = rnd0(br * .75f); rect(cx - rnd0(br) - 1, base + 1, 2 * rnd0(br) + 3, rnd0(ry * .35f) + 2, 0); for (int q = -f; q <= f; q++) dot(cx + q, base + 1, g); at -= ry * .35f; }      /* (it stands in the soil) */
        for (int y = -(int)(ry * .7f) + (i ? 0 : 2); y <= (int)(ry * .7f); y++) { dot(rnd0(bx - br * .35f), rnd0(at) + y, d); dot(rnd0(bx + br * .4f), rnd0(at) + y, d); if ((l->kind & VARIE) && i & 1) dot(rnd0(bx), rnd0(at) + y, d); }
        for (int e = -1; e <= 1; e += 2) for (int m = -1; m <= 1; m += 2) { if ((i == 2 && e == -s) || (i == 3 && e == s)) continue; for (int q = 1; q <= L + 1 && L; q++) dot(rnd0(bx + (float)e * (br * .85f + (float)q)), rnd0(at + (float)m * ry * .4f) - q / 2, g); }
        if (i > 1 && L) for (int q = 1; q <= L; q++) dot(rnd0(bx), rnd0(at - ry) - q, g);
        up += i < 2 ? ry * 1.72f : 0.f;
    }
}
/* one stem: as wide as its sound is full, its spines as long as it is bright. It leans, more towards the top. back: one behind, plainer */
static void stem_(int cx, int base, int h, float w, float lean, const plant_t *p, const look_t *l, int back, int dim)
{
    int club = l->sound[S_BODY] > 110, g = INK_G | (dim ? dim : back ? D75 : 0), d = INK_G | (dim ? dim : back ? D45 : D60), top = base - h, n = l->ribs, L = sunken(p) ? 0 : 1 + spines(p, l, 0); float hw = w * .5f, prev = 0.f;
    if (h < 4) return;
#define AT(y) ((float)cx + lean * (float)(base - (y)) * (float)(base - (y)) / (float)(h * h))
    for (int y = top; y <= base; y++) {
        float q = (float)(y - top) / (hw * 1.5f), k, xm; if (q > 1.f) q = 1.f; k = hw * root(1.f - (1.f - q) * (1.f - q)); xm = AT(y);
        if (club) { float u = ((float)(y - top) / (float)h - .3f) * 2.f; u = u < 0.f ? 0.f : u > 1.f ? 1.f : u; k *= 1.f - .12f * u; }
        int x0 = rnd0(xm - k), x1 = rnd0(xm + k), e = rnd0(xm + prev); dot(x0 - 1, y, 0); dot(x1 + 1, y, 0);              /* (a dark edge, to stand clear of what is behind) */
        for (int x = x0; x <= x1; x++) dot(x, y, x == x0 || x == x1 || y == top || (y < top + 5 && (x > e || x < rnd0(xm - prev))) ? g : (l->kind & VARIE) && x > rnd0(xm) && ((x ^ y) & 1) ? d : 0);
        for (int r = -3; r <= 3; r++) { float t = .03f + ((float)r + .5f) / (float)n; if (t > -.21f && t < .21f && y > top + 1) dot(rnd0(xm + trn(t) * (k - .5f)), y, d); }
        prev = k;
    }
    for (int x = -(int)hw; x <= (int)hw; x++) dot(cx + x, base + ((x < 0 ? -x : x) < (int)hw - 1 ? 1 : 0), g);
    for (int y = base - 5, m = 0, s = L > 2 ? 9 : 6; y > top + 3; y -= s, m++) {
        if (!back) for (int r = -3; r <= 3; r++) { float t = .03f + (float)r / (float)n; int v = y - (r & 1) * 3; if (t > -.2f && t < .2f && v > top + 3) dot(rnd0(AT(v) + trn(t) * (hw - .3f)), v, g); }
        for (int e = -1; e <= 1 && L; e += 2) {
            int v = y - (e > 0 ? s / 2 : 0), x = rnd0(AT(v)) + e * rnd0(hw), len_ = back ? 1 : L == 3 ? 5 : L; if (v < top + 4) continue;
            for (int k = 1; k <= len_; k++) dot(x + e * k, v - k / 3, g);
            if (len_ > 2) dot(x + e, v + 1, g);
        }
    }
    if (L && !back) for (int e = -1; e <= 1; e++) for (int k = 1; k <= L; k++) dot(rnd0(AT(top)) + e * (k + 1) / 2 + e, top - k, g);
#undef AT
}
/* a plant from the side, after Theo's garden: a clump, its stems of different heights and leaning. stems: it gets more as it ages */
static void column(int cx, int base, int hh, const plant_t *p, float grow, int stems, int dim)
{
    look_t l; express(p, &l); int h = (int)((float)hh * grow + .5f); float w = (5.f + (float)lim(l.sound[S_BODY], 0, 125) * 6.f / 125.f) * (size_of(&l) * .5f + .55f);
    if (h < 4) return;
    u32 k = mix_((u32)p->h[0].dom[0] * 31u + p->h[1].dom[1] + 3u); int s = k & 1 ? 1 : -1; float a = (float)(k >> 8 & 255u) / 255.f;
    for (int x = 1; x < rnd0(w); x += 2) dot(cx + rnd0(w * .5f) + x, base + 1, INK_G | D45);                                /* its shade on the soil */
    if (l.kind & CREST) { crest_(cx, base, h, rnd0(w), p, &l, dim); return; }
    if (l.kind & MONST) { stack_(cx, base, h, w * .5f, p, &l, sunken(p) ? 0 : 1 + spines(p, &l, 0), dim); return; }
    if (stems > 2) stem_(cx - s * rnd0(w * .8f), base - 1, h * (50 + (int)(a * 12.f)) / 100, w * .8f, (float)-s * 3.f, p, &l, 1, dim);
    if (stems > 1) stem_(cx + s * rnd0(w * .75f), base - 2, h * (72 + (int)(a * 12.f)) / 100, w * .85f, (float)s * 2.5f, p, &l, 1, dim);
    stem_(cx, base, h, w, (float)s * (a * 3.f - 1.f), p, &l, 0, dim);
}
static void flower(int x, int y, float o)
{
    if (o <= 0.f) return;
    float l = o > 1.f ? 6.f : 6.f * o; for (int q = 0; q < 12; q++) ray((float)x, (float)y, trn((float)q / 12.f), cosn((float)q / 12.f), q & 1 ? l : l * .7f, INK_W);
    rect(x - 1, y - 1, 3, 3, INK_M);
}
