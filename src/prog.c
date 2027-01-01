/* The progression: up to eight chords, each so many bars long, going round under the whole song while LOOP is at PROG. Part of strofa.c's unit, inside compose.c.
 * It runs from PLAY on, whatever the sections do, so a section is on other chords each time it comes round: play.c has the next round written before it is due (round.c).
 * A chord is a place on the scale (one of sc.rt, so that another scale has one there too) and a type, which the pads play; the other parts have its root, third and fifth.
 * The chords Strofa found itself are still worked out, in found_: what you played is moved from them to these. Locked bars stay as they are. */
enum { PR_MOST = 8, PR_LONG = 8, PT_PLAIN = 0, PT_7, PT_9, PT_SUS2, PT_SUS4, PT_5, PTYPES };
static u8 found_[SECS][BARS]; static volatile int pr_from; static int bk_off;             /* pr_from: the bar since PLAY that this round's first is (round.c); bk_off: the bar of the progression that the sections begin on, as they are being written */
static int loop_(void) { return g.loop || g.pr_on; }
static int pr_bars(int k) { return (g.pr_t[k] >> 3) + 1; }
static int pr_type(int k) { return g.pr_t[k] & 7; }
static int pr_root(int k) { return sc.rt[g.pr_c[k] % sc.roots]; }
static int pr_total(void) { int n = 0; for (int i = 0; i < g.pr_n; i++) n += pr_bars(i); return n ? n : 1; }
static int pr_mod(int b) { const int t = pr_total(); b %= t; return b < 0 ? b + t : b; }
static int pr_slot(int b) { b = pr_mod(b); int k = 0; while (k + 1 < g.pr_n && b >= pr_bars(k)) b -= pr_bars(k++); return k; }
static int steps_up(int c, int semis) { int best = 1, e = 99; for (int q = 1; q < sc.n; q++) { const int x = iabs(gap_(c, q) - semis); if (x < e) { e = x; best = q; } } return best; }      /* the scale's step so many semitones over c, or the nearest */
static int ptone_(int c, int k, int type)                    /* tone_(), for the pads: sus has another note for its third, a fifth none */
{
    const int third = k == 1 || k == 4, up = k == 4 ? sc.n : 0; if (!third || type < PT_SUS2) return tone_(c, k); return c + up + (type == PT_SUS2 ? steps_up(c, 2) : type == PT_SUS4 ? steps_up(c, 5) : sc.n);
}
static void prog_in(int si)                                  /* after the section's own chords: these instead */
{
    for (int b = 0; b < BARS; b++) { found_[si][b] = chord(si)[b]; ctype(si)[b] = 0; }
    if (!g.pr_on || !g.pr_n) return; const int bars = g.s[si].bars; for (int b = 0; b < BARS; b++) { const int k = pr_slot(bk_off + b % bars); chord(si)[b] = (u8)pr_root(k); ctype(si)[b] = (u8)pr_type(k); }
}
