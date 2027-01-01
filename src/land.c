/* The landscape: the night scene of the power-on mock-up Theo approved (2026-12-26) and asked to have back (2026-12-27), dot for dot:
 * its hills, stars, moon and soil, and plants in plain outline. What moves says something: the moon, or by day the sun, crosses once in
 * sixteen bars, the moon a phase further each time (Theo, 2026-12-28), stars come out when nothing plays, and a flower is open on each plant that plays,
 * but for the crested ones, which rarely flower (Theo). */
static const u8 RIDGE[SW] = {16,18,19,20,21,23,24,24,25,26,27,27,27,27,27,27,27,27,26,25,25,24,23,23,23,23,23,23,23,23,22,22,21,20,19,19,18,17,16,15,13,12,11,11,10,11,12,13,15,16,17,18,19,20,21,21,22,23,23,24,24,24,24,24,24,24,24,24,25,26,26,27,27,27,27,27,27,26,26,25,24,24,23,21,20,19,18,16,15,15,15,15,14,14,14,14,14,14,14,15,15,16,16,17,17,18,18,18,18,18,19,20,21,22,23,24,25,26,27,27};      /* the hills, dots above the ground */
static const i8 SOIL[SW] = {0,0,0,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,1,0,0,0,0,-1,-1,-1,-1,-1,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-1,-1,-1,-1,-1,-1,0,0,0,0,1,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,1,1,1,0,0,0,0,0,-1,-1,-1,-1,-1,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-1,-1,-1,-1,-1,0,0,0,0,0,1,1,1,1};      /* the ground's own rise and fall */
static int ground(int top) { return top ? top + 72 : 70; }               /* a page with a header and a foot, or the whole screen */
/* the moon lies on its back, as over the Andes, where these cacti are from: a bowl that fills from below and empties the same way, each phase the same
 * on its left and right (Theo, 2026-12-29: leaning, at this size, it looked wrong). How far down the light starts, a column each from the middle out:
 * thin, half, fat; 3 full, 4..6 the three back again, 7 new: dim */
static const i8 MOON[3][7] = {{4,4,4,3,3,1,-2}, {2,2,2,1,1,0,-1}, {-3,-3,-3,-2,-2,-1,0}};
static int moon_at(int x, int y, int ph) { return ph == 3 || ph == 7 || y >= MOON[ph < 4 ? ph : 6 - ph][x < 0 ? -x : x]; }
/* ph: the moon's phase, 0..7. sky: 0..1, how far the moon is across. stars: how many of 30. day: a sun, no stars. dim: added to every ink (a failed install) */
static void land_back(float sky, int stars, int day, int top, int dim, int tw, int ph)
{
    int g = INK_G | dim, d = INK_G | D45, gy = ground(top), y0 = gy - 72, end = top ? 109 : SW, mx = (int)(8.f + sky * 96.f + .5f), my = y0 + 30 - rnd0(trn(sky * .5f) * 18.f);
    for (int k = 0; k < stars && !day; k++) { int x = (k * 73 + 11) % SW, y = y0 + 3 + (k * 37 + k * k * 5) % 40; if (y >= top) dot(x, y, k % 3 && (k * 13 + tw) % 11 ? d : g); }
    for (int y = -6; y <= 6; y++) for (int x = -6; x <= 6; x++) if (x * x + y * y <= 42 && (day || moon_at(x, y, ph)) && my + y >= top) dot(mx + x, my + y, day ? INK_S : ph == 7 ? d : g);
    for (int x = 0; x < SW; x++) {
        int r = gy - RIDGE[x], h = gy + SOIL[x];
        for (int y = r; y < h; y++) dot(x, y, y == r ? g : !(x & 1) && !(y & 1) ? d : 0);
        dot(x, h, g); for (int y = h + 1; y < end; y++) dot(x, y, (x * 7 + y * 13) % 29 ? 0 : d);
    }
}
/* a crested plant, traced from one of Theo's own: its outline and the lines between its ribs, in 60ths of its height. Drawn at any size,
 * either way round */
