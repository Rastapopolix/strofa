/* From phrases to a song: the key, the chords, how a phrase grows, and what each part adds of its own. Part of strofa.c's unit. */
#define GEN_AB_N 14
#include "gen_grids.h"
#include "gen_atlas_banks.h"

#include "scales.h"
/* The scale the song is in, made ready by scale_in(): n steps, and what a chord on each of them is. Seven steps stack thirds as ever (a step, the third and the fifth from it).
 * With five, six, eight or twelve a chord takes the scale's own notes nearest a third and a fifth, so what is made up never leaves the scale. */
static struct { u8 n, minor, roots, rt[8], third[12], fifth[12], as[12]; const u8 *key; } sc = {7, 0, 0, {0}, {0}, {0}, {0}, SCALE_[0].key};      /* rt: the steps a chord may stand on; as: which of a major or minor key's seven it moves like */
static int tun_[128];                                        /* each key's pitch, in tenths of a cent from key 0: the interrupt reads it */
static int minor_(const scale_t *c) { int m = 0, M = 0; for (int i = 0; i < c->n; i++) { m |= c->key[i] == 3; M |= c->key[i] == 4; } return c->n == 7 ? c->key[2] == 3 : m && !M; }
static int gap_(int a, int b) { return (sc.key[(a + b) % sc.n] + 12 - sc.key[a]) % 12; }      /* from step a to the one b above it, in keys */
static void tune_in(void)
{
    static int was = -1; const int now = g.scale << 16 | g.tune << 8 | g.key; if (now == was) return; was = now; const scale_t *c = &SCALE_[g.scale]; const tune_t *t = &TUNE_[g.tune]; const int home = 60 + g.key;
    for (int n = 0; n < 128; n++) {
        int d = (n - home) * 1000, k = (n - g.key + 120) % 12; for (int i = 0; i < c->n; i++) if (c->key[i] == k) d += c->off[i] * 10;      /* the scale's own tuning of its steps; then the nearest note of TUNE */
        if (t->n) {
            const int per = t->at ? t->at[t->n] : 12000; int o = 0, best = 99999, to = d, x = d; while (x < 0) { x += per; o--; } while (x >= per) { x -= per; o++; }
            for (int i = 0; i <= t->n; i++) { const int y = t->at ? t->at[i] : (12000 * i + t->n / 2) / t->n; if (iabs(y - x) < best) { best = iabs(y - x); to = o * per + y; } }
            d = to;
        }
        tun_[n] = home * 1000 + d;
    }
}
static void scale_in(void)
{
    static const u8 AS[12] = {0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6}, SEVEN[7] = {0, 2, 4, 5, 7, 9, 11}; static int was = -1; if (g.scale == was) return; was = g.scale;
    const scale_t *c = &SCALE_[g.scale]; const int n = c->n; sc.n = (u8)n; sc.key = c->key; sc.minor = (u8)minor_(c); sc.roots = (u8)(n == 12 ? 7 : n); for (int i = 0; i < sc.roots; i++) sc.rt[i] = n == 12 ? SEVEN[i] : (u8)i;
    for (int i = 0; i < n; i++) {
        int a = 2, b = 4; sc.as[i] = n == 7 ? (u8)i : AS[c->key[i]];
        if (n == 12) { a = i == 2 || i == 4 || i == 9 || i == 11 ? 3 : 4; b = i == 11 ? 6 : 7; }
        else if (n != 7) { int e = 99; for (int q = 1; q < n; q++) { const int x = iabs(gap_(i, q) * 2 - 7); if (x < e) { e = x; a = q; } } e = 99; for (int q = a + 1; q < n; q++) { const int x = iabs(gap_(i, q) - 7); if (x <= e) { e = x; b = q; } } }
        sc.third[i] = (u8)a; sc.fifth[i] = (u8)b;
    }
}
/* A song that was moved to another key (transpose.c) is made as it was, only higher or lower: steps are counted from the keynote it had, moved as far (base_), and heights that the parts keep to move too (+ g.key_by) */
static int base_(void) { return (g.key - g.key_by + 24) % 12 + g.key_by; }
static int deg_of(int n, int *off)                           /* a note as steps of the scale from the key's lowest, and what is left over */
{
    int k = n - base_(), o = 0, i = sc.n - 1; while (k < 0) { k += 12; o--; } while (k > 11) { k -= 12; o++; }
    while (i && sc.key[i] > k) i--;
    if (off) *off = k - sc.key[i];
    return o * sc.n + i;
}
static int note_of(int d) { int o = 0; while (d < 0) { d += sc.n; o--; } while (d >= sc.n) { d -= sc.n; o++; } return lim(base_() + 12 * o + sc.key[d], 0, 127); }
static int mod_(int d) { d %= sc.n; return d < 0 ? d + sc.n : d; }
static int tone_(int c, int k) { return c + (k == 1 ? sc.third[c] : k == 2 ? sc.fifth[c] : k == 3 ? sc.n : k == 4 ? sc.n + sc.third[c] : 0); }      /* the chord on step c: its root, third, fifth, and the first two again */
static int near_(int m) { return m > sc.n / 2 ? m - sc.n : m < -(sc.n / 2) ? m + sc.n : m; }      /* a move from chord to chord, the short way */
static int in_chord(int d, int c) { d = mod_(d - c); return d == 0 || d == sc.third[c] || d == sc.fifth[c]; }
static int to_chord(int d, int c, int up) { for (int k = 0; k < sc.n; k++) { const int a = up ? d + k : d - k, b = up ? d - k : d + k; if (in_chord(a, c)) return a; if (in_chord(b, c)) return b; } return d; }
static int dim(int c) { return gap_(c, sc.fifth[c]) == 6; }

/* The key of what was played: how well its notes, by how long they last, match what a listener expects of each key
 * (Krumhansl and Kessler's ratings), with the note it ends on counting for the key */
