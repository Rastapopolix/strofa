/* The power-on: the shore, a trunk, and a pad of needles for each part, the lowest first; the name; then the pads slide out and are the song's five lanes, and the
 * first screen comes in along them. 2.3 s, silent, and any touch ends it: the sound and the keys are there from the start. After Strofa's logo. Part of strofa.c's unit. */
static float boot_t;
enum { BOOT_GO = 165, BOOT_IN = 203, BOOT_END = 230 };       /* hundredths: the pads set off; the screen comes in; done */
static float ease_(float a, float b) { const float t = (boot_t * 100.f - a) / (b - a); return t <= 0.f ? 0.f : t >= 1.f ? 1.f : t * t * (3.f - 2.f * t); }
static int fades(int c, float k) { return k > .85f ? c : k > .55f ? c | MID : k > .2f ? c | FAINT : 0; }      /* an ink has three strengths, no more */
static void boot_page(void)                                  /* over HOME, which is drawn: it shows as far as the screen has come in */
{
    static const u8 PAD[PARTS][3] = {{44, 16, 40}, {18, 30, 38}, {62, 40, 42}, {22, 54, 34}, {60, 66, 34}}, IN[6] = {6, 3, 2, 1, 0, 0}, GAP[PARTS] = {9, 15, 28, 11, 7}, ON[PARTS] = {5, 13, 26, 8, 4};
    const float go_ = ease_(BOOT_GO, BOOT_IN), left = 1.f - go_; const int in = boot_t * 100.f < BOOT_IN ? 0 : (int)(ease_(BOOT_IN, BOOT_END) * (float)SW), half = (int)(60.f * ease_(0.f, 30.f)), soil = 94, far_ = fades(INK_W, left);
    if (in) { for (int y = 0; y < SW; y++) memset(fb + y * SW + in, 0, (unsigned)(SW - in)); } else wiped();
    if (far_) {
        for (int x = 60 - half; x < 60 + half; x++) dot(x, soil, far_);
        for (int i = 0; i < 9 && boot_t < 1.15f; i++) { const int x = (i * 37 + 11) % 112; if (iabs(x - 60) < half) rect(x, 98 + i * 7 % 9, 4 + i % 4, 1, INK_W | FAINT); }
        if (!day_) for (int i = 0; i < 16; i++) if (boot_t > .2f + (float)i * .03f && left > .4f) dot((i * 53 + 17) % 118, (i * 29 + 5) % 70, INK_W | FAINT);
        for (int h = 0; h < (int)(78.f * ease_(15.f, 95.f)); h++) { const int y = soil - h, w = 2 + (y > 60) + (y > 84) + (y > 91) * 2; rect(near0_(60.f + 5.f * turn1_((float)h * .0132629f) + (float)h * .02f) - w / 2, y, w, 1, fades(3, left)); }
    }
    for (int p = PARTS - 1; p >= 0; p--) {
        const float a = 35.f + 17.f * (float)(PARTS - 1 - p), g_ = ease_(a, a + 27.f), w0 = (float)PAD[p][2], w = w0 + ((float)LW - w0) * go_; if (g_ <= 0.f) continue;
        const int y = near0_((float)PAD[p][1] + (float)(LY + LH * p + 5 - PAD[p][1]) * go_); const float x = (float)PAD[p][0] + (float)(LX - PAD[p][0]) * go_, m = x + w * .5f, hw = w * .5f * g_;
        for (int r = 0; r < 6; r++) {
            if (go_ > .5f && (float)r > 2.f + left * 6.f) continue;
            const float n = (float)IN[r] * left; for (int q = lim((int)(m - hw + n), in, SW); q < (int)(m + hw - n); q++) { if (go_ >= .5f && lim(q - (int)x, 0, SW) % GAP[p] >= ON[p]) continue; if (r == 5 && (q + p) % 4 > 1) continue; dot(q, y + r, p + 1); }
        }
        if (go_ > .6f && in < 7) text(1, LY + LH * p + 3, P1_[p], p + 1);
    }
    if (left > .4f) { char b[7] = "STROFA"; b[(int)(6.f * ease_(115.f, 150.f) + .01f)] = 0; int x = 25; for (const char *s = b; *s; s++, x += 12) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[*s - 32][r] >> (4 - k) & 1) rect(x + 2 * k, 101 + 2 * r, 2, 2, far_); }
}
EXPORT(boot_at) void boot_at(int ms) { boot_t = (float)ms * .001f; }      /* a page may start it again (0), or have none (9999) */
