/* A part's bars, one by one: another version of one, busier or simpler, kept as it is, or played over. Part of strofa.c's unit, inside compose.c. The smallest thing is a bar, never a step.
 * A bar of a part is a cell. What is kept of it in the song (bars_t):
 *   way    which version of it, 0 the first. The part is written again from another seed and this bar taken from that; if that comes out the same, vary_() makes it another
 *   bend   BUSY and REACH, -3 to 3, and ENDS: bent from what is there
 *   flag   C_LOCK: nothing changes it. C_OWN: its notes were played over it, or copied from another bar, so they are kept whether or not it is locked
 *   id     which of the blocks in the pool has its notes; 0 none: it is worked out like the rest. Bars that are alike share a block
 *   ch     by section and bar: the chord it stays on, from 1, while something with a pitch is kept there; CH_YOURS, one you chose
 * All of it 0 is a song from before this, note for note. */
static int cell_(int si, int p, int b) { return (si * PARTS + p) * BARS + b; }
static int busy_(u8 x) { const int v = x & 7; return v > 3 ? v - 8 : v; }
static int reach_(u8 x) { const int v = x >> 3 & 7; return v > 3 ? v - 8 : v; }
static int ends_(u8 x) { return x >> 6; }
static u8 bent(int busy, int reach, int ends) { return (u8)((busy & 7) | (reach & 7) << 3 | ends << 6); }
static int locked(int si, int p, int b) { return g.b.flag[cell_(si, p, b)] & C_LOCK; }

/* ---- the pool: blocks one after another, each a head (vel: how many notes) and its notes, at counted from the bar ---- */
static int block_at(int id) { int at = 0; for (int i = 1; i < id; i++) at += 1 + g.b.pool[at].vel; return at; }
static void let_go_of(int c)                                 /* the cell has no notes of its own any more; a block nobody has is taken out */
{
    const int id = g.b.id[c]; g.b.id[c] = 0; g.b.flag[c] = 0; if (!id) return; for (int i = 0; i < CELLS; i++) if (g.b.id[i] == id) return;
    const int at = block_at(id), n = 1 + g.b.pool[at].vel; for (int i = at; i + n < g.b.used; i++) g.b.pool[i] = g.b.pool[i + n]; g.b.used = (u16)(g.b.used - n); memset(&g.b.pool[g.b.used], 0, (u32)n * sizeof(ev_t));
    for (int i = 0; i < CELLS; i++) if (g.b.id[i] > id) g.b.id[i]--;
}
static int alike(const ev_t *a, const ev_t *b, int n) { for (int i = 0; i < n; i++) if (a[i].at != b[i].at || a[i].len != b[i].len || a[i].n != b[i].n || a[i].vel != b[i].vel || off_(&a[i]) != off_(&b[i])) return 0; return 1; }
static int keep_bar(int c, ev_t *e, int n, int flag)      /* these are its notes now (at within the bar). 0: there is no room, and nothing has changed */
{
    if (n > BAR_N) n = BAR_N; for (int i = 0; i < n; i++) if (e[i].len > 64) e[i].len = 64; int id = 1, at = 0;      /* (as long as it can be saved: four bars) */
    for (; at < g.b.used; at += 1 + g.b.pool[at].vel, id++) if (g.b.pool[at].vel == n && alike(e, &g.b.pool[at + 1], n)) break;
    if (at >= g.b.used) { if (g.b.used + n + 1 > HELD) return 0; ev_t h; memset(&h, 0, sizeof h); h.vel = (u8)n; g.b.pool[at] = h; for (int i = 0; i < n; i++) g.b.pool[at + 1 + i] = e[i]; g.b.used = (u16)(g.b.used + n + 1); }
    if (g.b.id[c] != id) { const int was = g.b.id[c]; let_go_of(c); for (int i = 0; was && i < CELLS; i++) if (g.b.id[i] == was) { g.b.id[c] = (u8)id; break; }
        if (!g.b.id[c]) { id = 1; for (at = 0; at < g.b.used; at += 1 + g.b.pool[at].vel, id++) if (g.b.pool[at].vel == n && alike(e, &g.b.pool[at + 1], n)) break; g.b.id[c] = (u8)id; } }      /* (its old block may have gone from under it) */
    g.b.flag[c] = (u8)flag; return 1;
}
static int bars_ok(const song_t *q)                          /* one from outside: whole, or not at all */
{
    int at = 0, ids = 0; if (q->b.used > HELD) return 0; while (at < q->b.used) { const int n = q->b.pool[at].vel; if (n > BAR_N || at + 1 + n > q->b.used || ids == 255) return 0; for (int i = 1; i <= n; i++) { const ev_t e = q->b.pool[at + i]; if (e.at > 15 || !e.len || !(e.vel & 127)) return 0; } at += 1 + n; ids++; }
    for (int i = 0; i < CELLS; i++) if (q->b.id[i] > ids || q->b.way[i] > WAYS || q->b.flag[i] > (C_LOCK | C_OWN) || !q->b.flag[i] != !q->b.id[i] || (q->b.bend[i] & 7) == 4 || (q->b.bend[i] >> 3 & 7) == 4 || q->b.bend[i] >> 6 == 3) return 0;
    for (int i = 0; i < SECS * BARS; i++) if ((q->b.ch[i] & 127) > 12) return 0;
    return 1;
}