static void find_key(const phrase_t *only)               /* only: of this one phrase */
{
    static const float M[2][12] = {{6.35f,2.23f,3.48f,2.33f,4.38f,4.09f,2.52f,5.19f,2.39f,3.66f,2.29f,2.88f}, {6.33f,2.68f,3.52f,5.38f,2.60f,3.53f,2.54f,4.75f,3.98f,2.69f,3.34f,3.17f}};
    float w[12] = {0}, best = -1.0e9f, all = 0.f; int last = -1, low = -1, first = -1;
    for (int p = BASS; p < PARTS; p++) if (only ? p == LEAD : g.s[0].p[p].mine & 1) {
        const phrase_t *f = only ? only : &g.s[0].p[p].ph; for (int i = 0; i < f->n; i++) { float v = (float)lim(f->e[i].len, 1, 8) * (f->e[i].at % 4 ? 1.f : 1.4f); w[f->e[i].n % 12] += v; all += v; }
        if (f->n && (p == LEAD || last < 0)) { last = f->e[f->n - 1].n % 12; first = f->e[0].n % 12; } if (f->n && p == BASS) low = f->e[0].n % 12;
    }
    if (all <= 0.f) { if (!only) for (int p = BASS; p < PARTS; p++) if (g.s[0].p[p].mine == M_BEAT) { g.key = 0; g.scale = 1; } return; }      /* only rhythms so far: C minor, as a new song, whatever key they were tapped on */
    for (int m = 0; m < 2; m++) for (int k = 0; k < 12; k++) {
        float s = 0.f, mean = m ? 3.709f : 3.483f; for (int i = 0; i < 12; i++) s += w[(k + i) % 12] / all * (M[m][i] - mean);
        if (last == k) s += .35f; if (first == k) s += .25f; if (low == k) s += .7f;
        for (int i = 0; i < 12; i++) { int in = 0; for (int j = 0; j < 7; j++) in |= SCALE_[m].key[j] == i; if (!in) s -= 2.2f * w[(k + i) % 12] / all; }      /* a note outside it counts against */
        if (s > best) { best = s; g.key = (u8)k; g.scale = (u8)m; }
    }
}

/* ---- the drum map: Grids' (ALL), or one of ATLAS's genre banks ---- */
static int drum_dx, drum_dy;                                 /* (bars.c) */
static int map_level(const sec_t *s, int x, int y, int step, int part)
{
    const u8 (*n)[96] = s->bank && s->bank < GEN_AB_N ? GEN_ATLAS_BANK[s->bank - 1] : GEN_GRIDS_NODE;
    int i = x >> 6, j = y >> 6, fx = x << 2 & 255, fy = y << 2 & 255, o = part * 32 + (step * 2 & 31);
    int a = n[i * 5 + j][o], b = n[(i + 1) * 5 + j][o], c = n[i * 5 + j + 1][o], d = n[(i + 1) * 5 + j + 1][o];
    a = (a * (255 - fx) + b * fx) >> 8; c = (c * (255 - fx) + d * fx) >> 8; return (a * (255 - fy) + c * fy) >> 8;
}
static int thin(const sec_t *s, int part)                    /* how full the drums are here, by what the section is for */
{
    int d = s->dens; if (s->kind == K_LIFT) d += 14; if (s->kind == K_CONTRAST) d -= 6; if (s->kind == K_BREAK) d = part == 2 ? d - 12 : 0;
    return lim(d, 0, 100);
}
#include "spot.c"
static int drum_level(const sec_t *s, int step, int part) { const spot_t *o = spot_((int)(s - g.s)); return map_level(s, lim(o->x + drum_dx, 0, 255), lim(o->y + drum_dy, 0, 255), step, part); }
static int hit(const sec_t *s, int step, int part) { int d = thin(s, part), l = drum_level(s, step & 15, part); return d && l > 255 - d * 255 / 100 ? l > 192 ? 2 : 1 : 0; }

/* ---- writing notes ---- */
static ev_t *W; static int wn;                               /* where bake() is writing, and how many so far */
static void put(int at, int len, int n, int vel) { if (wn < BAKED && at >= 0 && at < BARS * 16 && len > 0) W[wn++] = (ev_t)EV_((u8)at, (u8)lim(len, 1, 127), (u8)lim(n, 0, 127), (u8)vel); }
static void sort(ev_t *e, int n) { for (int i = 1; i < n; i++) { ev_t t = e[i]; int j = i; while (j && (e[j - 1].at > t.at || (e[j - 1].at == t.at && e[j - 1].n > t.n))) { e[j] = e[j - 1]; j--; } e[j] = t; } }
static void tight(phrase_t *f) { sort(f->e, f->n); for (int i = 0; i + 1 < f->n; i++) if (f->e[i + 1].at > f->e[i].at && f->e[i].at + f->e[i].len > f->e[i + 1].at) f->e[i].len = (u8)(f->e[i + 1].at - f->e[i].at); }      /* one line: a note ends where the next starts */
static int chord_at(int s, int at) { return chord(s)[(at >> 4) % BARS]; }

/* How a phrase grows. unit 1 is the answer: it opens as the phrase did and turns away; unit 3 the ending: it opens the
 * same and walks home. stray says how early it turns away, and how far; 0 is the phrase again, note for note. */
enum { U_SAME, U_ANSWER, U_AGAIN, U_ENDING };
static void grow_unit(const phrase_t *f, phrase_t *o, int unit, int stray, u32 sd)
{
    *o = *f; if (!stray || unit == U_SAME || (unit == U_AGAIN && stray < 55) || f->n < 2) return;
    seed(sd, (u32)unit, f->n); const int all = f->bars * 16; int n = f->n;
    if (unit == U_AGAIN) {                                   /* the phrase again, with an ornament or two */
        for (int i = 0; i + 1 < o->n && o->n < NOTES - 1; i++) if (o->e[i].len >= 4 && chance(stray / 2)) {
            int d = deg_of(o->e[i].n, 0), t = deg_of(o->e[i + 1].n, 0); ev_t e = o->e[i]; e.at = (u8)(e.at + e.len - 2); e.len = 2; e.n = (u8)note_of(d + (t > d ? 1 : -1)); e.vel = (u8)(e.vel * 3 / 4);
            o->e[i].len -= 2; for (int j = o->n; j > i + 1; j--) o->e[j] = o->e[j - 1]; o->e[i + 1] = e; o->n++; i++;
        }
        return;
    }
    int from = all - all * (unit == U_ENDING ? 34 + stray / 4 : 28 + stray * 45 / 100) / 100; from = (from + 2) & ~3;      /* where it turns away: on a beat */
    int a = 0; while (a < n && f->e[a].at < from) a++;
    if (a >= n) a = n - 1; if (a < 1) a = 1;
    int d[NOTES], off = 0; for (int i = 0; i < n; i++) d[i] = deg_of(f->e[i].n, &off);
    if (unit == U_ANSWER) {
        int how = pick(stray > 25 ? 4 : 2), by = chance(50) ? 1 : -1; if (stray > 50 && chance(60)) by *= 2; int mid = 0; for (int i = 0; i < n; i++) mid += d[i]; mid /= n;
        if (d[a] > mid + 2 && by > 0) by = -by; if (d[a] < mid - 2 && by < 0) by = -by;           /* a high tail falls, a low one rises */
        for (int i = a; i < n; i++) {
            int v = how == 2 ? 2 * d[a] - d[i] : how == 3 ? d[n - 1 - (i - a)] : d[i] + by;      /* moved along the scale; turned over; or back to front */
            if (how == 2) v += by; o->e[i].n = (u8)note_of(v);
        }
        if (stray > 65) for (int i = 1; i < a; i++) if (chance(stray - 50)) o->e[i].n = (u8)note_of(d[i] + by);
        int t = deg_of(o->e[n - 1].n, 0), m = mod_(t); if (m == 0) t += chance(50) ? 1 : -3; o->e[n - 1].n = (u8)note_of(t);      /* it is a question: it does not come home */
    } else {
        int last = n - 1; while (last > a && f->e[last].at >= all - 4) last--;                    /* room to breathe before it goes round */
        o->n = (u8)(last + 1); int t = d[a - 1], h = t; while (mod_(h)) h--; if (t - h > sc.n / 2) h += sc.n;      /* home: the nearest keynote */
        int left = last - a + 1; for (int i = a; i <= last; i++) { int to = left - 1 - (i - a), v = t >= h ? h + to : h - to; if (to > 3) v = d[i]; if (to == 1 && t == h) v = h + 1; o->e[i].n = (u8)note_of(v); }
        o->e[last].n = (u8)note_of(h); o->e[last].len = (u8)lim(all - o->e[last].at - 1, 2, 12); if (o->e[last].vel < 90) o->e[last].vel = 90;
    }
    if (stray > 45) for (int i = a; i + 1 < o->n && o->n < NOTES - 1; i++) if (o->e[i].len >= 6 && chance(stray - 30)) {      /* a long note becomes two */
        ev_t e = o->e[i]; int h = e.len / 2 & ~1; if (h < 2) continue; e.at = (u8)(e.at + h); e.len = (u8)(e.len - h); e.n = (u8)note_of(deg_of(e.n, 0) + (chance(50) ? 1 : -1));
        o->e[i].len = (u8)h; for (int j = o->n; j > i + 1; j--) o->e[j] = o->e[j - 1]; o->e[i + 1] = e; o->n++; i++;
    }
    for (int i = 1; i < o->n; i++) { while (o->e[i].n > o->e[i - 1].n + 14) o->e[i].n -= 12; while (o->e[i].n + 14 < o->e[i - 1].n) o->e[i].n += 12; }      /* no leap it can't sing */
}

