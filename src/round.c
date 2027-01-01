/* The progression's rounds. Part of strofa.c's unit, inside play.c, before tick(). Three copies of what is written: one being played (br), one for when this round ends (bx), one to write
 * in (bw, the main loop's alone). Each knows which bar of the progression it is for, and which state of the song (ver). tick() changes br and bx round on the step; if what it needs isn't
 * ready (a section jumped to at the last moment), the old one goes on for the picture or so that pr_frame() takes. */
/* pr_next, pr_now: bars begun since PLAY: the next one's number, and this one's */
static void pr_begin(int from)                               /* a round begins, in the sound's time. from: the bar of its section it begins on */
{
    pr_from = (int)pr_now - from; if (!g.pr_on) return; const int w = pr_mod(pr_from); if ((br->off != w || br->ver != bake_ver) && bx->off == w && bx->ver == bake_ver) { baked_t *t = br; br = bx; bx = t; }
}
static int pr_ahead(void)                                    /* the bar of the progression that the next round begins on; -1: there is none */
{
    ST_LOCK(); const int si = sec_now(), len = song_ ? item_len(item) * 16 : g.s[si].bars * 16, raw = (int)(steps_ - begun); int at = (int)pr_next + len / 16 - (raw + 15) / 16, from = song_ ? item + 1 < g.nchain ? item_from(item + 1) : -1 : 0;
    if (pf_next >= 0) { const int drop = lb_on == 3 ? 0 : lb_on == 2 ? (lb_len - lb_at + 15) / 16 - 1 : 99; if (pf_soon) { at = (int)pr_next; from = 0; } else if (lb_on > 1 && (int)pr_next + drop <= at) { at = (int)pr_next + drop; from = 0; } else if (lb_on < 2) from = 0; }
    ST_FREE(); return from < 0 ? -1 : pr_mod(at - from);
}
static void pr_frame(void)                                   /* the main loop, each picture: this round's, if it isn't, and then the next one's */
{
    if (!g.pr_on) return; if (!run) pr_from = song_ ? -item_from(0) : 0; if (br->off != pr_mod(pr_from)) { bake(); return; } if (!run) return;
    const int w = pr_ahead(); if (w < 0 || (bx->off == w && bx->ver == bake_ver)) return; bake_to(w); ST_LOCK(); baked_t *t = bw; bw = bx; bx = t; ST_FREE();
}
EXPORT(rounds) void rounds(void) { pr_frame(); }              /* for whoever plays it without looking: the MIDI file, a browser's tab at the back */
/* ---- changing it. The one who asks has called mark() ---- */
static void pr_seed(void)                                    /* the first time: the chords the section has, one after another */
{
    const int n = g.loop ? lim(g.loop, 1, g.s[g.cur].bars) : g.s[g.cur].bars; g.pr_n = 0; for (int b = 0; b < n; b++) { int k = 0; const int c = started(g.cur) ? br->c[g.cur][b] : 0; while (k < sc.roots - 1 && sc.rt[k] != c) k++; if (g.pr_n && g.pr_c[g.pr_n - 1] == k && pr_bars(g.pr_n - 1) < PR_LONG) { g.pr_t[g.pr_n - 1] = (u8)(g.pr_t[g.pr_n - 1] + 8); continue; } g.pr_c[g.pr_n] = (u8)k; g.pr_t[g.pr_n++] = 0; }
}
static void pr_set(int k, int root, int type, int bars)      /* the k-th; one past the last is a new one. root -1: it goes, if it isn't the only one */
{
    if (k < 0 || k > g.pr_n || k >= PR_MOST) return; ST_LOCK();
    if (root < 0) { if (g.pr_n > 1 && k < g.pr_n) { for (int i = k; i + 1 < g.pr_n; i++) { g.pr_c[i] = g.pr_c[i + 1]; g.pr_t[i] = g.pr_t[i + 1]; } g.pr_n--; } }
    else { if (k == g.pr_n) g.pr_n++; g.pr_c[k] = (u8)lim(root, 0, sc.roots - 1); g.pr_t[k] = (u8)(lim(type, 0, PTYPES - 1) | (lim(bars, 1, PR_LONG) - 1) << 3); }
    if (g.pr_n) { g.pr_on = 1; g.own_key |= 1; } ST_FREE(); bake();
}
