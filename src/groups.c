/* The drums in groups: the kick, the snare and clap, the hats, and the percussion (the toms and perc.c's layers). Part of strofa.c's unit, inside compose.c, before bars.c. Each has a level (note(), sound.c),
 * and in a song they come in and leave one by one (ways.c). Here: the fill at a section's end, as much of it as you like, and the turn at the end of a phrase, both over whatever beat there is */
enum { DG_KICK, DG_SNARE, DG_HATS, DG_PERC, DGS, FL_AUTO = 0, FL_MOST = 11, DR_MOST = 150 };      /* dr_fill: AUTO, by STRAY, as it was; 1 none; then 10 to 100 */
enum { DW_ALL, DW_KICK, DW_TOPS, DW_SWAP, DW_DICE, DW_MOST = DW_DICE + 19, DO_AUTO = 0, DO_OFF, DO_IN, DO_ON, DO_OUT, DOS };      /* DO_: nobody; its second half; all of it; its first half */
static int dg_(int n) { return n == 35 || n == 36 ? DG_KICK : n >= 37 && n <= 40 ? DG_SNARE : n == 42 || n == 44 || n == 46 || n == 49 ? DG_HATS : DG_PERC; }
static int dr_level(int n, int vel) { const int l = 100 + g.dr_lev[dg_(n)]; return l == 100 ? vel : l <= 0 ? 0 : lim((vel * l + 50) / 100, 1, 127); }
static int phrase_end(int b, int bars, int every) { return b % every == every - 1 || b == bars - 1; }
static int fill_len(int si)                                  /* how many steps of the section's end are a fill */
{
    const sec_t *s = &g.s[si]; const part_t *p = &s->p[DRUMS]; if (s->bars < 2) return 0;
    if (g.dr_fill != FL_AUTO) { const int a = g.dr_fill - 1; return !a || s->kind == K_BREAK ? 0 : a <= 3 ? 4 : a <= 6 ? 8 : a <= 8 ? 12 : 16; }
    if (p->stray <= 8) return 0; if (p->mine && p->ph.n) return s->bars > p->ph.bars ? 4 : 0; return s->kind == K_BREAK ? 0 : p->stray > 60 ? 8 : 4;
}
static int snare_(void) { for (int i = 0; i < wn; i++) if (dg_(W[i].n) == DG_SNARE) return W[i].n; return 38; }      /* the beat's own */
static void drop_from(int from, int to) { int k = 0; for (int i = 0; i < wn; i++) if (W[i].at < from || W[i].at >= to) W[k++] = W[i]; wn = k; }
static void fill_(int from, int l, int a)                    /* l steps of it, a: 1 to 10, how full */
{
    drop_from(from, from + l); for (int k = 0; k < l; k++) {
        const int x = k * 10 / l; if (k % 4 == 0) put(from + k, 1, 36, 94); if (k % 2 ? chance(a * 9) : k == l - 2 || chance(55 + a * 5)) put(from + k, 1, x >= 7 ? 38 : x >= 4 && chance(70) ? 45 : chance(50) ? 38 : 45, 62 + x * 5);
    }
}
static void drums_more(int si, int w)                        /* over the beat in W: the fill, if its amount was set, and the turns */
{
    const sec_t *s = &g.s[si]; const int all = s->bars * 16, l = fill_len(si), a = g.dr_fill - 1;
    if (g.dr_fill > 1 && l) { seed(s->p[DRUMS].seed + 131u + (u32)w, (u32)si, (u32)a); fill_(all - l, l, a); if (a >= 9 && s->bars >= 4) fill_(all / 2 - 4, 4, a - 4); }
    if (!g.dr_turn) return; const int every = g.dr_turn == 1 ? 4 : 2, sn_ = snare_();
    for (int b = 0; b < s->bars; b++) {                      /* the last steps of the bar: a little of each group, so that there is one whoever is heard */
        static const u8 T[6][3][4] = {      /* kick, snare, hats; 2: the open one */
            {{0, 0, 90, 0}, {0, 0, 0, 62}, {60, 78, 0, 70}}, {{0, 72, 0, 92}, {0, 0, 88, 0}, {70, 0, 2, 0}}, {{92, 0, 0, 80}, {0, 58, 0, 84}, {64, 52, 74, 60}},
            {{0, 0, 84, 92}, {80, 0, 0, 0}, {0, 0, 2, 0}}, {{90, 0, 0, 0}, {0, 60, 72, 92}, {0, 2, 0, 66}}, {{0, 88, 0, 0}, {78, 0, 64, 0}, {66, 0, 78, 88}}};
        if (!phrase_end(b, s->bars, every) || (b == s->bars - 1 && l)) continue; const int at = b * 16 + 12, k_ = (int)(stir_(s->p[DRUMS].seed + (u32)w, (u32)(si * 8 + b), 77u) % 6u);
        int any = 0; for (int i = 0; i < wn; i++) any |= 1 << dg_(W[i].n); drop_from(at, at + 4);
        for (int q = 0; q < 3; q++) if (any >> q & 1) for (int k = 0; k < 4; k++) { const int v_ = T[k_][q][k]; if (v_) put(at + k, 1, q == 0 ? 36 : q == 1 ? sn_ : v_ == 2 ? 46 : 42, v_ == 2 ? 80 : v_); }
    }
}
static int groups_in(const ev_t *e, int n, int si)           /* which a section's beat has, a bit each; its fill and its turns don't count */
{
    const int end = g.s[si].bars * 16 - fill_len(si); int m = 0; for (int i = 0; i < n; i++) if (e[i].at < end && !(e[i].n == 49 || (g.dr_turn && (e[i].at & 15) > 11))) m |= 1 << dg_(e[i].n); return m;
}
static int own_of(int it, int q) { return g.dr_own[it] >> (3 * q) & 7; }
static void own_set(int it, int q, int x) { g.dr_own[it] = (u16)((g.dr_own[it] & ~(7 << (3 * q))) | lim(x, 0, DOS - 1) << (3 * q)); }