/* A new section's tune, from the first section's */
static void turn_into(const phrase_t *f, phrase_t *o, int kind, u32 sd)
{
    *o = *f; if (!f->n) return; seed(sd, (u32)kind * 31u, 5); const int all = f->bars * 16; int d[NOTES], mean = 0; for (int i = 0; i < f->n; i++) { d[i] = deg_of(f->e[i].n, 0); mean += f->e[i].n; } mean /= f->n;
    if (kind == K_LIFT) {                                    /* higher, and busier: the tune you know, with its arms up */
        int up = 2 + pick(3); if (mean < 64 + g.key_by) up += 3; if (mean > 76 + g.key_by) up = 2;
        for (int i = 0; i < f->n; i++) { o->e[i].n = (u8)note_of(d[i] + up); o->e[i].vel = (u8)lim(o->e[i].vel + 12, 1, 127); }
        for (int i = 0; i < o->n && o->n < NOTES - 1; i++) if (o->e[i].len >= 4 && chance(60)) { ev_t e = o->e[i]; int h = e.len >= 8 ? 4 : 2; e.at = (u8)(e.at + e.len - h); e.len = (u8)h; o->e[i].len = (u8)(o->e[i].len - h); e.n = (u8)note_of(deg_of(e.n, 0) + (chance(70) ? 1 : 2)); for (int j = o->n; j > i + 1; j--) o->e[j] = o->e[j - 1]; o->e[i + 1] = e; o->n++; i++; }
    } else if (kind == K_CONTRAST) {                         /* its second half first, turned over, with fewer and longer notes */
        int half = all / 2, k = 0, ax = d[0]; phrase_t t; memset(&t, 0, sizeof t); t.bars = f->bars;
        for (int i = 0; i < f->n; i++) { ev_t e = f->e[i]; e.at = (u8)((e.at + half) % all); if (e.at % 4 && e.at % 4 != 2) continue; if (e.at % 4 && chance(45)) continue; e.n = (u8)note_of(2 * ax - d[i] + 2); t.e[t.n++] = e; }
        if (!t.n) t.e[t.n++] = f->e[0]; sort(t.e, t.n);
        for (int i = 0; i < t.n; i++) { int to = i + 1 < t.n ? t.e[i + 1].at : all; if (to <= t.e[i].at) continue; t.e[i].len = (u8)lim(to - t.e[i].at, 1, 10); while (t.e[i].n < 55 + g.key_by) t.e[i].n += 12; while (t.e[i].n > 84 + g.key_by) t.e[i].n -= 12; o->e[k++] = t.e[i]; }
        o->n = (u8)k;
    } else {                                                 /* only its bones: what falls on the half bar, held */
        int k = 0; for (int i = 0; i < f->n; i++) { if (k && f->e[i].at < o->e[k - 1].at + 8) continue; o->e[k] = f->e[i]; o->e[k].vel = (u8)(f->e[i].vel * 3 / 4); k++; }
        for (int i = 0; i < k; i++) o->e[i].len = (u8)lim((i + 1 < k ? o->e[i + 1].at : all) - o->e[i].at, 1, 14);
        o->n = (u8)k;
    }
}