static const u8 CR_OUT[] = {27,60, 19,57, 12,52, 6,48, 2,44, 1,39, 2,34, 0,28, 1,23, 3,18, 7,16, 9,13, 8,10, 10,5, 15,3, 20,1, 27,0, 34,0, 39,2, 46,4, 51,8, 52,13, 55,19, 56,23, 57,27, 56,31, 55,35, 51,36, 47,35, 43,33, 39,31, 35,32, 32,34, 31,38, 34,38, 37,40, 39,44, 44,46, 49,48, 54,49, 58,52, 57,56, 50,59, 41,60};
static const u8 CR_RIB[] = {9, 30,57, 24,49, 22,40, 22,34, 25,27, 31,21, 38,14, 43,9, 44,4, 7, 26,56, 19,46, 17,37, 19,27, 20,17, 19,9, 18,2, 5, 16,36, 15,27, 14,19, 11,11, 9,7, 5, 24,52, 16,43, 9,33, 4,24, 2,19, 4, 22,55, 14,47, 7,41, 1,36, 4, 20,26, 26,19, 29,10, 28,0, 5, 23,31, 30,25, 39,19, 47,13, 52,11, 5, 26,36, 31,29, 39,24, 47,21, 55,20, 4, 34,31, 41,27, 47,27, 57,28, 3, 24,14, 24,7, 24,1, 3, 33,17, 35,9, 34,0, 3, 34,58, 33,49, 33,38, 3, 38,58, 40,51, 43,45, 3, 45,58, 50,54, 54,49, 0};
static void curve_(const u8 *p, int n, int shut, float ox, float oy, float sx, float sy, int c)      /* a smooth line through its points (Catmull-Rom) */
{
    for (int i = 0; i < (shut ? n : n - 1); i++) {
        int a = shut ? (i + n - 1) % n : i ? i - 1 : 0, b = i, e = (i + 1) % n, f = shut ? (i + 2) % n : i + 2 < n ? i + 2 : n - 1;
        for (int k = 0; k < 14; k++) {
            float t = (float)k / 14.f, u = t * t, w = u * t, A = -.5f * w + u - .5f * t, B = 1.5f * w - 2.5f * u + 1.f, C = -1.5f * w + 2.f * u + .5f * t, D = .5f * w - .5f * u;
            dot(rnd0(ox + sx * (A * p[2 * a] + B * p[2 * b] + C * p[2 * e] + D * p[2 * f])), rnd0(oy + sy * (A * p[2 * a + 1] + B * p[2 * b + 1] + C * p[2 * e + 1] + D * p[2 * f + 1])), c);
        }
    }
}
static int stem_ = INK_NO;                                               /* the ink of the plant being drawn */
static void crest_(int cx, int base, int h, const look_t *l, int L, u32 seed, int dim)
{
    int g = stem_ | dim, d = stem_ | (dim ? dim : D60), n = (int)sizeof CR_OUT / 2; float s = (float)h / 60.f, sx = seed & 1 ? s : -s, ox = (float)cx - sx * 29.f, oy = (float)(base - h);
    for (int y = 0; y <= h; y++) for (int x = -h; x <= h; x++) {                                       /* what is inside hides what is behind */
        float px = ((float)x + .5f + 29.f * sx) / sx, py = ((float)y + .5f) / s; int in = 0;
        for (int i = 0, j = n - 1; i < n; j = i++) { float yi = CR_OUT[2 * i + 1], yj = CR_OUT[2 * j + 1], xi = CR_OUT[2 * i], xj = CR_OUT[2 * j]; if ((yi > py) != (yj > py) && px < (xj - xi) * (py - yi) / (yj - yi) + xi) in ^= 1; }
        if (in) dot(cx + x, base - h + y, (l->kind & VARIE) && px > 30.f && ((x ^ y) & 1) ? stem_ | D45 : !((x * 7 + y * 4 + 700) % 27) && h > 24 ? g : 0);
    }
    for (const u8 *p = CR_RIB; *p; p += 1 + 2 * *p) curve_(p + 1, *p, 0, ox, oy, sx, s, d);
    curve_(CR_OUT, n, 1, ox, oy, sx, s, g);
    for (const u8 *p = CR_RIB; *p; p += 1 + 2 * *p) {                                                  /* the rim dips where a line meets it, and a spine stands on each side */
        const u8 *e = p + 1 + 2 * (*p - 1); int x = rnd0(ox + sx * e[0]), y = rnd0(oy + s * e[1]); dot(x, y, 0); dot(x, y + (e[1] < 30 ? 1 : 0), g);
        float vx = sx * ((float)e[0] - 28.f), vy = s * ((float)e[1] - 34.f), m = root(vx * vx + vy * vy); if (L && m > 1.f && e[1] < 42) ray((float)x + vx / m * 1.5f + 1.f, (float)y + vy / m * 1.5f, vx / m, vy / m, (float)L * .7f, g);
    }
}
static float side_(float dy, float hw, int h, int club)
{
    float q = dy / (hw * (club ? 1.5f : 1.2f)), k; if (q > 1.f) q = 1.f; k = 1.f - q; k = root(1.f - k * k * (.7f + .3f * k));
    if (club) { float u = (dy / (float)h - .24f) / .46f; u = u < 0.f ? 0.f : u > 1.f ? 1.f : u; k *= 1.f - .13f * u * u * (3.f - 2.f * u); }
    return k;
}
/* monstrose: still a column, but its growth has lost the pattern (Theo: not globes on top of each other). Down each side go knobs of any length, each
 * bulging out to a notch, never the same left and right; the ribs stop, start again and slip sideways; the areoles fall anywhere */
