/* MIDI, all of it in the sound's own time. Part of achuma.c's unit; the host gives AC_SEND(status, a, b) and calls clock_in, start_in, stop_in, note_in.
 *   In:  a clock is always followed, with Start, Continue and Stop. A note sets the key, if KEYS says so.
 *   Out: a player's notes, on its own channel, if OUT says so; the clock with Start and Stop, if CLOCK says so and none is being followed. */
enum { O_FM1, O_BOTH, O_MIDI, HELD_N = 24, CLK_N = 24 };
static u8 out_[PLAYERS], chan_[PLAYERS] = {0, 1, 2, 3}, clk_out, key_in;                 /* the settings; a channel from 0 */
static struct { u8 on, p, ch, nt; int left; } hd[HELD_N];                               /* the notes out and not yet let go */
static u8 as_out[PLAYERS], as_ch[PLAYERS]; static int was_run, sent_;                    /* as the sound has them; the clock's pulses out in this 16th */
static u32 ct_[CLK_N]; static int cn_, pulse_, due_; static volatile int ext_;          /* a clock in: its pulses' times, how many, the place in the 16th; ext_: samples until it counts as gone */

static void let_(int i) { hd[i].on = 0; AC_SEND(0x80 | hd[i].ch, hd[i].nt, 0); }
static void let_player(int p) { for (int i = 0; i < HELD_N; i++) if (hd[i].on && hd[i].p == p) let_(i); }
static void send_note(int p, int nt, int vel, float secs)
{
    int at = 0, ch = as_ch[p], left = (int)(secs * rate), most = (int)(spb * 4.f); if (vel < 1) return;
    if (left > most) left = most; if (left < (int)(rate * .03f)) left = (int)(rate * .03f);
    for (int i = 0; i < HELD_N; i++) if (hd[i].on && hd[i].ch == ch && hd[i].nt == nt) let_(i);          /* the same note again: let go first */
    for (int i = 0; i < HELD_N; i++) { if (!hd[i].on) { at = i; break; } if (hd[i].left < hd[at].left) at = i; }
    if (hd[at].on) let_(at);
    hd[at].on = 1; hd[at].p = (u8)p; hd[at].ch = (u8)ch; hd[at].nt = (u8)nt; hd[at].left = left; AC_SEND(0x90 | ch, nt, vel > 127 ? 127 : vel);
}
static void midi_block(int n)                                            /* at the start of each block: what has been turned, what has rung out, start and stop */
{
    for (int p = 0; p < PLAYERS; p++) if (as_out[p] != out_[p] || as_ch[p] != chan_[p]) { let_player(p); as_out[p] = out_[p]; as_ch[p] = chan_[p]; }
    for (int i = 0; i < HELD_N; i++) if (hd[i].on && (!run || (hd[i].left -= n) <= 0)) let_(i);
    if (ext_ && (ext_ -= n) < 0) ext_ = 0;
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
EXPORT(start_in) void start_in(int again) { ext_ = (int)(rate * .5f); pulse_ = due_ = 0; if (!again) step = 0; left_ = 0.f; run = 1; }        /* the first pulse after it is the first beat */
EXPORT(stop_in) void stop_in(void) { run = due_ = 0; }
EXPORT(note_in) void note_in(int n) { if (key_in) key = n % 12; }
