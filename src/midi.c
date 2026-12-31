/* MIDI, all of it in the sound's own time. Part of achuma.c's unit; the host gives AC_SEND(status, a, b) and calls clock_in, start_in, stop_in, note_in.
 *   In:  a clock is always followed, with Start, Continue and Stop. A note sets the key, if KEYS says so.
 *   Out: a player's notes, on its own channel, if OUT says so (or to crow: crow.c); the clock with Start and Stop, if CLOCK says so and none is being followed. */
enum { O_FM1, O_BOTH, O_MIDI, O_CROW, O_JF, O_WS, HELD_N = 24, CLK_N = 24 };
static u8 out_[PLAYERS], chan_[PLAYERS] = {0, 1, 2, 3}, clk_out, key_in, key_ch;                 /* the settings; a channel from 0; key_ch: the one heard, 0 all */
static u32 seen_in, seen_out;                                            /* the last message each way but a clock's, for MONITOR */
static struct { u8 on, p, ch, nt, dev; int left; } hd[HELD_N];                               /* the notes out and not yet let go */
static u8 as_out[PLAYERS], as_ch[PLAYERS]; static int was_run, sent_;                    /* as the sound has them; the clock's pulses out in this 16th */
static u32 ct_[CLK_N]; static int cn_, pulse_, due_; static volatile int ext_;          /* a clock in: its pulses' times, how many, the place in the 16th; ext_: samples until it counts as gone */