static void monst_(int cx, int base, int h, float hw, const look_t *l, int spiny, u32 z, int dim)
{
    int top = base - h, g = stem_ | dim, d = stem_ | (dim ? dim : D60); i8 in[2][128]; if (h > 120) h = 120;
    for (int e = 0; e < 2; e++) for (int i = 0, q = e; i <= h; q++) {                     /* e: left, right */
        u32 r = mix_(z + (u32)(q * 7 + e * 101)); int len = 5 + (int)(r % 8); float out = -.3f + .8f * (float)((r >> 8) % 4);
        for (int j = 0; j < len && i <= h; j++, i++) {
            float k = hw * side_((float)i, hw, h, 0) + ((float)i < hw * .9f ? 0.f : j == 0 ? -1.4f : j == 1 || j == len - 1 ? out * .4f - .3f : out);
            int v = rnd0(k < 1.f ? 1.f : k), was = i ? in[e][i - 1] : v; if ((float)i > hw * .9f) v = lim(v, was - 2, was + 1);          /* rounded, not cut square */
            in[e][i] = (i8)v;
        }
    }
    for (int i = 0; i <= h; i++) {
        int x0 = cx - in[0][i], x1 = cx + in[1][i], p0 = i ? cx - in[0][i - 1] : cx, p1 = i ? cx + in[1][i - 1] : cx;
        for (int x = x0; x <= x1; x++) dot(x, top + i, x == x0 || x == x1 || !i || x < p0 || x > p1 ? g : (l->kind & VARIE) && x > cx && ((x ^ i) & 1) ? d : 0);
        for (int x = p0; x < x0; x++) dot(x, top + i, g);                                 /* the notch, closed */
        for (int x = p1; x > x1; x--) dot(x, top + i, g);
    }
    int n = hw < 5.f ? 1 : hw < 8.f ? 2 : 3;
    for (int k = 0; k < n; k++) {
        int x = cx + rnd0(((float)k - (float)(n - 1) * .5f) * hw * 1.9f / (float)(n + 1));
        for (int i = 3 + (int)(mix_(z + (u32)k * 53u) % 5), q = 0; i < h; q++) {
            u32 r = mix_(z + (u32)(k * 977 + q * 31)); int len = 6 + (int)(r % 11), to = x + ((r >> 8) & 1 ? 1 : -1) * (1 + (int)((r >> 9) & 1)), c_ = cx + rnd0(((float)k - (float)(n - 1) * .5f) * hw * 1.9f / (float)(n + 1));
            for (int j = 0; j < len && i < h; j++, i++) if (x > cx - in[0][i] + 1 && x < cx + in[1][i] - 1) dot(x, top + i, d);
            if (i < h - 2 && x > cx - in[0][i] + 2 && x < cx + in[1][i] - 2) dot(x + ((r >> 10) & 1 ? 2 : -2), top + i - (int)(r >> 12) % 4, g);          /* an areole where it broke */
            i += (int)(r >> 16) % 4; if (to > c_ + 2 || to < c_ - 2) to = c_; x = to;
        }
    }
    if (spiny) for (int e = 0; e < 2; e++) for (int i = 6 + 3 * e, q = 0; i < h - 1; q++) {
        u32 r = mix_(z + (u32)(q * 19 + e * 401 + 7)); int s_ = e ? 1 : -1, x = cx + s_ * in[e][i], m = spiny > 1 ? 3 : 2;
        for (int j = 1; j <= m; j++) dot(x + s_ * j, top + i - ((r & 1) ? j - 1 : 0), g);
        dot(x + s_ * 2, top + i + 2, g); if (r & 2) dot(x + s_, top + i - 2, g);
        i += 7 + (int)(r >> 4) % 8;
    }
}
/* a plant from the side: as wide as its sound is full, its spines those of its species. grow: 0..1 */
static void stem_of(int cx, int base, int hh, int w, const plant_t *p, float grow, int dim)
{
    look_t l; express(p, &l); int h = (int)((float)hh * grow + .5f), n = l.ribs, sp = l.sound[S_INDEX] < 45 ? 0 : l.sound[S_INDEX] < 115 ? 1 : 2;
    int brush = sp == 2 && l.sound[S_FB] > 72, club = l.sound[S_BODY] > 110, st = club ? 8 : 9;
    int top = base - h, g = stem_ | dim, d = stem_ | (dim ? dim : D60); float hw = (float)w * .5f, prev = 0.f;
    if (h < 3) return;
    if (l.kind & CREST) { crest_(cx, base, h, &l, sunken(p) ? 0 : 1 + spines(p, &l, 0), mix_((u32)p->h[0].dom[1] * 31u + p->h[1].dom[2] + 7u), dim); return; }
    if (l.kind & MONST) { monst_(cx, base, h, hw, &l, sunken(p) ? 0 : 1 + (sp == 2), mix_((u32)p->h[0].dom[1] * 31u + p->h[1].dom[2] + 7u), dim); return; }
#define SIDE(y) (hw * side_((float)((y) - top), hw, h, club))
    for (int y = top; y <= base; y++) {
        float k = SIDE(y); int x0 = rnd0((float)cx - k), x1 = rnd0((float)cx + k), e = rnd0(prev);
        for (int x = x0; x <= x1; x++) dot(x, y, x == x0 || x == x1 || y == top || (y < top + 5 && (x > cx + e || x < cx - e)) ? g : (l.kind & VARIE) && x > cx && ((x ^ y) & 1) ? d : 0);
        for (int r = -5; r < 6; r++) { float t = .0255f + ((float)r + .5f) / (float)n; if (t > -.226f && t < .226f && y > top + 1) dot(rnd0((float)cx + trn(t + 1.f) * (k - .5f)), y, d); }
        prev = k;
    }
    for (int y = base - 3; y > top + 3; y -= st) for (int r = -5; r < 6; r++) {
        float t = .0255f + (float)r / (float)n; if (t < -.2387f || t > .2387f) continue;
        float k = SIDE(y); int x = rnd0((float)cx + trn(t + 1.f) * (k - .3f)), v = y - (r & 1) * (st >> 1); if (v < top + 3) continue;
        dot(x, v, g);
    }
    /* in outline, an open cluster at each areole, its spines at different angles (Theo): bridgesii's leads with one long one, peruvianus' are
     * a star, the rest have short ones, and pure scopulicola's are sunk. Dot by dot: rays this short only clot */
    static const i8 BR[] = {1,0, 2,-1, 3,-1, 4,-2, 5,-2, 1,-2, 2,-3, 2,1, 3,2, 1,3}, PE[] = {1,0, 2,0, 3,0, 4,0, 1,-2, 2,-3, 3,-4, 1,2, 2,3, 3,4}, SH[] = {1,0, 2,-1, 2,1};
    const i8 *sh = sp < 2 ? SH : brush ? PE : BR; int ns = sh == SH ? 3 : 10;
    for (int e = -1; e <= 1 && !sunken(p); e += 2) for (int y = base - (e > 0 ? 4 : 8); y > top + 4; y -= 9) for (int q = 0; q < ns; q++) dot(cx + e * (rnd0(SIDE(y)) + sh[2 * q]), y + sh[2 * q + 1], g);
#undef SIDE
}
/* grafted: the scion on its rootstock, a stouter stem cut flat, with the join between them */
static void column(int cx, int base, int hh, int w, const plant_t *p, float grow, int dim)
{
    if (!(p->h[0].crest & GRAFTED)) { stem_of(cx, base, hh, w, p, grow, dim); return; }
    const int h = (int)((float)hh * grow + .5f), st = h * 2 / 5, top = base - st, k = w / 2 + 3, g = stem_ | dim, d = stem_ | (dim ? dim : D60); if (h < 3) return;
    for (int y = top; y <= base; y++) for (int x = cx - k; x <= cx + k; x++) { const int e = x == cx - k || x == cx + k || y == top; if (y == top && (x == cx - k || x == cx + k)) continue; dot(x, y, e ? g : (x - cx + 60) % 4 == 0 ? d : 0); }
    for (int y = base - 4; y > top + 2; y -= 8) for (int e = -1; e <= 1; e += 2) { dot(cx + e * (k + 1), y, g); dot(cx + e * (k + 2), y - 1, g); }
    stem_of(cx, top - 2, hh - hh * 2 / 5, w - 2 < 5 ? 5 : w - 2, p, grow, dim); rect(cx - k + 2, top - 1, 2 * k - 3, 1, INK_W | dim);      /* the join */
}
/* a flower, after Theo's own on the night he was pollinating them: as wide as the plant or wider, white, pointed petals round a green throat
 * with yellow stamens, at the end of a hairy tube. (x0, y0): the areole it comes from; turn: how far round its petals are; side: -1 or 1 if it
 * faces that way, so it looks narrower, 0 if it faces us */
