/* RHYME: the lead's phrases as the lines of a verse, ABAB, AABB or ABBA. Part of strofa.c's unit, inside compose.c, after bars.c.
 * Two lines rhyme when they end with the same rhythm and the same shape of line. The notes themselves are not the same: the ending is moved along the scale to where the line was going
 * anyway, so that its last note is one of that bar's chord. The two rhymes of a verse end differently: if they don't, the second is turned over, or its last note split, moved or left out.
 *   An ending is at most the last four notes of a line's last bar with a note in it, and never leaves that bar, as a bar is what is locked.
 *   The first line of an A gives the ending, and of a B the one that grew an ending of its own; if the other is locked, it gives and the first takes.
 *   Never touched: the first line, if the phrase is yours, and any bar that is locked, played over, or that LISTEN has taken. STRAY at 0 is your phrase note for note, so there it does nothing.
 * It comes after bars_of(), on the notes as they will be heard, so only the setting is kept (g.rhyme), and the counter hears the rhymed lead. Everything here is worked out from what is
 * there, with no chance in it, so locking a line that rhymes changes nothing. */
enum { RH_OFF, RH_ABAB, RH_AABB, RH_ABBA, RHYMES, TAIL_N = 4 };
static const u8 RH_[RHYMES][4] = {{0, 0, 0, 0}, {0, 1, 0, 1}, {0, 0, 1, 1}, {0, 1, 1, 0}};      /* which rhyme each line has */
typedef struct { ev_t e[TAIL_N + 1]; u8 n, bar; } tail_t;    /* an ending: at within its bar; bar: which of the line's */
static u8 rh_n[SECS], rh_at[SECS][BARS];                     /* for the page: how many lines there are; where each one's ending starts, 128 none */

