/* MIDI, all of it in the sound's own time. Part of strofa.c's unit. The host gives ST_SEND(status, a, b), and calls clock_in, start_in, stop_in and midi_in from the
 * sound's interrupt. After Achuma's.
 *   In:  a clock is always followed, with Start, Continue and Stop. Notes play the part you are on, or the part whose channel they come on, and are kept as the keys' are.
 *   Out: what a part plays, the song's, the answers' and yours, on its own channel, if PLAYS says so; the clock with Start and Stop, if CLOCK says so and none is followed. */
enum { O_FM1, O_BOTH, O_MIDI, O_CROW, O_JF, O_WS, KIN_OFF = 0, KIN_HERE, KIN_CHAN, KINS, OUT_N = 40, CLK_N = 24, IN_N = 64, SRC_KEYS = -1, SRC_USB = 0, SRC_TRS = 9 };      /* a source from 1 to 4: a device on the hub */
static struct { u8 out[PARTS], chan[PARTS], dev[PARTS], clk, kin, kch; } mi_ = {{0, 0, 0, 0, 0}, {9, 0, 1, 2, 3}, {0, 0, 0, 0, 0}, 0, KIN_HERE, 0};      /* the settings: they are the FM-1's, not a song's. kch: the channel heard, 0 all */
static u8 as_out[PARTS], as_ch[PARTS], as_dev[PARTS], to_; static int src_ = SRC_KEYS, usb_host;      /* as the sound has them; to_: the ports what goes out now is for, a bit each, 0 all */
static struct { u8 on, p, ch, n, dev, live, key, gen; int left; } mo_n[OUT_N];                 /* the notes out and not yet let go; key: which key of yours it was */
static int was_run, again_; static float pulse_left;
static u32 ct_[CLK_N]; static int cn_, pulse_, due_; static volatile int ext_; static float hold_;      /* a clock in: its pulses' times, how many, the place in the 16th; ext_: samples until it counts as gone; hold_: swing */
static struct { float t; u8 n, vel, p; } mi_q[IN_N]; static volatile u32 mi_w, mi_r; static volatile int mi_went;      /* what was played by MIDI, for the screen's loop to keep */
/* The drums, a lane each: on the part's channel with General MIDI's note, or on a channel and a note of their own, for a drum machine whose tracks have one each. As Rinse's and Soft Wax's */
enum { LN_KICK, LN_SNARE, LN_RIM, LN_CLAP, LN_TOM, LN_HAT, LN_OPEN, LN_CRASH, LN_PERC, LANES, LS_GM = 0, LS_EACH, LS_RYTM, LS_OWN, LSETS };
static struct { u8 ch[LANES], note[LANES]; } ln_ = {{0}, {128, 128, 128, 128, 128, 128, 128, 128, 128}};      /* a channel from 1, 0 the part's; 128: the note it has in General MIDI */
static const u8 LANE_K[LANES] = {36, 38, 37, 39, 45, 42, 46, 49, 0}; static const char *const LANE_S[LANES] = {"KICK", "SNAR", "RIM", "CLAP", "TOM", "HAT", "OPEN", "CRSH", "PERC"}, *const LSET_N[LSETS] = {"GM", "1-9", "RYTM", "OWN"};
static const u8 LSET[LS_OWN][2][LANES] = {{{0}, {128, 128, 128, 128, 128, 128, 128, 128, 128}}, {{1, 2, 3, 4, 5, 6, 7, 8, 9}, {60, 60, 60, 60, 60, 60, 60, 60, 60}}, {{1, 2, 3, 4, 6, 9, 10, 11, 12}, {36, 36, 36, 36, 36, 36, 36, 36, 36}}};      /* (36 plays a Rytm's track as it is) */
static int lane_of(int n) { for (int i = 0; i < LN_PERC; i++) if (LANE_K[i] == n) return i; return LN_PERC; }
static int lane_set(void) { for (int k = 0; k < LS_OWN; k++) { int is = 1; for (int i = 0; i < LANES; i++) is &= ln_.ch[i] == LSET[k][0][i] && ln_.note[i] == LSET[k][1][i]; if (is) return k; } return LS_OWN; }
static void lanes_as(int k) { for (int i = 0; i < LANES; i++) { ln_.ch[i] = LSET[k][0][i]; ln_.note[i] = LSET[k][1][i]; } }
EXPORT(drum_lane) int drum_lane(int i, int what, int x) { u8 *q = what ? &ln_.note[lim(i, 0, LANES - 1)] : &ln_.ch[lim(i, 0, LANES - 1)]; if (x >= 0) *q = (u8)lim(x, 0, what ? 128 : 16); return *q; }      /* for the page and the tests: 0 its channel, 1 its note; x below 0 only asks */
static int src_fd(int src) { return src == SRC_TRS ? FD_TRS : src; }
/* where a part's channel can go: MIDI's sixteen; crow's pairs and triggers, the drums' four triggers (0) or one; a voice of JF's or W/'s, 0 any (the drums: a voice a drum) */
static int chan_top(int p, int o) { return p == DRUMS && o == O_CROW ? 4 : CH_TOP[o]; }
static const char *chan_name(int p)
{
    static const char *const C[8] = {"1+2", "3+4", "1+2E", "3+4E", "1T", "2T", "3T", "4T"}; static char b[4]; const int o = mi_.out[p], c = mi_.chan[p];
    if (o == O_FM1) return "-"; if (o == O_CROW) return p == DRUMS ? c ? C[3 + c] : "1-4" : C[c & 7]; if (o > O_CROW) { if (!c) return "ANY"; num(b, c); return b; } num(b, c + 1); return b;
}
static int by_crow(void) { return crow_here && was_crow && (as_in[0] == IN_CLOCK || as_in[1] == IN_CLOCK); }      /* crow's input is the clock: a pulse is a sixteenth, however far apart */
static u8 edge_was; static int edge_t;
static void crow_edges(int n)
{
    if (edge_t < 1 << 28) edge_t += n;
    if (edge_ == edge_was) return;
    edge_was = edge_; if (!by_crow()) return;
    if ((float)edge_t > rate * .03f && (float)edge_t < rate * 2.f) spb = (float)edge_t;
    edge_t = 0; ext_ = (int)(rate * 2.2f); if (run) { due_ = 1; hold_ = steps_ & 1 ? spb * (float)g.swing * .01f : 0.f; }
}