static void flower(int x0, int y0, int x, int y, float o, float turn, int side)
{
    if (o <= 0.f) return;
    if (o > 1.f) o = 1.f;
    float dx = (float)(x - x0), dy = (float)(y - y0), m = root(dx * dx + dy * dy), R = 2.f + 7.5f * o; if (m < 1.f) m = 1.f;
    for (int e = -1; e <= 1; e++) ray((float)x0 + (float)e * dy / m, (float)y0 - (float)e * dx / m, dx / m, dy / m, m, e ? INK_L : INK_L | D45);
    for (int q = 1; q < (int)m; q += 2) { int e = q & 2 ? 2 : -2; dot(rnd0((float)x0 + dx * (float)q / m + (float)e * dy / m), rnd0((float)y0 + dy * (float)q / m - (float)e * dx / m), INK_L | D60); }
    for (int j = -11; j <= 11; j++) for (int i = -11; i <= 11; i++) {
        float fx = (float)i * (side ? 1.3f : 1.f), fy = (float)j * 1.12f, d2 = fx * fx + fy * fy, best = -99.f, cr = 0.f; if (d2 > R * R) continue;
        for (int q = 0; q < 11; q++) { float ux = cosn((float)q / 11.f + turn), uy = trn((float)q / 11.f + turn), a = fx * ux + fy * uy; if (a > best) { best = a; cr = fx * uy - fy * ux; } }
        if (cr < 0.f) cr = -cr;
        float w = (R - best) * .62f; if (w > 2.4f) w = 2.4f;                /* a petal: as wide as its place, then to a point */
        if (cr > w) { if (d2 < R * R * .5f) dot(x + i, y + j, INK_W | D45); continue; }
        dot(x + i, y + j, cr > best * .245f && best > 3.f ? INK_W | D45 : INK_W);
    }
    x += side;
    if (o > .5f) { rect(x - 2, y - 2, 5, 4, INK_L | D45); rect(x - 1, y - 2, 3, 1, 0); dot(x - 2, y, INK_M); dot(x, y, INK_M); dot(x + 2, y, INK_M); rect(x - 1, y + 1, 3, 1, INK_M); dot(x + 1, y + 2, INK_M); }
}
/* by day a flower is shut (Theo, with his own in front of him): a long scaly stalk, woolly where it leaves the plant, leaning out and up to a pointed
 * bud with a reddish tip, green scales running up into it. steep: 0 leans out, 1 nearly upright; n: how long */