static int rh_fixed(int si, int b) { return g.b.id[cell_(si, LEAD, b)] || (hk_here(si) && hk_by(si) == LEAD && hk.n[b]); }
static int rh_last(int si, int u) { const ev_t *e = bk(si)[LEAD]; const int z = (u + 1) * line_b * 16; int k = -1; for (int i = 0; i < bn(si)[LEAD]; i++) if (e[i].at >= z - line_b * 16 && e[i].at < z) k = i; return k; }      /* the line's last note; -1: it is silent */
static int rh_keep(int si, int u, int b) { return (!u && g.s[si].p[LEAD].mine && g.s[si].p[LEAD].ph.n) || rh_fixed(si, b); }      /* it gives, and never takes: b, a bar of it */
static int tail_of(int si, int u, tail_t *t)
{
    const ev_t *e = bk(si)[LEAD]; const int k = rh_last(si, u), a = u * line_b * 16; t->n = 0; if (k < 0) return 0; int all = 0, i = k; for (int j = 0; j <= k; j++) all += e[j].at >= a;
    const int most = lim((all + 1) / 2, 1, TAIL_N); while (i && k - i + 1 < most && e[i - 1].at >> 4 == e[k].at >> 4 && e[k].at - e[i - 1].at <= 8) i--;
    t->bar = (u8)((e[k].at >> 4) - u * line_b); for (; i <= k; i++) { t->e[t->n] = e[i]; t->e[t->n++].at &= 15; } return 1;
}
static int rhymes_with(int si, const tail_t *t, int u)       /* does the line end so? */
{
    const ev_t *e = bk(si)[LEAD]; const int b0 = (u * line_b + t->bar) * 16; int k = 0, by = 0;
    for (int i = 0; i < bn(si)[LEAD]; i++) if (e[i].at >= b0 + t->e[0].at && e[i].at < (u + 1) * line_b * 16) {
        if (k == t->n || e[i].at - b0 != t->e[k].at) return 0; const int d = deg_of(e[i].n, 0) - deg_of(t->e[k].n, 0); if (k && d != by) return 0; by = d; k++;
    }
    return k == t->n;
}
static int rh_note(int d, int off) { const int a = note_of(d); return off && a + off < note_of(d + 1) ? a + off : a; }      /* a step of the scale, and what the player had over it if there is room for that here */
static int rh_put(int si, int u, tail_t t, int from, int aim, int home)      /* the line ends with t, from that step of the bar on, moved so that it suits the chord and lands near aim. 0: it can't, as a bar there is kept or it plays on past that bar, and nothing has changed */
{
    ev_t *e = bk(si)[LEAD]; int n = bn(si)[LEAD]; const int b = u * line_b + t.bar, a = b * 16 + from, z = (u + 1) * line_b * 16, c = chord(si)[b], m = t.n - 1; int d[TAIL_N + 1], off[TAIL_N + 1], was = -1, best = 1 << 20, by = 0;
    if (n + t.n > BAKED || rh_keep(si, u, b)) return 0;
    for (int i = 0; i < n; i++) { if (e[i].at >= b * 16 + 16 && e[i].at < z) return 0; if (e[i].at < a) { if (e[i].at + e[i].len > a && rh_fixed(si, e[i].at >> 4)) return 0; if (e[i].at >= u * line_b * 16) was = e[i].n; } }
    for (int i = 0; i <= m; i++) d[i] = deg_of(t.e[i].n, &off[i]);
    off[m] = 0;                                              /* (the last is one of the chord's) */
    for (int k = -2 * sc.n; k <= 2 * sc.n; k++) {
        if (!in_chord(d[m] + k, c)) continue; int x = 2 * iabs(note_of(d[m] + k) - aim) + (k ? 0 : 3) - (home && !mod_(d[m] + k) ? 8 : 0);
        for (int i = 0; i <= m; i++) { const int v_ = rh_note(d[i] + k, off[i]) - g.key_by; if (i < m && !(t.e[i].at & 3) && !in_chord(d[i] + k, c)) x += 3; if (v_ < 50) x += (50 - v_) * 8; if (v_ > 90) x += (v_ - 90) * 8; }
        if (was >= 0) { const int leap = iabs(note_of(d[0] + k) - was); if (leap > 7) x += (leap - 7) * 3; } if (x < best) { best = x; by = k; }
    }
    if (best == 1 << 20) return 0;
    int k = 0; for (int i = 0; i < n; i++) { if (e[i].at >= a && e[i].at < z) continue; e[k] = e[i]; if (e[k].at < a && e[k].at + e[k].len > a) e[k].len = (u8)((a - e[k].at) & 127); k++; }
    for (int i = 0; i <= m; i++) { ev_t q = t.e[i]; q.at = (u8)((b * 16 + q.at) & 127); q.n = (u8)(rh_note(d[i] + by, off[i]) & 127); q.vel &= 127; if (q.at + q.len > z) q.len = (u8)((z - q.at) & 127); e[k++] = q; }
    sort(e, k); bn(si)[LEAD] = (u8)k; return 1;
}
static int rh_other(tail_t *t, int how, int beat)            /* another ending than this one, the how-th way: 1 it is one. beat: the rhythm is yours, and stays */
{
    const int m = t->n - 1; ev_t *l = &t->e[m]; int flat = 1; const int d0 = deg_of(t->e[0].n, 0); for (int i = 1; i <= m; i++) flat &= deg_of(t->e[i].n, 0) == d0;
    if (how < 2 && !flat) for (int i = 1; i <= m; i++) t->e[i].n = (u8)note_of(2 * d0 - deg_of(t->e[i].n, 0));      /* turned over */
    if (how == 1) return !flat;
    if (how == 4) { if (m) l->n = (u8)note_of(deg_of(t->e[m - 1].n, 0) + (deg_of(l->n, 0) > deg_of(t->e[m - 1].n, 0) ? -2 : 2)); return m; }      /* it leaves the other way */
    if (beat) return 0;
    if (how == 0) { const int h = l->len / 2 & ~1; if (l->len < 4 || l->at + h > 15) return 0; ev_t q = *l; q.at = (u8)((l->at + h) & 15); q.len = (u8)((l->len - h) & 127); q.n = (u8)note_of(deg_of(l->n, 0) - 1); l->len = (u8)(h & 127); t->e[t->n++] = q; return 1; }      /* and its last note is two */
    if (how == 2) { const int gap = m ? l->at - t->e[m - 1].at : l->at; if (gap < 4) return 0; l->at = (u8)((l->at - 2) & 15); l->len = (u8)((l->len + 2) & 127); if (m && t->e[m - 1].len > gap - 2) t->e[m - 1].len = (u8)((gap - 2) & 127); return m > 0; }      /* the last comes sooner */
    if (how == 3) { if (!m) return 0; t->e[m - 1].len = (u8)((l->at + l->len - t->e[m - 1].at) & 127); t->n--; return 1; }      /* the one before it holds on */
    if (l->at > 13) return 0; { ev_t q = *l; q.at = (u8)((l->at + 2) & 15); q.n = (u8)note_of(deg_of(l->n, 0) - 1); if (l->len > 2) { q.len = (u8)((l->len - 2) & 127); l->len = 2; } t->e[t->n++] = q; return 1; }      /* one more, just after */
}
static void rh_settle(int si, int u, int home)               /* an ending of ours that isn't on its bar's chord yet is moved there. One that is your phrase again stays */
{
    tail_t t; if (!tail_of(si, u, &t) || rh_keep(si, u, u * line_b + t.bar)) return; const ev_t l = t.e[t.n - 1]; int off; const int d = deg_of(l.n, &off); if ((l.vel & MINE) || (!off && in_chord(d, chord(si)[u * line_b + t.bar]))) return;
    (void)rh_put(si, u, t, t.e[0].at, l.n, home);
}
static void rh_verse(int si, int u0, int units, const u8 *w)      /* four lines */
{
    tail_t A, t; const part_t *p = &g.s[si].p[LEAD]; const int beat = p->mine == M_BEAT && p->ph.n; A.n = 0;
    for (int r = 0; r < 2; r++) {
        int l[2], n = 0; for (int i = 0; i < 4; i++) if (w[i] == r) l[n++] = u0 + i;
        const int own = unit_kind(l[0], units), s = r && (own == U_SAME || own == U_AGAIN) ? 1 : 0, from = l[s], to = l[!s], hf = unit_kind(from, units) == U_ENDING, ht = unit_kind(to, units) == U_ENDING;
        if (!tail_of(si, from, &t)) continue;
        if (r && A.n && !rh_keep(si, from, from * line_b + t.bar) && rhymes_with(si, &A, from)) {      /* the second rhyme is another one */
            const tail_t was = t; const int step = A.bar == t.bar && A.e[0].at < t.e[0].at ? A.e[0].at : t.e[0].at, aim = t.e[t.n - 1].n;
            for (int how = 0; how < 6; how++) { t = was; if (rh_other(&t, how, beat) && rh_put(si, from, t, t.e[0].at < step ? t.e[0].at : step, aim, 0) && !rhymes_with(si, &A, from)) break; if (how == 5) (void)rh_put(si, from, was, step, aim, 0); }
        }
        rh_settle(si, from, hf); (void)tail_of(si, from, &t);
        if (rhymes_with(si, &t, to)) rh_settle(si, to, ht);
        else {
            const int k = rh_last(si, to);
            if (!rh_put(si, to, t, t.e[0].at, k < 0 ? t.e[t.n - 1].n : bk(si)[LEAD][k].n, ht) && tail_of(si, to, &t)) (void)rh_put(si, from, t, t.e[0].at, bk(si)[LEAD][rh_last(si, from)].n, hf);      /* it can't, or mustn't: then the other way about */
        }
        if (!r) (void)tail_of(si, l[0], &A);
    }
}
static void rhyme_(int si)
{
    const sec_t *s = &g.s[si]; const part_t *p = &s->p[LEAD]; const int units = line_b ? s->bars / line_b : 0, w = g.rhyme[si]; ev_t *e = bk(si)[LEAD]; tail_t t; rh_n[si] = (u8)units; memset(rh_at[si], 128, BARS);
    if (w && units >= 4 && !(p->mine && p->ph.n && !p->stray)) {
        for (int u = 0; u < units; u += 4) rh_verse(si, u, units, RH_[w]);
        for (int i = 0; i + 1 < bn(si)[LEAD]; i++) if (e[i + 1].at > e[i].at && e[i].at + e[i].len > e[i + 1].at && !rh_fixed(si, e[i].at >> 4)) e[i].len = (u8)((e[i + 1].at - e[i].at) & 127);      /* (one line, up to a bar that is locked too) */
    }
    for (int u = 0; u < units && u < BARS; u++) if (tail_of(si, u, &t)) rh_at[si][u] = (u8)((u * line_b + t.bar) * 16 + t.e[0].at);
}
static int rh_why(void) { const part_t *p = &g.s[g.cur].p[LEAD]; return !rh_n[g.cur] ? 1 : rh_n[g.cur] < 4 ? 2 : p->mine && p->ph.n && !p->stray ? 3 : 0; }      /* why nothing rhymes here: no lead yet, too few phrases, or all four as you played them */