/* ---- bending a bar: a[] its notes, at from the section's start, in order ---- */
static const char *const RP[6] = {"x.......x.......", "x..x..x.........", "..x...x...x...x.", "x.....x...x.....", "....x.......x...", "x...x...x...x..."};      /* the pads' */
static int fold(int p, int n) { const int lo = (p == BASS ? 28 : p == COUNTER ? 48 : p == PADS ? 48 : 55) + g.key_by, hi = (p == BASS ? 55 : p == COUNTER ? 81 : p == PADS ? 81 : 88) + g.key_by; while (n < lo) n += 12; while (n > hi) n -= 12; return n; }
static int weigh(const ev_t *e, int p) { const int k = e->at & 15, w = !k ? 50 : k == 8 ? 40 : !(k & 3) ? 30 : !(k & 1) ? 18 : 8; return w + (e->len > 6 ? 6 : e->len) + (p == DRUMS ? e->n == 36 ? 14 : e->n == 42 || e->n == 46 ? -6 : 10 : 0); }
static int hits_in(const ev_t *a, int n) { int h = 0; for (int i = 0; i < n; i++) h += !i || a[i].at != a[i - 1].at; return h; }
static int cut_(ev_t *a, int n, int i) { for (; i + 1 < n; i++) a[i] = a[i + 1]; return n - 1; }
static int in_(ev_t *a, int n, ev_t e) { if (n >= BAR_N) return n; int i = n; while (i && (a[i - 1].at > e.at || (a[i - 1].at == e.at && a[i - 1].n > e.n))) { a[i] = a[i - 1]; i--; } a[i] = e; return n + 1; }
static int there(const ev_t *a, int n, int at, int note_) { for (int i = 0; i < n; i++) if (a[i].at == at && (note_ < 0 || a[i].n == note_)) return 1; return 0; }

