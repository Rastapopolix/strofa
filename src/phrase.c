/* Strofa's side of the travelling phrase (travel.c): the phrase of the part you are on, out and in. Part of strofa.c's unit, after panel.c.
 * Out: yours, as GRID has it, with the song's key and scale. More than 32 notes: as many whole bars as fit. In: into that part, as REC would keep it, with rests to the end of its last bar.
 * A part moved by OCT: the phrase goes out as it is heard, and one that comes in is heard as it was sent.
 * Its key and scale become the song's only while Strofa looks for the key itself and nothing else with a pitch has been played. */
#include "travel.c"
static int scale_bits(int s) { int m = 0; for (int i = 0; i < SCALE_[s].n; i++) m |= 1 << SCALE_[s].key[i]; return m; }
static int tp_give(trip_t *t)
{
    const int si = sec_now(), p = g.part, m = scale_bits(g.scale); const part_t *a = &g.s[si].p[p]; if (!a->ph.n) { say("NO PHRASE OF YOURS"); return 0; }
    const phrase_t *f = yours(si, p); int len = f->bars * 16, n = f->n; if (n > TP_NOTES) { len = f->e[TP_NOTES].at; if (len > 15) len &= ~15; }
    if (len > TP_LONG) len = TP_LONG;
    t->beat = a->mine == M_BEAT; t->len = (u8)len; t->root = g.key; t->lo = (u8)(m & 127); t->hi = (u8)(m >> 7);
    for (int i = 0; i < n && t->n < TP_NOTES; i++) { const ev_t e = f->e[i]; if (e.at < len) t->e[t->n++] = (tnote_t){e.at, (u8)moved_(p, e.n, g.oct[p]), (u8)lim(e.len, 1, len - e.at), (u8)lim(e.vel & 127, 1, 127)}; }
    say(t->n < n ? "SENT, NOT ALL OF IT" : "PHRASE SENT"); return 1;
}
static int tp_have(const trip_t *t)
{
    if (pf_rec || sv_ask > 0.f) return TP_BUSY;
    static phrase_t f; const int si = sec_now(), p = g.part; int bars = 1, others = 0; while (bars * 16 < t->len) bars *= 2; memset(&f, 0, sizeof f); f.bars = (u8)bars;
    for (int i = 0; i < t->n; i++) {
        const tnote_t q = t->e[i]; const int n = p != DRUMS || q.n == 36 || q.n == 37 || q.n == 38 || q.n == 39 || q.n == 42 || q.n == 45 || q.n == 46 || q.n == 49 ? moved_(p, q.n, -g.oct[p]) : as_drum(q.n); int dup = 0;
        for (int k = 0; k < f.n; k++) if (f.e[k].at == q.at && (f.e[k].n == n || p == LEAD || p == COUNTER || p == BASS)) { dup = 1; if (p == BASS ? n < f.e[k].n : n > f.e[k].n) f.e[k].n = (u8)(n & 127); }      /* (as caught() has it) */
        if (!dup) { f.e[f.n] = (ev_t)EV_(q.at, p == DRUMS ? 1 : q.len, n, q.vel); off_to(&f.e[f.n++], 0); }
    }
    sort(f.e, f.n); if (p != PADS && p != DRUMS) tight(&f);
    for (int i = 0; i < SECS; i++) for (int k = BASS; k < PARTS; k++) others |= g.s[i].used && g.s[i].p[k].mine && g.s[i].p[k].ph.n && !(i == si && k == p);
    mark(); part_t *a = &g.s[si].p[p]; a->ph = f; a->mine = t->beat && p != DRUMS ? M_BEAT : M_ALL; a->on = 1; a->grid = 0; if (g.s[si].bars < bars) g.s[si].bars = (u8)bars;
    if (!(g.own_key & 1) && !others && !t->beat && p != DRUMS) for (int i = 0; i < SCALES; i++) if (scale_bits(i) == (t->lo | t->hi << 7)) { g.key = t->root; g.scale = (u8)i; g.own_key |= 1; break; }
    caps = 0; hush(); bake(); say("TAKEN AS THE "); copy(say_ + 13, PART_N[p], 8); return TP_OK;
}