/* ---- half of what you played: its rhythm, or its notes ---- */
static const char *const LINE_R[6] = {"x..x..x...x.x...", "x...x.x...x.x.x.", "..x.x.x...x.x...", "x.....x.x...x...", "x..x...x..x.....", "x.x.x...x.....x."}, *const BASS_R[6] = {"", "x.....x...x.....", "..x...x...x...x.", "x...x...x...x...", "x...............", "x..x..x.x..x..x."};
static int pad_len(int how, int k) { return how == 0 ? k == 0 ? 16 : 0 : how == 1 ? k % 8 == 0 ? 7 : 0 : how == 2 ? k % 8 == 4 ? 2 : 0 : k == 0 ? 5 : k == 6 ? 4 : k == 12 ? 3 : 0; }
static int beat_(const phrase_t *f, int at, int *vel)        /* what the phrase begins here, going round: how long it is, 0 nothing */
{
    int l = 0; at %= f->bars * 16; *vel = 0; for (int i = 0; i < f->n; i++) if (f->e[i].at == at) { if (f->e[i].len > l) l = f->e[i].len; if ((f->e[i].vel & 127) > *vel) *vel = f->e[i].vel & 127; } return l;
}
static void on_a_beat(int si, int p, phrase_t *o)            /* the part's notes, in the order they were played, on a rhythm of ours. All of them are heard once before any comes again */
{
    const sec_t *s = &g.s[si]; const part_t *a = &s->p[p]; const phrase_t *f = &a->ph; u8 g0[NOTES + 1]; int n = 0; memset(o, 0, sizeof *o);
    for (int i = 0; i < f->n; i++) if (!i || f->e[i].at != f->e[i - 1].at) g0[n++] = (u8)i;      /* what was struck together stays together */
    g0[n] = f->n; if (!n) return; const int how = a->seed % 6;
    if (p == PADS) {                                         /* a chord a bar */
        int bars = 1; while (bars < n && bars < s->bars) bars *= 2; o->bars = (u8)bars;
        const int w = a->seed % 4, hits = w ? w == 3 ? 3 : 2 : 1, every = n <= bars * hits ? 0 : n <= bars * 4 ? 4 : n <= bars * 8 ? 2 : 1;      /* (too many for that: evenly, so that all of them fit) */
        for (int b = 0, i = 0; b < bars; b++) for (int k = 0, h = 0; k < 16; k++) {
            int l = every ? k % every ? 0 : every : pad_len(w, k); if (!l) continue; 
            for (int j = g0[i]; j < g0[i + 1] && o->n < NOTES; j++) o->e[o->n++] = (ev_t)EV_((u8)(b * 16 + k), (u8)l, f->e[j].n, (u8)(k ? 70 : 84));
            if (++h == hits || n > bars) { i = (i + 1) % n; if (n <= bars) break; }
        }
        return;
    }
    const char *r = p == BASS ? BASS_R[how ? how : 3] : LINE_R[how], *q = p == BASS ? r : LINE_R[(how + a->seed / 6 + 1) % 6]; int each = 0; for (int k = 0; k < 16; k++) each += (r[k] == 'x') + (q[k] == 'x');
    int bars = 2, dense = 0; if (n > each && s->bars >= 4) { bars = 4; each *= 2; } if (n > each) dense = n > bars * 8 ? 1 : 2;
    u8 at[65]; int m = 0; for (int k = 0; k < bars * 16; k++) if (dense ? k % dense == 0 : (k / 16 & 1 ? q : r)[k & 15] == 'x') at[m++] = (u8)k;
    at[m] = (u8)(bars * 16); o->bars = (u8)bars; for (int i = 0; i < m; i++) for (int j = g0[i % n]; j < g0[i % n + 1] && o->n < NOTES; j++) o->e[o->n++] = (ev_t)EV_(at[i], (u8)lim(at[i + 1] - at[i], 1, 6), f->e[j].n, (u8)(at[i] % 8 ? 80 : 98));
}

/* ---- the chords: of each bar's seven, the run that suits the notes in it, moves well, and starts and ends where it should ---- */
static float likes[BARS][8];                                 /* by sc.rt */
static void hear(const ev_t *e, int n, int bars, float much, int part)
{
    for (int i = 0; i < n; i++) for (int b = e[i].at >> 4; b < bars && b * 16 < e[i].at + e[i].len; b++) {
        int a = lim(e[i].at, b * 16, b * 16 + 15), z = lim(e[i].at + e[i].len, a + 1, b * 16 + 16), o, d = mod_(deg_of(e[i].n, &o)); float w = (float)lim(z - a, 1, 8) * (a % 4 ? 1.f : 1.5f) * (a % 16 ? 1.f : 1.3f) * much;
        for (int i_ = 0; i_ < sc.roots; i_++) { const int c = sc.rt[i_], r = mod_(d - c); likes[b][i_] += o ? 0.f : w * (r == 0 ? part == BASS && a % 16 == 0 ? 3.f : 1.f : r == sc.third[c] ? 1.f : r == sc.fifth[c] ? .75f : r == sc.n - 1 ? -.25f : -.6f); }
    }
}
#include "prog.c"
/* A track's chords: a run of one, two or four bars that suits all the bars it falls on, and leads back into its own beginning */
static void loop_chords(int si, int n, const float (*go_)[7], const float *often)
{
    const sec_t *s = &g.s[si]; float e[4][8], best = -1.0e9f; int c[4] = {0}, top[4] = {0}; const int R = sc.roots;
    for (int b = n; b < s->bars; b++) for (int k = 0; k < R; k++) likes[b % n][k] += likes[b][k];
    for (int b = 0; b < n; b++) {
        float m = 1.f; for (int k = 0; k < R; k++) { float a = iabs((int)(likes[b][k] * 16.f)) * (1.f / 16.f); if (a > m) m = a; }
        for (int k = 0; k < R; k++) { e[b][k] = likes[b][k] / m * 1.9f + often[sc.as[sc.rt[k]]] - (dim(sc.rt[k]) ? 1.5f : 0.f) + (s->cseed ? (float)pick(100) * .008f - .4f : 0.f) + (!b && !k ? .45f : 0.f); }
    }
    int all = 1; for (int b = 0; b < n; b++) all *= R;
    for (int i = 0; i < all; i++) {
        int q = i; float x = 0.f; for (int b = 0; b < n; b++) { c[b] = q % R; q /= R; x += e[b][c[b]]; }
        if (n > 1) for (int b = 0; b < n; b++) x += go_[sc.as[sc.rt[c[b]]]][sc.as[sc.rt[c[(b + 1) % n]]]] * .8f;
        if (n == 4 && c[0] == c[2] && c[1] == c[3]) x -= .5f;
        if (x > best) { best = x; for (int b = 0; b < n; b++) top[b] = c[b]; }
    }
    for (int b = 0; b < BARS; b++) chord(si)[b] = sc.rt[top[b % n]];
}
static int any_mine(const sec_t *s) { for (int p = BASS; p < PARTS; p++) if (s->p[p].mine && s->p[p].ph.n) return 1; return 0; }
static int any_notes(const sec_t *s) { for (int p = BASS; p < PARTS; p++) if (s->p[p].mine & 1 && s->p[p].ph.n) return 1; return 0; }      /* (a rhythm alone has no say in the chords) */
static int kept_chord(int si, int b) { const int c = g.b.ch[si * BARS + b] & 127; return c ? (c - 1) % sc.n : -1; }      /* the one it stays on, or -1 */
static const float MAJ[7][7] = {      /* from, to: how often one follows the other in songs, roughly */
    {-.5f, .15f, .0f, .5f, .5f, .5f, -1.f}, {0.f, -.6f, -.2f, .1f, .7f, 0.f, -.8f}, {-.2f, -.1f, -.6f, .4f, 0.f, .5f, -1.f}, {.45f, .2f, -.2f, -.5f, .6f, .2f, -.8f}, {.6f, -.3f, -.2f, .15f, -.5f, .5f, -1.f}, {.1f, .25f, .1f, .55f, .35f, -.5f, -.9f}, {.4f, -1.f, .1f, -.5f, -.3f, .1f, -1.f}};
static const float MIN[7][7] = {
    {-.5f, -.9f, .2f, .35f, .2f, .5f, .5f}, {0.f, -1.f, -.3f, 0.f, .4f, 0.f, 0.f}, {.1f, -.9f, -.6f, .3f, 0.f, .4f, .5f}, {.4f, -.8f, .1f, -.5f, .4f, .2f, .45f}, {.55f, -.9f, 0.f, .2f, -.5f, .4f, .1f}, {.25f, -.8f, .4f, .2f, .15f, -.5f, .6f}, {.55f, -1.f, .4f, .1f, 0.f, .4f, -.5f}};