static int vary_(ev_t *a, int n, int si, int p, int b, int w)      /* another of the same */
{
    if (!n) return n; const int at0 = b * 16, c = chord(si)[b]; ev_t o[BAR_N]; const int n0 = n; for (int i = 0; i < n; i++) o[i] = a[i]; seed((u32)w * 19u + 7u, (u32)(si * PARTS + p), (u32)b + 3u);
    if (p == DRUMS) {
        for (int i = 0; i < n; i++) { const int k = a[i].at & 15; if (!(k & 3) || !chance(38)) continue; const int to = at0 + lim(k + (chance(50) ? 2 : -1), 1, 15); if (!there(a, n, to, a[i].n)) a[i].at = (u8)to; }
        for (int k = 0; k < 2; k++) { const int at = at0 + 1 + pick(14), d = chance(50) ? 36 : 38; if (at % 4 && !there(a, n, at, -1)) n = in_(a, n, (ev_t)EV_((u8)at, 1, (u8)d, (u8)(d == 36 ? 82 : 52))); } sort(a, n);
    } else if (p == PADS) {                                  /* the bar's first chord, on another rhythm, turned over */
        int v[6], m = 0, vl = a[0].vel & 127; for (int i = 0; i < n && m < 6; i++) if (a[i].at == a[0].at) v[m++] = a[i].n; const int up = w / 6 % 3, r = (w + w / 6 + b) % 6; for (int i = 0; i < up && i < m - 1; i++) v[i] = fold(PADS, v[i] + 12); n = 0;
        for (int k = 0; k < 16; k++) if (RP[r][k] == 'x') { int l = 1; while (k + l < 16 && RP[r][k + l] != 'x') l++; for (int i = 0; i < m; i++) if (!there(a, n, at0 + k, v[i])) n = in_(a, n, (ev_t)EV_((u8)(at0 + k), (u8)(l > 2 ? l - 1 : l), (u8)v[i], (u8)lim(k ? vl - 8 : vl, 20, 127))); }
    } else {
        int d[BAR_N]; for (int i = 0; i < n; i++) d[i] = deg_of(a[i].n, &(int){0}); const int how = (w + (w >> 2)) & 3, by = (w >> 3 ^ w) & 1 ? 1 : -1;
        if (how == 3 || n < 3) {                             /* its notes in turn, on another rhythm */
            const char *r = p == BASS ? BASS_R[1 + (w / 8 + w) % 5] : LINE_R[(w / 8 + w) % 6]; const int vl = lim(a[0].vel & 127, 50, 110); int k_ = 0, m = 0; for (int k = 0; k < 16; k++) if (r[k] == 'x') { int l = 1; while (k + l < 16 && r[k + l] != 'x') l++; o[k_ % BAR_N] = (ev_t)EV_((u8)(at0 + k), (u8)lim(l, 1, 6), (u8)note_of(d[k_ % n] + (k_ >= n && chance(60) ? by : 0)), (u8)(k % 4 ? vl * 4 / 5 : vl)); k_++; m++; }
            n = m; for (int i = 0; i < n; i++) a[i] = o[i]; for (int i = 0; i < n0 && i < n; i++) o[i].n = 0;
        } else for (int i = 1; i < n; i++) a[i].n = (u8)lim(note_of(how == 1 ? d[n - 1 - i] : how == 0 ? i * 2 >= n ? d[i] + by * (2 + (w >> 3)) : d[i] + (chance(30) ? by : 0) : 2 * d[0] - d[i]), 0, 127);
        for (int i = 0; i < n; i++) { if (!(a[i].at & 3) || a[i].len >= 4) a[i].n = (u8)note_of(p == BASS && !(a[i].at & 15) ? c + deg_of(a[i].n, &(int){0}) - mod_(deg_of(a[i].n, &(int){0})) : to_chord(deg_of(a[i].n, &(int){0}), c, i & 1)); a[i].n = (u8)fold(p, a[i].n); }
    }
    if (n == n0) { int same = 1; for (int i = 0; i < n; i++) if (a[i].at != o[i].at || a[i].n != o[i].n) same = 0; if (same && p != DRUMS) { const int i = n - 1; a[i].n = (u8)fold(p, note_of(to_chord(deg_of(a[i].n, &(int){0}) + 2, c, 1))); } }
    for (int i = 0; i < n; i++) a[i].vel &= 127; return n;
}
static int bend_(ev_t *a, int n, int si, int p, int b, u8 how)
{
    const int busy = busy_(how), reach = reach_(how), ends = ends_(how), at0 = b * 16, c = chord(si)[b]; if (!how) return n; seed((u32)(p * 8 + b) + 5u, (u32)si + 9u, 13u); ev_t o[BAR_N]; const int n0 = n; for (int i = 0; i < n; i++) o[i] = a[i];
    if (busy < 0) {                                          /* fewer: the ones that matter least go, a chord as one thing, and the one before holds on over the gap */
        const int h = hits_in(a, n); int left = busy == -1 ? (h * 2 + 2) / 3 : busy == -2 ? (h + 2) / 3 : 1; if (left >= h && h > 1) left = h - 1;
        for (int go_ = h - left; go_ > 0 && n > 1; go_--) {
            int low = 999, at = -1; for (int i = 0; i < n; i++) { const int w = weigh(&a[i], p); if (w < low || (w == low && a[i].at > at)) { low = w; at = a[i].at; } } int len = 0, k = -1;
            if (p == DRUMS) { for (int i = 0; i < n; i++) if (a[i].at == at && weigh(&a[i], p) == low) { n = cut_(a, n, i); break; } if (hits_in(a, n) > h - (h - left - go_ + 1)) go_++; continue; }
            for (int i = 0; i < n;) if (a[i].at == at) { if (a[i].len > len) len = a[i].len; n = cut_(a, n, i); } else i++;
            for (int i = 0; i < n; i++) if (a[i].at < at && (k < 0 || a[i].at > a[k].at)) k = i; if (k >= 0) { const int from = a[k].at; for (int i = 0; i < n; i++) if (a[i].at == from && a[i].at + a[i].len >= at - 2) a[i].len = (u8)lim(at + len - a[i].at, 1, 32); }
        }
    }
    for (int r = 0; r < busy; r++) {                         /* more */
        if (p == DRUMS) {
            static const u8 K[3][6] = {{2, 6, 10, 14, 0, 0}, {3, 7, 11, 15, 0, 0}, {7, 9, 13, 10, 0, 0}}; for (int i = 0; i < 4; i++) { const int d = r < 2 ? 42 : i == 3 ? 36 : 38, at = at0 + K[r][i]; if (!there(a, n, at, d)) n = in_(a, n, (ev_t)EV_((u8)at, 1, (u8)d, (u8)(d == 42 ? 58 : d == 36 ? 80 : 46))); }
        } else for (int k = p == PADS ? 1 : 2; k; k--) {     /* the longest is struck again half way: a chord as it is, a line's note on its neighbour */
            int best = -1, room = 0; for (int i = 0; i < n; i++) { int to = at0 + 16; for (int j = 0; j < n; j++) if (a[j].at > a[i].at && a[j].at < to) to = a[j].at; if (to - a[i].at > room) { room = to - a[i].at; best = a[i].at; } }
            if (best < 0 || room < 2) break; const int at = best + (room > 3 ? (room / 2 + 1) & ~1 : 1), m = n; for (int i = 0; i < m && n < BAR_N; i++) if (a[i].at == best) { ev_t e = a[i]; e.at = (u8)at; e.len = (u8)lim(at0 + 16 - at < room - (at - best) ? at0 + 16 - at : room - (at - best), 1, 8); e.vel = (u8)lim((e.vel & 127) * 4 / 5, 20, 127); if (p != PADS) { const int d = deg_of(e.n, &(int){0}); e.n = (u8)fold(p, note_of(p == BASS ? to_chord(d + (chance(50) ? 2 : sc.n), c, 1) : at & 3 ? d + (chance(50) ? 1 : -1) : to_chord(d + 1, c, 1))); } if (a[i].at + a[i].len > at) a[i].len = (u8)(at - a[i].at); a[n++] = e; }
            sort(a, n);
        }
    }
    if (reach && p == PADS) for (int i = 0; i < n;) {        /* a chord opens: its low notes go up, or its high ones down */
        int j = i; while (j < n && a[j].at == a[i].at) j++; const int m = j - i; for (int k = 0; k < iabs(reach) && k < m; k++) { ev_t *e = reach > 0 ? &a[i + k] : &a[j - 1 - k]; const int v = e->n + (reach > 0 ? 12 : -12); if (v >= 40 + g.key_by && v < 90 + g.key_by) e->n = (u8)v; } i = j;
    }
    if (reach && p != PADS && p != DRUMS && n) {             /* a line's steps from its middle, drawn in or stretched */
        int mid = 0; for (int i = 0; i < n; i++) mid += deg_of(a[i].n, &(int){0}) * 4; mid = (mid + n / 2) / n; for (int i = 0; i < n; i++) { const int d = deg_of(a[i].n, &(int){0}), x = (d * 4 - mid) * (3 + reach) / 3; int v = (mid + x + (mid + x < 0 ? -2 : 2)) / 4; if (reach > 0 && v == d) v += i % 2 ? reach : -reach; if (!(a[i].at & 3) && v != d) v = to_chord(v, c, x > 0); a[i].n = (u8)lim(note_of(v), (p == BASS ? 24 : 40) + g.key_by, (p == BASS ? 60 : 96) + g.key_by); }
    }
    if (ends && n) {
        if (p == DRUMS) {                                    /* 1 no fill: its last beat as its others. 2 a fill */
            for (int i = 0; i < n;) if (a[i].at >= at0 + 12 && !(a[i].n == 42)) n = cut_(a, n, i); else i++;
            if (ends == 1) { if (!there(a, n, at0 + 12, 38)) n = in_(a, n, (ev_t)EV_((u8)(at0 + 12), 1, 38, 100)); } else for (int k = 0; k < 4; k++) n = in_(a, n, (ev_t)EV_((u8)(at0 + 12 + k), 1, (u8)(k > 1 ? 38 : k ? 45 : 38), (u8)(74 + k * 12)));
        } else if (p == PADS) { const int last = a[n - 1].at; for (int i = 0; i < n; i++) if (a[i].at == last) a[i].len = (u8)(ends == 1 ? at0 + 16 - last : lim(a[i].len / 3, 1, 2)); }
        else { ev_t *e = &a[n - 1]; int d = deg_of(e->n, &(int){0}), k = 0; if (ends == 1) { while (k < sc.n && mod_(d - k) != c && mod_(d + k) != c) k++; d = mod_(d - k) == c ? d - k : d + k; e->len = (u8)lim(at0 + 16 - e->at, 1, 16); } else { do { d += k & 1 ? -(k + 1) : k + 1; k++; } while (k < 2 * sc.n && (mod_(d) == c || !in_chord(d, c))); } e->n = (u8)fold(p, note_of(d)); }      /* 1 it comes to rest, 2 it leaves off asking */
    }
    for (int i = 0; i < n; i++) { int same = 0; for (int j = 0; j < n0; j++) same |= o[j].at == a[i].at && o[j].n == a[i].n && o[j].vel & MINE; if (!same) a[i].vel &= 127; }
    return n;
}

