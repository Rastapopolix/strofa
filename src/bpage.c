/* PART, ARP's pages: a part's bars, and what is done to the ones chosen. Part of strofa.c's unit, inside panel.c. SELECT picks a bar, or all of them; ALGORITHM a part, and after the last all five.
 * While one bar is chosen it goes round alone (play.c, zoom_), so each version is heard at once. What is locked is stepped over. */
static int all_, bar_c, from_, from_of = -1;                 /* all five parts; the bar, from 1, 0 all; FROM: which on its list, and for which choice that was */
static bars_t from_was ST_POOL;
static int on_bars(void) { return page_ == PG_BARS || page_ == PG_PART || page_ == PG_PLACE; }
static int bar_now(void) { return lim(bar_c, 0, g.s[g.cur].bars); }
static int p0_(void) { return all_ ? 0 : g.part; }
static int p1_(void) { return all_ ? PARTS : g.part + 1; }
static int b0_(void) { const int b = bar_now(); return b ? b - 1 : 0; }
static int b1_(void) { const int b = bar_now(); return b ? b : g.s[g.cur].bars; }
#define EACH_BAR for (int p = p0_(); p < p1_(); p++) for (int b = b0_(); b < b1_(); b++)
static int locks(void) { int n = 0, all = 0; EACH_BAR { all++; n += locked(g.cur, p, b) != 0; } return !n ? 0 : n == all ? 2 : 1; }      /* none, some, all */
static int first_free(void) { EACH_BAR if (!locked(g.cur, p, b)) return cell_(g.cur, p, b); return cell_(g.cur, p0_(), b0_()); }      /* the one the knobs show */
static int from_n(void) { int n = bar_now() ? g.s[g.cur].bars - 1 : 0; for (int i = 0; i < SECS; i++) if (i != g.cur && g.s[i].used) n += bar_now() ? g.s[i].bars : 1; return n; }
static void from_at(int k, int *si, int *b)                  /* the k-th on FROM's list, from 1: this section's other bars, then the other sections'. For all the bars: only a section */
{
    k--; const int me = bar_now(); *si = g.cur; *b = 0; if (me) { if (k < g.s[g.cur].bars - 1) { *b = k < me - 1 ? k : k + 1; return; } k -= g.s[g.cur].bars - 1; }
    for (int i = 0; i < SECS; i++) if (i != g.cur && g.s[i].used) { const int n = me ? g.s[i].bars : 1; if (k < n) { *si = i; *b = k; return; } k -= n; }
}
static int chosen_(void) { return g.cur * 64 + bar_now() * 8 + (all_ ? 7 : g.part); }
static void place_knobs(void); static void place_turn(int i, int o); static int pl_cell(void);
static void bars_knobs(void)
{
    if (page_ == PG_PLACE) { place_knobs(); return; }
    const int c = first_free(), drums = !all_ && g.part == DRUMS, pads = !all_ && g.part == PADS; const u8 q = g.b.bend[c]; const part_t *a = &g.s[g.cur].p[g.part];
    if (page_ == PG_BARS) {
        copy(kn_[0], "WAY", 6); num(kv_[0], g.b.way[c] + 1); copy(kn_[1], "BUSY", 6); num(kv_[1], busy_(q)); kf_[1] = (busy_(q) + 3) * 100 / 6; if (!drums) { copy(kn_[2], "REACH", 6); num(kv_[2], reach_(q)); kf_[2] = (reach_(q) + 3) * 100 / 6; }
        copy(kn_[3], "LOCK", 6); { const int l = locks(); copy(kv_[3], l == 2 ? "YES" : l ? "SOME" : "NO", 6); } return;
    }
    static const char *const E[3][3] = {{"-", "REST", "ASK"}, {"-", "PLAIN", "FILL"}, {"-", "HELD", "CUT"}}, *const M[4] = {"NONE", "ALL", "BEAT", "NOTES"}, *const G_N[3] = {"16", "8", "4"}; copy(kn_[0], "ENDS", 6); copy(kv_[0], E[drums ? 1 : pads ? 2 : 0][ends_(q)], 6);
    copy(kn_[1], "FROM", 6); if (from_of != chosen_()) from_ = 0; if (!from_) copy(kv_[1], !all_ && g.b.flag[c] & C_OWN ? "OWN" : "-", 6); else { int si, b; from_at(from_, &si, &b); kv_[1][0] = (char)('A' + si); kv_[1][1] = bar_now() ? (char)('1' + b) : 0; kv_[1][2] = 0; }
    if (!all_) { copy(kn_[2], "YOURS", 6); copy(kv_[2], a->ph.n ? M[a->mine] : "-", 6); copy(kn_[3], "GRID", 6); copy(kv_[3], timed(a) ? G_N[a->grid] : "-", 6); if (pads) { copy(kn_[3], "TIED", 6); copy(kv_[3], g.tied ? "ON" : "OFF", 6); } }
}
static void bars_turn(int i, int d, int o)                   /* mark() is done */
{
    const int si = g.cur, l = locks(); part_t *a = &g.s[si].p[g.part];
    if (page_ == PG_BARS && i == 3) {
        int full = 0; if ((o > 0 && l == 2) || (o < 0 && !l)) return; if (!started(si) && !g.s[si].p[DRUMS].ph.n) { say("PLAY SOMETHING FIRST"); return; }
        EACH_BAR if (!lock_(si, p, b, o > 0)) full = 1; bake(); if (full) say("NO ROOM: UNLOCK SOME"); return;
    }
    if (page_ == PG_PLACE && (i < 3 || save_ || pl_cell())) { place_turn(i, o); return; }
    if (page_ == PG_PART && i == 2) { if (all_) return; if (!a->ph.n) say("NOTHING OF YOURS YET"); else set(V_MINE, g.part, lim(a->mine + o, 0, 3)); return; }
    if (page_ == PG_PART && i == 3 && g.part == PADS && !all_) { set(V_TIED, 0, o > 0); return; }      /* (their GRID is on PLACE) */
    if (page_ != PG_BARS && i == 3) { if (all_) return; if (!a->ph.n) say("NOTHING OF YOURS YET"); else if (!timed(a)) say("YOURS: ALL OR BEAT"); else set(V_GRID, g.part, lim(a->grid + o, 0, 2)); return; }
    if (l == 2) { say("LOCKED"); return; }
    if (page_ == PG_PART && i == 1) {
        if (from_of != chosen_()) { from_ = 0; from_of = chosen_(); } if (!from_ && o < 0) { EACH_BAR if (!locked(si, p, b)) made_again(si, p, b); bake(); return; }
        const int n = from_n(), to = lim(from_ + o, 0, n); if (to == from_) { if (!n) say("NO OTHER TO TAKE"); return; } if (!from_) from_was = g.b; else { g.b = from_was; bake(); } from_ = to; if (!to) return;
        int s2, b2, full = 0; from_at(to, &s2, &b2); for (int b = b0_(); b < b1_(); b++) { const int q = bar_now() ? b2 : b % g.s[s2].bars; if (all_ && !kept_any(si, b)) g.b.ch[si * BARS + b] = (u8)(rb[s2]->c[q] + 1); for (int p = p0_(); p < p1_(); p++) if (!locked(si, p, b) && !as_bar(si, p, b, s2, q, !all_)) full = 1; }
        bake(); if (full) say("NO ROOM: UNLOCK SOME"); return;
    }
    EACH_BAR { const int c = cell_(si, p, b); if (locked(si, p, b)) continue; const u8 q = g.b.bend[c]; if (page_ == PG_PART) g.b.bend[c] = bent(busy_(q), reach_(q), lim(ends_(q) + o, 0, 2)); else if (i == 0) g.b.way[c] = (u8)lim(g.b.way[c] + o, 0, WAYS); else if (i == 1) g.b.bend[c] = bent(lim(busy_(q) + o, -3, 3), reach_(q), ends_(q)); else if (p != DRUMS) g.b.bend[c] = bent(busy_(q), lim(reach_(q) + o, -3, 3), ends_(q)); }
    bake(); (void)d;
}
static void bars_picture(void)                               /* the section: the parts down, the bars across; what is chosen is framed, what is locked has a line under it */
{
    const int si = g.cur, bars = g.s[si].bars, X = 10, W_ = 110 / bars, here = sec_now() == si && run ? at_ : -1;
    for (int p = 0; p < PARTS; p++) {
        const int y = 54 + p * 11, on = g.s[si].p[p].on, me = all_ || p == g.part; const ev_t *e = bk(si)[p]; const int n = bn(si)[p]; int lo = 127, hi = 0; for (int i = 0; i < n; i++) { if (e[i].n < lo) lo = e[i].n; if (e[i].n > hi) hi = e[i].n; }
        if (me) { rect(0, y - 1, 8, 9, p + 1); text(1, y, P1_[p], 0); } else text(1, y, P1_[p], (p + 1) | (on ? 0 : FAINT));
        for (int i = 0; i < n; i++) { const int row = p == DRUMS ? e[i].n == 36 ? 5 : e[i].n == 42 || e[i].n == 46 || e[i].n == 49 ? 1 : 3 : hi > lo ? 6 - (e[i].n - lo) * 5 / (hi - lo) : 3, now = here >= 0 && on && e[i].at <= here && here < e[i].at + e[i].len, x = X + e[i].at * W_ / 16; rect(x + 1, y + row, p == DRUMS ? 1 : lim(e[i].len * W_ / 16 - 1, 1, X + bars * W_ - x - 2), p == DRUMS ? 1 : p == PADS ? 1 : 2, now ? INK_W : on && e[i].vel & MINE ? p + 1 : (p + 1) | FAINT); }
        for (int b = 0; b < bars; b++) { const int x = X + b * W_; if (locked(si, p, b)) rect(x + 1, y + 8, W_ - 2, 1, on ? p + 1 : (p + 1) | FAINT); else if (b) for (int j = 1; j < 8; j += 3) dot(x - 1, y + j, INK_W | FAINT); }
    }
    { const int x = X + b0_() * W_, w = (b1_() - b0_()) * W_, y = 52 + p0_() * 11, h = (p1_() - p0_()) * 11; rect(x - 1, y, w + 1, 1, INK_W); rect(x - 1, y + h, w + 1, 1, INK_W); rect(x - 1, y, 1, h + 1, INK_W); rect(x + w - 1, y, 1, h + 1, INK_W); }
}
static int bars_rec(void)                                    /* REC there: what you just played is this bar. 0: as on any page */
{
    if (!on_bars() || !bar_now() || !heard_you()) return 0; if (all_) { say("PICK ONE PART FIRST"); return 1; } if (!started(g.cur) && g.part != DRUMS) return 0;
    const int n = add_bar(bar_now() - 1); if (n > 0) { say("YOURS, AND LOCKED: BAR "); say_[19] = 0; copy(say_, "BAR 1 IS YOURS", 20); say_[4] = (char)('0' + bar_now()); if (!run) go(1, 0, 0); } else say(n < 0 ? "NO ROOM: UNLOCK SOME" : "PLAY SOMETHING FIRST"); return 1;
}