/* LISTEN's: what you played over the section, a bar each, until it passes (listen.c). None of it is in the song */
enum { HK_OFF, HK_ROUND, HK_BAR, HK_N = 12, HL_WHEN = 0, HL_PULL, HL_BY, HL_HOLD };
static struct { u8 si, part, on, age, ch[BARS], n[BARS]; ev_t e[BARS][HK_N]; } hk;      /* on: it counts; age: how many rounds ago; ch: a bar's chord moved to suit you, from 1 */
static int hk_here(int si) { return hk.on && hk.si == si; }
static int hk_by(int si) { const int p = hk.part == DRUMS ? g.hear[HL_BY] ? DRUMS : -1 : g.hear[HL_BY] ? g.hear[HL_BY] : -1; return p > DRUMS && g.s[si].p[p].mine && g.s[si].p[p].ph.n ? -1 : p; }      /* the part that takes it up; -1 none: a part that is yours stays yours */
static void chords_found(int si, const ev_t *tune, int nt)
{
    static const float P[2][7] = {{.3f, 0.f, -.15f, .15f, .15f, .15f, -1.4f}, {.3f, -1.4f, .1f, .12f, .05f, .15f, .15f}};
    const sec_t *s = &g.s[si]; const int bars = s->bars, minor = sc.minor, R = sc.roots; static float best[BARS][8][8]; static u8 from[BARS][8][8];      /* the best way to be on c with p before it: two back, so it can tell a progression from a swing between two */
    for (int b = 0; b < BARS; b++) for (int c = 0; c < 8; c++) likes[b][c] = 0.f;
    for (int i = 0; i < nt; i++) hear(tune + i, 1, bars, tune[i].vel & MINE ? 1.f : .4f, LEAD);
    if (hk_here(si) && g.hear[HL_WHEN] == HK_ROUND && hk.part != DRUMS) for (int b = 0; b < bars; b++) hear(hk.e[b], hk.n[b], bars, (float)g.hear[HL_PULL] * .04f, hk.part);
    for (int p = BASS; p < PARTS; p++) if (p != LEAD && s->p[p].mine & 1 && s->p[p].on) { static phrase_t my; const phrase_t *f = yours(si, p); if (s->p[p].mine == M_NOTES) { on_a_beat(si, p, &my); f = &my; } static ev_t t[NOTES]; for (int u = 0; u * f->bars < bars; u++) { for (int i = 0; i < f->n; i++) { t[i] = f->e[i]; t[i].at = (u8)(t[i].at + u * f->bars * 16); } hear(t, f->n, bars, p == PADS ? 1.6f : p == BASS ? 1.5f : .6f, p); } }
    seed(s->cseed * 7u + 3u, (u32)si, s->kind);
    if (g.loop) {                                            /* a track keeps its loop from section to section, unless you play into one or ask for others */
        if (si && !s->cseed && !any_notes(s) && !hk_here(si)) for (int b = 0; b < BARS; b++) chord(si)[b] = found_[0][b]; else loop_chords(si, lim(g.loop, 1, bars), minor ? MIN : MAJ, P[minor]);
        return;
    }
    for (int b = 0; b < bars; b++) {
        float top = 1.f; for (int c = 0; c < R; c++) { float a = likes[b][c] < 0.f ? -likes[b][c] : likes[b][c]; if (a > top) top = a; }
        for (int k = 0; k < R; k++) {
            const int c = sc.as[sc.rt[k]]; float e = likes[b][k] / top * 1.9f + P[minor][c]; if (dim(sc.rt[k])) e -= 1.5f;
            if (s->cseed) e += (float)pick(100) * .008f - .4f;                                     /* OTHER CHORDS: each a little more or less likely */
            if (kept_chord(si, b) == sc.rt[k]) e += 100.f;                                          /* (the others lead to it, and on from it) */
            if (!b) e += s->kind == K_OWN ? c == 0 ? .55f : 0.f : s->kind == K_BREAK ? c == 5 ? .5f : c == 3 ? .4f : 0.f : c == 0 ? -.8f : c == 3 || c == 5 ? .5f : 0.f;      /* the first section starts at home, the others somewhere else */
            if (bars > 2 && b == bars / 2 - 1) e += c == 4 || (minor && c == 6) ? .5f : c == 0 ? -.5f : 0.f;      /* half way: a question */
            if (bars > 2 && b == bars - 2) e += c == 4 || (minor && c == 6) ? .4f : c == 3 ? .25f : c == 0 ? -.5f : 0.f;
            if (bars > 2 && b == bars - 1) e += c == 0 ? .9f : c == 4 || (minor && c == 6) ? .35f : 0.f;      /* and at the end, home, or the chord that wants it */
            for (int q = 0; q < R; q++) {
                best[b][q][k] = -1.0e9f; if (!b) { best[b][q][k] = q ? -1.0e9f : e; continue; }
                const float step_ = (minor ? MIN : MAJ)[sc.as[sc.rt[q]]][c] * .8f; if (b == 1) { best[b][q][k] = best[0][0][q] + e + step_; continue; }
                for (int f = 0; f < R; f++) { float x = best[b - 1][f][q] + e + step_ - (f == k ? .55f : 0.f) - (f == q && q == k ? .8f : 0.f); if (x > best[b][q][k]) { best[b][q][k] = x; from[b][q][k] = (u8)f; } }
            }
        }
    }
    int q = 0, c = 0; for (int i = 0; i < R; i++) for (int k = 0; k < R; k++) if (best[bars - 1][i][k] > best[bars - 1][q][c]) { q = i; c = k; }
    for (int b = bars - 1; b >= 0; b--) { chord(si)[b] = sc.rt[c]; int f = b > 1 ? from[b][q][c] : 0; c = q; q = f; }
    for (int b = bars; b < BARS; b++) chord(si)[b] = chord(si)[b % bars];
}

static void find_chords(int si, const ev_t *tune, int nt) { chords_found(si, tune, nt); for (int b = 0; b < g.s[si].bars; b++) { if (kept_chord(si, b) >= 0) chord(si)[b] = (u8)kept_chord(si, b); else if (hk_here(si) && hk.ch[b]) chord(si)[b] = (u8)((hk.ch[b] - 1) % sc.n); } prog_in(si); }

