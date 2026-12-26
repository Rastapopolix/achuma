/* The landscape. Its hills, stars and moon are Tessera's LANDSCAPE, number for number (firmware/src/ui_land.c, by way of Carpincho's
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
static void land_disc(int cx, int cy, int r, int c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r && (unsigned)(cx + x) < SW && cy + y < land_top(cx + x)) dot(cx + x, cy + y, c); }
/* sky: 0..1, how far the moon is across. stars: how many. day: a sun, no stars. dim: added to every ink (a failed install) */
static void land_back(float sky, int stars, int day, int top, int dim, int tw)
{
    u32 s = LAND_SEED; int mx = 8 + (int)(sky * 103.f), my = top + 24 - (int)(18.f * trn(sky * .5f)), g = INK_G | dim, d = INK_G | D45;
    for (int i = 0; i < 25 && !day; i++) {
        s = s * 1103515245u + 12345u; int x = 2 + (int)((s >> 8) % 116u), y = top + 2 + (int)((s >> 20) % (u32)(HOR - top - 14));
        if (i < stars && (x - mx) * (x - mx) + (y - my) * (y - my) > 81) dot(x, y, s >> 30 && ((s >> 23 ^ (u32)tw) & 7u) ? g : d);
    }
    if (day) { land_disc(mx, my, 4, g); land_disc(mx, my, 3, 0); for (int i = 0; i < 8; i++) { int x = mx + 7 * land_sin(i * 32 + 64) / 127, y = my + 7 * land_sin(i * 32) / 127; if (y >= top && x >= 0 && x < SW && y < land_top(x)) dot(x, y, g); } }
    else { land_disc(mx, my, 5, g); land_disc(mx + 3, my - 2, 4, 0); }
    for (int x = 0; x < SW; x++) {
        int y0 = land_top(x), l = x ? land_top(x - 1) : y0, r = x < SW - 1 ? land_top(x + 1) : y0, e = l > r ? l : r;
        for (int y = y0; y < e && y < HOR; y++) dot(x, y, d);
        dot(x, y0, d); for (int y = y0 + 1 + ((x ^ y0) & 1); y < HOR; y += 2) dot(x, y, d);
        dot(x, HOR, g); for (int y = HOR + 2; y < 109 + (top ? 0 : 11); y++) if ((x * 7 + y * 13) % 29 == 0) dot(x, y, d);      /* the soil */
    }
}
/* a plant from the side: as wide as its sound is full, its spines as long as it is bright, a club when it is roundest. grow: 0..1 */
/* a crested plant from the side: a short stalk, and a fan of ribs with a lobed rim */
static void fan_(int cx, int base, int h, const look_t *l, int L, int dim)
{
    int g = INK_G | dim, d = INK_G | D60, m = l->ribs + 5; float r0 = (float)h * .57f; if (r0 > 16.f) r0 = 16.f;
    int cy = base - h + (int)r0;                                       /* (stand() gives it half a column's height: the fan sits on the ground) */ float px = 0.f, py = 0.f;
    for (int y = cy; y <= base; y++) { rect(cx - 3, y, 7, 1, 0); dot(cx - 3, y, g); dot(cx + 3, y, g); if (y & 1) dot(cx, y, d); }
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k <= m * 12; k++) {
        float q = (float)k / 12.f, t = -.31f + .62f * (float)k / (float)(m * 12), c = trn((q - (float)(int)q) * .5f), e = r0 * (.84f + .16f * root(c < 0.f ? 0.f : c)), x = trn(t), y = -cosn(t);
        if (!pass) { ray((float)cx, (float)cy, x, y, e, 0); ray((float)cx + .5f, (float)cy, x, y, e, 0); continue; }
        if (k % 12 == 0 && k && k < m * 12) ray((float)cx + x * r0 * .22f, (float)cy + y * r0 * .22f, x, y, e - r0 * .22f, d);
        if ((l->kind & VARIE) && t > 0.f && k % 3 == 1) ray((float)cx + x * 5.f, (float)cy + y * 5.f, x, y, e - 6.f, d);
        if (k % 24 == 6) ray((float)cx + x * e, (float)cy + y * e, x, y, (float)(L > 3 ? 3 : L), g);
        x = (float)cx + x * e; y = (float)cy + y * e; if (k) ray(px, py, x - px, y - py, 1.f, g);
        px = x; py = y;
    }
}
static void column(int cx, int base, int hh, const plant_t *p, float grow, int dim)
{
    look_t l; express(p, &l); int body = lim(l.sound[S_BODY], 0, 125), w = 6 + body * 10 / 125, club = body > 110, h = (int)((float)hh * grow + .5f), g = INK_G | dim, d = INK_G | D60, top = base - h, L = sunken(p) ? 0 : 2 + 2 * (l.sound[S_INDEX] < 45 ? 0 : l.sound[S_INDEX] < 115 ? 1 : 2); w = rnd0((float)w * size_of(&l) * 1.08f);
    if (h < 4) return;
    if (l.kind & CREST) { fan_(cx, base, h, &l, L, dim); return; }
    float hw = (float)w * .5f, prev = 0.f; int monst = l.kind & MONST;
    for (int y = top; y <= base; y++) {
        float q = (float)(y - top) / (hw * (club ? 1.5f : 1.2f)), k; if (q > 1.f) q = 1.f; k = hw * root(1.f - (1.f - q) * (1.f - q));
        if (club) { float u = ((float)(y - top) / (float)h - .24f) * 2.2f; u = u < 0.f ? 0.f : u > 1.f ? 1.f : u; k *= 1.f - .13f * u * u * (3.f - 2.f * u); }
        if (monst) k += 1.6f * trn((float)(y - top) * .083f + .2f) * (y > top + 2 ? 1.f : 0.f);                     /* lumps */
        int x0 = rnd0((float)cx - k), x1 = rnd0((float)cx + k), e = rnd0((float)cx + prev);
        for (int x = x0; x <= x1; x++) dot(x, y, x == x0 || x == x1 || y == top || (y < top + 6 && (x > e || x < 2 * cx - e)) ? g : (l.kind & VARIE) && x > cx && ((x ^ y) & 1) ? d : 0);
        for (int r = -3; r <= 3; r++) { float t = .03f + ((float)r + .5f) / (float)l.ribs; if (t > -.22f && t < .22f && y > top + 1) dot(rnd0((float)cx + trn(t) * (k - .5f)), y, d); }
        prev = k;
    }
    for (int y = base - 3, n = 0; y > top + 4; y -= L > 4 ? 7 : 5, n++) for (int r = -3; r <= 3; r++) {
        float t = .03f + (float)r / (float)l.ribs; if (t < -.24f || t > .24f) continue;
        int v = y - (r & 1) * 2, x = rnd0((float)cx + trn(t) * (hw - .3f)), sd = t < 0.f ? -1 : 1; if (v < top + 4) continue;
        dot(x, v, g); if ((t < -.12f || t > .12f)) for (int k = 1; k <= L; k++) dot(x + sd * k, v - k / 2, g);
    }
}
static void flower(int x, int y, float o)
{
    if (o <= 0.f) return;
    float l = o > 1.f ? 6.f : 6.f * o; for (int q = 0; q < 12; q++) ray((float)x, (float)y, trn((float)q / 12.f), cosn((float)q / 12.f), q & 1 ? l : l * .7f, INK_W);
    rect(x - 1, y - 1, 3, 3, INK_M);
}
