/* The screen, as it would be on the FM-1: 120 x 120 dots, a byte each: a part's ink (1 to 5) or white (6), bit 3 for faint, bit 4 for a label (look.c has the colours). The section on top, a lane
 * a part, the chain at the foot. What you played is bright; what was made up from it is faint. Part of strofa.c's unit. */
#include "font.h"
enum { SW = 120, INK_W = 6, FAINT = 8, MID = 16, LX = 9, LW = 110, LY = 27, LH = 14 };
static u8 fb[SW * SW];
static void dot(int x, int y, int c) { if (x >= 0 && y >= 0 && x < SW && y < SW) fb[y * SW + x] = (u8)c; }
static void rect(int x, int y, int w, int h, int c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) dot(x + i, y + j, c); }
#ifndef STROFA_FM1
static struct { short x, y, n; } tx_[80]; static int txn;      /* what was written, for the tests: lint() */
#define NOTED_(x_, y_, n_) do { if (txn < 80) { tx_[txn].x = (short)(x_); tx_[txn].y = (short)(y_); tx_[txn++].n = (short)(n_); } } while (0)
#else
#define NOTED_(x_, y_, n_) (void)0
#endif
static int text(int x, int y, const char *s, int c) { { int n_ = 0; while (s[n_]) n_++; if (n_) NOTED_(x, y, n_); } for (; *s; s++, x += 6) if (*s >= 32 && *s < 125) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[*s - 32][r] >> (4 - k) & 1) dot(x + k, y + r, c); return x; }
static void wiped(void) { memset(fb, 0, sizeof fb);
#ifndef STROFA_FM1
    txn = 0;
#endif
}
static int wide(const char *s) { int n = 0; while (s[n]) n++; return n * 6 - 1; }
static const char *pc_name(int n)
{
    static const char *const S[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"}, *const F[12] = {"C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B"};
    int m = (g.key + SCALE_[g.scale].major) % 12; return (m == 5 || m == 10 || m == 3 || m == 8 || m == 1 ? F : S)[n % 12];
}
EXPORT(chord_name) const char *chord_name(int d)
{
    static char b[8]; d = lim(d, 0, sc.n - 1); const int t = gap_(d, sc.third[d]), f = gap_(d, sc.fifth[d]); int k = 0; for (const char *s = pc_name(g.key + sc.key[d]); *s; s++) b[k++] = *s;
    if (f == 6) b[k++] = 'o'; else if (t == 3) b[k++] = 'm'; else if (t == 2 || t == 5) b[k++] = 's'; else if (t == 4 && f == 8) b[k++] = '+'; b[k] = 0; return b;
}
static void copy_(char *d, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
EXPORT(key_name) const char *key_name(void) { return pc_name(g.key); }
static int live_high(int i) { int h = 2; for (int p = 0; p < PARTS; p++) h += (g.play[i] >> p & 1) * 2; return h; }      /* a block of a performance: as high as there are parts in it */
static int said_(void);
EXPORT(draw) const u8 *draw(void)
{
    static const char NAME[PARTS + 1] = "DBPLC"; think(); hark(); pr_frame(); wiped(); const int si = sec_now(), len = g.s[si].bars * 16; const sec_t *s = &g.s[si]; char b[12]; const int at = run ? at_ : -1;
    const int as = get(V_ASTATE, 0); if (!said_()) {
    b[0] = (char)('A' + si); b[1] = 0; rect(0, 0, 9, 9, INK_W); for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[b[0] - 32][r] >> (4 - k) & 1) dot(2 + k, 1 + r, 0);
    int bar = at < 0 ? 0 : at / 16 + 1; b[0] = (char)('0' + bar); b[1] = '/'; b[2] = (char)('0' + s->bars); b[3] = 0; text(13, 1, bar ? b : b + 2, INK_W); if (!bar) text(13 + 6, 1, " BARS", INK_W | MID);
    if (run && song_ && g.how[item] >= I_BEATS && !get(V_ASTATE, 0)) { static const char *const HN[HOWS - I_BEATS] = {"BEATS", "GROOVE", "RIDE", "BREAK", "BUILD", "DROP", "OUT", "LIVE"}; text(38, 1, HN[g.how[item] - I_BEATS], g.how[item] == I_DROP ? 1 : INK_W); }
    if (as) { char w[12] = "ANSWER 0"; w[7] = (char)('0' + (as - 1) % 10); if (as == 1) text(38, 1, "YOU", INK_W); else text(38, 1, w, answerer(call_p) + 1); }
    if (started(si)) { char sn[6]; const char *k = pc_name(g.key); copy_(sn, SCALE_[g.scale].name, as || (run && song_ && g.how[item] >= I_BEATS) ? 4 : 6); text(SW - wide(sn) - 6 - wide(k), 1, k, INK_W); text(SW - wide(sn), 1, sn, INK_W | MID); }
    }
    rect(0, 9, SW, 1, INK_W);
    for (int i = 0; i < s->bars; i++) { int x = LX + i * LW / s->bars; if (started(si)) { const char *c = chord_name(chord(si)[i]); const int r = SW - wide(c); text(x + 1 > r ? r : x + 1, s->bars == 8 && i & 1 ? 19 : 12, c, at >= 0 && at / 16 == i ? INK_W : INK_W | MID); } for (int y = LY; y < LY + 5 * LH; y += 2) if (i) dot(x - 1, y, INK_W | FAINT); }
    for (int p = 0; p < PARTS; p++) {
        int y = LY + p * LH, lo = 127, hi = 0, on = s->p[p].on && (at < 0 || heard(p, at)), c = p + 1; char l[2] = {NAME[p], 0}; if (p == g.part) { rect(0, y + 2, 7, 9, c); for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[l[0] - 32][r] >> (4 - k) & 1) dot(1 + k, y + 3 + r, 0); } else text(1, y + 3, l, on ? c : c | FAINT);
        const ev_t *e = bk(si)[p]; int en = bn(si)[p]; static ev_t sh[NOTES]; int sn_ = 0;
        if (run && as > 1 && p == answerer(call_p)) { for (int i = 0; i < saidn; i++) { ev_t q = said[i]; int t = ((int)(said_t0 + .5f) + q.at - (int)begun) % len; if (t < 0) t += len; q.at = (u8)t; q.vel |= MINE; sh[sn_++] = q; } e = sh; en = sn_; on = 1; }      /* its lane shows the answer */
        for (int i = 0; i < en; i++) { if (e[i].n < lo) lo = e[i].n; if (e[i].n > hi) hi = e[i].n; }
        if (!en) { for (int x = LX; x < SW; x += 4) dot(x, y + LH / 2, c | FAINT); continue; }
        for (int i = 0; i < en; i++) {
            int x = LX + e[i].at * LW / len, w = lim(e[i].len * LW / len - (len < 128), 1, 99), row = p == DRUMS ? e[i].n == 36 ? 10 : e[i].n == 42 || e[i].n == 46 || e[i].n == 49 ? 2 : 6 : hi > lo ? 11 - (e[i].n - lo) * 10 / (hi - lo) : 6, now = at >= 0 && e[i].at <= at && at < e[i].at + e[i].len && on;
            rect(x, y + row, p == DRUMS ? len > 64 ? 1 : 2 : w, p == DRUMS ? 2 : len > 64 && p == PADS ? 1 : 2, now ? INK_W : on && e[i].vel & MINE ? c : c | FAINT);
        }
    }
    if (at >= 0) { int x = LX + at * LW / len; for (int y = LY; y < LY + 5 * LH; y += 1) if (!fb[y * SW + x]) dot(x, y, y & 1 ? INK_W | FAINT : 0); }
    rect(0, 100, SW, 1, INK_W); int all = 0; for (int i = 0; i < g.nchain; i++) all += item_len(i);
    for (int i = 0, t = 0; i < g.nchain; i++) { int n = item_len(i), x = t * SW / all, w = (t + n) * SW / all - x - 1, me = song_ && run && i == item; t += n;
        if (g.how[i] >= I_BEATS) {                           /* a track's: as high as it is loud, a build a slope */
            static const u8 HI[HOWS - I_BEATS] = {4, 7, 9, 4, 0, 13, 5, 0}; const int k = g.how[i] - I_BEATS; for (int a = 0; a < w; a++) { int h = g.how[i] == I_LIVE ? live_high(i) : k == 4 ? 3 + a * 10 / (w > 1 ? w - 1 : 1) : k == 6 ? 7 - a * 5 / (w > 1 ? w - 1 : 1) : HI[k]; rect(x + a, 116 - h, 1, h, me ? INK_W : k == 5 ? INK_W | FAINT : 4 | FAINT); }
            if (me) rect(x, 118, lim((at - item_at(i)) * w / (n * 16), 1, w), 2, INK_W); continue;
        }
        if (me) rect(x, 103, w, 13, INK_W); else { rect(x, 103, w, 1, INK_W | FAINT); rect(x, 115, w, 1, INK_W | FAINT); rect(x, 103, 1, 13, INK_W | FAINT); rect(x + w - 1, 103, 1, 13, INK_W | FAINT); }
        int ch = 'A' + g.chain[i], tx = x + w / 2 - 2; for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[ch - 32][r] >> (4 - k) & 1) dot(tx + k, 106 + r, me ? 0 : g.how[i] ? INK_W | FAINT : INK_W); if (me) rect(x, 118, lim((at - item_at(i)) * w / (n * 16), 1, w), 2, INK_W); }
    return fb;
}
