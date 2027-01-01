/* Who of the drums is heard in a song: the kick, the snare, the hats and the percussion (groups.c) come in and leave by themselves. Part of strofa.c's unit, inside play.c, after perform.c.
 *   ALL     the whole kit or none of it, as the chain has it
 *   KICK    first, then the hats, the snare, the percussion          TOPS   the hats and the percussion first, the kick last
 *   SWAP    two or three at a time, which trade places from block to block; all together in the drops
 *   DICE n  a plan of its own for each n
 * It is worked out from the chain each time it is asked, so a block that is changed or added fits in. A group that the beat hasn't got is left out of the plan: another comes in its turn, and
 * there is always someone. Each group of each block can be set by hand over it (dr_own: three bits a group). What a fill plays is heard whoever has the block */
static const char *const DO_N[DOS] = {"AUTO", "OFF", "IN", "ON", "OUT"};
static const char *way_name(int w) { static char b[8]; static const char *const N[DW_DICE] = {"ALL", "KICK", "TOPS", "SWAP"}; if (w < DW_DICE) return N[w]; int n = w - DW_DICE + 1, k = 4; b[0] = 'D'; b[1] = 'I'; b[2] = 'C'; b[3] = 'E'; if (n > 9) b[k++] = (char)('0' + n / 10); b[k++] = (char)('0' + n % 10); b[k] = 0; return b; }
static int kit_of(int si) { int m = rb[si]->dr; for (int l = 0; l < LAYERS; l++) if (g.perc[l][PC_HITS] && g.perc[l][PC_LEVEL]) m |= 1 << DG_PERC; return m; }
static int layered(int how) { return how == I_BEATS || how == I_GROOVE || how == I_RIDE; }
static int kit_all(int it, int half)                         /* ALL: 15 or 0 */
{
    const int how = g.how[it]; if (how == I_LIVE) return g.play[it] & 1 ? 15 : 0; if (how >= I_BEATS) return LAYER[how - I_BEATS][half] & 1 ? 15 : 0;
    return (how == I_INTRO && !half) || (how == I_OUTRO && half) ? 0 : 15;
}
static int kit_plan(int it, int si, int half)
{
    static const u8 O[DW_DICE][DGS] = {{0}, {DG_KICK, DG_HATS, DG_SNARE, DG_PERC}, {DG_HATS, DG_PERC, DG_SNARE, DG_KICK}, {DG_KICK, DG_HATS, DG_PERC, DG_SNARE}}, PAIR[4] = {1 | 4, 1 | 8, 2 | 4 | 8, 1 | 2 | 8};
    const int how = g.how[it], w = g.dr_way, has = kit_of(si); if (w == DW_ALL || how == I_LIVE || g.nchain < 2) return kit_all(it, half); if (!has) return 15;
    const u32 no = (u32)w * 97u; const int dice = w >= DW_DICE, swap = w == DW_SWAP || (dice && stir_(no, 1u, 7u) % 3u == 0), tops = w == DW_TOPS || (dice && stir_(no, 2u, 7u) & 1);
    u8 o[DGS]; int n = 0; if (!dice) for (int i = 0; i < DGS; i++) { if (has >> O[w][i] & 1) o[n++] = O[w][i]; }
    else { int left = has; while (left) { int q = (int)(stir_(no, (u32)n, 11u) & 3u); while (!(left >> q & 1) || (!n && q == DG_SNARE && left != 1 << DG_SNARE)) q = (q + 1) & 3; left &= ~(1 << q); o[n++] = (u8)q; } }      /* (the snare never opens a song) */
#define FIRST(c) ({ int m_ = 0; for (int i_ = 0; i_ < (c) && i_ < n; i_++) m_ |= 1 << o[i_]; m_; })
    if (how == I_INTRO) return half ? FIRST(n > 2 ? 2 : 1) : tops || swap ? FIRST(1) : 0;
    if (how == I_OUTRO) return half ? 0 : FIRST(2);
    if (how == I_WHOLE) {                                    /* a verse: the last to come waits for the middle of the first one, and after that one of them rests now and then; a lift has them all */
        const int kind = g.s[si].kind; if (kind == K_LIFT) return has; if (kind == K_BREAK) return FIRST(half ? 2 : 1); int t = 0; for (int i = 0; i < it; i++) t += g.how[i] == I_WHOLE && g.chain[i] == g.chain[it];
        if (half || n < 3) return has; if (!t) return FIRST(n - 1); return swap || t & 1 ? has & ~(1 << o[(t + (swap ? 0 : n - 2)) % n]) : has;
    }
    if (how == I_DROP) return has;
    if (how == I_BREAK) return has & (!half ? 0 : tops ? 1 << DG_HATS : swap ? 1 << DG_PERC : 0);
    if (how == I_BUILD) return has & (half ? 1 << DG_HATS | 1 << DG_PERC : tops || swap ? 1 << DG_HATS : 0);      /* (the roll is its own: build_drums) */
    if (how == I_OUT) return FIRST(half ? 1 : 2);
    int open = 0; while (open < g.nchain && layered(g.how[open])) open++;
    if (it < open) {                                         /* the way in, up to the first break or drop */
        if (!swap) { const int slots = 2 * open - 1; return FIRST(1 + (2 * it + half) * (n - 1) / slots); }
        int m = 0, k = dice ? (int)(stir_(no, 5u, 3u) & 1u) : 0; for (int i = 0; i <= it; i++) { const int was = m; for (int z = 0; z < 4; z++) { m = PAIR[k++ & 3] & has; if (m && m != was) break; } } return m ? m : has;
    }
    int t = 0, x = n - 1; for (int i = open; i < it; i++) if (layered(g.how[i])) { t++; if (dice) x = (x + 1 + (int)(stir_(no, (u32)i, 23u) % (u32)(n > 1 ? n - 1 : 1))) % n; }      /* after that they are all there, but for one that rests, for the block or its first half: another each time */
    if (n < 3) return has; if (!dice) x = swap ? (n - 1 + t) % n : n - 1 - t % (n - 1); return has & ~(!half || swap ? 1 << o[x] : 0);
#undef FIRST
}
static int kit_at(int it, int si, int at)                    /* who is heard at this step of the song, a bit a group */
{
    const int len = item_len(it) * 16, in = at - item_at(it), half = in >= len / 2, how = g.how[it]; int m = kit_plan(it, si, half), by = 0;
    for (int q = 0; q < DGS; q++) { const int x = own_of(it, q); if (!x) { by |= 1 << q; continue; } m = (m & ~(1 << q)) | (x == DO_ON || x == (half ? DO_IN : DO_OUT)) << q; }
    if (m && m != 15 && how != I_BREAK && how != I_BUILD && how != I_OUT && at >= g.s[si].bars * 16 - fill_len(si)) m |= by & (1 << DG_SNARE | 1 << DG_PERC);      /* (the fill) */
    return m;
}
/* MOVE in a song: how busy a block is for what it is for, -100 to 100, 0 as its section is */
static int energy_(int it, int si, int at)
{
    static const i8 E[HOWS] = {0, -80, -80, -100, -40, 30, -80, 0, 100, -80, 0}; const int how = g.how[it], len = item_len(it) * 16, in = at - item_at(it); int e = E[how];
    if (how == I_BUILD) e = -80 + 180 * in / len; if (how == I_OUT && in >= len / 2) e = -100; if (how == I_WHOLE && g.nchain > 1) { int t = 0; for (int i = 0; i < it; i++) t += g.how[i] == I_WHOLE && g.chain[i] == g.chain[it]; e = g.s[si].kind == K_LIFT ? 50 + 25 * lim(t, 0, 2) : g.s[si].kind == K_BREAK ? 0 : t ? 15 : -40; }
    return lim(e * g.dr_move / 60, -100, 100);
}
static int moved_bar(int si, int at)                         /* this bar is the map's, and not in a fill or a turn */
{
    const part_t *p = &g.s[si].p[DRUMS]; const int b = at >> 4, c = cell_(si, DRUMS, b); return !(p->mine && p->ph.n) && !(g.b.way[c] | g.b.bend[c] | g.b.id[c]) && at < g.s[si].bars * 16 - fill_len(si) && !(g.dr_turn && (at & 15) > 11 && phrase_end(b, g.s[si].bars, g.dr_turn == 1 ? 4 : 2));
}
static const u8 GOES_[16] = {97, 12, 70, 25, 88, 6, 64, 31, 94, 18, 76, 37, 82, 3, 58, 45};      /* the order the steps of a bar come and go in, by how much: the sixteenths first */
static int calmer(int it, int si, int at, int n)             /* this hit isn't played here */
{
    const int q = dg_(n); if (!song_ || !g.dr_move || lb_on > 1 || (q != DG_SNARE && q != DG_HATS) || n == 49) return 0; const int e = energy_(it, si, at); return e < 0 && moved_bar(si, at) && !(sp_[si].calm[q == DG_HATS] >> (at & 15) & 1) && GOES_[at & 15] < -e;
}
static void busier(int it, int si, int at, int kit)          /* and these are, softly */
{
    if (!song_ || !g.dr_move || lb_on > 1) return; const int e = energy_(it, si, at), k = at & 15; if (e <= 0 || !moved_bar(si, at) || GOES_[k] >= e) return; const ev_t *w = rb[si]->e[DRUMS];
    for (int p = 0; p < 2; p++) {
        if (!(sp_[si].busy[p] >> k & 1) || !(kit >> (p ? DG_HATS : DG_SNARE) & 1)) continue; int there_is = 0; for (int i = 0; i < rb[si]->n[DRUMS]; i++) there_is |= w[i].at == at && dg_(w[i].n) == (p ? DG_HATS : DG_SNARE); if (there_is) continue;
        const int b = g.s[si].bank; later(DRUMS, p ? 42 : b && b < GEN_AB_N ? GEN_AB_SNARE[b - 1] : 38, (p ? k & 1 ? 46 : 60 : 40) + (int)(stir_(steps_, 9u, 5u) & 7u), 0.f, 0.f);
    }
}
static int kit_now(int it, int si, int at) { return song_ ? kit_at(it, si, at) : 15; }
static int kit_shown(int it, int half) { return it < g.nchain ? kit_at(it, g.chain[it], item_at(it) + (half ? item_len(it) * 8 : 0)) & kit_of(g.chain[it]) : 0; }      /* for the ORDER page */
