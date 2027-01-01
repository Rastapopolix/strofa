/* RIFF, for the parts that are a line (the bass, the lead, the counter): a bar's rhythm and notes made again as one figure, the same in every bar and moved to its chord, and a small turn where a phrase ends. Part of strofa.c's unit, inside bars.c.
 * Nothing is written over: the part is made as ever, this goes over each of its bars that isn't locked or played over, and with its knobs at 0 it isn't there. By part, for the whole song (song_t's riff):
 *   HITS   so many, as evenly as sixteen steps allow (Euclid): 16 sixteenths, 8 eighths, 4 beats, 5 a clave. Each has the note the line had there. 0: its own rhythm. A breakdown has half
 *   SHIFT  that rhythm, so many steps later
 *   WALK   how many of a hundred notes go for a walk, one at the least: a chain (Markov) among the chord's notes and their neighbours. One walk a section, so its bars are alike; the first note of a bar stays
 *   TURN   every fourth bar, or every second, leads to the next. The lead and the counter: the last note gives its end to a step up or down, a thirty-second long (turns_(), play.c). It is struck,
 *          never written: there is no such place in a bar. The bass, where so short a note is only a thump: its last two sixteenths walk to the note the next bar begins on (run_in), and are written
 * Another riff of the same: the bar's WAY, or the part made again. */
