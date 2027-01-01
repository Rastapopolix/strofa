/* PERFORM's page, GLO's first: the keys are its buttons. Part of strofa.c's unit, inside panel.c.
 *   white: F G A B C the parts, out and back; D E F G the sections; A B C D loop a bar, half, a beat, half a beat; E fill, F break, G build
 *   black: the first five, over the parts, hear one alone; then every part back, the four knobs back to 0, and the long build, tapped */
static u8 ps_[27]; static int pp_was;                        /* the keys that are down there, + 1 */
static int black_(int k) { int n = 0; if (white(k) >= 0) return -1; for (int i = 0; i < k; i++) n += white(i) < 0; return n; }
static void ps_holds(void)                                   /* what is held, from the keys that are down */
{
    int solo = 0, loop = 0, fill = 0, brk = 0, build = 0; for (int k = 0; k < 27; k++) if (ps_[k]) { const int w = white(k), b = black_(k); if (b >= 0 && b < PARTS) solo |= 1 << b; if (w >= 9 && w < 13) loop = 16 >> (w - 9); fill |= w == 13; brk |= w == 14; build |= w == 15; }
    pf_solo = (u8)solo; pf_loop = (u8)loop; pf_fill = (u8)fill; pf_brk = (u8)brk; if (build) { if (run) pf_build = 1; } else if (pf_build == 1) pf_build = run ? 2 : 0;
}
static int ps_up(int k) { if (!ps_[k]) return 0; ps_[k] = 0; ps_holds(); return 1; }
static void ps_down(int k)
{
    const int w = white(k), b = black_(k); static const char *const L[7] = {"LOOP: A BAR", "LOOP: HALF A BAR", "LOOP: A BEAT", "LOOP: HALF A BEAT", "FILL", "BREAK", "BUILD: LET GO, DROP"}; ps_[k] = 1;
    if (w >= 0 && w < PARTS) { pf_out ^= (u8)(1 << w); say(PART_N[w]); int n = 0; while (say_[n]) n++; copy(say_ + n, pf_out >> w & 1 ? " OUT" : " BACK", 6); }
    else if (w >= 5 && w < 9) {
        const int s = w - 5; char m[20] = "SECTION A"; m[8] = (char)('A' + s); if (!g.s[s].used) { copy(m, "NO SECTION A YET", 20); m[11] = (char)('A' + s); } else if (!run) { set(V_CUR, 0, s); } else if (pf_next == s) { pf_soon = 1; copy(m + 9, " AT THE BAR", 11); m[9] = ':'; copy(m, "A AT THE BAR", 20); m[0] = (char)('A' + s); } else { pf_soon = 0; pf_next = (signed char)s; copy(m, lb_on ? "A AT THE DROP" : "A IS NEXT", 20); m[0] = (char)('A' + s); }
        say(m);
    } else if (w >= 9) say(L[w - 9]); else if (b >= 0 && b < PARTS) { copy(say_, PART_N[b], 10); int n = 0; while (say_[n]) n++; copy(say_ + n, " ALONE", 8); say_t = 1.6f; knob_t = 0.f; } else if (b == 5) { pf_out = 0; say("ALL PARTS BACK"); } else if (b == 6) { for (int i = 0; i < 4; i++) set(V_PF, i, 0); say("KNOBS AT 0"); }
    else if (b == 7) { const int on = lb_on; if (!run) say("PRESS PLAY FIRST"); else if (!on) { lb_on = 1; say("BUILD: "); num(say_ + 7, 4 << lb_set[LB_LONG]); int n = 0; while (say_[n]) n++; copy(say_ + n, " BARS", 6); } else if (on == 1) { lb_on = 0; say("NO BUILD"); } else { lb_on = 3; say("DROP AT THE BAR"); } }
    ps_holds(); pr_frame();                                  /* (a section asked for just before the bar has its chords in time) */
}
static int ps_light(int k)
{
    const int w = white(k), b = black_(k); if (ps_[k]) return 2; if (w >= 0 && w < PARTS) return pf_out >> w & 1 ? 1 : 2; if (w >= 5 && w < 9) return !g.s[w - 5].used ? 0 : sec_now() == w - 5 ? 2 : 1; if (w >= 9) return 1; return b == 7 && lb_on ? steps_ & 2 ? 1 : 2 : b < 8;
}
static void ps_kept(void)                                    /* the recording ends: it is the song's order */
{
    const int n = pf_keep(); if (!n) { say("NOTHING TO KEEP"); return; } copy(say_, "KEPT: ", 8); num(say_ + 6, n); int k = 6; while (say_[k]) k++; copy(say_ + k, n == 1 ? " BLOCK" : " BLOCKS", 8); say_t = 2.4f; knob_t = 0.f; dirty = 1;
}
static void ps_rec(void) { if (pf_rec) { ps_kept(); return; } rbn = 0; pf_rec = 1; say("RECORDING THIS"); if (!run) go(1, 0, 0); }
static void ps_frame(void) { if (pp_was && !run && pf_rec) ps_kept(); pp_was = run; if (!run) pf_build = lb_on = 0; if (pf_rec && rbn >= PF_BARS) ps_kept(); }      /* stopped, or full: it is kept */
static void ps_knobs(void)
{
    static const char *const N[4] = {"ENRG", "SWEEP", "ROOM", "DIRT"}; for (int i = 0; i < 4; i++) { const int x = pf_k[i]; copy(kn_[i], N[i], 6); num(kv_[i], x); kf_[i] = i < 2 ? x + 50 : x; }
}
static void ps_picture(void)                                 /* the keys, as they lie, and what each does */
{
    static const char T[16] = {'D', 'B', 'P', 'L', 'C', 'A', 'B', 'C', 'D', '1', '2', '4', '8', 'F', 'K', 'U'}; const int now = sec_now(); int w = 0;
    for (int k = 0; k < 27; k++) if (white(k) >= 0) {
        const int x = 4 + w * 7, part = w < PARTS, sect = w >= 5 && w < 9, there_ = !sect || g.s[w - 5].used, on = ps_[k] || (part && !(pf_out >> w & 1)) || (sect && now == w - 5) || (sect && pf_next == w - 5 && (!run || at_ & 2)), ink = part ? w + 1 : INK_W; const char s[2] = {T[w], 0};
        rect(x, 54, 6, 23, on ? ink : ink | FAINT); if (!on) rect(x + 1, 55, 4, 21, 0); text(x + 1, 79, s, on ? ink : there_ ? ink | MID : ink | FAINT); w++;      /* (the letter under its key: a key is as wide as a letter) */
    }
    w = 0; for (int k = 0; k < 27; k++) { if (white(k) >= 0) { w++; continue; } const int x = 4 + w * 7 - 3, b = black_(k), c = b < PARTS ? b + 1 : INK_W; rect(x, 53, 5, 20, 0); if (b < 8) rect(x + 1, 54, 3, 18, ps_[k] || (b == 7 && lb_on && steps_ & 2) ? INK_W : c | (b < PARTS ? FAINT : MID)); else rect(x + 1, 54, 3, 18, INK_W | FAINT); }
    text(5, 90, "PARTS", INK_W | MID); text(40, 90, "SECT", INK_W | MID); text(68, 90, "LOOP", INK_W | MID); text(21, 99, "FILL BREAK BUILD", INK_W | MID);
}
static const char *ps_foot(void)
{
    static char b[22]; if (pf_rec) { copy(b, "REC: ", 8); num(b + 5, rbn); int k = 5; while (b[k]) k++; copy(b + k, " BARS KEPT", 12); return b; } if (pf_next >= 0 && run) { copy(b, pf_soon ? "A AT THE BAR" : lb_on ? "A AT THE DROP" : "A WHEN THIS ENDS", 20); b[0] = (char)('A' + pf_next); return b; }
    if (lb_on == 1) return "BUILD AT THE BAR"; if (lb_on == 3) return "DROP AT THE BAR"; if (lb_on) { copy(b, "BUILD: BAR ", 12); num(b + 11, (lb_at >> 4) + 1); int k = 11; while (b[k]) k++; copy(b + k, " OF ", 5); num(b + k + 4, lb_len >> 4); return b; } return 0;
}