#include "riff.c"
/* ---- the part's bars, each from where it comes ---- */
static void write_part(int si, int p, int go);
/* (a version of the drums is a step to one side on their map: drum_dx) */
static void written(int si, int p, int go, int w, ev_t *to, int *n)      /* the whole part, the w-th way */
{
    static const i8 STEP[8][2] = {{0, 0}, {26, 10}, {-24, 16}, {14, -30}, {-34, -20}, {44, 34}, {-10, 48}, {52, -26}}; part_t *a = &g.s[si].p[p]; const u8 was = a->seed, line = line_b; a->seed = (u8)(a->seed + w); if (p == DRUMS && w) { drum_dx = STEP[w & 7][0] + (w >> 3) * 17; drum_dy = STEP[w & 7][1] - (w >> 3) * 13; }
    W = to; wn = 0; write_part(si, p, go); if (p == DRUMS) drums_more(si, w); sort(W, wn); *n = wn; a->seed = was; drum_dx = drum_dy = 0; if (w) line_b = line;
}
static int taken_up(ev_t *a, int m, int si, int p, int b)    /* what you played over this bar, as this part has it: in its own range, on the chord where it counts, and each time round a little further from you. The drums add it to what they have */
{
    const ev_t *q = hk.e[b]; if (p == DRUMS) { for (int i = 0; i < hk.n[b]; i++) if (!there(a, m, q[i].at, q[i].n)) { ev_t e = q[i]; e.vel &= 127; m = in_(a, m, e); } return m; }
    m = hk.n[b]; for (int i = 0; i < m; i++) { a[i] = q[i]; a[i].vel = (u8)lim((q[i].vel & 127) * 4 / 5, 20, 127); off_to(&a[i], 0); int off; const int d = deg_of(q[i].n, &off); a[i].n = (u8)fold(p, !(a[i].at & 3) || a[i].len >= 4 ? note_of(to_chord(d, chord(si)[b], i & 1)) : q[i].n); }
    if (p != PADS) for (int i = 0; i + 1 < m;) { if (a[i + 1].at == a[i].at) { if (p == BASS ? a[i + 1].n < a[i].n : a[i + 1].n > a[i].n) a[i] = a[i + 1]; for (int j = i + 1; j + 1 < m; j++) a[j] = a[j + 1]; m--; } else { if (a[i].at + a[i].len > a[i + 1].at) a[i].len = (u8)(a[i + 1].at - a[i].at); i++; } }      /* (a line is one note at a time) */
    return hk.age > 1 ? vary_(a, m, si, p, b, hk.age - 1) : m;
}
static void bars_of(int si, int p, int go)                   /* into bk, bn */
{
    static ev_t first[BAKED], other_[BAKED]; ev_t *to = bk(si)[p]; int n0, nw = 0, w_ = -1, plain = 1; const int bars = g.s[si].bars, c0 = cell_(si, p, 0); for (int b = 0; b < bars; b++) if (g.b.way[c0 + b] | g.b.bend[c0 + b] | g.b.id[c0 + b]) plain = 0; const int took = hk_here(si) && hk_by(si) == p; if (took || riffs(p)) plain = 0;
    written(si, p, go, 0, plain ? to : first, &n0); if (plain) { bn(si)[p] = (u8)n0; leaning(si, p, to, n0); return; }
    int n = 0;
    for (int b = 0; b < bars; b++) {
        const int c = c0 + b, w = g.b.way[c], own = g.b.flag[c] & C_OWN; ev_t a[BAR_N]; int m = 0; if (n >= BAKED) break;
        if (g.b.id[c]) { const ev_t *q = &g.b.pool[block_at(g.b.id[c])]; m = q->vel; for (int i = 0; i < m; i++) { a[i] = q[1 + i]; a[i].at = (u8)(a[i].at + b * 16); } if (own && w) m = vary_(a, m, si, p, b, w); }
        else {
            for (int i = 0; i < n0 && m < BAR_N; i++) if (first[i].at >> 4 == b) a[m++] = first[i];
            if (w) {                                         /* by turns the part written again, and this bar turned about */
                const int again = p == DRUMS ? w : w & 1 ? (w + 1) / 2 : 0; ev_t z[BAR_N]; int k = m, same = 1; for (int i = 0; i < m; i++) z[i] = a[i];
                if (again) { if (again != w_) { written(si, p, go, again, other_, &nw); w_ = again; } k = 0; for (int i = 0; i < nw && k < BAR_N; i++) if (other_[i].at >> 4 == b) z[k++] = other_[i]; same = k == m; for (int i = 0; same && i < m; i++) same = z[i].at == a[i].at && z[i].n == a[i].n; }
                if (!k) { const int b2 = b ? b - 1 : bars - 1; for (int i = 0; i < n0 && k < BAR_N; i++) if (first[i].at >> 4 == b2) { z[k] = first[i]; z[k++].at = (u8)((first[i].at & 15) + b * 16); } same = 1; }      /* (a bar's rest: something from the one before) */
                m = k; for (int i = 0; i < k; i++) a[i] = z[i]; if (same || (p == PADS && again > 3) || (p == BASS && again > 5)) m = vary_(a, m, si, p, b, w);
            }
        }
        const int mine_ = took && hk.n[b] && !g.b.id[c], rf = riffs(p) && !g.b.id[c] && !mine_; if (rf) m = riff_(a, m, si, p, b, w); if (mine_) m = taken_up(a, m, si, p, b); else if (own || !g.b.id[c]) m = bend_(a, m, si, p, b, g.b.bend[c]);
        if (!g.b.id[c]) leaning(si, p, a, m);
        if (p != DRUMS && p != PADS && m && (w || g.b.bend[c] || own || took || riffs(p) || (b && (g.b.way[c - 1] || g.b.bend[c - 1] || g.b.flag[c - 1] & C_OWN)))) for (int i = 0; i < n; i++) if (to[i].at + to[i].len > a[0].at) to[i].len = (u8)(a[0].at - to[i].at);      /* one line: a note from the bar before ends where this one starts */
        for (int i = 0; i < m && n < BAKED; i++) { if (a[i].at + a[i].len > bars * 16) a[i].len = (u8)(bars * 16 - a[i].at); to[n++] = a[i]; }
    }
    sort(to, n); bn(si)[p] = (u8)n;
}

