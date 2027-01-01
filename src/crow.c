/* crow, and Just Friends and W/ on its ii bus: a part's notes out as short Lua lines, and crow's inputs back. After Achuma's crow.c (after Carpincho's out.c), which follows Soft Wax's
 * sw_crow.c and Tessera MIDI's crow.c (all Theo Dainis, GPL-3.0). Part of strofa.c's unit, before midi.c. Nothing is sent until a part, the clock or an input uses it;
 * the first use sends crow.reset(), which stops crow's own script until its next power-on.
 * All of it runs in the audio, but crow_take and crow_in, in the USB's interrupt: the text has one writer and one reader each way. */
#ifdef STROFA_FM1
#define CROW_PUB() __asm__ volatile("" ::: "memory")
#else
#define CROW_PUB() ((void)0)
#endif
enum { CQ = 512, II_MOST = 12, OUTS = 6, CR_ENV = 2, CR_TRIG = 4 };         /* II_MOST: ii calls waiting; crow drops them past 16 */
enum { IN_OFF, IN_CLOCK, IN_KEY, IN_RESET, INS };                        /* an input: nothing; each pulse a sixteenth; its volts the key; a pulse starts the section again */
static const u8 CH_TOP[OUTS] = {15, 15, 15, 7, 6, 4};                    /* a way out's channels, less one: MIDI's; crow's outputs (1+2, 3+4, with an envelope, a trigger each); ANY and JF's voices; ANY and W/'s */
static volatile u8 crow_here, host_on;                                   /* the host's */
static u8 cw_clk, cw_in[2], cw_glide, cw_zero = 48, cw_mv;                      /* the settings: the output that clocks, 0 none; the inputs; pitch's glide, 0-100; the note at 0 V; the output that moves (move.c), 0 none */
static u8 ii_how[PARTS], as_how[PARTS];                                    /* HOLD or PLUCK, a part: 1 plucked on Just Friends, 2 held on W/. 0, as it comes: held there, plucked here */
static i8 ii_oct[PARTS];                                                 /* Just Friends and W/: how many octaves each part is moved there */
static char cq_[CQ]; static volatile u32 cqw_, cqr_;
static u8 use_, was_crow, as_in[2], act_[4], act_v[4]; static int act_ms[4], glide_at[2], jf_at, ws_at, scan_, ii_left; static float ii_t;
enum { II_V = 10, WS_0 = 6 };                                            /* their voices: six of JF's, then four of W/'s */
static struct { u8 on, p, rang, gen; int left, key, mv, lv; } jf_[II_V]; static u8 mv_out; static int mv_mv, jf_last, jf_rest;      /* the voices still held, in samples; rang: JF's plucked, and never let go; key: which of your keys holds it, -1 none; mv: its pitch; lv: its level if JF is still to be told. mv_out, mv_mv: the output that moves, as crow has it, and its thousandths of a volt */
static char cl_[40]; static int cln_; static volatile u8 edge_, reset_, volt_; static volatile int volts_in;
static volatile int key_want;                                            /* crow's key, + 1: for the screen's loop to set, as the parts are worked out again */
static void crow_boot(void) { jf_rest = 0; mv_out = 0; key_want = 0; cqw_ = cqr_ = 0; use_ = was_crow = 0; as_in[0] = as_in[1] = 0; jf_at = ws_at = scan_ = cln_ = 0; ii_left = II_MOST; ii_t = 0.f; edge_ = reset_ = volt_ = 0; mon_out[0] = mon_in[0] = 0; for (int i = 0; i < 4; i++) act_[i] = 0; glide_at[0] = glide_at[1] = 0; for (int i = 0; i < II_V; i++) jf_[i].on = jf_[i].rang = 0; }
EXPORT(crow_wants_) int crow_wants_(void) { return cqw_ != cqr_; }
EXPORT(crow_take_) u32 crow_take_(u8 *b, u32 most)                       /* whole lines, as many as fit; a long one in pieces */
{
    u32 r = cqr_, w = cqw_, n = 0, end = 0; CROW_PUB();
    while (r + n != w && n < most) { char c = cq_[(r + n) & (CQ - 1)]; b[n++] = (u8)c; if (c == '\n') end = n; }
    if (!end && n == most) end = n;
    cqr_ = r + end; return end;
}
static char *cs_(char *d, const char *s) { while (*s) *d++ = *s++; return d; }
static char *cv_(char *d, int mv)                                        /* thousandths: "-1.25", "5", "0.083" */
{
    u32 a = (u32)(mv < 0 ? -mv : mv), f = a % 1000u, v = a / 1000u; char t[10]; int n = 0; if (mv < 0) *d++ = '-';
    do t[n++] = (char)('0' + v % 10u); while (v /= 10u); while (n) *d++ = t[--n];
    if (f) { *d++ = '.'; *d++ = (char)('0' + f / 100u); if (f % 100u) { *d++ = (char)('0' + f / 10u % 10u); if (f % 10u) *d++ = (char)('0' + f % 10u); } }
    return d;
}
static int line_out(const char *b, char *e)                              /* 0: no room, and the line is dropped */
{
    *e++ = '\n'; u32 n = (u32)(e - b), i; if (CQ - (cqw_ - cqr_) < n) return 0;
    for (i = 0; i < n; i++) cq_[(cqw_ + i) & (CQ - 1)] = b[i];
    CROW_PUB(); cqw_ += n; mon_line(mon_out, b, n - 1u); return 1;
}
static int volts_(int nt, int zero) { int s = tun_[nt & 127] - zero * 1000; return (s + (s < 0 ? -6 : 6)) / 12; }
/* output o fires a pulse, or an envelope of ms at v tenths of a volt; its action is sent when it changes */
static char *fire_(char *d, int o, int env, int ms, int v)
{
    if (!env) { ms = 10; v = 50; } else ms = (ms + 5) / 10 * 10;
    if (act_[o] != env + 1 || act_ms[o] != ms || act_v[o] != v) {
        d = cs_(d, "output["); *d++ = (char)('1' + o);
        if (env) { d = cv_(cs_(d, "].action=ar(0.002,"), ms); *d++ = ','; d = cs_(cv_(d, v * 100), ") "); } else d = cs_(d, "].action=pulse(0.01,5) ");
        act_[o] = (u8)(env + 1); act_ms[o] = ms; act_v[o] = (u8)v;
    }
    d = cs_(d, "output["); *d++ = (char)('1' + o); return cs_(d, "]()");
}
/* JF rings its voices as it goes into mode(1), and crow gives an ii call up after two tries: so it has 0.3 s to itself (jf_rest, in samples), and the voices still held then are struck.
 * A voice is let go at its own pitch: at 0 V its tail would jump to C3.
 * Plucked, a voice is struck and never let go: JF on TRANSIENT, W/ in ar_mode(1). That mode is all of W/'s, so once a part is held there, one that is plucked gets a short gate instead */