enum { RF_HITS, RF_SHIFT, RF_WALK, RF_TURN, RFS };
static int lines_(int p) { return p == BASS || p == LEAD || p == COUNTER; }
static int riffs(int p) { return lines_(p) && (g.riff[p][RF_HITS] | g.riff[p][RF_WALK]) != 0; }
static int riff_hit(int p, int kind, int t)                  /* of 16 */
{
    int h = g.riff[p][RF_HITS]; if (kind == K_BREAK) h = (h + 1) / 2; return ((t - g.riff[p][RF_SHIFT] + 16) & 15) * h % 16 < h;
}
static int riff_(ev_t *a, int n, int si, int p, int b, int w)      /* a[]: the bar, at from the section's start, in order. Answers how many it has now */
{
    if (!riffs(p) || !n) return n; const sec_t *s = &g.s[si]; const int at0 = b * 16, c = chord(si)[b], walk = g.riff[p][RF_WALK], vl = lim(a[0].vel & 127, 40, 120);
    if (g.riff[p][RF_HITS]) {
        ev_t o[BAR_N]; const int n0 = n; for (int i = 0; i < n; i++) o[i] = a[i]; n = 0;
        for (int t = 0; t < 16; t++) if (riff_hit(p, s->kind, t)) {
            int l = 1, k = 0; while (t + l < 16 && !riff_hit(p, s->kind, t + l)) l++; for (int i = 0; i < n0; i++) if (o[i].at <= at0 + t) k = i;
            a[n++] = (ev_t)EV_((u8)(at0 + t), (u8)lim(l, 1, 6), o[k].n, (u8)(t & 3 ? vl * 4 / 5 : t ? vl * 9 / 10 : vl));
        }
    }
    if (walk) {
        static const u8 GO[7][7] = {      /* from, to: the root, the third, the fifth, the root above; the step under the root, the one over it, and the one under the root above */
            {3, 3, 4, 2, 2, 2, 1}, {4, 1, 4, 1, 1, 3, 0}, {4, 3, 1, 4, 0, 1, 2}, {3, 1, 4, 1, 0, 0, 4}, {9, 1, 1, 0, 0, 1, 0}, {5, 5, 1, 0, 1, 0, 0}, {1, 0, 4, 7, 0, 0, 0}};
        int mid = 0; for (int i = 0; i < n; i++) mid += deg_of(a[i].n, &(int){0}); mid = (mid + n / 2) / n; int r = mid - mod_(mid - c); if ((mid - r) * 2 > sc.n) r += sc.n;
        const int to[7] = {0, sc.third[c], sc.fifth[c], sc.n, -1, 1, sc.n - 1}; int st = 0; seed(s->p[p].seed + (u32)w * 31u + 101u, (u32)(si * PARTS + p), 47u);
        int lot[BAR_N], free_ = 0; for (int i = 0; i < n; i++) { lot[i] = a[i].at & 15 ? pick(1000) * 32 + i : 1 << 20; free_ += (a[i].at & 15) != 0; } const int many = (free_ * walk + 99) / 100;      /* that share of them, one at the least: those with the lowest lots, so more WALK keeps the ones that went before */
        for (int i = 0; i < n; i++) {
            const int t = a[i].at & 15, K = t & 3 ? 7 : 4; int all = 0, less = 0; for (int k = 0; k < K; k++) all += GO[st][k]; int x = pick(all), k = 0; while (x >= GO[st][k]) x -= GO[st][k++]; if (!t) { st = 0; continue; } st = k;      /* on a beat, the chord's own */
            for (int q = 0; q < n; q++) less += lot[q] < lot[i]; if (less >= many) continue;
            int to_ = a[i].n; for (int q = 0; q < K && to_ == a[i].n; q++) to_ = fold(p, note_of(r + to[(k + q) % K])); a[i].n = (u8)to_;      /* (somewhere else than where it was) */
        }
    }
    for (int i = 0; i < n; i++) { a[i].vel &= 127; off_to(&a[i], 0); } return n;
}
/* the turn's note, from the bar's last one to what comes after it: a step towards that, or, where that is the step, one on the other side. -1: there is none here. (The sound asks: of the block that is played, never the one being written) */
static int turn_note(int si, int p, int b, int *last)
{
    const int bars = g.s[si].bars, n = rb[si]->n[p], t = lines_(p) && p != BASS ? g.riff[p][RF_TURN] : 0; const ev_t *e = rb[si]->e[p]; int k = -1; if (!t || g.b.flag[cell_(si, p, b)] || !phrase_end(b, bars, t == 1 ? 4 : 2)) return -1;
    for (int i = 0; i < n; i++) if (e[i].at >> 4 == b) k = i; if (k < 0) return -1; *last = k;
    const int d = deg_of(e[k].n, &(int){0}), to = deg_of(e[k + 1 < n ? k + 1 : 0].n, &(int){0}), up = to > d ? 1 : to < d ? -1 : b & 2 ? -1 : 1; return note_of(iabs(to - d) == 1 ? d - up : d + up);
}
static int turns_at(int si, int p, int b) { int k; return p != BASS ? turn_note(si, p, b, &k) >= 0 : g.riff[BASS][RF_TURN] && !g.b.flag[cell_(si, p, b)] && phrase_end(b, g.s[si].bars, g.riff[BASS][RF_TURN] == 1 ? 4 : 2); }      /* for the page */
/* the bass's turn: two sixteenths before the bar line, a note of the chord and then the step next to where it is going, so that the three are a line. From above, unless it goes high */
static int run_in(ev_t *a, int n, int si)                    /* the whole part, in order: how many it has now */
{
    const int bars = g.s[si].bars;
    for (int b = 0; b < bars; b++) {
        if (!turns_at(si, BASS, b)) continue; const int at = b * 16 + 14; int last = -1, next = -1; for (int i = 0; i < n; i++) { if (a[i].at >= b * 16 && a[i].at < at) last = i; if (next < 0 && a[i].at >= b * 16 + 16) next = i; } if (next < 0) next = 0;
        if (last < 0) continue; const int c = chord(si)[b], to = deg_of(a[next].n, &(int){0}), up = a[next].n < 43 + g.key_by || b & 2 ? 1 : -1, d1 = to + up; int d0 = d1 + up; for (int k = 0; k < 3 && !in_chord(d0, c); k++) d0 += up;
        int m = 0; const int v_ = a[last].vel & 127; for (int i = 0; i < n; i++) { if (a[i].at >= at && a[i].at < at + 2) continue; if (a[i].at < at && a[i].at + a[i].len > at) a[i].len = (u8)(at - a[i].at); a[m++] = a[i]; } n = m; if (n + 2 > BAKED) break;
        a[n++] = (ev_t)EV_((u8)at, 1, (u8)fold(BASS, note_of(d0)), (u8)lim(v_ * 4 / 5, 40, 127)); a[n++] = (ev_t)EV_((u8)(at + 1), 1, (u8)fold(BASS, note_of(d1)), (u8)lim(v_ * 9 / 10, 44, 127)); sort(a, n);
    }
    return n;
}
EXPORT(turn_at) int turn_at(int p, int b) { int k; return turn_note(g.cur, p, b, &k); }
