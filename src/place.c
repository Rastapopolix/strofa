/* PLACE, ARP's third page: where your own notes are, one by one or all together. Part of strofa.c's unit, inside panel.c, after bpage.c. It is the one place where a note is chosen and
 * not a bar, and only a note that you played: of your phrase, or of a bar that you played over. Each turn is worked out from how it was before the first one, so nothing is worn away
 * on the way there and back. A step is GRID's: a sixteenth, an eighth or a beat. How early or late a note was struck goes with it (FEEL) */
enum { PL_MOVE = 1, PL_SHIFT };
static phrase_t pl_was ST_POOL, pl_f ST_POOL; static int pl_i, pl_i0, pl_op, pl_for, pl_net; static u32 pl_sum;      /* as it was; as it is; which note, and which it was; what is being done, to what, and how far */
static const char *pl_get(phrase_t *f)                       /* what is chosen, into f; else why not */
{
    const int b = bar_now() - 1; const part_t *a = &g.s[g.cur].p[g.part]; if (all_) return "PICK ONE PART FIRST";
    if (b >= 0) { const int c = cell_(g.cur, g.part, b); if (g.b.id[c]) { if (!(g.b.flag[c] & C_OWN)) return "LOCKED"; const int at = block_at(g.b.id[c]), n = g.b.pool[at].vel; f->bars = 1; f->n = (u8)n; for (int i = 0; i < n; i++) f->e[i] = g.b.pool[at + 1 + i]; return 0; } }
    if (!a->ph.n) return "NOTHING OF YOURS YET"; if (!timed(a)) return "YOURS: ALL OR BEAT"; if (b >= a->ph.bars) return "NOT IN YOUR PHRASE"; *f = a->ph; return 0;
}
static int pl_cell(void) { const int b = bar_now() - 1; return !all_ && b >= 0 && g.b.id[cell_(g.cur, g.part, b)]; }      /* it is a bar that is kept by itself */
static int pl_grid(void) { return pl_cell() || all_ ? 0 : g.s[g.cur].p[g.part].grid; }
static int pl_in(const phrase_t *f, int i) { const int b = bar_now() - 1; return pl_cell() || b < 0 || f->e[i].at >> 4 == b; }
static int pl_many(const phrase_t *f) { int n = 0; for (int i = 0; i < f->n; i++) n += pl_in(f, i); return n; }
static int pl_nth(const phrase_t *f, int k) { for (int i = 0; i < f->n; i++) if (pl_in(f, i) && !k--) return i; return -1; }      /* the k-th of those there */
static int pl_now(const phrase_t *f) { return pl_nth(f, lim(pl_i, 0, pl_many(f) - 1)); }
static u32 pl_sum_(const phrase_t *f) { u32 h = f->bars * 77u + f->n; for (int i = 0; i < f->n; i++) { const ev_t *e = &f->e[i]; h = (h ^ ((u32)e->at | (u32)e->len << 8 | (u32)e->n << 16 | (u32)e->vel << 24)) * 0x9E3779B1u; h ^= h >> 15; } return h; }
static int pl_on(int op) { return pl_op == op && pl_for == chosen_() && pl_sum == pl_sum_(&pl_f); }      /* (pl_f is filled) the same thing is still being done */
static void place_pick(int o) { const char *no = pl_get(&pl_f); if (no) { say(no); return; } pl_i = lim(lim(pl_i, 0, pl_many(&pl_f) - 1) + o, 0, lim(pl_many(&pl_f) - 1, 0, NOTES)); pl_op = 0; }
static void place_turn(int i, int o)                         /* mark() is done. 1: MOVE, 2: SHIFT */
{
    const char *no = pl_get(&pl_f); if (no) { say(no); return; } if (!pl_many(&pl_f)) { say("NO NOTES IN THIS BAR"); return; }
    const int line = g.part != PADS && g.part != DRUMS, own = pl_cell(), all = pl_f.bars * 16, b = bar_now() - 1, st = pl_grid() == 1 ? 2 : pl_grid() ? 4 : 1; if (!pl_on(i)) { pl_was = pl_f; pl_op = i; pl_net = 0; pl_i0 = pl_now(&pl_f); }
    static phrase_t f ST_POOL; f = pl_was; int to = 0; const int n0 = f.e[pl_i0].n;
    if (i == PL_MOVE) for (int k = 0; k <= all; k++) {       /* to the next place where there is room for it */
        pl_net += o; to = ((f.e[pl_i0].at + pl_net * st) % all + all) % all; int full = 0; for (int j = 0; j < f.n; j++) full |= j != pl_i0 && pl_was.e[j].at == to && (line || pl_was.e[j].n == n0); if (!full) { f.e[pl_i0].at = (u8)(to & 127); break; }
    } else {
        pl_net += o; const int a0 = own || b < 0 ? 0 : b * 16, len = own || b < 0 ? all : 16; if (pl_net * st >= len || pl_net * st <= -len) pl_net = 0;
        for (int j = 0; j < f.n; j++) if (pl_in(&pl_was, j)) f.e[j].at = (u8)((a0 + ((f.e[j].at - a0 + pl_net * st) % len + len) % len) & 127);
    }
    sort(f.e, f.n); if (line) tight(&f); if (!own) for (int j = 0; j < f.n; j++) if (f.e[j].at + f.e[j].len > all) f.e[j].len = (u8)(all - f.e[j].at);
    if (own) { const int c = cell_(g.cur, g.part, b); if (!keep_bar(c, f.e, f.n, g.b.flag[c])) { say("NO ROOM: UNLOCK SOME"); return; } } else g.s[g.cur].p[g.part].ph = f;
    if (i == PL_MOVE) { if (!own && b >= 0) bar_c = (to >> 4) + 1; pl_i = 0; for (int j = 0, k = 0; j < f.n; j++) if (pl_in(&f, j)) { if (f.e[j].at == to && f.e[j].n == n0) pl_i = k; k++; } }      /* (over a bar's line: the next bar is the one chosen) */
    bake(); pl_for = chosen_(); (void)pl_get(&pl_f); pl_sum = pl_sum_(&pl_f);
}
static void place_knobs(void)
{
    static const char *const G_N[3] = {"16", "8", "4"}; const char *no = pl_get(&pl_f); copy(kn_[0], "NOTE", 6); copy(kn_[1], "MOVE", 6); copy(kn_[2], "SHIFT", 6); copy(kn_[3], "GRID", 6); for (int i = 0; i < 4; i++) copy(kv_[i], "-", 6);
    if (!all_ && timed(&g.s[g.cur].p[g.part])) copy(kv_[3], G_N[g.s[g.cur].p[g.part].grid], 6); if (no || !pl_many(&pl_f)) return;
    const int k = pl_now(&pl_f), at = gr_at(&pl_f.e[k], pl_grid(), pl_f.bars * 16); num(kv_[0], lim(pl_i, 0, pl_many(&pl_f) - 1) + 1);
    num(kv_[1], (at >> 4) + 1 + (pl_cell() ? bar_now() - 1 : 0)); { int n = 0; while (kv_[1][n]) n++; kv_[1][n++] = '.'; num(kv_[1] + n, (at & 15) + 1); } num(kv_[2], pl_on(PL_SHIFT) ? pl_net : 0);
}
static void place_picture(void)                              /* your notes, over a bar or the phrase; the lines are beats, the tall ones bars. The one chosen is white, and its bar and sixteenth are MOVE's */
{
    const char *no = pl_get(&pl_f); const int p = g.part, b = bar_now() - 1, one = b >= 0; if (no || !pl_many(&pl_f)) { mid_(74, no ? no : "NO NOTES IN THIS BAR", INK_W | MID); return; }
    const int all = pl_f.bars * 16, a0 = one && !pl_cell() ? b * 16 : 0, len = one ? 16 : all, W_ = one ? 112 : 120, X = one ? 4 : 0, pick_ = pl_now(&pl_f); int lo = 127, hi = 0; for (int i = 0; i < pl_f.n; i++) if (pl_in(&pl_f, i)) { const int n = pl_f.e[i].n; if (n < lo) lo = n; if (n > hi) hi = n; }
    for (int k = 0; k <= len; k += one ? 1 : 4) { const int x = X + k * W_ / len, bar = !(k & 15), beat = !(k & 3); if (x < SW) for (int y = bar ? 53 : beat ? 56 : 103; y < 107; y += bar ? 2 : beat ? 4 : 2) dot(x, y, INK_W | FAINT); }
    for (int i = 0; i < pl_f.n; i++) {
        if (!pl_in(&pl_f, i)) continue; const ev_t e = pl_f.e[i]; const int at = gr_at(&e, pl_grid(), all) - a0, me = i == pick_, x = X + lim(at, 0, 127) * W_ / len, y = hi > lo ? 98 - (e.n - lo) * 42 / (hi - lo) : 77, w = p == DRUMS ? one ? 5 : 2 : e.len * W_ / len - 1;
        rect(x + 1, y, lim(w, 1, SW - x - 1), 3, me ? INK_W : p + 1); if (me) { rect(x, 53, 1, 54, INK_W); rect(x + 1, y - 1, lim(w, 1, SW - x - 1), 5, INK_W); }
    }
}
