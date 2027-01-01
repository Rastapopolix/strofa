/* The long build: 4 to 64 bars, started by a tap on PERFORM's last lit black key, and then on its own. Part of strofa.c's unit, inside play.c; its state is in perform.c.
 *   It starts at the next bar. The parts that are out come back one by one. The filters open over all of it, here and outside (moving, move.c); the map's next hits are added to
 *   the drums, and the bass repeats itself on the steps between. The last four bars (two of four) are a build's roll. Then the drop, at the bar: everything back, a crash, and the section
 *   that was asked for. Tapped again, it drops at the next bar.
 * All of it is added as it plays: nothing that was written or played is changed, and as it is notes it goes wherever the part does. */
static int lb_ends(int raw) { return lb_on > 1 && (lb_at + 1 >= lb_len || (lb_on == 3 && !(raw & 15))); }
static int lb_when(int p, int outs, int bars)                /* the bar at which a part that was out is back */
{
    static const u8 ORDER[PARTS] = {DRUMS, BASS, PADS, COUNTER, LEAD}; int n = 0, k = 0; for (int i = 0; i < PARTS; i++) if (outs >> ORDER[i] & 1) { n++; if (ORDER[i] == p) k = n; }
    const int b = k * bars / (n + 1); return b < 1 ? 1 : b;
}
static int lb_step(int raw)                                  /* each sixteenth, before its notes. 1: this is the drop */
{
    const int bar = !(raw & 15); if (lb_on && (pf_build || !run)) lb_on = 0;
    if (lb_on == 1) { if (!bar) return 0; lb_on = 2; lb_at = 0; lb_len = 64 << lb_set[LB_LONG]; lb_outs = pf_out; lb_back = 0; return 0; }
    if (lb_on < 2) return 0;
    if (lb_ends(raw)) { lb_on = 0; pf_out = 0; return 1; }
    lb_at++; if (!(lb_at & 15)) for (int p = 0; p < PARTS; p++) if ((lb_outs & ~lb_back) >> p & 1 && lb_at >> 4 >= lb_when(p, lb_outs, lb_len >> 4)) { lb_back |= (u8)(1 << p); pf_out &= (u8)~(1 << p); }
    return 0;
}
static int struck_(int si, int p, int at, int n) { for (int i = 0; i < bn(si)[p]; i++) { const ev_t *e = &bk(si)[p][i]; if (e->at == at && (n < 0 || e->n == n)) return 1; } return 0; }
static void lb_more(int it, int si, int at)                  /* what it adds to this step */
{
    if (lb_on < 2) return; const sec_t *s = &g.s[si]; const float x = (float)lb_at / (float)lb_len;
    const int thick = (int)(x * (float)lb_set[LB_DRUM] * .7f); if (thick && heard_in(it, si, DRUMS, at)) for (int r = 1; r < 3; r++) {
        const int d = thin(s, r), l = map_level(s, sp_[si].x, sp_[si].y, at & 15, r), n = r == 1 ? s->bank && s->bank < GEN_AB_N ? GEN_AB_SNARE[s->bank - 1] : 38 : 42;
        if ((d && l > 255 - d * 255 / 100) || l <= 255 - lim(d + thick, 0, 100) * 255 / 100 || struck_(si, DRUMS, at, n) || (r == 2 && struck_(si, DRUMS, at, 46))) continue;
        later(DRUMS, n, (r == 1 ? 40 : 46) + (int)(x * 34.f), 0.f, 0.f);
    }
    const int busy = (int)(x * (float)lb_set[LB_BASS]); if ((busy >= 12 && at % 4 == 2) || (busy >= 40 && at % 2 == 0) || busy >= 75) {
        if (!heard_in(it, si, BASS, at) || struck_(si, BASS, at, -1)) return; int n = -1, was = -1; for (int i = 0; i < bn(si)[BASS]; i++) { const ev_t *e = &bk(si)[BASS][i]; if (e->at < at && e->at > was) { was = e->at; n = e->n; } }
        if (!bn(si)[BASS]) return; if (n < 0 || was >> 4 != at >> 4) n = root_note(chord(si)[at >> 4], n < 0 ? 36 : n);      /* the bar's own, or its root if it has had none yet */
        later(BASS, n, 66 + (int)(x * 26.f), .6f * spb / rate, 0.f);
    }
}
