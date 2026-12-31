/* LISTEN: the song hears what you play over it, and changes with you. Part of strofa.c's unit, inside play.c, after perform.c. The main loop does all of it, once a picture (hark), and the
 * song is written again; the sound's interrupt only plays the new one. compose.c has what was heard (hk) and hears it in the chords, bars.c has a part take it up.
 *   WHEN   OFF; ROUND: when the section comes round, chords that suit all you played, each bar's where you played it; BAR: at the next bar, a chord that suits the bar you just played
 *   PULL   how far your notes move the chords        BY   the part that takes your phrase up, where you played it, or a bar later      HOLD   how many rounds it lasts once you stop
 * What is locked, and what you played before, stays. It passes, unless REC keeps it. */
static u32 hk_bar, hk_done; static int hk_at = -1, hk_new;   /* the step this bar began at, and the one that was dealt with; which bar of the section it is; something was heard this round */
static const u8 HOLDS[5] = {1, 2, 4, 8, 0};                  /* 0: until something else is played */
static void hk_clear(void) { memset(&hk, 0, sizeof hk); hk_at = -1; hk_new = 0; }
EXPORT(hk_drop) void hk_drop(void) { const int was = hk.on; hk_clear(); if (was) bake(); }
static int hk_take(u32 from, int to, int si)          /* the notes of the bar that began at that step, into bar `to`: how many */
{
    int n = 0; const int part = g.part; ev_t e[HK_N]; for (int i = 0; i < caps && n < HK_N; i++) {
        const float t = cap[i].t - (float)from; if (t < -.5f || t >= 15.5f) continue; const int at = (int)(t + .5f), nn = part == DRUMS ? as_drum(cap[i].n) : cap[i].n; if (there(e, n, to * 16 + at, nn)) continue;
        const float l = cap[i].open ? now_() - cap[i].t : cap[i].len; n = in_(e, n, (ev_t)EV_((u8)(to * 16 + at), (u8)(part == DRUMS ? 1 : lim((int)(l + .5f), 1, 16 - at)), (u8)nn, cap[i].vel)); if (n > HK_N) n = HK_N;
    }
    if (!n) return 0; if (hk.on && (hk.si != si || hk.part != part)) hk_clear(); hk.si = (u8)si; hk.part = (u8)part; for (int i = 0; i < n; i++) hk.e[to][i] = e[i]; hk.n[to] = (u8)n; return n;
}
static int hk_chord(int b, int now)                          /* the chord for the bar after b: what you played there wants, most of all what you ended on, and how one leads to the other. now: the chord that was there; -1: as it is */
{
    float x[8] = {0.f}, top = 1.f, best = -1.0e9f; int k_ = -1; if (hk.part == DRUMS) return -1;
    for (int i = 0; i < hk.n[b]; i++) { const ev_t e = hk.e[b][i]; int off; const int d = mod_(deg_of(e.n, &off)); if (off) continue; const float w = (float)e.len * ((e.at & 15) + e.len > 9 ? 1.6f : .8f) * ((e.at & 3) ? 1.f : 1.4f); for (int k = 0; k < sc.roots; k++) { const int c = sc.rt[k], r = mod_(d - c); x[k] += w * (r == 0 ? hk.part == BASS ? 2.f : 1.f : r == sc.third[c] ? 1.f : r == sc.fifth[c] ? .75f : -.6f); } }
    int from = 0; for (int k = 0; k < sc.roots; k++) { if (sc.rt[k] == now) from = k; if (iabs((int)(x[k] * 16.f)) > (int)(top * 16.f)) top = x[k] < 0.f ? -x[k] : x[k]; }
    for (int k = 0; k < sc.roots; k++) { const float y = x[k] / top * (float)g.hear[HL_PULL] * .03f + (sc.minor ? MIN : MAJ)[sc.as[sc.rt[from]]][sc.as[sc.rt[k]]] * .5f - (dim(sc.rt[k]) ? 1.2f : 0.f); if (y > best) { best = y; k_ = k; } } return k_ < 0 ? -1 : sc.rt[k_];
}
static void hark(void)
{
    const int when = g.hear[HL_WHEN]; if (!run || !steps_) { hk_at = -1; hk_done = ~0u; return; } if (!when) { if (hk.on) hk_drop(); return; }
    ST_LOCK(); const u32 now = steps_ - 1u, bg = begun; const int a = at_, si = sec_now(), len = (song_ ? item_len(item) : g.s[si].bars) * 16, raw = (int)(now - bg); ST_FREE(); if (raw < 0 || raw >= len) return;
    const u32 bar = bg + (u32)(raw & ~15); const int b = lim(a >> 4, 0, g.s[si].bars - 1), last = raw + 16 >= len, bars = g.s[si].bars; if (bar != hk_bar) { hk_bar = bar; hk_at = b; }
    if ((raw & 15) < 13 || hk_done == bar) return; hk_done = bar;      /* once a bar, three steps before the next: there is time to write it */
    const int next_ = last ? song_ ? -1 : 0 : b + 1 < bars ? b + 1 : 0, to = when == HK_BAR ? next_ : b; int again = 0;
    if (to >= 0 && hk_take(bar, to, si)) {
        hk_new = 1; if (when == HK_BAR) { const int c = hk_chord(to, br->c[si][b]); hk.ch[to] = (u8)(c < 0 ? 0 : c + 1); hk.on = 1; hk.age = 1; again = 1; }
    }
    if (last) {                                              /* it comes round */
        if (hk_new) { hk.on = 1; hk.age = 1; again = 1; } else if (hk.on && hk.si == si) { const int h = HOLDS[g.hear[HL_HOLD] % 5]; if (h && hk.age >= h) { hk_drop(); hk_new = 0; return; } if (hk.age < 30) hk.age++; again = 1; } hk_new = 0;
    }
    if (again) bake();
}
static int hk_keep(void)                                     /* REC on its page: the chords and the part that took you up are the song's now. How many bars, 0 nothing, -1 no room */
{
    if (!hk.on) return 0; const int si = hk.si, p = hk_by(si); int n = 0, full = 0; mark();
    for (int b = 0; b < g.s[si].bars; b++) { u8 *q = &g.b.ch[si * BARS + b]; int did = 0; if (!*q && hk.part != DRUMS && (hk.ch[b] || (g.hear[HL_WHEN] == HK_ROUND))) { *q = (u8)(CH_YOURS | (br->c[si][b] + 1)); did = hk.ch[b] || hk.n[b]; } if (p >= 0 && hk.n[b] && !locked(si, p, b)) { ev_t a[BAR_N]; const int m = part_bar(si, p, b, a); if (!yours_(si, p, b, a, m, 0)) full = 1; else did = 1; } n += did; }
    g.own_key |= 1; hk_clear(); caps = 0; bake(); return full ? -1 : n;
}
