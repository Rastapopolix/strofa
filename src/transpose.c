/* Another key. Part of strofa.c's unit, inside play.c. The made-up notes and the chords are places on the scale, so they go with the key by themselves. What was played is kept as pitches, and so are
 * locked bars: key_to() moves those. They are never more than six semitones from where they were played: key_by is how far they are now, kept with the song, so a song that goes round and round
 * through the keys (from crow, say) doesn't climb away. key_is() is the key and nothing else, for one that was guessed wrong: the notes are right as they are. The one who asks bakes after. */
static u8 up_(u8 n, int d) { const int x = n + d; return (u8)(x < 0 ? x + 12 : x > 127 ? x - 12 : x); }
static void key_is(int k) { g.key = (u8)lim(k, 0, 11); g.own_key |= 1; }
static void key_to(int k)
{
    const int was = g.key_by, to = (was + lim(k, 0, 11) - g.key + 42) % 12 - 6, d = to - was; key_is(k); if (!d) return; g.key_by = (i8)to;
    for (int i = 0; i < SECS; i++) for (int p = BASS; p < PARTS; p++) { phrase_t *f = &g.s[i].p[p].ph; for (int j = 0; j < f->n; j++) f->e[j].n = up_(f->e[j].n, d); }
    if (hk.part != DRUMS) for (int b = 0; b < BARS; b++) for (int j = 0; j < hk.n[b]; j++) hk.e[b][j].n = up_(hk.e[b][j].n, d);      /* (what LISTEN has in hand) */
    /* the bars of one's own: a block that the drums have too goes with the others, and the drums get theirs back after */
    u8 both[32] = {0}; int id = 1, left = 0;
    for (int at = 0; at < g.b.used; at += 1 + g.b.pool[at].vel, id++) {
        int dr = 0, other_ = 0; for (int c = 0; c < CELLS; c++) if (g.b.id[c] == id) { if (c / BARS % PARTS == DRUMS) dr = 1; else other_ = 1; }
        if (!other_) continue; for (int j = 1; j <= g.b.pool[at].vel; j++) g.b.pool[at + j].n = up_(g.b.pool[at + j].n, d); if (dr) { both[id >> 3] |= (u8)(1 << (id & 7)); left++; }
    }
    for (int c = 0; left && c < CELLS; c++) {
        const int x = g.b.id[c]; if (c / BARS % PARTS != DRUMS || !x || !(both[x >> 3] >> (x & 7) & 1)) continue;
        ev_t e[BAR_N]; const ev_t *q = &g.b.pool[block_at(x)]; const int n = q->vel; for (int j = 0; j < n; j++) { e[j] = q[1 + j]; e[j].n = up_(e[j].n, -d); } if (!keep_bar(c, e, n, g.b.flag[c])) let_go_of(c);      /* (no room: made up again) */
    }
}