static void send_(int dev, int st, int a, int b) { mon_midi(&mon_mout, (u32)st, (u32)a, (u32)b); to_ = (u8)(dev ? 1 << (dev - 1) : 0); ST_SEND(st, a, b); to_ = 0; }
static void let_(int i) { mo_n[i].on = 0; send_(mo_n[i].dev, 0x80 | mo_n[i].ch, mo_n[i].n, 0); }
static void let_part(int p) { for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && (p < 0 || mo_n[i].p == p)) let_(i); }
static int thru(int p) { return src_ == SRC_KEYS || src_ == SRC_TRS || (usb_host && src_ > 0 && as_dev[p] && as_dev[p] != src_); }      /* what came by USB does not go back where it came from */
/* A note of a part's, on its way to be heard: sent, if the part plays by MIDI. 1: and not to sound here */
static int out_note(int p, int n, int key, int vel, float secs, int live)
{
    if (as_out[p] == O_FM1) return 0;
    if (uses_crow(as_out[p])) {                              /* crow's, and never here */
        const int o = as_out[p], k = live && p == DRUMS ? as_drum(n) : n, d = k == 36 ? 0 : k >= 37 && k <= 39 ? 1 : k == 42 || k == 46 ? 2 : 3; int c = as_ch[p];
        if (p == DRUMS) c = o == O_CROW ? CR_TRIG + (c ? c - 1 : d) : c ? c : d + 1;
        if (secs == 0.f) secs = .08f; jf_last = -1; crow_note(p, o, c, k, vel, secs < 0.f ? .3f : secs); if (jf_last >= 0 && live && p != DRUMS) jf_[jf_last].key = key; return 1;
    }
    if (live && !thru(p)) return as_out[p] == O_MIDI; int ch = as_ch[p], at = 0, k = p == DRUMS && live ? as_drum(n) : n; const int dev = as_dev[p]; if (p == DRUMS) { const int l = lane_of(k); if (ln_.ch[l]) ch = ln_.ch[l] - 1; if (ln_.note[l] < 128) k = ln_.note[l]; }
    int gone = -1; if (tying) for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && mo_n[i].p == p && !mo_n[i].live && tie_old(mo_n[i].gen)) { if (mo_n[i].n == k && mo_n[i].ch == ch && mo_n[i].dev == dev) { mo_n[i].left = (int)(secs * rate); mo_n[i].gen = tie_gen; return as_out[p] == O_MIDI; } if (gone < 0 && !tie_has(mo_n[i].n)) gone = i; }      /* TIED (tie.c) */
    for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && mo_n[i].ch == ch && mo_n[i].n == k && mo_n[i].dev == dev) let_(i);                 /* the same note again: let go first */
    if (p == BASS || p == LEAD) for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && mo_n[i].p == p && !mo_n[i].live && !live) let_(i);      /* one line */
    for (int i = 0; i < OUT_N; i++) { if (!mo_n[i].on) { at = i; break; } if (!mo_n[i].live && (mo_n[at].live || mo_n[i].left < mo_n[at].left)) at = i; }
    if (mo_n[at].on) let_(at);
    mo_n[at].on = 1; mo_n[at].gen = tying ? tie_gen : 0; mo_n[at].p = (u8)p; mo_n[at].ch = (u8)ch; mo_n[at].n = (u8)k; mo_n[at].dev = (u8)dev; mo_n[at].live = (u8)(live && p != DRUMS); mo_n[at].key = (u8)key; mo_n[at].left = lim(secs < 0.f ? 0 : (int)(secs * rate), (int)(rate * .04f), 1 << 28);
    send_(dev, 0x90 | ch, k, lim(vel, 1, 127)); if (gone >= 0 && gone != at && mo_n[gone].on) let_(gone);      /* (the new one first) */
    return as_out[p] == O_MIDI;
}
static void tie_off(void) { for (int i = 0; i < VOICES; i++) v[i].gen = 0; for (int i = 0; i < II_V; i++) jf_[i].gen = 0; for (int i = 0; i < OUT_N; i++) mo_n[i].gen = 0; }      /* nothing that sounds now is tied to: another sound, octave, tuning or key */
static void out_up(int n) { for (int i = 0; i < II_V; i++) if (jf_[i].on && jf_[i].key == n) jf_let(i); for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && mo_n[i].live && mo_n[i].key == n) let_(i); }
#include "gear_cc.c"
static void mv_turned(int n); static void mv_block(int n); static void mv_heard(int cc, int src);
static void midi_block(int n)                                /* at the start of each block: what has been turned, what has rung out, start and stop */
{
    mv_turned(n); for (int p = 0; p < PARTS; p++) if (as_out[p] != mi_.out[p] || as_ch[p] != mi_.chan[p] || as_dev[p] != mi_.dev[p] || as_gear[p] != gc_gear[p]) { gc_take(p); as_gear[p] = gc_gear[p]; if (as_out[p] == mi_.out[p] && as_ch[p] == mi_.chan[p] && as_dev[p] == mi_.dev[p]) continue; let_part(p); ii_hush(p); as_out[p] = mi_.out[p]; as_ch[p] = mi_.chan[p]; as_dev[p] = mi_.dev[p]; }
    for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && !mo_n[i].live && (mo_n[i].left -= n) <= 0) let_(i);
    for (int p = 0; p < PARTS; p++) if (as_how[p] != ii_how[p]) { ii_hush(p); as_how[p] = ii_how[p]; }
    if (!run && was_run) ii_hush(-1);
    { u32 w = cw_clk || cw_mv ? 1u : 0u; for (int p = 0; p < PARTS; p++) w |= as_out[p] == O_CROW ? 1u : as_out[p] == O_JF ? 2u : as_out[p] == O_WS ? as_how[p] & 2 ? 12u : 4u : 0u; crow_block(n, w); } gc_block(n); mv_block(n); crow_edges(n);
    if (ext_ && (ext_ -= n) <= 0) { ext_ = 0; due_ = 0; left_ = 0.f; }
    const int on_ = run && !count_; if (on_ != was_run || (again_ && on_)) { if (mi_.clk && !ext_) { if (was_run) send_(0, 0xFC, 0, 0); if (on_) send_(0, 0xFA, 0, 0); } if (!run) for (int i = 0; i < OUT_N; i++) if (mo_n[i].on && !mo_n[i].live) mo_n[i].left = lim(mo_n[i].left, 0, ended ? 1 << 28 : 1); was_run = on_; pulse_left = 0.f; }
    again_ = 0;
}
static void began_out(void) { if (was_run) return; if (mi_.clk && !ext_) send_(0, 0xFA, 0, 0); was_run = 1; pulse_left = 0.f; }      /* the count-in is over */
static void pulses_out(int m) { if (!run || count_ || !mi_.clk || ext_) return; while (pulse_left <= 0.f) { ST_SEND(0xF8, 0, 0); pulse_left += spb * (1.f / 6.f); } pulse_left -= (float)m; }      /* even, whatever the swing */
/* a clock's pulse, at a time in a count of `per` a second (it may wrap). The tempo is measured over a beat, and let be while it hardly moves: the echo's time follows it */
EXPORT(clock_in) void clock_in(u32 t, float per)
{
    if (by_crow()) return;
    if (cn_ && (float)(t - ct_[(cn_ - 1) % CLK_N]) > per * .3f) { cn_ = 0; if (!run) pulse_ = 0; }
    ct_[cn_ % CLK_N] = t; cn_++; if (cn_ >= 1 << 20) cn_ -= CLK_N * 1000;
    if (cn_ > 6) { int k = cn_ < CLK_N ? cn_ - 1 : CLK_N - 1; float s = (float)(t - ct_[(cn_ - 1 - k) % CLK_N]) * 6.f * rate / (per * (float)k), d = s - spb; if (s > rate * .04f && s < rate * .55f && (d > spb * .004f || d < spb * -.004f)) spb = s; }
    ext_ = (int)(rate * .5f); if (run && pulse_ == 0) { due_ = 1; hold_ = steps_ & 1 ? spb * (float)g.swing * .01f : 0.f; } pulse_ = pulse_ == 5 ? 0 : pulse_ + 1;
}
static void start_(int whole, int from);
static int cut16_;                                             /* where in a 16th a Stop came: Continue goes on from there, or it would be out of step from then on */
EXPORT(start_in) void start_in(int again) { mon_midi(&mon_min, again ? 0xFB : 0xFA, 0, 0); ext_ = (int)(rate * .5f); pulse_ = again ? cut16_ : 0; cut16_ = 0; count_ = 0; if (again) run = 1; else { start_(song_, 0); mi_went = 1; } due_ = 0; }      /* the first pulse after it is the first beat. Plays what PLAY last played: the section, or the song */
EXPORT(stop_in) void stop_in(void) { mon_midi(&mon_min, 0xFC, 0, 0); if (run) { cut16_ = pulse_; for (int i = 0; i < VOICES; i++) if (v[i].left > 0.f) v[i].left = 1.f; run = count_ = 0; mi_went = 1; } due_ = 0; }
static int gm_(int n)                                        /* a drum as a drum machine sends it, as the key that plays it here */
{
    static const u8 K[25] = {60, 60, 61, 62, 63, 62, 67, 64, 67, 64, 67, 65, 67, 67, 70, 67, 70, 70, 70, 63, 64, 70, 64, 70, 64};      /* from 35 */
    return n >= 35 && n < 60 ? K[n - 35] : n;
}
/* any message but a clock's: a note plays a part at once, and waits in mi_q to be kept with the time it was played */
EXPORT(midi_in) void midi_in(int st, int a, int b, int src)
{
    const int ch = st & 15, on = (st & 0xF0) == 0x90 && b, off = (st & 0xF0) == 0x80 || ((st & 0xF0) == 0x90 && !b); int p = g.part; mon_midi(&mon_min, (u32)st, (u32)a, (u32)b);
    if ((st & 0xF0) == 0xB0) { mv_heard(a, src); fd_heard(src_fd(src), a, b); }
    if ((st & 0xF0) == 0xB0 && (a == 120 || a == 123)) { for (int i = 0; i < VOICES; i++) if (v[i].on && v[i].live == 2) v[i].left = 0.f; return; }
    if ((!on && !off) || mi_.kin == KIN_OFF || a > 127) return;
    if (mi_.kin == KIN_CHAN) { for (p = 0; p < PARTS && (mi_.chan[p] != ch || uses_crow(mi_.out[p])); p++) {} if (p == PARTS) return; } else if (mi_.kch && ch != mi_.kch - 1) return;
    const int n = midi_plays(p, p == DRUMS ? gm_(a) : a, on); if (n < 0) return; src_ = src;
    if (on) note(p, n, b, -1.f, 2); else { for (int i = 0; i < VOICES; i++) if (v[i].on && v[i].live == 2 && v[i].left < 0.f && v[i].n == n) v[i].left = 0.f; out_up(n); }
    src_ = SRC_KEYS; if (mi_w - mi_r < IN_N) { const u32 i = mi_w % IN_N; mi_q[i].t = now_(); mi_q[i].n = (u8)n; mi_q[i].vel = (u8)(on ? b : 0); mi_q[i].p = (u8)p; ST_FENCE(); mi_w++; }
}
static void taken(int n, int vel, float t); static void let_go(int n, float t);
static void midi_keep(void)                                  /* the screen's loop: what came in is kept as if from the keys */
{
    if (mi_went) { mi_went = 0; hush(); } if (key_want) { const int k = key_want - 1; key_want = 0; g.key = (u8)k; g.own_key |= 1; bake(); }
    while (mi_r != mi_w) { const u32 i = mi_r % IN_N; const int p = mi_q[i].p; if (p != g.part && mi_q[i].vel) g.part = (u8)p, caps = 0; if (mi_q[i].vel) taken(mi_q[i].n, mi_q[i].vel, mi_q[i].t); else let_go(mi_q[i].n, mi_q[i].t); ST_FENCE(); mi_r++; }
}
enum { MIDI_KEPT = 3 * PARTS + 3 + HOST_PORTS };             /* the settings as the image has them (save.c, part 2) */
static u8 *midi_set(int i) { return i < PARTS ? &mi_.out[i] : i < 2 * PARTS ? &mi_.chan[i - PARTS] : i < 3 * PARTS ? &mi_.dev[i - 2 * PARTS] : i == 3 * PARTS ? &mi_.clk : i == 3 * PARTS + 1 ? &mi_.kin : i == 3 * PARTS + 2 ? &mi_.kch : &pt_.id[i - 3 * PARTS - 3]; }
static void midi_get(const u8 *d, int n) { if (n < MIDI_KEPT) return; for (int i = 0; i < MIDI_KEPT; i++) *midi_set(i) = (u8)(i < PARTS ? lim(d[i], 0, OUTS - 1) : i < 2 * PARTS ? d[i] & 15 : i < 3 * PARTS ? lim(d[i], 0, HOST_PORTS) : i == 3 * PARTS ? d[i] & 1 : i == 3 * PARTS + 1 ? lim(d[i], 0, KINS - 1) : i == 3 * PARTS + 2 ? lim(d[i], 0, 16) : d[i]); for (int p = 0; p < PARTS; p++) if (mi_.chan[p] > chan_top(p, mi_.out[p])) mi_.chan[p] = 0; }
EXPORT(host_asks) int host_asks(void) { return usb_host; }
#ifndef STROFA_FM1
static u32 mo_q[256]; static u32 mo_w, mo_r;                 /* the browser takes what goes out from here */
static void web_send(int st, int a, int b) { if (mo_w - mo_r < 256) mo_q[mo_w++ % 256] = (u32)st | (u32)a << 8 | (u32)b << 16 | (u32)to_ << 24; }
EXPORT(midi_take) u32 midi_take(void) { return mo_r == mo_w ? 0u : mo_q[mo_r++ % 256]; }
#endif
