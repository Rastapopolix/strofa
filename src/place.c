/* PLACE, ARP's third page: where the notes are, one by one or all together, and which note each one is. Part of strofa.c's unit, inside panel.c, after bpage.c. It is the one place where a
 * note is chosen and not a bar: of your phrase, or of a single bar, whoever made it. A bar that Strofa made up, or that is locked, is as it is heard until the first turn; from then on it is
 * yours, and locked, as if you had played it. A part with no phrase of yours goes bar by bar by itself (pl_b): NOTE goes on into the next one.
 * With SAVE held, NOTE takes the white note out, or puts one in after it (place_note). A bar may be left with none: it rests.
 * Each turn is worked out from how it was before the first one, so nothing is worn away on the way there and back. A step is GRID's: a sixteenth, an eighth or a beat. How early or late a
 * note was struck goes with it (FEEL) */
enum { PL_MOVE = 1, PL_SHIFT, PL_PITCH };
static phrase_t pl_was ST_POOL, pl_f ST_POOL; static int pl_i, pl_i0, pl_op, pl_for, pl_net, pl_b; static u32 pl_sum;      /* as it was; as it is; which note, and which it was; what is being done, to what, and how far; the bar, when none is chosen */
static int pl_yours(void) { return timed(&g.s[g.cur].p[g.part]); }
static int pl_bar(void) { const int b = bar_now() - 1; return b >= 0 || all_ || pl_yours() ? b : lim(pl_b, 0, g.s[g.cur].bars - 1); }      /* -1: the phrase, all of it */
static int pl_id(void) { return chosen_() * 16 + pl_bar() + 1; }
static int pl_cell(void) { const int b = pl_bar(); return !all_ && b >= 0 && (g.b.id[cell_(g.cur, g.part, b)] || !pl_yours() || b >= g.s[g.cur].p[g.part].ph.bars); }      /* a bar by itself, and not the phrase */
static const char *pl_get(phrase_t *f)                       /* what is chosen, into f; else why not */
{
    if (all_) return "PICK ONE PART FIRST"; const int b = pl_bar(); const part_t *a = &g.s[g.cur].p[g.part]; if (!pl_cell()) { *f = a->ph; return 0; }
    const int c = cell_(g.cur, g.part, b); if (!started(g.cur) && !g.s[g.cur].p[DRUMS].ph.n) return "PLAY SOMETHING FIRST"; f->bars = 1;
    if (g.b.flag[c] & C_OWN && !g.b.way[c] && !g.b.bend[c]) { const int at = block_at(g.b.id[c]), n = g.b.pool[at].vel; f->n = (u8)n; for (int i = 0; i < n; i++) f->e[i] = g.b.pool[at + 1 + i]; }
    else f->n = (u8)part_bar(g.cur, g.part, b, f->e);
    return 0;
}
static int pl_grid(void) { return all_ || pl_cell() ? 0 : g.s[g.cur].p[g.part].grid; }
static int pl_in(const phrase_t *f, int i) { const int b = pl_bar(); return pl_cell() || b < 0 || f->e[i].at >> 4 == b; }
static int pl_many(const phrase_t *f) { int n = 0; for (int i = 0; i < f->n; i++) n += pl_in(f, i); return n; }
static int pl_nth(const phrase_t *f, int k) { for (int i = 0; i < f->n; i++) if (pl_in(f, i) && !k--) return i; return -1; }      /* the k-th of those there */
static int pl_now(const phrase_t *f) { return pl_nth(f, lim(pl_i, 0, pl_many(f) - 1)); }
static u32 pl_sum_(const phrase_t *f) { u32 h = f->bars * 77u + f->n; for (int i = 0; i < f->n; i++) { const ev_t *e = &f->e[i]; h = (h ^ ((u32)e->at | (u32)e->len << 8 | (u32)e->n << 16 | (u32)e->vel << 24)) * 0x9E3779B1u; h ^= h >> 15; } return h; }
static int pl_on(int op) { return pl_op == op && pl_for == pl_id() && pl_sum == pl_sum_(&pl_f); }      /* (pl_f is filled) the same thing is still being done */
static void place_pick(int o)
{
    const char *no = pl_get(&pl_f); if (no) { say(no); return; } const int n = pl_many(&pl_f), to = lim(pl_i, 0, lim(n - 1, 0, NOTES)) + o; pl_op = 0;
    if (bar_now() || pl_yours() || (to >= 0 && to < n)) { pl_i = lim(to, 0, lim(n - 1, 0, NOTES)); return; }
    const int was = pl_bar(); for (pl_b = was + o; pl_b >= 0 && pl_b < g.s[g.cur].bars; pl_b += o) { (void)pl_get(&pl_f); if (pl_f.n || g.b.flag[cell_(g.cur, g.part, pl_b)] & C_OWN) { pl_i = o > 0 || !pl_f.n ? 0 : pl_f.n - 1; return; } } pl_b = was;      /* (the next bar that has any, or that was emptied by hand) */
}
static int pl_other(const phrase_t *f, int i, int o, int net)       /* the note that is so many steps from where it was; -1: none */
{
    int n = f->e[i].n; if (g.part == DRUMS) { int k = 0; while (k < 8 && LANE_K[k] != n) k++; k = (k == 8 && o < 0 ? 0 : k) + net; return LANE_K[(k % 8 + 8) % 8]; }
    int off; const int d = deg_of(n, &off); n = note_of(d + net + (off && o < 0 && net < 0 ? 1 : 0)); return n < 12 || n > 115 ? -1 : n;
}
static int pl_put(phrase_t *f)                               /* these are the notes now, of the phrase or of the bar. 0: there is no room */
{
    const int line = g.part != PADS && g.part != DRUMS, own = pl_cell(), all = f->bars * 16, b = pl_bar();
    sort(f->e, f->n); if (line) tight(f); if (!own) for (int j = 0; j < f->n; j++) if (f->e[j].at + f->e[j].len > all) f->e[j].len = (u8)(all - f->e[j].at);
    if (own) { const int c = cell_(g.cur, g.part, b), made = !(g.b.flag[c] & C_OWN); if (made || g.b.way[c] || g.b.bend[c] ? !yours_(g.cur, g.part, b, f->e, f->n, C_LOCK) : !keep_bar(c, f->e, f->n, g.b.flag[c])) { say("NO ROOM: UNLOCK SOME"); return 0; } if (made) say("THIS BAR IS YOURS NOW"); } else g.s[g.cur].p[g.part].ph = *f;
    return 1;
}
static void place_note(int o)                                /* the white note goes, or there is one more, on the next step that is free */
{
    const char *no = pl_get(&pl_f); if (no) { say(no); return; } const int n = pl_many(&pl_f), own = pl_cell(), b = pl_bar(), all = pl_f.bars * 16, st = pl_grid() == 1 ? 2 : pl_grid() ? 4 : 1, me = n ? pl_now(&pl_f) : -1, line = g.part != PADS && g.part != DRUMS;
    static phrase_t f ST_POOL; f = pl_f; int at = -1, nn = 0; pl_op = 0;
    if (o < 0) {
        if (!n) { say("NO NOTES IN THIS BAR"); return; } if (!own && f.n == 1) { say("THE LAST ONE STAYS"); return; }
        for (int j = me; j + 1 < f.n; j++) f.e[j] = f.e[j + 1]; f.n--;
    } else {
        const int a0 = own || b < 0 ? 0 : b * 16, len = own || b < 0 ? all : 16; if (f.n >= (own ? BAR_N : NOTES)) { say("NO ROOM HERE"); return; }
        ev_t e = (ev_t)EV_(0, (u8)st, 0, 90); if (me >= 0) { e = f.e[me]; e.len = (u8)st; off_to(&e, 0); }
        else { const int c = chord(g.cur)[b < 0 ? 0 : b]; e.n = (u8)(g.part == DRUMS ? 36 : g.part == BASS ? root_note(c, 36 + g.key_by) : note_of((g.part == LEAD ? 5 : 4) * sc.n + c)); }      /* into an empty bar: the chord's root, on the one */
        for (int k = me < 0 ? 0 : 1; k * st < len && at < 0; k++) { const int to = a0 + ((me < 0 ? 0 : e.at - a0) + k * st) % len; int full = 0; for (int j = 0; j < f.n; j++) full |= f.e[j].at == to && (line || f.e[j].n == e.n); if (!full) at = to; }
        if (at < 0) { say("NO ROOM HERE"); return; } e.at = (u8)(at & 127); if (!line || me < 0) e.len = (u8)lim(e.len, 1, all - at); nn = e.n; f.e[f.n++] = e;
    }
    mark(); if (!pl_put(&f)) return;
    if (o < 0) pl_i = lim(pl_i, 0, lim(n - 2, 0, NOTES)); else for (int j = 0, k = 0; j < f.n; j++) if (pl_in(&f, j)) { if (f.e[j].at == at && f.e[j].n == nn) pl_i = k; k++; }
    bake();
}
static void place_turn(int i, int o)                         /* mark() is done. 1: MOVE, 2: SHIFT, 3: another note */
{
    const char *no = pl_get(&pl_f); if (no) { say(no); return; } if (!pl_many(&pl_f)) { say("NO NOTES IN THIS BAR"); return; }
    const int line = g.part != PADS && g.part != DRUMS, own = pl_cell(), all = pl_f.bars * 16, b = pl_bar(), st = pl_grid() == 1 ? 2 : pl_grid() ? 4 : 1; if (!pl_on(i)) { pl_was = pl_f; pl_op = i; pl_net = 0; pl_i0 = pl_now(&pl_f); }
    static phrase_t f ST_POOL; f = pl_was; int to = f.e[pl_i0].at, n0 = f.e[pl_i0].n;
    if (i == PL_MOVE) for (int k = 0; k <= all; k++) {       /* to the next place where there is room for it */
        pl_net += o; to = ((f.e[pl_i0].at + pl_net * st) % all + all) % all; int full = 0; for (int j = 0; j < f.n; j++) full |= j != pl_i0 && pl_was.e[j].at == to && (line || pl_was.e[j].n == n0); if (!full) { f.e[pl_i0].at = (u8)(to & 127); break; }
    } else if (i == PL_PITCH) for (int k = 0; k < 9; k++) {     /* the scale's next note, past one that its chord has already */
        pl_net += o; const int x = pl_other(&pl_was, pl_i0, o, pl_net); if (x < 0) { pl_net -= o; return; } int full = 0; for (int j = 0; j < f.n; j++) full |= j != pl_i0 && f.e[j].at == to && f.e[j].n == x; if (!full) { f.e[pl_i0].n = (u8)(n0 = x); break; }
    } else {
        pl_net += o; const int a0 = own || b < 0 ? 0 : b * 16, len = own || b < 0 ? all : 16; if (pl_net * st >= len || pl_net * st <= -len) pl_net = 0;
        for (int j = 0; j < f.n; j++) if (pl_in(&pl_was, j)) f.e[j].at = (u8)((a0 + ((f.e[j].at - a0 + pl_net * st) % len + len) % len) & 127);
    }
    if (!pl_put(&f)) return;
    if (i != PL_SHIFT) { if (i == PL_MOVE && !own && b >= 0) bar_c = (to >> 4) + 1; pl_i = 0; for (int j = 0, k = 0; j < f.n; j++) if (pl_in(&f, j)) { if (f.e[j].at == to && f.e[j].n == n0) pl_i = k; k++; } }      /* (over a bar's line: the next bar is the one chosen) */
    bake(); pl_for = pl_id(); (void)pl_get(&pl_f); pl_sum = pl_sum_(&pl_f);
}
static void place_knobs(void)
{
    static const char *const G_N[3] = {"16", "8", "4"}; const char *no = pl_get(&pl_f); copy(kn_[0], save_ ? "- +" : "NOTE", 6); copy(kn_[1], "MOVE", 6); copy(kn_[2], "SHIFT", 6); copy(kn_[3], "GRID", 6); for (int i = 0; i < 4; i++) copy(kv_[i], "-", 6);
    const int pitch = !all_ && (save_ || pl_cell()); if (pitch) copy(kn_[3], g.part == DRUMS ? "DRUM" : "PITCH", 6); else if (!all_ && pl_yours()) copy(kv_[3], G_N[g.s[g.cur].p[g.part].grid], 6); if (no || !pl_many(&pl_f)) return;
    const int k = pl_now(&pl_f); if (pitch) { const int n = pl_f.e[k].n; if (g.part == DRUMS) { int l = 0; while (l < 8 && LANE_K[l] != n) l++; copy(kv_[3], LANE_S[l], 6); } else { copy(kv_[3], pc_name(n), 4); int q = 0; while (kv_[3][q]) q++; num(kv_[3] + q, n / 12 - 1); } } const int at = gr_at(&pl_f.e[k], pl_grid(), pl_f.bars * 16); num(kv_[0], lim(pl_i, 0, pl_many(&pl_f) - 1) + 1);
    num(kv_[1], (at >> 4) + 1 + (pl_cell() ? pl_bar() : 0)); { int n = 0; while (kv_[1][n]) n++; kv_[1][n++] = '.'; num(kv_[1] + n, (at & 15) + 1); } num(kv_[2], pl_on(PL_SHIFT) ? pl_net : 0);
}
static void place_picture(void)                              /* your notes, over a bar or the phrase; the lines are beats, the tall ones bars. The one chosen is white, and its bar and sixteenth are MOVE's */
{
    const char *no = pl_get(&pl_f); const int p = g.part, b = pl_bar(), one = b >= 0; if (no || !pl_many(&pl_f)) { mid_(74, no ? no : "NO NOTES IN THIS BAR", INK_W | MID); return; }
    const int all = pl_f.bars * 16, a0 = one && !pl_cell() ? b * 16 : 0, len = one ? 16 : all, W_ = one ? 112 : 120, X = one ? 4 : 0, pick_ = pl_now(&pl_f); int lo = 127, hi = 0; for (int i = 0; i < pl_f.n; i++) if (pl_in(&pl_f, i)) { const int n = pl_f.e[i].n; if (n < lo) lo = n; if (n > hi) hi = n; }
    for (int k = 0; k <= len; k += one ? 1 : 4) { const int x = X + k * W_ / len, bar = !(k & 15), beat = !(k & 3); if (x < SW) for (int y = bar ? 53 : beat ? 56 : 103; y < 107; y += bar ? 2 : beat ? 4 : 2) dot(x, y, INK_W | FAINT); }
    for (int i = 0; i < pl_f.n; i++) {
        if (!pl_in(&pl_f, i)) continue; const ev_t e = pl_f.e[i]; const int at = gr_at(&e, pl_grid(), all) - a0, me = i == pick_, x = X + lim(at, 0, 127) * W_ / len, y = hi > lo ? 98 - (e.n - lo) * 42 / (hi - lo) : 77, w = p == DRUMS ? one ? 5 : 2 : e.len * W_ / len - 1;
        rect(x + 1, y, lim(w, 1, SW - x - 1), 3, me ? INK_W : p + 1); if (me) { rect(x, 53, 1, 54, INK_W); rect(x + 1, y - 1, lim(w, 1, SW - x - 1), 5, INK_W); }
    }
}