/* ---- what each part plays by itself ---- */
static void own_line(int si, int part, phrase_t *o, const phrase_t *beat)      /* no tune was played: two bars of one, on the chords. beat: its rhythm, if that was; its notes come next to each other, on the chord where it counts */
{
    const part_t *p = &g.s[si].p[part]; const char *const *R = LINE_R; const int all = beat && beat->bars > 2 ? beat->bars * 16 : 32, low = (part == COUNTER ? 52 : 60) + g.key_by, top = (part == COUNTER ? 72 : 81) + g.key_by; seed(p->seed + (part == COUNTER ? 51u : 11u), (u32)si, g.s[si].cseed); const char *r = R[pick(6)], *q = chance(60) ? r : R[pick(6)]; int d = 5 * sc.n + tone_(chord(si)[0], pick(3)), n = 0, l = 0, vl = 0; if (note_of(d) > top - 5) d -= sc.n;
    for (int at = 0; at < all && n < NOTES; at++) { if (beat ? !(l = beat_(beat, at, &vl)) : (at < 16 ? r : q)[at & 15] != 'x' || (at > 27)) continue; int c = chord_at(si, at); if (at) d += chance(70) ? chance(50) ? 1 : -1 : chance(50) ? 2 : -2; if (note_of(d) > top) d -= 3; if (note_of(d) < low) d += 3; if (at % 4 == 0) d = to_chord(d, c, chance(50)); o->e[n++] = (ev_t)EV_((u8)at, (u8)(beat ? l : 2), (u8)note_of(d), (u8)(beat ? vl : at % 8 ? 78 : 96)); }
    o->n = (u8)n; o->bars = (u8)(all / 16); if (beat) return; for (int i = 0; i < n; i++) o->e[i].len = (u8)lim((i + 1 < n ? o->e[i + 1].at : 32) - o->e[i].at, 1, 6);
}
static int root_note(int c, int was) { int n = (note_of(c + sc.n) - g.key_by) % 12 + 24, b = n, bd = 99; was -= g.key_by; for (; n < 47; n += 12) if (n >= 29) { int e = iabs(n - was) + (n > 43 ? 4 : 0); if (e < bd) { bd = e; b = n; } } return b + g.key_by; }
static void own_bass(int si, const phrase_t *beat)           /* beat: your rhythm for it; else one of ours */
{
    const char *const *R = BASS_R; const sec_t *s = &g.s[si]; const part_t *p = &s->p[BASS]; int how = p->seed % 6, was = 36 + g.key_by, vl = 0; if (beat) how = p->seed & 3 ? 1 + p->seed % 3 : 0; else if (s->kind == K_BREAK) how = 4; else if (s->kind == K_LIFT && p->seed < 6 && how != 2) how = 5; seed(p->seed + 23u, (u32)si, 9);
    for (int b = 0; b < s->bars; b++) {
        int c = chord(si)[b], r = root_note(c, was), nx = chord(si)[(b + 1) % s->bars], at[17], n = 0; was = r;
        for (int k = 0; k < 16; k++) if (beat ? beat_(beat, b * 16 + k, &vl) : how ? R[how][k] == 'x' : !k || (hit(s, k, 0) && !(k & 1))) at[n++] = k;
        at[n] = 16;
        for (int i = 0; i < n; i++) {
            int v = r; if (how == 3 && i) v = note_of(deg_of(r, 0) + (i < 3 ? tone_(c, i) : tone_(c, 2) + 1) - c); if (how == 2 && i & 1) v = r + 12; if (how == 5 && i == 4) v = r + 12;
            if (nx != c && i == n - 1 && i && (how == 3 || chance(p->stray))) { int to = deg_of(root_note(nx, r), 0); v = note_of(to + (deg_of(v, 0) > to ? 1 : -1)); }      /* it leans into the next chord */
            if (beat) { const int l = beat_(beat, b * 16 + at[i], &vl); put(b * 16 + at[i], l, v, vl); } else put(b * 16 + at[i], how == 2 ? 2 : how == 4 ? 15 : lim(at[i + 1] - at[i], 1, 6), v, at[i] ? 86 : 104);
        }
    }
}
static void own_pads(int si, const phrase_t *beat)
{
    const sec_t *s = &g.s[si]; const part_t *p = &s->p[PADS]; int how = p->seed % 4, was[3] = {55 + g.key_by, 60 + g.key_by, 64 + g.key_by}, rich = p->stray; if (beat) for (int i = 0; i < 3; i++) was[i] += p->seed % 4 == 1 ? 7 : p->seed % 4 == 2 ? -5 : p->seed % 4 == 3 ? 4 : 0; if (s->kind == K_BREAK) how = 0; if (s->kind == K_LIFT && !how) how = 1; seed(p->seed + 41u, (u32)si, 2);
    for (int b = 0; b < s->bars; b++) {
        const int ty = ctype(si)[b]; int c = chord(si)[b], best = 999, v[3] = {0}, t[3];
        for (int inv = 0; inv < 3; inv++) for (int o = 4; o < 6; o++) {                             /* the way to play it that moves the hand least */
            int d = o * sc.n; t[0] = d + ptone_(c, inv > 0 ? 3 : 0, ty); t[1] = d + ptone_(c, inv > 1 ? 4 : 1, ty); t[2] = d + ptone_(c, 2, ty); for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) if (t[j] > t[j + 1]) { int q = t[j]; t[j] = t[j + 1]; t[j + 1] = q; }
            int m = 0, lo = note_of(t[0]), hi = note_of(t[2]); for (int i = 0; i < 3; i++) m += iabs(note_of(t[i]) - was[i]); if (lo < 50 + g.key_by) m += 40; if (hi > 74 + g.key_by) m += 40; if (m < best) { best = m; for (int i = 0; i < 3; i++) v[i] = t[i]; }
        }
        int add = rich > 20 && chance(rich) ? c + sc.n - 1 : -1; if (ty) add = ty == PT_7 ? c + sc.n - 1 : ty == PT_9 ? c + sc.n + steps_up(c, 2) : -1; for (int i = 0; i < 3; i++) was[i] = note_of(v[i]);
        for (int k = 0; k < 16; k++) {
            int vl = k ? 70 : 80, l = beat ? beat_(beat, b * 16 + k, &vl) : pad_len(how, k); if (!l) continue;
            for (int i = 0; i < 3; i++) if (!i || v[i] != v[i - 1]) put(b * 16 + k, l, note_of(v[i]), vl);
            if (add >= 0) { int a = add + 4 * sc.n; while (a < v[0]) a += sc.n; int nn = note_of(a), near = 0; for (int i = 0; i < 3; i++) if (iabs(nn - note_of(v[i])) < (ty ? 1 : 2)) near = 1; if (!near && nn < (ty ? 84 : 77) + g.key_by) put(b * 16 + k, l, nn, 62); }
        }
    }
}
static int lead_busy(int si, int at) { for (int i = 0; i < bn(si)[LEAD]; i++) if (bk(si)[LEAD][i].at <= at && at < bk(si)[LEAD][i].at + (bk(si)[LEAD][i].len > 3 ? 2 : bk(si)[LEAD][i].len)) return 1; return 0; }
static void own_counter(int si)
{
    const sec_t *s = &g.s[si]; const part_t *p = &s->p[COUNTER]; int how = p->seed % 3, high = 0, n = bn(si)[LEAD]; for (int i = 0; i < n; i++) high += bk(si)[LEAD][i].n; high = n && high / n < 66 + g.key_by; seed(p->seed + 57u, (u32)si, 4);
    int base = (high ? 6 : 4) * sc.n;                               /* over a low tune, under a high one */
    if (s->kind == K_BREAK && how != 2) how = 2;
    if (how == 0) {                                          /* a broken chord, in the tune's gaps */
        static const u8 UP[4][4] = {{0,1,2,3}, {3,2,1,2}, {0,2,3,2}, {2,3,4,3}}; int w = pick(4), k = 0;
        for (int at = 0; at < s->bars * 16; at += 2) if (!lead_busy(si, at) || (p->stray > 70 && chance(p->stray - 60))) put(at, 2, note_of(base + tone_(chord_at(si, at), UP[w][k++ & 3])), at % 4 ? 62 : 74);
    } else if (how == 1) {                                   /* it echoes the end of what the tune just said */
        for (int i = 0; i < n; i++) {
            const ev_t *e = &bk(si)[LEAD][i]; int end = e->at + lim(e->len, 1, 4), next = i + 1 < n ? bk(si)[LEAD][i + 1].at : s->bars * 16; if (next - end < 4) continue;
            int from = i > 1 ? i - 2 : 0, t0 = bk(si)[LEAD][from].at, at0 = (end + 1) & ~1;
            for (int j = from; j <= i; j++) { int at = at0 + bk(si)[LEAD][j].at - t0; if (at + 1 >= next || at >= s->bars * 16) break; int d = deg_of(bk(si)[LEAD][j].n, 0) + (high ? sc.n : -sc.n); d = to_chord(d, chord_at(si, at), j & 1); put(at, 2, note_of(d), 66); }
        }
    } else {                                                 /* one long note a bar, moving as little as it can */
        int d = base + tone_(chord(si)[0], 4); for (int b = 0; b < s->bars; b++) { d = to_chord(d, chord(si)[b], b & 1); put(b * 16 + (b & 1 ? 0 : 4), b & 1 ? 14 : 11, note_of(d), 68); }
    }
}
static void own_drums(int si)
{
    const sec_t *s = &g.s[si]; const part_t *p = &s->p[DRUMS]; seed(p->seed + 71u, (u32)si, 6);
    int fill = !g.dr_fill && p->stray > 8 && s->kind != K_BREAK, long_ = p->stray > 60 ? 8 : 4;
    for (int b = 0; b < s->bars; b++) for (int k = 0; k < 16; k++) {
        int at = b * 16 + k, run = fill && b == s->bars - 1 && s->bars > 1 && k >= 16 - long_, h;
        if (run) { if (k % 2 == 0 || chance(p->stray)) put(at, 1, k >= 14 ? 38 : k >= 12 ? 45 : chance(50) ? 38 : 45, 70 + (k - 8) * 6); if (k % 4 == 0) put(at, 1, 36, 96); continue; }
        if ((h = hit(s, k, 0))) put(at, 1, 36, h > 1 ? 112 : 88);
        else if (b & 1 && p->stray > 30 && (k == 7 || k == 10) && s->kind != K_BREAK && chance(p->stray / 3)) put(at, 1, 36, 74);      /* a kick of its own now and then */
        if ((h = hit(s, k, 1))) put(at, 1, s->bank && s->bank < GEN_AB_N ? GEN_AB_SNARE[s->bank - 1] : 38, h > 1 ? 108 : 78);
        if ((h = hit(s, k, 2))) put(at, 1, s->kind == K_LIFT && k % 4 == 2 ? 46 : 42, h > 1 ? 88 : 62);
    }
    if (s->kind == K_LIFT) put(0, 1, 49, 92);                /* a crash to open it */
}

