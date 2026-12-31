/* What makes it less of a machine. Part of strofa.c's unit. Four knobs, 0 to 100 (g.live); at 0 each is as Strofa was without it, and an older song has them all at 0.
 *   FEEL   your timing. How early or late you played each note is kept with it, in sixteenths of a sixteenth; the parts that are made up lean the same way at the same places in the bar
 *   TOUCH  no two notes quite alike (brightness, attack, a few cents), pads strummed, lines that swell and ease off, fills that rise into a lift
 *   LIFE   each time a section comes round again one to a few made-up notes change; and the others make room while you play. What you played is never touched
 *   DRIFT  each part's tone and room wander, over a minute or so
 * What changes is worked out from the round's number, so a song plays the same way every time. */
enum { L_FEEL, L_TOUCH, L_LIFE, L_DRIFT };
static int off_(const ev_t *e) { const int x = e->ta << 3 | e->tb << 2 | e->tc << 1 | (e->vel & 1); return x > 7 ? x - 16 : x; }      /* -8 to 7 */
static void off_to(ev_t *e, int x) { x = lim(x, -8, 7) & 15; e->ta = (u8)(x >> 3 & 1); e->tb = (u8)(x >> 2 & 1); e->tc = (u8)(x >> 1 & 1); e->vel = (u8)((e->vel & 254) | (x & 1)); if (!(e->vel & 127)) e->vel |= 2; }
static int timed(const part_t *a) { return a->ph.n && (a->mine == 1 || a->mine == 2); }      /* your own notes, or your own rhythm: M_ALL, M_BEAT */
/* GRID: your notes on eighths, or on the beat. ph is as it was played and stays so: the bake reads it here, moved. Rounded from when each was struck, not from its sixteenth, which would often
 * be half way; just between two, it is the earlier. One that leaves its sixteenth has no lean. A new take starts on sixteenths */
static void sort(ev_t *e, int n); static void tight(phrase_t *f);
static phrase_t gr_[2][PARTS] ST_POOL; static u8 gr_have[2], gr_of[2];      /* the first section's, and the one being baked: worked out when asked for, forgotten at the next bake */
static void on_grid(const part_t *a, int p, phrase_t *o)
{
    const int step = a->grid == 1 ? 2 : 4, half = step * 8, all = a->ph.bars * 16; o->n = 0; o->bars = a->ph.bars;
    for (int i = 0; i < a->ph.n; i++) {
        ev_t e = a->ph.e[i]; const int at = (e.at * 16 + off_(&e) + half - 1) / (step * 16) * step % all; int dup = 0; if (at != e.at) { off_to(&e, 0); e.at = (u8)(at & 127); }
        for (int k = 0; k < o->n; k++) if (o->e[k].at == at && (o->e[k].n == e.n || p == LEAD || p == COUNTER || p == BASS)) { dup = 1; if (p == BASS ? e.n < o->e[k].n : e.n > o->e[k].n) o->e[k] = e; }      /* (as caught() has it) */
        if (!dup) o->e[o->n++] = e;
    }
    sort(o->e, o->n); if (p != PADS && p != DRUMS) tight(o); for (int i = 0; i < o->n; i++) if (o->e[i].at + o->e[i].len > all) o->e[i].len = (u8)((all - o->e[i].at) & 127);
}
static const phrase_t *yours(int si, int p)                  /* your phrase, on its grid */
{
    const part_t *a = &g.s[si].p[p]; const int k = si != 0; if (!a->grid || !a->ph.n) return &a->ph; if (gr_of[k] != si) { gr_of[k] = (u8)si; gr_have[k] = 0; }
    if (!(gr_have[k] >> p & 1)) { on_grid(a, p, &gr_[k][p]); gr_have[k] |= (u8)(1 << p); } return &gr_[k][p];
}
static i8 lean_[16];                                         /* how the section leans, a place in the bar each */
static void lean(int si)                                     /* from everything of yours in it, or in the first section; where you played nothing, from the places like it */
{
    int sum[16] = {0}, num_[16] = {0}, own = 0; for (int p = 0; p < PARTS; p++) own |= timed(&g.s[si].p[p]);
    for (int p = 0; p < PARTS; p++) { const part_t *a = &g.s[own ? si : 0].p[p]; if (timed(a)) { const phrase_t *f = yours(own ? si : 0, p); for (int i = 0; i < f->n; i++) { sum[f->e[i].at & 15] += off_(&f->e[i]); num_[f->e[i].at & 15]++; } } }
    for (int k = 0; k < 16; k++) {
        int s = sum[k], n = num_[k]; if (!n) for (int j = k & 3; j < 16; j += 4) { s += sum[j]; n += num_[j]; } if (!n) for (int j = k & 1; j < 16; j += 2) { s += sum[j]; n += num_[j]; } if (!n) for (int j = 0; j < 16; j++) { s += sum[j]; n += num_[j]; }
        s *= 3; n *= 4; lean_[k] = (i8)(n ? s >= 0 ? (s + n / 2) / n : -((-s + n / 2) / n) : 0);      /* (three quarters of it: they follow you, they don't copy you) */
    }
}
static void leaning(int si, int p, ev_t *e, int n)           /* the baked notes of a part: yours as you played them, the rest with the lean */
{
    const part_t *a = &g.s[si].p[p]; int from = si; if (!timed(a)) { a = &g.s[0].p[p]; from = 0; } const int own = timed(a) && (p != COUNTER || from == si), all = own ? a->ph.bars * 16 : 1; const phrase_t *f = yours(from, p);
    for (int i = 0; i < n; i++) { int x = lean_[e[i].at & 15]; if (own) for (int j = 0; j < f->n; j++) if (f->e[j].at == e[i].at % all) { x = off_(&f->e[j]); if (f->e[j].n == e[i].n) break; } off_to(&e[i], x); }
}
/* the offsets of what was just kept, from when each note was struck: at[] in sixteenths from the phrase's start. Played with no beat to hear, or all over the place, they say little: they are drawn in */
static void timed_by(phrase_t *f, const float *t)
{
    float q = 0.f; for (int i = 0; i < f->n; i++) q += t[i] * t[i]; if (f->n) q /= (float)f->n; const float k = q > .04f ? .04f / q : 1.f;
    for (int i = 0; i < f->n; i++) { const float x = t[i] * k * 16.f; off_to(&f->e[i], x < 0.f ? -(int)(.5f - x) : (int)(x + .5f)); }
}

/* ---- LIFE: what a round changes ---- */
static u32 stir_(u32 a, u32 b, u32 c) { u32 h = a * 0x9E3779B1u ^ b * 0x85EBCA6Bu ^ c * 0xC2B2AE35u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; h *= 0x297A2D39u; return h ^ h >> 16; }
enum { N_SAME, N_REST, N_TURN, N_TWICE };
static int new_this(int lap, int si, int p, int i, int n, int bars)      /* note i of n: an N_. Round 0 is as written */
{
    if (!lap || !g.live[L_LIFE] || !n) return N_SAME; const int most = 1 + g.live[L_LIFE] * bars / 200;
    for (int k = 0; k < most; k++) { const u32 h = stir_((u32)lap * 8u + (u32)si, (u32)p * 16u + (u32)k, 77u); if ((int)(h % 100u) < 40 + g.live[L_LIFE] / 2 && (int)((h >> 8) % (u32)n) == i) return 1 + (int)((h >> 24) % 3u); }
    return N_SAME;
}
