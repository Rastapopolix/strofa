/* The pages, in Tessera's grammar. Part of strofa.c's unit, inside panel.c.
 *   Rows 0-9 what you are on: the part's letter if the page is a part's, its name, its place in the group. 11-46 the four knobs: an amount is a ring, a choice a box; the one
 *   being turned is inverted. A dotted line at 50. 52-107 a picture of what the knobs do. 109 a line, then the group's pages, this one inverted, or what was just done.
 * HOME is the exception: the song is the instrument, so it has the whole screen, and the knobs show at its foot while they turn. */
static float root_(float x) { float r = x > 1.f ? x : 1.f; if (x <= 0.f) return 0.f; for (int i = 0; i < 12; i++) r = .5f * (r + x / r); return r; }
static float turn1_(float t) { t -= (float)(int)t; if (t < 0.f) t += 1.f; return sn((u32)(t * 4294967040.f)); }      /* the sine of t turns */
static int near0_(float x) { return x < 0.f ? -(int)(.5f - x) : (int)(x + .5f); }
static void seg_(float x, float y, float u, float w, int c) { const float dx = u - x, dy = w - y, a = dx < 0.f ? -dx : dx, b = dy < 0.f ? -dy : dy; const int n = (int)(a > b ? a : b) + 1; for (int i = 0; i <= n; i++) dot(near0_(x + dx * (float)i / (float)n), near0_(y + dy * (float)i / (float)n), c); }
static int box_bad;                                          /* a boxed word without a clear cell to each side, or a box against another: tests/ui.mjs asks */
static void dotted(int y, int c) { for (int x = 0; x < SW; x += 2) dot(x, y, c); }
static void inv_(int x, int y, const char *s, int c) { rect(x - 1, y - 1, wide(s) + 2, 9, c); text(x, y, s, 0); }
static void mid_(int y, const char *s, int c) { text((SW - wide(s)) / 2, y, s, c); }
static void big_(int y, const char *s, int c) { int x = (SW - 2 * wide(s)) / 2; for (; *s; s++, x += 12) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[*s - 32][r] >> (4 - k) & 1) rect(x + 2 * k, y + 2 * r, 2, 2, c); }
static const char P1_[PARTS][2] = {"D", "B", "P", "L", "C"};
static int white(int k); static int key_note(int k); static int key_shines(int k);
static int said_(void)                                       /* what was just done, in the title's place, inverted: the header's words wait */
{
    if (say_t <= 0.f) return 0; const int n = wide(say_); rect(0, 0, n + 3 > SW ? SW : n + 3, 9, INK_W); text(n + 1 > SW ? 0 : 1, 1, say_, 0); return 1;
}
static void head_(const char *title, int part, int at, int n)  /* part -1: the page is all the parts'. at of n: its place among its button's pages; n 0 or 1: nothing to say */
{
    rect(0, 9, SW, 1, INK_W); if (said_()) return; int x = 1; if (part >= 0) { rect(0, 0, 9, 9, part + 1); text(2, 1, P1_[part], 0); x = 13; } text(x, 1, title, INK_W);
    if (n > 1 && at >= 0) { char b[8]; num(b, at + 1); int k = 0; while (b[k]) k++; b[k++] = '/'; num(b + k, n); text(SW - 1 - wide(b), 1, b, INK_W | MID); }
}
static void parts_(const char *title, int part)              /* the five parts by the page's number: the one the page is for stands tall, one that is off is faint. Not beside a title too long for them, nor under what was just said */
{
    if (say_t > 0.f || wide(title) + (part >= 0 ? 13 : 1) > 75) return;
    for (int i = 0; i < PARTS; i++) { const int h = i == part ? 7 : 3; rect(78 + i * 4, 8 - h, 3, h, (i + 1) | (g.s[g.cur].p[i].on ? 0 : FAINT)); }
}
static void note_bars(int y)                                 /* the twelve notes from C, standing on y: the scale's are tall, its keynote white */
{
    for (int n = 0; n < 12; n++) { int in = 0; for (int i = 0; i < SCALE_[g.scale].n; i++) in |= (g.key + SCALE_[g.scale].key[i]) % 12 == n; const int h = in ? 14 : 3; rect(1 + n * 10, y - h, 8, h, n == g.key ? INK_W : in ? INK_W | MID : INK_W | FAINT); }
}
static void tune_bars(int y)                                 /* how far each key from C is from the piano's: on the dotted line, not at all; the edges are half a semitone and more. The keynote is white */
{
    dotted(y, INK_W | FAINT); for (int n = 0; n < 12; n++) { const int off = lim((tun_[60 + n] - (60 + n) * 1000) * 7 / 500, -7, 7), x = 1 + n * 10; rect(x, off > 0 ? y - off : y, 8, iabs(off) + 1, INK_W | FAINT); rect(x, y - 1 - off, 8, 3, n == g.key ? INK_W : INK_W | MID); }
}
static void foot_(const char *s) { rect(0, 109, SW, 1, INK_W); if (s) mid_(112, s, INK_W | MID); }
static int tabs_w(const char *const *t, int n) { int x = 1; for (int i = 0; i < n; i++) x += wide(t[i]) + 4; return x - 4; }
static void wedge_(int x, int o) { for (int i = 0; i < 3; i++) rect(x + o * i, 115 - i, 1, 1 + 2 * i, INK_W | MID); }
static void tabs_(const char *const *t, int at, int n)       /* the group's pages, this one inverted; more than fit: from late enough to show it, and a wedge where there are more. As Tessera's mo_foot */
{
    const int gap = tabs_w(t, n) + n - 1 > 119 ? 4 : 5, fit = gap == 5 || tabs_w(t, n) <= 119, x0 = fit ? 1 : 5, x1 = fit ? 119 : 113; int from = 0, x, i; rect(0, 109, SW, 1, INK_W);
    for (;; from++) { for (x = x0, i = from; i <= at; i++) x += wide(t[i]) + gap; if (from >= at || x - gap <= x1) break; }
    for (x = x0, i = from; i < n && x + wide(t[i]) <= x1; i++) { if (i == at) inv_(x + 1, 112, t[i], INK_W); else text(x + 1, 112, t[i], INK_W | MID); x += wide(t[i]) + gap; }
    if (from) wedge_(0, 1);
    if (i < n) wedge_(119, -1);
}
#include "row.h"
static void dials(int c_)                                    /* kn_, kv_ and kf_, which knobs() has filled */
{
    int n_[4], x_[4], w_[4]; char bx[4]; for (int i = 0; i < 4; i++) { bx[i] = kf_[i] < 0; n_[i] = !kn_[i][0] ? 0 : bx[i] ? wide(kv_[i]) : 15; } row_fit(n_, bx, x_, w_);
    for (int i = 0; i < 4; i++) {
        const int cx = 15 + 30 * i, hot = knob_t > 0.f && i == knob_, w = wide(kv_[i]), c = page_ == PG_LEV ? lev_of(i) + 1 : c_; if (!kn_[i][0]) continue;
        text(cx - wide(kn_[i]) / 2, 12, kn_[i], hot ? INK_W : INK_W | MID);
        if (kf_[i] < 0) { const int b = w_[i], x = x_[i]; rect(x, 21, b, 15, hot ? INK_W : c); if (!hot) rect(x + 1, 22, b - 2, 13, 0); text(x + (b - w) / 2, 25, kv_[i], hot ? 0 : INK_W); for (int k = 0; k < i; k++) if (n_[k] && x_[k] + w_[k] >= x) box_bad = 1; if (x < 0 || x + b > SW || b < w + 4) box_bad = 1; continue; }
        const float a = .375f + .0075f * (float)kf_[i]; for (int k = 0; k < 64; k++) dot(near0_((float)cx + 7.f * turn1_((float)k / 64.f + .25f)), near0_(28.f + 7.f * turn1_((float)k / 64.f)), hot ? INK_W : c);
        seg_((float)cx, 28.f, (float)cx + 7.f * turn1_(a + .25f), 28.f + 7.f * turn1_(a), hot ? INK_W : c); if (hot) inv_(cx - w / 2, 39, kv_[i], INK_W); else text(cx - w / 2, 39, kv_[i], INK_W);
    }
    dotted(50, INK_W | FAINT);
}
static void lane_(int p, int y, int h)                       /* what a part plays in this section, h dots high: yours bright, the rest faint, what sounds now white */
{
    const int si = sec_now(), len = g.s[si].bars * 16, at = run ? at_ : -1, on = g.s[si].p[p].on; const ev_t *e = bk(si)[p]; const int n = bn(si)[p]; int lo = 127, hi = 0;
    for (int i = 0; i < n; i++) { if (e[i].n < lo) lo = e[i].n; if (e[i].n > hi) hi = e[i].n; }
    for (int i = 1; i < g.s[si].bars; i++) for (int j = y; j < y + h; j += 2) dot(i * SW / g.s[si].bars, j, INK_W | FAINT);
    if (!n) { dotted(y + h / 2, (p + 1) | FAINT); return; }
    for (int i = 0; i < n; i++) { const int now = at >= 0 && on && e[i].at <= at && at < e[i].at + e[i].len, r = p == DRUMS ? e[i].n == 36 ? h - 4 : e[i].n == 42 || e[i].n == 46 || e[i].n == 49 ? 1 : h / 2 - 1 : hi > lo ? (h - 3) - (e[i].n - lo) * (h - 3) / (hi - lo) : h / 2; rect(e[i].at * SW / len, y + r, p == DRUMS ? 2 : lim(e[i].len * SW / len - 1, 1, SW), 3, now ? INK_W : on && e[i].vel & MINE ? p + 1 : (p + 1) | FAINT); }
    if (at >= 0) for (int j = y; j < y + h; j++) if (!fb[j * SW + at * SW / len]) dot(at * SW / len, j, j & 1 ? INK_W | FAINT : 0);
}
static void picture(int c)
{
    const sec_t *s = &g.s[sec_now()]; const i8 *y = g.syn[g.part], *f = g.fx; const int p = g.part;
    switch (page_) {
    case PG_DRUM:                                            /* the map, where you are on it, and the first bar it makes: hats, snares, kicks */
        for (int i = 0; i < 53; i += 2) { dot(i, 53, c | FAINT); dot(i, 105, c | FAINT); dot(0, 53 + i, c | FAINT); dot(52, 53 + i, c | FAINT); } for (int i = 13; i < 52; i += 13) for (int j = 13; j < 52; j += 13) dot(i, 53 + j, c | FAINT);
        { const int mx = 3 + s->x * 46 / 255, my = 102 - s->y * 46 / 255; seg_((float)mx, 54.f, (float)mx, 104.f, c | FAINT); seg_(1.f, (float)my, 51.f, (float)my, c | FAINT); rect(mx - 2, my - 2, 5, 5, INK_W); const int nx = 3 + sp_[g.cur].x * 46 / 255, ny = 102 - sp_[g.cur].y * 46 / 255; if (nx != mx || ny != my) { rect(nx - 1, ny - 1, 3, 3, c); dot(nx, ny, 0); } }      /* (and where MOVE has it) */
        for (int i = 0; i < 16; i++) for (int r = 0; r < 3; r++) dot(60 + i * 15 / 4, 62 + 18 * r, c | FAINT);
        for (int i = 0; i < bn(sec_now())[DRUMS]; i++) { const ev_t e = bk(sec_now())[DRUMS][i]; if (e.at < 16) rect(59 + e.at * 15 / 4, 60 + 18 * (e.n == 36 ? 2 : e.n == 42 || e.n == 46 || e.n == 49 ? 0 : 1), 3, 5, run && (at_ & 15) == e.at ? INK_W : c); } break;
    case PG_SOUND: { char b[22]; copy(b, SND[p][g.sound[p]].name, 12); int k = 0; while (b[k]) k++; copy(b + k, ", ", 3); copy(b + k + 2, engine_name(p, g.sound[p]), 9); mid_(54, b, INK_W); lane_(p, 67, 40); break; }
    case PG_SEND: lane_(p, 54, 52); break;
    case PG_RIFF: {                                          /* a bar's sixteen steps, those struck filled; and the part, with its turns as dots after the bars they end */
        if (!lines_(p)) { mid_(64, "FOR THE BASS,", INK_W); mid_(75, "LEAD AND COUNTER", INK_W); break; }
        const int si = sec_now(), bars = g.s[si].bars, now = run ? at_ & 15 : -1; for (int t = 0; t < 16; t++) { int hit_ = g.riff[p][RF_HITS] ? riff_hit(p, g.s[si].kind, t) : 0; if (!g.riff[p][RF_HITS]) for (int i = 0; i < bn(si)[p]; i++) hit_ |= bk(si)[p][i].at == (run ? at_ & ~15 : 0) + t; const int x = 5 + t * 7; if (hit_) rect(x, 55, 5, 5, t == now ? INK_W : p + 1); else rect(x + 2, 57, 1, 1, t == now || !(t & 3) ? INK_W : (p + 1) | FAINT); }
        lane_(p, 66, 34); for (int b = 0; b < bars; b++) { if (turns_at(si, p, b)) rect((b + 1) * SW / bars - 3, 102, 3, 3, INK_W); } break; }
    case PG_FILT: {                                          /* what gets through, low to high */
        const float xc = y[SY_TYPE] ? 60.f + (float)y[SY_CUT] * .9f : 95.f + (float)y[SY_CUT] * 1.5f, q = .7f + (float)y[SY_RES] * .06f; float w = 1.f, was = 0.f; for (int i = 0; i < near0_(xc < 0.f ? -xc : xc); i++) w *= xc > 0.f ? .9330330f : 1.0717735f;      /* an octave is ten dots */
        for (int x = 0; x < SW; x++, w *= 1.0717735f) { const float a = 1.f - w * w, b = w / q, h0 = 1.f / root_(a * a + b * b), h = (y[SY_TYPE] == 0 ? h0 : y[SY_TYPE] == 1 ? h0 * b : y[SY_TYPE] == 2 ? h0 * w * w : h0 * (a < 0.f ? -a : a)) * 26.f, t = h > 50.f ? 50.f : h; if (x) seg_((float)(x - 1), 106.f - was, (float)x, 106.f - t, c); for (int j = 107 - (int)t; j < 107; j++) if (!((x + j) & 3) && !fb[j * SW + x]) dot(x, j, c | FAINT); was = t; } break; }
    case PG_KIT: case PG_FILL: {                             /* the beat by groups: two bars of it, the last two for the fill. A tall hit is a hard one */
        const int si = sec_now(), bars = g.s[si].bars, n = bars < 2 ? 1 : 2, b0 = page_ == PG_FILL ? bars - n : run ? lim((at_ >> 4) & ~1, 0, bars - n) : 0, now = run ? at_ - b0 * 16 : -1; static const char *const L[DGS] = {"K", "S", "H", "P"};
        for (int q = 0; q < DGS; q++) { text(1, 56 + q * 13, L[q], INK_W | MID); for (int t = 0; t < n * 16; t += 4) dot(12 + t * 108 / (n * 16), 62 + q * 13, t & 15 ? c | FAINT : INK_W | MID); }
        for (int i = 0; i < bn(si)[DRUMS]; i++) { const ev_t e = bk(si)[DRUMS][i]; const int t = e.at - b0 * 16, q = dg_(e.n), v_ = dr_level(e.n, e.vel & 127); if (t < 0 || t >= n * 16 || !v_) continue; const int h = 2 + v_ * 7 / 127; rect(11 + t * 108 / (n * 16), 63 + q * 13 - h, n > 1 ? 2 : 5, h, t == now ? INK_W : c); }
        if (page_ == PG_FILL && fill_len(si)) rect(11 + (n * 16 - fill_len(si)) * 108 / (n * 16), 106, fill_len(si) * 108 / (n * 16), 1, INK_W); break; }
    case PG_AMP: {                                           /* how a note comes and goes. 0 is as the sound has it */
        const float a = 4.f + (float)(y[SY_ATK] + 50) * .26f, d = 4.f + (float)(y[SY_DEC] + 50) * .26f, r = 4.f + (float)(y[SY_REL] + 50) * .26f, l = 105.f - (float)(y[SY_SUS] + 50) * .5f; seg_(0.f, 105.f, a, 54.f, c); seg_(a, 54.f, a + d, l, c); seg_(a + d, l, 116.f - r, l, c); seg_(116.f - r, l, 116.f, 105.f, c);
        for (int j = 54; j < 106; j += 2) { dot((int)a, j, c | FAINT); if ((float)j > l) { dot((int)(a + d), j, c | FAINT); dot((int)(116.f - r), j, c | FAINT); } } dotted(106, c | FAINT); break; }
    case PG_LFO1: case PG_LFO2: {                            /* two turns of it, as deep as it goes; a dot runs along it */
        const int i = page_ == PG_LFO2; const i8 *l = y + SY_TO + 4 * i; const float d = (float)(l[2] + 25) * .25f; float was = 0.f; const int k = l[0] ? c : c | FAINT; dotted(80, c | FAINT);
        for (int x = 0; x < SW; x++) { const float t = (float)(x % 60) / 60.f, v_ = 80.f - wave_(l[3], t, lturn[p][i] + (u32)(x / 60)) * d; if (x) seg_((float)(x - 1), was, (float)x, v_, k); was = v_; }
        if (l[0] && run) { const float t = lph[p][i], v_ = 80.f - wave_(l[3], t, lturn[p][i]) * d; rect((int)(t * 60.f) - 1, near0_(v_) - 1, 3, 3, INK_W); } if (!l[0]) { rect(26, 74, 67, 13, 0); mid_(77, "TURN TO", INK_W | MID); } break; }
    case PG_ECHO: {                                          /* a sound, and its echoes: how far apart, and how they die away. The dotted lines are beats */
        static const float T[9] = {.5f, 1.f, 1.3333333f, 2.f, 2.6666667f, 3.f, 4.f, 6.f, 8.f}; const float d = T[lim(f[FX_TIME] + 5, 0, 8)] * 3.75f, k = (float)(f[FX_FEED] + 42) * .01f; float h = 50.f; for (int i = 0; i < 8; i++) for (int j = 54; j < 107; j += 3) dot(i * 15, j, INK_W | FAINT);
        rect(0, 56, 2, 51, INK_W); h *= (float)(f[FX_ECHO] + 50) * .008f + .1f; for (float x = d; x < 118.f && h > 1.f; x += d) { const int t = (int)(h > 50.f ? 50.f : h); rect((int)x, 107 - t, 2, t, c); h *= k; } break; }
    case PG_VERB: { const float l = 6.f + (float)(f[FX_DECAY] + 50) * .9f; float h = 6.f + (float)(f[FX_VERB] + 50) * .44f; for (int x = 0; x < SW; x++) { const int t = (int)(h * (.55f + .45f * (dice_((u32)x + 9u) * .5f + .5f))); for (int j = 107 - t; j < 107; j++) if (h > 20.f || !((x + j) & 1)) dot(x, j, h > 8.f ? c : c | FAINT); h -= h / l; } break; }
    case PG_LEV:                                             /* the five levels: a part that is off is faint, the one you are on has its letter in a box, one that sounds is white */
        for (int i = 0; i < PARTS; i++) { const int h = g.level[i] * 34 / 100, x = 6 + i * 23, k = (i + 1) | (s->p[i].on ? 0 : FAINT); for (int j = 53; j < 87; j += 2) { dot(x, j, (i + 1) | FAINT); dot(x + 14, j, (i + 1) | FAINT); } rect(x, 87 - h, 15, h, s->p[i].on && lit[i] ? INK_W : k); if (i == p) inv_(x + 5, 91, P1_[i], i + 1); else text(x + 5, 91, P1_[i], k); }
        text(SW - 24, 100, "SAVE", save_ ? INK_W : INK_W | MID); break;
    case PG_MIX: {                                           /* PUMP, over the section's first bar: the kicks below, and how the bass and the pads dip under each */
        static const int Q[2] = {BASS, PADS}; const int si = sec_now(); const float back = 1.f - (spb / 7.5f) / (rate * .11f + spb / 7.5f); float d = 1.f, was[2] = {0.f, 0.f}; dotted(56, INK_W | FAINT);
        for (int x = 0; x < SW; x++) {
            for (int i = 0; i < bn(si)[DRUMS]; i++) { const ev_t e = bk(si)[DRUMS][i]; if (e.n == 36 && e.at < 16 && (e.at * 15 + 1) / 2 == x) { d = 1.f - .75f * (float)(e.vel & 127) * (1.f / 127.f); rect(x, 101, 3, 5, DRUMS + 1); } }
            for (int k = 0; k < 2; k++) { const float t = 57.f + (1.f - dip_(Q[k], d)) * 40.f; if (x) seg_((float)(x - 1), was[k], (float)x, t, Q[k] + 1); was[k] = t; } d += (1.f - d) * (1.f - back);
        } break; }
    case PG_KEY: {                                           /* the twelve notes from C: tall ones are the scale's, the white one its keynote. Then the FM-1's keys: which play, which of those are keynotes */
        static const char *const Q[QNTS] = {"EACH ITS OWN NOTE", "OTHERS SNAP DOWN", "SCALE ON WHITE KEYS", "ALL KEYS, IN SCALE", "NEAREST CHORD NOTE", "COUNT UP THE CHORD"};
        char b[24]; copy(b, knob_t > 0.f && knob_ == 3 ? Q[qnt()] : SCALE_[g.scale].title, 21); for (int i = 0; b[i]; i++) { if (b[i] >= 'a' && b[i] <= 'z') b[i] = (char)(b[i] - 32); }
        mid_(53, b, INK_W);
        note_bars(78); for (int n = 0; n < 12; n++) { const int x = 1 + n * 10; if (n != 1 && n != 3 && n != 6 && n != 8 && n != 10) { static const char *const W[12] = {"C", "", "D", "", "E", "F", "", "G", "", "A", "", "B"}; text(x + 2, 80, W[n], n == g.key ? INK_W : INK_W | MID); } }
        for (int dark = 0, k; dark < 2; dark++) for (k = 0; k < 27; k++) {
            int w = 0; for (int i = 0; i < k; i++) w += white(i) >= 0; if ((white(k) < 0) != dark) continue; const int x = 4 + 7 * w - dark * 2, y = 91, h = dark ? 9 : 17, wd = dark ? 3 : 6, n = g.part == DRUMS ? -1 : key_note(k), in = n >= 0 && snapped(n) == n, c_ = n >= 0 && key_shines(k) ? INK_W : in ? INK_W | MID : INK_W | FAINT;
            if (dark) rect(x - 1, y, 5, h + 1, 0); if (n >= 0) rect(x, y, wd, h, c_); else { rect(x, y, wd, 1, c_); rect(x, y + h - 1, wd, 1, c_); rect(x, y, 1, h, c_); rect(x + wd - 1, y, 1, h, c_); }
        }
        break; }
    case PG_ANS: { const int a = get(V_ASTATE, 0), q = answerer(calln ? call_p : p), w = calln ? call_p : p; text(1, 54, "YOU", a == 1 ? INK_W : INK_W | MID); lane_(w, 63, 16); dotted(82, INK_W | FAINT); text(1, 85, PART_N[q], a > 1 ? INK_W : INK_W | MID); lane_(q, 94, 14); if (!g.an_on) text(SW - 17, 54, "OFF", INK_W | MID); break; }
    case PG_HEAR: {                                          /* the section's chords, the ones you moved underlined; what was heard; the part that took it up */
        const int si = sec_now(), bars = g.s[si].bars, on = hk_here(si), by = on ? hk_by(si) : -1, W_ = SW / (bars > 4 ? 4 : bars);
        for (int b = 0; b < bars; b++) { const int x = b % 4 * W_, y0 = 54 + b / 4 * 11, now = run && at_ >> 4 == b; const char *n = started(si) ? chord_name(chord(si)[b]) : "-"; if (now) inv_(x + 2, y0, n, INK_W); else text(x + 2, y0, n, on && hk.ch[b] ? INK_W : INK_W | MID); if (on && (hk.ch[b] || (hk.n[b] && g.hear[0] == HK_ROUND && hk.part != DRUMS))) rect(x + 2, y0 + 8, wide(n), 1, INK_W); }
        dotted(77, INK_W | FAINT); int any = 0; if (hk.si == si) for (int b = 0; b < bars; b++) any |= hk.n[b]; if (any) { const char l[2] = {P1_[hk.part][0], 0}; text(1, 80, l, hk.part + 1); } else text(1, 80, "YOU", INK_W | MID); int lo = 127, hi = 0; for (int b = 0; b < bars; b++) for (int i = 0; i < hk.n[b]; i++) { if (hk.e[b][i].n < lo) lo = hk.e[b][i].n; if (hk.e[b][i].n > hi) hi = hk.e[b][i].n; }
        if (hk.si == si) for (int b = 0; b < bars; b++) for (int i = 0; i < hk.n[b]; i++) { const ev_t e = hk.e[b][i]; rect(LX + e.at * LW / (bars * 16), 86 - (hi > lo ? (e.n - lo) * 7 / (hi - lo) : 3), lim(e.len * LW / (bars * 16), 1, 28), 2, (hk.part + 1) | (on ? 0 : MID)); }
        if (by >= 0) { const char l[2] = {P1_[by][0], 0}; lane_(by, 92, 15); rect(0, 91, 9, 16, 0); text(1, 96, l, by + 1); } else mid_(96, !g.hear[0] ? "OFF: IT ONLY PLAYS" : !run ? "PRESS PLAY FIRST" : hk.on || hk_new ? "HEARD" : "PLAY OVER IT", INK_W | MID); break; }
    case PG_MIDI: { static const char *const O[OUTS] = {"FM-1", "BOTH", "MIDI", "CROW", "JF", "W/"}; for (int i = 0; i < PARTS; i++) { const int Y = 54 + 11 * i, was = g.part, o = mi_.out[i]; (void)was; if (i == p) { rect(0, Y - 1, 9, 9, i + 1); text(2, Y, P1_[i], 0); } else text(2, Y, P1_[i], i + 1); text(18, Y, O[o], i == p ? INK_W : INK_W | MID); if (o != O_FM1) text(54, Y, chan_name(i), i == p ? INK_W : INK_W | MID); if (o == O_BOTH || o == O_MIDI) text(84, Y, host_to4(mi_.dev[i]), i == p ? INK_W : INK_W | MID); if (o > O_CROW) text(84, Y, plucked_(i, o, ii_how) ? "PLCK" : "HOLD", i == p ? INK_W : INK_W | MID); } break; }
    case PG_FEEL: {                                          /* the first bar, the grid dotted: where each note of the part falls, as FEEL has it. Yours are bright */
        const int si_ = sec_now(); for (int k = 0; k < 16; k++) for (int j = 54; j < 106; j += k % 4 ? 6 : 2) dot(4 + k * 7, j, INK_W | FAINT); int any = 0;
        for (int i = 0; i < bn(si_)[p]; i++) { const ev_t e = bk(si_)[p][i]; if (e.at >= 16) continue; const int o = off_(&e), x = 4 + e.at * 7 + near0_((float)(o * g.live[L_FEEL]) * (7.f / 1600.f)), m = e.vel & MINE; any |= o; rect(x, 58 + (i & 3) * 11, 2, 9, run && (at_ & 15) == e.at ? INK_W : m ? c : c | MID); }
        if (!any && bn(si_)[p]) { rect(20, 98, 80, 9, 0); mid_(99, "ON THE GRID", INK_W | MID); } break; }
    case PG_PC1: case PG_PC2: case PG_PC3: case PG_PCM:      /* the three layers, a round of each: a tall bar is a hit, white the step it is at */
        for (int l = 0; l < LAYERS; l++) {
            const u8 *w = g.perc[l]; const int Y = 54 + 18 * l, me = page_ == PG_PCM || page_ - PG_PC1 == l, st = w[PC_STEPS], now = run ? (int)((steps_ + (u32)st - 1u) % (u32)st) : -1, ink = me ? c : c | FAINT; char b[2] = {(char)('1' + l), 0}; text(1, Y + 4, b, me ? INK_W : INK_W | MID);
            for (int i = 0; i < st; i++) { const int h = perc_hit(w, i), x = 10 + i * 110 / st, wd = 110 / st - 2 > 9 ? 9 : 110 / st - 2; if (h) rect(x, Y + (h > 1 ? 0 : 3), wd, h > 1 ? 14 : 11, i == now ? INK_W : ink); else rect(x, Y + 12, wd, 2, i == now ? INK_W : ink | FAINT); }
        } break;
    case PG_BUILD: {                                         /* all of it, left to right: the filters' way up; where each part that is out comes back; the drums' and the bass's more; from the dotted line, the roll */
        const int bars = 4 << lb_set[0], on = lb_on > 1, outs = on ? lb_outs : pf_out, rx = SW - (bars > 4 ? 480 / bars : 60); const float o = (float)lb_set[LB_OPEN] * .01f;
        for (int j = 54; j < 107; j += 2) dot(rx, j, INK_W | MID); seg_(0.f, 66.f + 7.5f * o, 119.f, 66.f - 12.f * o, INK_W);
        for (int i = 0; i < PARTS; i++) if (outs >> i & 1) { const int x = lb_when(i, outs, bars) * SW / bars; rect(x, 54, 2, 24, i + 1); text(x + 4 > 114 ? 114 : x + 4, (i == PADS ? 72 : i == BASS || i == LEAD ? 63 : 54), P1_[i], i + 1); }
        for (int x = 0; x < rx - 1; x += 4) { const int h = 2 + x * lb_set[LB_DRUM] / 1300; rect(x, 92 - h, 2, h, DRUMS + 1); } for (int x = rx + 1; x < SW; x += 2) rect(x, 81, 1, 11, DRUMS + 1);
        for (int x = 0; x < SW; x += 4) { const int h = 2 + x * lb_set[LB_BASS] / 1300; rect(x, 107 - h, 2, h, BASS + 1); }
        if (on) { const int x = lb_at * (SW - 1) / lb_len; rect(x, 53, 1, 54, INK_W); } break; }
    default: break;
    }
}
#include "land.c"
/* ---- the settings, HOME held: Tessera's list, of what is set once and left alone ---- */
enum { ROW_MIDI, ROW_USB, ROW_MVCC, ROW_MVCW, ROW_CLICK, ROW_COUNT, ROW_LOOK, ROW_DAY, ROW_ACCEL, ROW_LIGHTS, ROW_DARK, ROW_POWER, ROW_FADERS, ROW_ABOUT, ROWS }; static int setup_; static void to_page(int p);
typedef struct { const char *name, *says; } card_t;
static const card_t ROW[ROWS] = {{"MIDI SETUP", "THE DEVICES, WHERE EACH PART AND DRUM PLAYS, THE CLOCK, CROW, AND A MONITOR. SELECT TURNS ITS PAGES, HOME LEAVES."}, {"USB HOST", "THE USB PORT RUNS YOUR GEAR: MIDI DEVICES, A CROW, A HUB. OFF AT EVERY POWER-ON."}, {"SWEEP CC", "WHAT SWEEP, A BUILD AND A RIDE DO, AS THIS CC ON EACH MIDI PART'S CHANNEL. 74 IS OFTEN THE CUTOFF. 64 IS THE MIDDLE."}, {"CROW SWEEP", "WHAT SWEEP, A BUILD AND A RIDE DO, AS A VOLTAGE: -5 TO 5, AND 0 AT REST. AN OUTPUT NO PART USES."},
    {"CLICK", "A METRONOME WHILE IT PLAYS. LIGHT: THE SCREEN'S EDGE AND PLAY FLASH. IT IS NEVER IN THE SONG."}, {"COUNT-IN", "WITH THE CLICK ON, A BAR OF IT BEFORE PLAY BEGINS."}, {"COLOR", "A COLOR A PART, OR ONE INK FOR ALL. ALSO SAVE + OCT+."}, {"DAY OR NIGHT", "DARK INK ON PAPER, OR LIGHT ON BLACK. ALSO SAVE + GLO."},
    {"KNOB ACCEL", "A FAST TURN GOES FURTHER, WHERE A KNOB HAS FAR TO GO."}, {"LIGHTS", "HOW BRIGHT THE KEYS AND BUTTONS ARE THAT ARE NOT LIT. +KEYS: EVERY KEY GLOWS TOO."}, {"SCREEN OFF", "AFTER THIS LONG UNTOUCHED. A TOUCH BRINGS IT BACK."}, {"BATTERY", "OF THREE BARS. USB: IT IS NOT RUNNING ON IT."},
    {"FADERS", "WHAT A 16N, OR ANYTHING THAT SENDS CCS, SETS. 24 LINKS."}, {"ABOUT", "WHICH BUILD THIS IS, HOW HARD THE FM-1 WORKS, WHO MADE IT. KNOB 1: THE MAKER'S MARK."}};