/* ---- what is done to them. The one who asks has called mark(), and bakes after ---- */
static int part_bar(int si, int p, int b, ev_t *a)           /* a bar as it is heard now, at from the bar */
{
    const ev_t *e = rb[si]->e[p]; int m = 0; for (int i = 0; i < rb[si]->n[p] && m < BAR_N; i++) if (e[i].at >> 4 == b) { a[m] = e[i]; a[m++].at &= 15; } return m;
}
static int kept_any(int si, int b) { int any = 0; for (int p = BASS; p < PARTS; p++) any |= g.b.id[cell_(si, p, b)]; return any; }      /* something with a pitch is */
static void chord_kept(int si, int b)                        /* its chord stays while something with a pitch does */
{
    const int any = kept_any(si, b); u8 *q = &g.b.ch[si * BARS + b]; if (!any) { if (!(*q & CH_YOURS)) *q = 0; } else if (!*q) *q = (u8)(rb[si]->c[b] + 1); if (any) g.own_key |= 1;
}
static int lock_(int si, int p, int b, int on)               /* 0: no room */
{
    const int c = cell_(si, p, b); if (!on) { if (!(g.b.flag[c] & C_LOCK)) return 1; if (g.b.flag[c] & C_OWN) g.b.flag[c] = C_OWN; else let_go_of(c); chord_kept(si, b); return 1; }
    if (g.b.flag[c] & C_LOCK) return 1; ev_t a[BAR_N]; const int n = part_bar(si, p, b, a), own = g.b.flag[c] & C_OWN; if (!keep_bar(c, a, n, C_LOCK | own)) return 0; if (own) g.b.way[c] = g.b.bend[c] = 0; chord_kept(si, b); return 1;
}
static int yours_(int si, int p, int b, ev_t *a, int n, int flag)      /* these notes are the bar now */
{
    const int c = cell_(si, p, b); if (!keep_bar(c, a, n, C_OWN | flag)) return 0; g.b.way[c] = g.b.bend[c] = 0; chord_kept(si, b); return 1;
}
static void made_again(int si, int p, int b) { const int c = cell_(si, p, b); if (g.b.flag[c] & C_OWN) { let_go_of(c); g.b.way[c] = g.b.bend[c] = 0; chord_kept(si, b); } }
static int as_bar(int si, int p, int b, int s2, int b2, int fit)      /* it becomes that other bar. fit: moved to the chord here */
{
    ev_t a[BAR_N]; const int n = part_bar(s2, p, b2, a); if (fit && p != DRUMS) { const int m = near_(rb[si]->c[b] - rb[s2]->c[b2]); if (m) for (int i = 0; i < n; i++) { int off; const int d = deg_of(a[i].n, &off); a[i].n = (u8)lim(note_of(d + m) + off, 0, 127); a[i].vel &= 127; } }
    return yours_(si, p, b, a, n, 0);
}
static void bars_drop(int si)                                /* the section goes, and all that was kept in it */
{
    for (int i = 0; i < PARTS * BARS; i++) { const int c = si * PARTS * BARS + i; let_go_of(c); g.b.way[c] = g.b.bend[c] = 0; } for (int b = 0; b < BARS; b++) g.b.ch[si * BARS + b] = 0;
}
