/* Achuma's side of the travelling phrase (travel.c): the chosen player's plant, out; a phrase in, onto OWN. Part of achuma.c's unit, after ui.c.
 * Out: its notes as they sound, without the REST after them; a crested plant's lowest of each three; a monstrose one's beats in the order they grew. In: at most nine beats, each note where a plant can
 * hold it, by octaves. The key and scale are changed only if the phrase doesn't fit those there are and Achuma has its own. It is a plant of yours like any made on OWN: OCT+ keeps it. */
#include "travel.c"
static int iabs_(int v) { return v < 0 ? -v : v; }
static int tp_give(trip_t *t)
{
    const int slot = pl[who].next ? pl[who].next - 1 : pl[who].slot; look_t l; if (!pl[who].on) { told("NOTHING PLAYS"); return 0; }
    ready(who, slot, &l); int beats = l.ribs, n = 0; u32 m = notes_(); const int ring = (int)((.05f + (float)(l.sound[S_DECAY] * l.sound[S_DECAY]) * 3.0e-5f) * rate / spb + .5f);
    for (int r = 0; r < l.ribs; r++) { int k = 0; for (int a = 0; a < AREOLES; a++) k += (l.step[r][a] & 0x30) != 0; if (n + k > TP_NOTES) { beats = r; break; } n += k; }      /* (nine full beats are more than a phrase holds) */
    t->len = (u8)(beats * AREOLES); t->root = (u8)key; t->lo = (u8)(m & 127u); t->hi = (u8)(m >> 7 & 31u);
    for (int s = 0; s < t->len; s++) { const int v_ = l.step[s >> 2][s & 3], sp = v_ >> 4 & 3; if (!sp) continue; int to = s + 1; while (to < t->len && !(l.step[to >> 2][to & 3] & 0x30)) to++; t->e[t->n++] = (tnote_t){(u8)s, (u8)pitch((v_ & 15) - 4, 1 + l.sound[S_OCT] + pl[who].oct), (u8)lim(ring, 1, to - s), (u8)(40 * sp)}; }
    told(beats < l.ribs ? "SENT 8 BEATS" : "PHRASE SENT"); return 1;
}
static int tp_have(const trip_t *t)
{
    if (sv_ask > 0.f || sc_st) return TP_BUSY;
    int from = 0, fits = 1; if (t->e[0].at >= RIBS * AREOLES) from = t->e[0].at & ~3;      /* (silent for nine beats: from where it begins) */
    const u32 its = (u32)t->lo | (u32)t->hi << 7; keepu(); memset(S.own, 0, sizeof S.own);
    for (int i = 0; i < t->n; i++) fits &= (int)(notes_() >> ((t->e[i].n - key + 120) % 12) & 1u);
    if (!fits && !t->beat) { int in = 1; for (int i = 0; i < t->n; i++) in &= (int)(its >> ((t->e[i].n - t->root + 120) % 12) & 1u); for (int k = 0; in && k < USER_; k++) if (SC[ORDER[k]].notes == its) { key = t->root; scale = ORDER[k]; if (fam_ && SC[scale].fam != fam_) fam_ = 0; break; } }
    const u32 m = notes_(); int n = 0; for (int i = 0; i < 12; i++) n += (int)(m >> i & 1u); const int lo = n < 4 ? -n : -4, hi = n < 5 && 3 * n < 12 ? 3 * n - 1 : 11, up = 1 + F[S.obody].sound[S_OCT] + pl[who].oct, len_ = t->len - from;
    S.obeats = (u8)lim((len_ + 3) >> 2, RIB_MIN, RIBS);
    for (int i = 0; i < t->n; i++) {
        const tnote_t q = t->e[i]; const int at = q.at - from; if (at >= RIBS * AREOLES) break; int best = 1 << 20, d = 0;
        for (int k = lo; k <= hi; k++) { const int p = pitch(k, up); int off = iabs_(p - q.n) % 12; if (off > 6) off = 12 - off; const int x = off * 1000 + iabs_(p - q.n); if (x < best) { best = x; d = k; } }      /* its own note first, then the nearest octave of it */
        const u8 v_ = (u8)((q.vel > 100 ? 3 : q.vel > 53 ? 2 : 1) << 4 | (d + 4)); for (int s = at; s < S.obeats * AREOLES; s += len_ < 16 ? (len_ + 3) & ~3 : 999) S.own[s >> 2][s & 3] = v_;      /* (the highest of a chord comes last; shorter than a plant can be: round again) */
    }
    own_at = 0; put(); page_to(PG_OWN); told(len_ > RIBS * AREOLES ? "FIRST 9 BEATS" : "PHRASE TAKEN"); return TP_OK;
}