static const char *row_value(int r)
{
    static const char *const C[CKS] = {"OFF", "SOUND", "LIGHT", "BOTH"}, *const L[7] = {"OFF", "LOW", "MID", "HIGH", "LOW+KEYS", "MID+KEYS", "HIGH+KEYS"}, *const D[5] = {"NEVER", "5 MIN", "15 MIN", "30 MIN", "60 MIN"}, *const P[5] = {"LOW", "1 BAR", "2 BARS", "3 BARS", "USB"}; static char b[8];
    switch (r) { case ROW_LOOK: return look_name(); case ROW_DAY: return day_ ? "DAY" : "NIGHT"; case ROW_USB: return usb_host ? "ON" : "OFF"; case ROW_MVCC: if (!mv_cc) return "OFF"; num(b, mv_cc); return b; case ROW_MVCW: if (!cw_mv) return "OFF"; copy(b, "OUT", 4); num(b + 3, cw_mv); return b; case ROW_CLICK: return C[own_click % CKS]; case ROW_COUNT: return own_count ? "1 BAR" : "OFF";
    case ROW_ACCEL: return own_accel ? "ON" : "OFF"; case ROW_LIGHTS: return L[own_lights % 7]; case ROW_DARK: return D[own_dark % 5]; case ROW_POWER: return own_power < 0 ? "-" : P[own_power % 5]; default: return ">"; }
}
static void row_set(int d)                                   /* that way; 0: the next value, and round, or in */
{
    const int s = d > 0 ? 1 : d < 0 ? -1 : 0; say_t = 0.f; if (row_ < ROW_POWER && row_ > ROW_USB) dirty = 1;
#define NEXT_(v_, n_) (s ? (v_) + s : ((v_) + 1) % (n_))
    switch (row_) { case ROW_MIDI: if (s >= 0) { menu_ = 0; to_page(setup_); } break; case ROW_CLICK: set(V_CLICK, 0, NEXT_(own_click, CKS)); break; case ROW_COUNT: own_count = (u8)(s ? s > 0 : !own_count); break; case ROW_LOOK: look_step(s ? s : 1); break; case ROW_DAY: day_ = (u8)(s ? s > 0 : !day_); break; case ROW_USB: set(V_USB, 0, s ? s > 0 : !usb_host); break;
    case ROW_MVCC: set(V_MVCC, 0, !mv_cc ? s < 0 ? 0 : 74 : s ? mv_cc + d : (mv_cc + 1) % 120); break; case ROW_MVCW: set(V_MVCW, 0, NEXT_(cw_mv, 5)); break;      /* (from OFF straight to 74) */
    case ROW_ACCEL: own_accel = (u8)(s ? s > 0 : !own_accel); break; case ROW_LIGHTS: own_lights = (u8)lim(NEXT_(own_lights, 7), 0, 6); break; case ROW_DARK: own_dark = (u8)lim(NEXT_(own_dark, 5), 0, 4); break; case ROW_POWER: break; case ROW_FADERS: if (s >= 0) menu_ = ME_FADERS; break; default: if (s >= 0) menu_ = ME_ABOUT; break; }
#undef NEXT_
}
static void bar_(int first, int vis, int n) { for (int i = 13; i < 107; i += 2) dot(118, i, INK_W | FAINT); const int h = 94 * vis / n; rect(118, 13 + (94 - h) * first / (n - vis), 2, h, INK_W | MID); }      /* where in a list */
static void mark_page(void)                                  /* the maker's mark, by night or by day, in the pads' ink: the whole screen */
{
    static const u8 INK[4] = {0, 3, 3 | FAINT, INK_W}; for (int i = 0; i < SW * SW; i++) fb[i] = INK[MARK[day_][i >> 2] >> (6 - 2 * (i & 3)) & 3];
}
static void menu_page(void)
{
    if (menu_ == ME_MARK) { mark_page(); return; }
    if (menu_ == ME_ABOUT) {
        static const char *const BY[4] = {"BY THEO DAINIS", "ON TESSERA'S", "PLATFORM, FROM", "MELODEE, FELUCCA"}; char b[8]; head_("ABOUT", -1, 0, 0); big_(16, "STROFA", INK_W); mid_(35, ST_BUILD, INK_W);
        int x = text(16, 46, "LOAD ", INK_W | MID); num(b, load_); x = text(x, 46, b, INK_W); x = text(x, 46, "%", INK_W); x = text(x + 6, 46, "TOP ", INK_W | MID); num(b, load_top); x = text(x, 46, b, INK_W); text(x, 46, "%", INK_W);
        dotted(57, INK_W | FAINT); for (int i = 0; i < 4; i++) mid_(61 + 9 * i, BY[i], i ? INK_W | MID : INK_W); mid_(99, "GPL-3.0", INK_W | MID); { static const char *const T[2] = {"INFO", "MARK"}; tabs_(T, 0, 2); } return;
    }
    if (menu_ == ME_FADERS) {
        const int top = lim(fd_at - 4, 0, FD_N - 7); char b[12]; static const char *const K[4] = {"LINK", "CC", "SETS", "FROM"}; head_("FADERS", -1, 0, 0); if (say_t <= 0.f) text(SW - wide(fd_whose()), 1, fd_whose(), INK_W | MID); for (int i = 0; i < 4; i++) text(15 + 30 * i - wide(K[i]) / 2, 13, K[i], INK_W | MID); dotted(22, INK_W | FAINT);
        for (int i = 0; i < 7; i++) {                        /* its CC, what it sets, and where it is */
            const int k = top + i, Y = 26 + i * 12, me = k == fd_at, c = !fd_to[k] ? INK_W | MID : fd_to[k] < FT_DENS ? (fd_to[k] - 1) % 5 + 1 : INK_W; if (me) rect(0, Y - 2, 116, 11, INK_W);
            if (fd_cc[k] == FD_NONE) copy(b, "-", 4); else num(b, fd_cc[k]); text(2, Y, b, me ? 0 : INK_W | MID); text(23, Y, fd_name(fd_to[k]), me ? 0 : c); if (fd_v[k]) { rect(92, Y + 3, 22, 1, me ? 0 : INK_W | FAINT); rect(92 + (fd_v[k] - 1) * 20 / 127, Y, 2, 7, me ? 0 : INK_W); }
        }
        bar_(top, 7, FD_N); foot_("SAVE + FADER: LEARN"); return;
    }
    const int vis = 8, first = lim(row_ - vis / 2, 0, ROWS - vis); head_("SETTINGS", -1, 0, 0);
    for (int i = 0; i < vis; i++) { const int r = first + i, Y = 15 + 12 * i, on = r == row_; const char *v_ = row_value(r); if (on) rect(0, Y - 2, 116, 11, INK_W); text(2, Y, ROW[r].name, on ? 0 : INK_W); text(115 - wide(v_), Y, v_, on ? 0 : INK_W | MID); }
    bar_(first, vis, ROWS); int by_midi = 0; for (int p = 0; p < PARTS; p++) by_midi |= mi_.out[p] == O_BOTH || mi_.out[p] == O_MIDI;
    foot_(row_ == ROW_MVCC && mv_cc && !by_midi ? "NO PART PLAYS MIDI" : row_ == ROW_MVCW && cw_mv && cw_busy(cw_mv - 1) ? "THAT ONE IS IN USE" : row_ == ROW_MVCW ? !usb_host ? "CROW NEEDS USB HOST" : crow_here ? "CROW READY" : "NO CROW FOUND" : row_ == ROW_USB ? usb_host ? host_words() : "NOT KEPT" : row_ == ROW_MIDI ? "OCT+ OPENS IT" : row_ == ROW_POWER ? "HOLD OCT+ FOR HELP" : dirty ? "TAP SAVE TO KEEP" : "HOLD OCT+ FOR HELP");
}
#include "help.c"