/* ---- CHORDS, SECTION and ORDER ---- */
static int ch_bar, ord_;                                     /* the bar whose chord it is, from 0; the place in the song */
static int chord_bar(void) { return lim(ch_bar, 0, g.s[g.cur].bars - 1); }
static int chord_turn(int o)                                 /* AUTO, then each chord there is. 0: notes locked there hold it */
{
    const int b = chord_bar(); u8 *q = &g.b.ch[g.cur * BARS + b]; if (kept_any(g.cur, b)) return 0; int k = 0; const int at = *q & CH_YOURS ? (*q & 127) - 1 : -1; if (at >= 0) for (int i = 0; i < sc.roots; i++) if (sc.rt[i] == at) k = i + 1;
    k = lim(k + o, 0, sc.roots); *q = k ? (u8)(CH_YOURS | (sc.rt[k - 1] + 1)) : 0; bake(); return 1;
}
/* ---- PROGRESSION: its chords, one after another. A key sets the one that is chosen, and goes to the next ---- */
static int pr_sel, pr_gone; static const char *const PT_N[PTYPES] = {"-", "7", "9", "SUS2", "SUS4", "5TH"};
static int prog_at(void) { return pr_sel = lim(pr_sel, 0, g.pr_n < PR_MOST ? g.pr_n : PR_MOST - 1); }      /* one past the last: a new one */
static const char *prog_root(int k) { return pc_name(g.key + sc.key[pr_root(k)]); }
static const char *prog_name(int k)                          /* "Dm7", "As4" */
{
    static const char *const T[PTYPES] = {"", "7", "9", "s2", "s4", "5"}; static char b[10]; const int t = pr_type(k); copy(b, t >= PT_SUS2 ? prog_root(k) : chord_name(pr_root(k)), 6); int n = 0; while (b[n]) n++; copy(b + n, T[t], 4); return b;
}
static void prog_knobs(void)
{
    if (knob_t <= 0.f && say_t <= 0.f) pr_gone = 0; const int k = prog_at(), new_ = k == g.pr_n; copy(kn_[0], "AT", 6); num(kv_[0], k + 1); copy(kn_[1], "ROOT", 6); copy(kv_[1], new_ ? "-" : prog_root(k), 6); copy(kn_[2], "TYPE", 6); copy(kv_[2], new_ ? "-" : PT_N[pr_type(k)], 6); copy(kn_[3], "BARS", 6); if (new_) copy(kv_[3], "-", 6); else num(kv_[3], pr_bars(k));
}
static void prog_turn(int i, int o)
{
    const int k = prog_at(), new_ = k == g.pr_n; if (i == 1 && o < 0 && pr_gone) return; pr_gone = 0;      /* (a chord has gone: the same turn doesn't go on into the next) */
    if (i == 0) { pr_sel = k + o; prog_at(); return; }
    if (new_) { if (i == 1 && o > 0) pr_set(k, 0, 0, k ? pr_bars(k - 1) : 1); else say("TURN ROOT, OR PLAY"); return; }
    const int r = g.pr_c[k] % sc.roots, t = pr_type(k), b = pr_bars(k); if (i == 1 && r + o < 0 && g.pr_n < 2) return; if (i == 1) { pr_gone = r + o < 0; pr_set(k, r + o, t, b); if (pr_gone) say("CHORD GONE"); } else if (i == 2) pr_set(k, r, t + o, b); else pr_set(k, r, t, b + o);
}
static void prog_key(int k)                                  /* the scale's step at or under it that a chord stands on */
{
    const int at = prog_at(), new_ = at == g.pr_n, d = mod_(deg_of(lim(LOW_KEY + k + 12 * oct_, 0, 127), &(int){0})); int r = 0; while (r + 1 < sc.roots && sc.rt[r + 1] <= d) r++;
    mark(); pr_set(at, r, new_ ? 0 : pr_type(at), new_ ? at ? pr_bars(at - 1) : 1 : pr_bars(at)); say(prog_name(at)); if (!run) { ST_LOCK(); const int c = pr_root(at), t = pr_type(at); for (int i = 0; i < 3; i++) note(PADS, note_of(4 * sc.n + ptone_(c, i, t)), 84, .8f, 0); ST_FREE(); } pr_sel = at + 1 < PR_MOST ? at + 1 : 0;
}
static void prog_picture(void)
{
    const int at = prog_at(), now = run && g.pr_on ? pr_slot((int)pr_now) : -1; for (int k = 0; k < PR_MOST; k++) {
        const int x = 1 + k % 4 * 30, y = 53 + k / 4 * 27, me = k == at; if (k >= g.pr_n) { if (me) { rect(x, y, 28, 24, INK_W | MID); rect(x + 1, y + 1, 26, 22, 0); text(x + 11, y + 8, "+", INK_W); } else rect(x + 11, y + 11, 5, 1, INK_W | FAINT); continue; }
        const char *s = prog_name(k); char b[4]; rect(x, y, 28, 24, me ? INK_W : now == k ? INK_W | MID : INK_W | FAINT); if (now != k) rect(x + 1, y + 1, 26, 22, 0); text(x + (28 - wide(s)) / 2, y + 4, s, now == k ? 0 : g.pr_on ? INK_W : INK_W | MID); num(b, pr_bars(k)); text(x + (28 - wide(b)) / 2, y + 14, b, now == k ? 0 : INK_W | MID);
    }
}
static const char *const HOW_N[HOWS] = {"WHOLE", "INTRO", "OUTRO", "BEATS", "GROOV", "RIDE", "BREAK", "BUILD", "DROP", "OUT", "LIVE"}, *const KIND_N[4] = {"PLAYED", "CONTRAST", "LIFT", "BREAKDOWN"};
static void rhyme_picture(void)                              /* the lead's lines, one under another, each with its letter and its ending in white. Eight are two verses, side by side */
{
    const int si = g.cur, n = lim(rh_n[si], 0, BARS), w = g.rhyme[si], why = rh_why(), two = n > 4; if (why == 1 || why == 2) { mid_(64, why == 1 ? "PLAY SOMETHING FIRST" : "IT NEEDS FOUR", INK_W); if (why == 2) { mid_(75, "PHRASES OF THE LEAD.", INK_W); mid_(91, "SECTION, BARS", INK_W | MID); } return; }
    const ev_t *e = bk(si)[LEAD]; const int len = g.s[si].bars * 16 / n, W_ = two ? 48 : 106; int lo = 127, hi = 0; for (int i = 0; i < bn(si)[LEAD]; i++) { if (e[i].n < lo) lo = e[i].n; if (e[i].n > hi) hi = e[i].n; }
    for (int u = 0; u < n; u++) { const int x = 1 + u / 4 * 61, y = 53 + u % 4 * 14; const char s[2] = {w ? (char)('A' + RH_[w][u & 3]) : '-', 0}; if (w && !why) inv_(x + 1, y + 3, s, RH_[w][u & 3] ? LEAD + 1 : INK_W); else text(x + 1, y + 3, s, INK_W | MID); if (u % 4) dotted(y - 1, INK_W | FAINT); }
    for (int i = 0; i < bn(si)[LEAD]; i++) {
        const int u = e[i].at / len, x = 12 + u / 4 * 61 + e[i].at % len * W_ / len, y = 53 + u % 4 * 14 + (hi > lo ? 9 - (e[i].n - lo) * 9 / (hi - lo) : 5), end = w && !why && rh_at[si][u] < 128 && e[i].at >= rh_at[si][u];
        rect(x, y, lim(e[i].len * W_ / len - 1, 1, W_ - e[i].at % len * W_ / len), 2, end ? INK_W : e[i].vel & MINE ? LEAD + 1 : (LEAD + 1) | FAINT);
    }
}
static void song_pictures(void)
{
    if (page_ == PG_RHY) rhyme_picture(); if (page_ == PG_PROG) prog_picture();
    const int si = g.cur, here = run ? at_ / 16 : -1;
    if (page_ == PG_CHRD) for (int b = 0; b < g.s[si].bars; b++) {
        const int x = 1 + b % 4 * 30, y = 56 + b / 4 * 25, me = b == chord_bar(), now = here == b && sec_now() == si; const char *s = started(si) ? chord_name(chord(si)[b]) : "-"; rect(x, y, 28, 21, me ? INK_W : now ? INK_W | MID : INK_W | FAINT); if (!now) rect(x + 1, y + 1, 26, 19, 0); text(x + (28 - wide(s)) / 2, y + 7, s, now ? 0 : INK_W);
        if (g.b.ch[si * BARS + b]) rect(x + 6, y + 17, 16, 1, now ? 0 : INK_W);
    }
    if (page_ == PG_SECT) for (int i = 0; i < SECS; i++) {
        const int y = 55 + i * 13, me = i == si; char b[8] = {(char)('A' + i), 0}; if (me) inv_(2, y, b, INK_W); else text(2, y, b, INK_W | MID); if (!g.s[i].used) { rect(16, y + 3, 5, 1, INK_W | FAINT); continue; }
        text(16, y, i ? KIND_N[g.s[i].kind & 3] : "FIRST", me ? INK_W : INK_W | MID); for (int k = 0; k < g.s[i].bars; k++) rect(76 + k * 5, y + 1, 4, 5, run && sec_now() == i && k == here ? INK_W : me ? INK_W | MID : INK_W | FAINT);
    }
    if (page_ == PG_ORD) for (int i = 0; i < CHAIN; i++) {
        const int small = g.nchain > 16, x = 1 + i % 8 * 15, y = small ? 54 + i / 8 * 13 : 57 + i / 8 * 25, H = small ? 12 : 21, me = i == lim(ord_, 0, g.nchain - 1), now = run && song_ && item == i; if (i >= g.nchain) { if (small || i < 16) dot(x + 6, y + H / 2, INK_W | FAINT); continue; }
        static const u8 HI[HOWS] = {7, 3, 3, 3, 5, 6, 3, 5, 8, 3, 0}; const char s[2] = {(char)('A' + g.chain[i]), 0}; rect(x, y, 13, H, me ? INK_W : now ? INK_W | MID : INK_W | FAINT); if (!now) rect(x + 1, y + 1, 11, H - 2, 0); text(x + 4, y + (small ? 2 : 3), s, now ? 0 : INK_W); if (small) continue;
        if (g.how[i] == I_LIVE) { for (int p = 0; p < PARTS; p++) if (g.play[i] >> p & 1) rect(x + 2 + p * 2, y + 14, 1, 5, now ? 0 : p + 1); continue; } if (save_) { for (int q = 0; q < DGS; q++) for (int z = 0; z < 2; z++) if (kit_shown(i, z) >> q & 1) rect(x + 2 + z * 5, y + 12 + q * 2, 4, 1, now ? 0 : me || own_of(i, q) ? INK_W : INK_W | MID); continue; } const int h = HI[g.how[i]]; rect(x + 3, y + 20 - h, 7, h, now ? 0 : INK_W | MID);      /* a performance's: a line a part heard in it */
    }
}