static void closed(int x0, int y0, int side, int n, float steep, float o)
{
    int room = side > 0 ? 117 - x0 : x0 - 2; float ux = .9f - .45f * steep, uy, x = (float)x0, y = (float)y0;
    n = (int)((float)n * o + .5f); if (n < 3) return;
    if (ux * (float)n > (float)room) ux = (float)room / (float)n;
    uy = root(1.f - ux * ux) * .72f;
    for (int pass = 0; pass < 2; pass++) { x = (float)x0; y = (float)y0; for (int q = 0; q <= n; q++) {
        float t = (float)q / (float)n, k = t < .45f ? 1.f + t * .7f : t < .62f ? 1.3f + (t - .45f) * 6.f : 2.4f * (1.f - t) / .38f; int X_ = rnd0(x), h = rnd0(k);
        if (!pass) rect(X_ - 1, rnd0(y) - h - 1, 3, 2 * h + 3, 0);          /* clear of what is behind */
        else {
            for (int j = -h; j <= h; j++) { int edge = j == -h || j == h, tip = t > .6f; dot(X_, rnd0(y) + j, tip ? t < .74f && ((q + j) & 1) ? INK_L : edge || q == n ? INK_X : INK_X | D60 : edge ? INK_L : (q + j) & 1 ? INK_L | D60 : INK_L); }
            if (t < .5f && q % 3 == 1) dot(X_, rnd0(y) + (q & 1 ? h + 1 : -h - 1), INK_L | D60);
        }
        x += ux * (float)side; y -= uy * (.55f + .8f * t);
    } }
}
/* a bud: hairy and green on a short tube, leaning out and up, with a white tip once it is nearly ready */
static void bud(int x0, int y0, int side, float o)
{
    int n = (int)(o * 7.f + .5f); if (n < 1) return;
    for (int q = 0; q < n; q++) {
        int x = x0 + side * (1 + q * 2 / 3), y = y0 - q, w = q > 1 && q < 6 ? 1 : 0;
        rect(x - w, y, 1 + 2 * w, 1, q == 6 ? INK_W : INK_L); if (q > 1 && q < 4) dot(x, y, INK_L | D45); if (q == 4 || q == 5) rect(x - (q == 4 ? 0 : w), y, q == 4 ? 1 : 3, 1, INK_W);
    }
}