/* ---- a played phrase, over the whole section ---- */
static int unit_kind(int u, int units)                       /* a loop has no ending: it asks again */
{
    if (u == units - 1 && units > 2) return loop_() ? U_ANSWER : U_ENDING;
    return units == 2 && u ? U_ANSWER : u & 3;
}
static void grown(int si, int part, const phrase_t *f, int mine)      /* mine: 1 as you played it, 2 only its notes: kept, but not marked as played, 3 only its rhythm: every note follows the chords */
{
    const sec_t *s = &g.s[si]; const part_t *p = &s->p[part]; const int len = f->bars * 16, units = lim(s->bars / f->bars, 1, BARS); static phrase_t o;
    for (int u = 0; u < units; u++) {
        int kind = unit_kind(u, units), same;
        if (part == LEAD || part == COUNTER) grow_unit(f, &o, kind, p->stray, (u32)p->seed + (u32)u / 4 * 7u + 5u); else o = *f;
        for (int i = 0; i < o.n; i++) {
            ev_t e = o.e[i]; int at = e.at + u * len; if (at >= s->bars * 16) continue; if (at + e.len > s->bars * 16) e.len = (u8)(s->bars * 16 - at);
            same = 0; for (int j = 0; j < f->n; j++) if (f->e[j].at == e.at && f->e[j].n == e.n) same = 1;
            if ((mine == 3 || (p->stray && (!same || !mine))) && (part == LEAD || part == COUNTER) && (e.at % 4 == 0 || e.len >= 4) && !(kind == U_ENDING && i >= o.n - 2)) { int off, d = deg_of(e.n, &off); e.n = (u8)note_of(to_chord(d, chord_at(si, at), u & 1)); }      /* what it made up agrees with the chord; what you played is left alone */
            if (part == PADS && g.pr_on && p->stray) { int off; const int m = near_(chord_at(si, at) - found_[si][(e.at >> 4) % BARS]), d = deg_of(e.n, &off); if (m) { e.n = (u8)lim(note_of(d + m) + off, 0, 127); same = 0; } }      /* and your chords, to the progression's */
            if (part == BASS && (u || g.pr_on) && p->stray) { int off, c0 = found_[si][e.at >> 4], c1 = chord_at(si, at), d = deg_of(e.n, &off), m = near_(c1 - c0); if (m) { int n = note_of(d + m) + off; while (n < 28 + g.key_by) n += 12; e.n = (u8)n; same = 0; } }      /* your bass line, moved to the chord */
            if (part == PADS && u & 1 && p->stray > 30 && i % 3 == 0 && e.n < 62 + g.key_by) { e.n += 12; same = 0; }
            if (part == DRUMS && !g.dr_fill && p->stray > 8 && u == units - 1 && units > 1 && e.at >= len - 4) continue;
            put(at, e.len, e.n, (e.vel & 127) | (mine == 1 && same ? MINE : 0));
        }
        if (part == DRUMS && !g.dr_fill && p->stray > 8 && u == units - 1 && units > 1) for (int k = 0; k < 4; k++) if (k % 2 == 0 || p->stray > 50) put(u * len + len - 4 + k, 1, k > 1 ? 38 : 45, 80 + k * 10);
    }
}
static const phrase_t *tune_of(int si, phrase_t *t, int *mine)          /* the tune a section grows, or 0: it has to make one up */
{
    const sec_t *s = &g.s[si]; *mine = 0; const int m = s->p[LEAD].ph.n ? s->p[LEAD].mine : 0, m0 = g.s[0].p[LEAD].ph.n ? g.s[0].p[LEAD].mine : 0; if (m == M_BEAT) return 0; if (m == M_NOTES) { *mine = 2; on_a_beat(si, LEAD, t); return t; } if (m) { *mine = 1; return yours(si, LEAD); }
    if (!si || s->kind == K_OWN) return 0;
    if (m0 == M_ALL) { turn_into(yours(0, LEAD), t, s->kind, s->p[LEAD].seed + 3u); return t; }
    static phrase_t a; if (m0 == M_NOTES) on_a_beat(0, LEAD, &a); else own_line(0, LEAD, &a, m0 == M_BEAT ? yours(0, LEAD) : 0); turn_into(&a, t, s->kind, s->p[LEAD].seed + 3u); return t;
}
static int started(int si) { for (int p = BASS; p < PARTS; p++) if (g.s[si].p[p].mine && g.s[si].p[p].ph.n) return 1; return g.s[si].kind != K_OWN; }
static u8 line_b;                                            /* how many bars the lead's phrase is, in the section being written; 0: it has none (rhyme.c) */
#include "groups.c"
#include "bars.c"
static const phrase_t *tune_here(int si, int go, int *mine, int *beat)      /* what the lead grows; beat: only its rhythm was yours */
{
    static phrase_t t, made; const sec_t *s = &g.s[si]; const phrase_t *f = tune_of(si, &t, mine); *beat = 0; if (f || !go) return f;
    *beat = s->p[LEAD].mine == M_BEAT && s->p[LEAD].ph.n; own_line(si, LEAD, &made, *beat ? yours(si, LEAD) : 0); return &made;
}
static void write_part(int si, int p, int go)                /* its notes, into W */
{
    const sec_t *s = &g.s[si]; const part_t *a = &s->p[p]; static phrase_t my;
    if (p == LEAD) { int mine, beat; const phrase_t *f = tune_here(si, go, &mine, &beat); line_b = f && go ? f->bars : 0; if (f && go) grown(si, LEAD, f, beat ? 3 : mine); }
    else if (a->mine == M_ALL && a->ph.n) grown(si, p, yours(si, p), 1);
    else if (a->mine == M_NOTES && a->ph.n) { on_a_beat(si, p, &my); grown(si, p, &my, 2); }
    else if (a->mine == M_BEAT && a->ph.n) { if (p == BASS) own_bass(si, yours(si, p)); else if (p == PADS) own_pads(si, yours(si, p)); else { own_line(si, p, &my, yours(si, p)); grown(si, p, &my, 3); } }
    else if (p == DRUMS) own_drums(si);
    else if (go) {
        const part_t *z = &g.s[0].p[BASS]; const phrase_t *zf = yours(0, BASS); const int moved = p == BASS && si && s->kind != K_OWN && s->kind != K_BREAK && z->mine && z->ph.n; if (moved && z->mine == M_NOTES) { on_a_beat(0, BASS, &my); zf = &my; }
        if (moved && z->mine != M_BEAT) {                    /* your bass line's rhythm and shape, on this section's chords */
            const int len = zf->bars * 16; for (int at0 = 0; at0 < s->bars * 16; at0 += len) for (int i = 0; i < zf->n; i++) { ev_t e = zf->e[i]; int at = at0 + e.at, off, m = near_(chord_at(si, at) - found_[0][e.at >> 4]); int n = note_of(deg_of(e.n, &off) + m); while (n < 28 + g.key_by) n += 12; if (at < s->bars * 16) put(at, e.len, n, e.vel); }
        } else if (p == BASS) own_bass(si, moved ? zf : 0); else if (p == PADS) own_pads(si, 0); else own_counter(si);
    }
}
#include "rhyme.c"
static void bake_one(int si)
{
    static phrase_t t; int mine; const sec_t *s = &g.s[si]; memset(bn(si), 0, PARTS); if (!s->used) return; (void)spot_(si);
    const phrase_t *f = tune_of(si, &t, &mine); const int go = started(si);
    static ev_t raw[BAKED]; W = raw; wn = 0; memset(chord(si), 0, BARS);
    if (f) { static phrase_t o; int units = s->bars / f->bars; for (int u = 0; u < units; u++) { grow_unit(f, &o, unit_kind(u, units), s->p[LEAD].stray, (u32)s->p[LEAD].seed + 5u); for (int i = 0; i < o.n; i++) { int same = 0; for (int j = 0; j < f->n; j++) if (f->e[j].at == o.e[i].at && f->e[j].n == o.e[i].n) same = 1; put(o.e[i].at + u * f->bars * 16, o.e[i].len, o.e[i].n, 90 | (mine && same ? MINE : 0)); } } if (units < 1) for (int i = 0; i < f->n; i++) if (f->e[i].at < s->bars * 16) raw[wn++] = f->e[i]; }
    find_chords(si, raw, wn);
    static const u8 ORDER[PARTS] = {LEAD, DRUMS, BASS, PADS, COUNTER}; lean(si);
    for (int q = 0; q < PARTS; q++) { bars_of(si, ORDER[q], go); if (ORDER[q] == LEAD) rhyme_(si); if (ORDER[q] == DRUMS) baked_of(si)->dr = (u8)groups_in(bk(si)[DRUMS], bn(si)[DRUMS], si); }      /* (the counter reads the lead: it comes after it) */
}
static u32 bake_ver;
static void bake_sec(int si, int off) { gr_of = 0; wb_of = si; bk_off = wb->off = off; wb->ver = bake_ver; bake_one(si); wb_of = -1; }      /* into wb, as the section is from this bar of the progression on */
static void bake(void)
{
    bake_ver++; if (!g.own_key) find_key(0); scale_in(); tune_in();
    for (int i = 0; i < SECS; i++) { bake_sec(i, g.pr_on ? pr_mod(pr_from) : 0); ST_LOCK(); baked_t *const t = wb; wb = rb[i]; rb[i] = t; ST_FREE(); }
}
#undef bk
#undef bn
#undef chord
#undef ctype
#define bk(s) rb[s]->e
#define bn(s) rb[s]->n
#define chord(s) rb[s]->c
#define ctype(s) rb[s]->t