static void jf_line(int i, int lv) { char b[64], *d = cv_(cs_(b, i < WS_0 ? "ii.jf.play_voice(" : "ii.wsyn.play_voice("), (i < WS_0 ? i + 1 : i - WS_0 + 1) * 1000); *d++ = ','; d = cv_(d, jf_[i].mv); *d++ = ','; line_out(b, cs_(cv_(d, lv), ")")); }
static void jf_let(int i) { const int told = !jf_[i].lv; jf_[i].on = 0; jf_[i].lv = 0; if (told && crow_here && was_crow) jf_line(i, 0); }
static void jf_wake(int n) { if (jf_rest <= 0 || (jf_rest -= n) > 0) return; for (int i = 0; i < 6; i++) if (jf_[i].on && jf_[i].lv) { if (crow_here && was_crow) jf_line(i, jf_[i].lv); jf_[i].lv = 0; } }
static int plucked_(int p, int o, const u8 *how) { return o == 4 ? how[p] & 1 : !(how[p] & 2); }
static void ii_hush(int p)                                               /* a part's voices let go, and JF's that were plucked: with its switch on SUSTAIN they would stay. p -1: only those, every part's */
{
    for (int i = 0; i < II_V; i++) { if (jf_[i].on && jf_[i].p == p) jf_let(i); if (jf_[i].rang && (p < 0 || jf_[i].p == p)) { jf_[i].rang = 0; if (!jf_[i].on && crow_here && was_crow) jf_line(i, 0); } }
}
static int ii_tie(int o, int nt, float secs)                             /* TIED (tie.c): 1, a voice already has it, or has gone there */
{
    const int from = o == 4 ? 0 : WS_0, to = o == 4 ? WS_0 : II_V, zero = 48 - 12 * ii_oct[PADS], mv = volts_(nt, zero); int at = -1, far = 1 << 30;
    for (int i = from; i < to; i++) {
        if (!jf_[i].on || jf_[i].p != PADS || jf_[i].key >= 0 || !tie_old(jf_[i].gen)) continue; if (jf_[i].mv == mv) { at = i; break; }
        int kept = 0; for (int k = 0; k < tie_n; k++) kept |= volts_(tie_set[k], zero) == jf_[i].mv; if (!kept && iabs(jf_[i].mv - mv) < far) { far = iabs(jf_[i].mv - mv); at = i; }      /* the nearest that no note of the chord wants */
    }
    if (at < 0) return 0;
    if (jf_[at].mv != mv) {
        if (!jf_[at].lv) { char b[64]; if (ii_left <= 0) return 0; ii_left--; char *d = cv_(cs_(b, o == 4 ? "ii.jf.pitch(" : "ii.wsyn.pitch("), (at - from + 1) * 1000); *d++ = ','; if (!line_out(b, cs_(cv_(d, mv), ")"))) return 0; }
        jf_[at].mv = mv;
    }
    jf_[at].left = (int)(secs * rate); jf_[at].gen = tie_gen; return 1;
}
static int uses_crow(int o) { return o >= 3 && o < OUTS; }
static void crow_note(int p, int o, int ch, int nt, int vel, float secs)
{
    char b[128], *d = b; int lv = lim(vel, 0, 127) * 50 / 127, ms = (int)(secs * 1000.f); if (!crow_here || !was_crow || vel < 1) return;
    if (o == 3) {
        if (ch >= CR_TRIG) { line_out(b, fire_(d, ch - CR_TRIG, 0, 0, 0)); return; }
        int q = ch & 1, at = 2 * q; if (glide_at[q] != cw_glide) { d = cs_(d, "output["); *d++ = (char)('1' + at); d = cs_(cv_(cs_(d, "].slew="), cw_glide * cw_glide / 10), " "); }
        d = cs_(d, "output["); *d++ = (char)('1' + at); d = cs_(cv_(cs_(d, "].volts="), volts_(nt, cw_zero)), " ");
        if (line_out(b, fire_(d, at + 1, ch >= CR_ENV, ms, lv))) glide_at[q] = cw_glide;
        return;
    }
    const int pluck = plucked_(p, o, as_how), held = (use_ & 8u) != 0; if (tying && !pluck && !ch && (o == 4 || held) && ii_tie(o, nt, secs)) return;
    if (ii_left <= 0) return;
    ii_left--; int jf = o == 4, n = ch;
    if (jf && (n < 1 || n > 6)) { int i = 0; while (i < 6 && jf_[(jf_at + i) % 6].on) i++; n = (jf_at + (i < 6 ? i : 0)) % 6 + 1; jf_at = n % 6; }      /* ANY: the next voice not held, else the next */
    if (!jf && (n < 1 || n > 4)) { int i = 0; while (i < 4 && jf_[WS_0 + ((ws_at + i) & 3)].on) i++; n = ((ws_at + (i < 4 ? i : 0)) & 3) + 1; ws_at = n & 3; }
    if (jf) { jf_[n - 1].mv = volts_(nt, 48 - 12 * ii_oct[p]); const int late = jf_rest > 0 || !(use_ & 2u); jf_[n - 1].lv = late ? (lv ? lv : 1) * 100 : 0; if (!late) jf_line(n - 1, lv * 100); }
    else { n += WS_0; jf_[n - 1].mv = volts_(nt, 48 - 12 * ii_oct[p]); jf_[n - 1].lv = 0; jf_line(n - 1, lv * 100); if (!held) return; }      /* (ar_mode(1): it lets go by itself) */
    jf_[n - 1].p = (u8)p; if (jf && pluck) { jf_[n - 1].on = 0; jf_[n - 1].lv = 0; jf_[n - 1].rang = 1; return; }
    jf_[n - 1].on = 1; jf_[n - 1].gen = tying ? tie_gen : 0; jf_[n - 1].rang = 0; jf_[n - 1].left = (int)((pluck ? .05f : secs) * rate); jf_[n - 1].key = -1; if (!pluck) jf_last = n - 1;
}
static const char *const IN_[INS] = {"'none')", "'change',1,0.1,'rising')", "'stream',0.05)", "'change',1,0.1,'rising')"};
static void crow_setup(u32 w)                                            /* crow as the settings want it. w: 1 its outputs, 2 JF, 4 W/, 8 a part is held there */
{
    char b[96], *d; int i, n = 0;
    if (!crow_here) { was_crow = use_ = 0; return; }
    if (w == use_ && cw_in[0] == as_in[0] && cw_in[1] == as_in[1]) return;
    if (!was_crow && !w && !cw_in[0] && !cw_in[1]) return;
    if (CQ - (cqw_ - cqr_) < 300u) return;                               /* (all of it, or later) */
    if (!was_crow) { was_crow = 1; use_ = mv_out = 0; line_out(b, cs_(b, "crow.reset()")); for (i = 0; i < 4; i++) act_[i] = 0; glide_at[0] = glide_at[1] = 0; as_in[0] = as_in[1] = 0; jf_at = ws_at = 0; for (i = 0; i < II_V; i++) jf_[i].on = jf_[i].rang = 0; }
    if ((w ^ use_) & 2u) { jf_rest = w & 2u ? (int)(rate * .3f) : 0; line_out(b, cs_(b, w & 2u ? "ii.pullup(true) ii.jf.mode(1)" : "ii.jf.play_voice(0,0,0) ii.jf.mode(0)")); }
    if (w & 4u && (w ^ use_) & 12u) { for (i = WS_0; i < II_V; i++) if (jf_[i].on) jf_let(i); line_out(b, cs_(b, w & 8u ? "ii.pullup(true) ii.wsyn.ar_mode(0)" : "ii.pullup(true) ii.wsyn.ar_mode(1)")); }
    for (n = 0; n < 2; n++) if (as_in[n] != cw_in[n]) { d = cs_(b, "input["); *d++ = (char)('1' + n); line_out(b, cs_(cs_(d, "].mode("), IN_[cw_in[n] % INS])); as_in[n] = cw_in[n]; }
    use_ = (u8)w;
}
static void crow_block(int n, u32 w)
{
    for (int i = 0; i < II_V; i++) if (jf_[i].on && jf_[i].key < 0 && (!run || (jf_[i].left -= n) <= 0)) jf_let(i);
    jf_wake(n);
    ii_t += (float)n; if (ii_t > rate * .005f) { ii_t = 0.f; if (ii_left < II_MOST) ii_left++; }
    if ((scan_ -= n) <= 0 || (crow_here && !was_crow)) { scan_ = (int)(rate * .02f); crow_setup(w); }
    if (volt_) { volt_ = 0; int c = volts_in, pc = (c + 1200000 + 50) / 100, near = c - ((c + 1200000 + 50) / 100 * 100 - 1200000); if (near > -40 && near < 40 && (pc % 12) != g.key) key_want = pc % 12 + 1; }      /* cents from C; between two notes it stays */
    if (reset_) { reset_ = 0; begun = steps_; at_ = 0; pr_next = 0; }
}
static void crow_step(void) { char b[64]; if (cw_clk && crow_here && was_crow) line_out(b, fire_(b, (cw_clk - 1) & 3, 0, 0, 0)); }
/* its text as it comes: ^^change(1,1), ^^stream(2,0.0833) */
EXPORT(crow_in_) void crow_in_(const u8 *b, u32 n)
{
    static const char *const W[2] = {"^^change(", "^^stream("};
    for (u32 i = 0; i < n; i++) {
        char c = (char)b[i]; if (c != '\n' && c != '\r') { if (cln_ < 39) cl_[cln_++] = c; continue; }
        cl_[cln_] = 0; if (!cln_) continue;
        for (int q = 0; q < 2; q++) {
            int k = 0; while (W[q][k] && cl_[k] == W[q][k]) k++;
            if (W[q][k] || (cl_[k] != '1' && cl_[k] != '2') || cl_[k + 1] != ',') continue;
            int m = as_in[cl_[k] - '1'], neg = 0, v_ = 0, f = 0; k += 2;
            if (!q) { if (cl_[k] == '1') { if (m == IN_CLOCK) edge_++; else if (m == IN_RESET) reset_ = 1; } }
            else if (m == IN_KEY) {                                      /* volts to cents: a volt is 1200 */
                if (cl_[k] == '-') { neg = 1; k++; }
                while (cl_[k] >= '0' && cl_[k] <= '9' && v_ < 100) v_ = v_ * 10 + cl_[k++] - '0';
                v_ *= 10000; if (cl_[k] == '.') for (f = 1000; f && cl_[++k] >= '0' && cl_[k] <= '9'; f /= 10) v_ += (cl_[k] - '0') * f;
                volts_in = (neg ? -v_ : v_) * 3 / 25; CROW_PUB(); volt_ = 1;
            }
        }
        mon_line(mon_in, cl_, (u32)cln_);
        cln_ = 0;
    }
}
EXPORT(crow_is) void crow_is(int here, int on) { crow_here = (u8)here; host_on = (u8)on; }          /* (and host_dev, host_is: host.c) */
EXPORT(crow_buf) char *crow_buf(void) { static char b[256]; u32 n = crow_take_((u8 *)b, 255); b[n] = 0; return b; }      /* the browser's, a zero after it */
EXPORT(crow_say) char *crow_say(void) { static char b[64]; return b; }                                             /* and what crow would say, put here for crow_in_ */
