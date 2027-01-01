/* PERFORM: a song shaped as it plays. Part of strofa.c's unit, inside play.c. None of it is in the song: it is what the hands do, until REC keeps it as the song's order.
 *   parts      out, or heard alone while a key is held          sections   the next one, when this has been round, or at the bar if asked twice
 *   loop       the last bar, half, beat or half beat, again and again while held; the section goes on underneath and is where it would have been
 *   fill, break, build    while held. A build let go is a drop: at the next bar everything is back, with a crash
 *   ENERGY (fewer parts and softer, or brighter, louder and more hats), SWEEP (the filters), ROOM (echo and reverb), DIRT. All at 0: as the song is
 * The keys are read by the main loop and heard by the sound's interrupt, a byte at a time. */
static volatile u8 pf_out, pf_solo, pf_brk, pf_fill, pf_build, pf_soon, pf_loop; static volatile signed char pf_next = -1;      /* pf_build: 1 held, 2 let go and waiting for the bar */
static int pf_since, pf_base, pf_looped;                     /* how long the build has been going; where the loop is, and which one that was for */
enum { PK_ENERGY, PK_SWEEP, PK_ROOM, PK_DIRT, P_FILL = 32, P_BUILD = 64, P_DROP = 128 };      /* the last three: g.play's, over a bit a part */
/* the long build (build.c): 1 waits for the bar, 2 on, 3 drops at the next bar; its four settings are the FM-1's, not a song's: 4 bars << LONG, and how much of the rest */
enum { LB_LONG, LB_DRUM, LB_BASS, LB_OPEN, LB_LONGS = 5 }; static volatile u8 lb_on; static u8 lb_set[4] = {2, 60, 60, 100}, lb_outs, lb_back; static int lb_at, lb_len = 64;
static int lb_roll(void) { return lb_len > 64 ? 64 : lb_len / 2; }                                   /* how long its roll is, and where in it we are; below 0, not yet */
static int lb_rolls(void) { return lb_on > 1 ? lb_at - (lb_len - lb_roll()) : -1; }
static int item_from(int i) { return g.how[i] == I_LIVE ? g.span[i] & 7 : 0; }                      /* a block of a kept performance is some bars of its section */
static int item_len(int i) { const int b = g.s[g.chain[i]].bars; if (g.how[i] != I_LIVE) return b; const int f = item_from(i), n = (g.span[i] >> 3 & 7) + 1; return f >= b ? 1 : lim(n, 1, b - f); }
static int item_at(int i) { const int f = item_from(i); return f < g.s[g.chain[i]].bars ? f * 16 : 0; }
static void item_set(int i, int si, int how, int play, int span) { g.chain[i] = (u8)si; g.how[i] = (u8)how; g.play[i] = (u8)play; g.span[i] = (u8)span; g.dr_own[i] = 0; }
static void item_copy(int to, int from) { g.chain[to] = g.chain[from]; g.how[to] = g.how[from]; g.play[to] = g.play[from]; g.span[to] = g.span[from]; g.dr_own[to] = g.dr_own[from]; }
static int pf_hears(int p)
{
    static const i8 GOES[PARTS] = {-60, -40, -20, -30, -10}; if (pf_solo) return pf_solo >> p & 1; if (pf_out >> p & 1 || (pf_brk && p <= BASS)) return 0; if (p == DRUMS && (pf_build || pf_fill || lb_rolls() >= 0)) return 0; return pf_k[PK_ENERGY] > GOES[p];
}
static void pf_reset(void) { pf_out = pf_solo = pf_brk = pf_fill = pf_build = pf_soon = pf_loop = lb_on = 0; pf_next = -1; for (int i = 0; i < 4; i++) pf_k[i] = 0; hand_to = 0.f; mv_src = 0; }
static void fill_hits(int at)                                /* a step of a fill */
{
    const u32 h = stir_(steps_, 5u, 41u); const int k = at & 15; if (k % 4 == 0) note(DRUMS, 36, 98, 0.f, 0); if (k % 2 == 0 || (int)(h % 100u) < 45) note(DRUMS, k >= 12 ? 38 : h >> 8 & 1 ? 45 : 38, 66 + (k & 7) * 6, 0.f, 0);
}