static u8 dev_[PLAYERS], as_dev[PLAYERS], to_;                          /* a player's notes to one device on the hub, 1-4, or to all, 0 (host.c's ports); to_: what goes out now, a bit a port, 0 all: AC_SEND reads it */
static void out3(int dev, int st, int a, int b) { seen_out = (u32)st | (u32)a << 8 | (u32)b << 16; to_ = (u8)(dev ? 1 << (dev - 1) : 0); AC_SEND(st, a, b); to_ = 0; }
static void let_(int i) { hd[i].on = 0; to_ = (u8)(hd[i].dev ? 1 << (hd[i].dev - 1) : 0); AC_SEND(0x80 | hd[i].ch, hd[i].nt, 0); to_ = 0; }
static void let_player(int p) { for (int i = 0; i < 6; i++) if (jf_[i].on && jf_[i].p == p) jf_let(i); for (int i = 0; i < HELD_N; i++) if (hd[i].on && hd[i].p == p) let_(i); }
static void send_note(int p, int nt, int vel, float secs)
{
    if (uses_crow(as_out[p])) { crow_note(p, as_out[p], as_ch[p], nt, vel, secs); return; }
    int at = 0, ch = as_ch[p], left = (int)(secs * rate), most = (int)(spb * 4.f); if (vel < 1) return;
    if (left > most) left = most; if (left < (int)(rate * .03f)) left = (int)(rate * .03f);
    for (int i = 0; i < HELD_N; i++) if (hd[i].on && hd[i].ch == ch && hd[i].nt == nt && hd[i].dev == as_dev[p]) let_(i);          /* the same note again: let go first */
    for (int i = 0; i < HELD_N; i++) { if (!hd[i].on) { at = i; break; } if (hd[i].left < hd[at].left) at = i; }
    if (hd[at].on) let_(at);
    hd[at].on = 1; hd[at].p = (u8)p; hd[at].ch = (u8)ch; hd[at].nt = (u8)nt; hd[at].left = left; hd[at].dev = as_dev[p]; out3(as_dev[p], 0x90 | ch, nt, vel > 127 ? 127 : vel);
}
/* crow's input as the clock: a pulse is a sixteenth, however far apart; the tempo is what lies between two */
static int by_crow(void) { return crow_here && was_crow && (as_in[0] == IN_CLOCK || as_in[1] == IN_CLOCK); }
static u8 edge_was; static int edge_t;
static void crow_edges(int n)
{
    if (edge_t < 1 << 28) edge_t += n;
    if (edge_ == edge_was) return;
    edge_was = edge_; if (!by_crow()) return;
    if ((float)edge_t > rate * .03f && (float)edge_t < rate * 2.f) spb = (float)edge_t;
    edge_t = 0; if (run) due_ = 1;
}
static void midi_block(int n)                                            /* at the start of each block: what has been turned, what has rung out, start and stop */
{
    for (int p = 0; p < PLAYERS; p++) if (as_out[p] != out_[p] || as_ch[p] != chan_[p] || as_dev[p] != dev_[p]) { let_player(p); as_out[p] = out_[p]; as_ch[p] = chan_[p]; as_dev[p] = dev_[p]; }
    for (int i = 0; i < HELD_N; i++) if (hd[i].on && (!run || (hd[i].left -= n) <= 0)) let_(i);
    if (ext_ && (ext_ -= n) < 0) ext_ = 0;
    { u32 w = cw_clk ? 1u : 0u; for (int p = 0; p < PLAYERS; p++) w |= as_out[p] == O_CROW ? 1u : as_out[p] == O_JF ? 2u : as_out[p] == O_WS ? 4u : 0u; crow_block(n, w); }
    crow_edges(n);
    if (run != was_run) { was_run = run; if (clk_out && !ext_) AC_SEND(run ? 0xFA : 0xFC, 0, 0); sent_ = 6; }
}
static void pulses_out(float gone)                                       /* the clock out: six a 16th, this far into it */
{
    while (sent_ < 6 && (float)sent_ * spb <= gone * 6.f) { sent_++; if (clk_out && !ext_) AC_SEND(0xF8, 0, 0); }
}
/* a clock's pulse, at a time in a count of `per` a second (it may wrap). The tempo is measured over a beat, and let be while it hardly moves: the echo's time follows it */
EXPORT(clock_in) void clock_in(u32 t, float per)
{
    if (cn_ && (float)(t - ct_[(cn_ - 1) % CLK_N]) > per * .3f) cn_ = 0;
    ct_[cn_ % CLK_N] = t; cn_++; if (cn_ >= 1 << 20) cn_ -= CLK_N * 1000;
    if (cn_ > 6) { int k = cn_ < CLK_N ? cn_ - 1 : CLK_N - 1; float s = (float)(t - ct_[(cn_ - 1 - k) % CLK_N]) * 6.f * rate / (per * (float)k), d = s - spb; if (s > rate * .04f && s < rate * .55f && (d > spb * .004f || d < spb * -.004f)) spb = s; }
    ext_ = (int)(rate * .5f);
    if (run && pulse_ == 0) due_ = 1;
    pulse_ = pulse_ == 5 ? 0 : pulse_ + 1;
}
static int cut_;                                                        /* where in a 16th a Stop came: Continue goes on from there, or it would be out of step from then on */
EXPORT(start_in) void start_in(int again) { ext_ = (int)(rate * .5f); pulse_ = again ? cut_ : 0; cut_ = due_ = 0; if (!again) { step = 0; off_ = 0; } left_ = 0.f; run = 1; }        /* the first pulse after a Start is the first beat */
EXPORT(stop_in) void stop_in(void) { if (run) cut_ = pulse_; run = due_ = 0; }
EXPORT(song_at) void song_at(int n) { step = (u32)n; off_ = 0; cut_ = pulse_ = 0; }                                    /* Song Position: that many 16ths from the top */
EXPORT(note_in) void note_in(int n) { if (key_in) key = n % 12; }
EXPORT(heard) void heard(int st, int a, int b)                           /* anything that comes in but a clock: MONITOR shows it; a note may set the key */
{
    seen_in = (u32)st | (u32)a << 8 | (u32)b << 16;
    if ((st & 0xF0) == 0x90 && b && (!key_ch || (st & 15) == key_ch - 1)) note_in(a);
}