/* ---- keeping it ---- */
enum { PF_BARS = 192 };
static struct { u8 where, play, kit; } rb_[PF_BARS]; static volatile u8 pf_rec; static volatile int rbn; static u8 rb_n[PARTS], rb_f;      /* a bar each: its section and which bar of it, and who was heard. pf_rec: 1 from the next bar, 2 on */
static int kit_now(int it, int si, int at);
static void pf_heard(int si, int raw, int on, int fresh)            /* each step: on: a bit a part, with the flags of this step */
{
    if (!pf_rec) return; const int k = raw & 15; if (!k) { for (int p = 0; p < PARTS; p++) rb_n[p] = 0; rb_f = 0; pf_rec = 2; } if (pf_rec < 2) return;
    for (int p = 0; p < PARTS; p++) rb_n[p] = (u8)(rb_n[p] + (on >> p & 1)); if (fresh) rb_f |= P_DROP; if (on & P_BUILD) rb_f = (u8)(rb_f + 1 < 32 ? rb_f | P_BUILD : rb_f); if (k >= 12 && on & P_FILL) rb_f |= P_FILL;
    if (k == 4 && rbn < PF_BARS) rb_[rbn].kit = (u8)kit_now(item, si, at_);
    if (k == 15 && rbn < PF_BARS) { int m = 0; for (int p = 0; p < PARTS; p++) if (rb_n[p] > 7) m |= 1 << p; rb_[rbn].where = (u8)(si | (at_ >> 4) << 2); rb_[rbn].play = (u8)(m | (rb_f & (P_FILL | P_BUILD | P_DROP))); rbn++; }
}
static int follows(int a, int b) { return (rb_[a].where & 3) == (rb_[b].where & 3) && (rb_[b].where >> 2) == (rb_[a].where >> 2) + 1; }      /* bar b is the one after a, in the same section */
static int pf_keep(void)                                     /* the performance is the song's order now: how many blocks, 0 nothing was played */
{
    static struct { u8 at, n, play; } q[PF_BARS]; int n = 0; pf_rec = 0; if (!rbn) return 0;
    for (int i = 0; i < rbn; i++) { const int x = rb_[i].play, w = n ? q[n - 1].play : 0; if (n && follows(i - 1, i) && (x & 31) == (w & 31) && !(x & P_DROP) && !(w & P_FILL) && (x & P_BUILD) == (w & P_BUILD) && (!(x & 1) || rb_[i].kit == rb_[i - 1].kit)) { q[n - 1].n++; q[n - 1].play |= (u8)(x & P_FILL); } else { q[n].at = (u8)i; q[n].n = 1; q[n++].play = (u8)x; } }
    while (n > CHAIN) {                                      /* too many: the shortest goes with the longer of its neighbours, if they are one run of bars */
        int best = -1, len = 99; for (int i = 0; i + 1 < n; i++) if (follows(q[i + 1].at - 1, q[i + 1].at)) { const int l = q[i].n < q[i + 1].n ? q[i].n : q[i + 1].n; if (l < len) { len = l; best = i; } }
        if (best < 0) { n = CHAIN; break; } if (q[best + 1].n > q[best].n) q[best].play = (u8)((q[best].play & P_DROP) | (q[best + 1].play & ~P_DROP)); q[best].n = (u8)(q[best].n + q[best + 1].n); for (int i = best + 1; i + 1 < n; i++) q[i] = q[i + 1]; n--;
    }
    mark(); ST_LOCK(); song_ = 0; for (int i = 0; i < n; i++) item_set(i, rb_[q[i].at].where & 3, I_LIVE, q[i].play, (rb_[q[i].at].where >> 2) | (q[i].n - 1) << 3); for (int i = 0; i < n; i++) if (q[i].play & 1 && rb_[q[i].at].kit != 15) for (int k = 0; k < DGS; k++) own_set(i, k, rb_[q[i].at].kit >> k & 1 ? DO_ON : DO_OFF); g.nchain = (u8)n; item = 0; ST_FREE(); rbn = 0; return n;
}
