/* BANK: the pads' soft, wide engine, after Unari's (Theo Dainis, GPL-3.0). There, each note is a bank of harmonics, a pair a hair apart for the two sides, each swelling and fading by itself.
 * Here the harmonics are kept in two waves, one a side, that all the voices read: one harmonic of one side is worked out again every 128 samples, so all of them go round every 0.12 s, and a
 * chord costs twice what WARM does, a fifth more than SILK (tests in wasm). Every voice reads both waves twice, a little apart. Part of strofa.c's unit, inside sound.c.
 *   index   which shape: 0 a harmonium's reeds, 1 bowed strings, 2 voices on slow vowels, 3 the mouth organ, most of it in the 2nd and 4th
 * The shapes are worked out as on a note of 220 Hz; the voice's own filter follows the note. */
enum { BK_H = 20, BK_N = 512, BK_SHAPES = 4 };
static float bank[2][BK_N + 1] ST_POOL, bk_a[2][BK_H]; static int bk_shape = -1, bk_at, bk_fast, bk_wait; static float bk_t;
static float ex_(float x) { if (x < -10.f) return 0.f; const float a = two_to(x * 8.6561702f); return a * a; }      /* e to the x */
static float form_(float f, float c, float w) { const float x = (f - c) / w; return ex_(-x * x); }
static float fade_(int h, float e) { static const float LN[BK_H] = {0.f, .6931f, 1.0986f, 1.3863f, 1.6094f, 1.7918f, 1.9459f, 2.0794f, 2.1972f, 2.3026f, 2.3979f, 2.4849f, 2.5649f, 2.6391f, 2.7081f, 2.7726f, 2.8332f, 2.8904f, 2.9444f, 2.9957f}; return ex_(-e * LN[h]); }      /* the harmonic's number to the -e */
static float slow_(float t) { t *= .15915494f; t -= (float)(int)t; return sn((u32)(t * 4294967040.f)); }      /* the sine of t, for t over 0 */
static float bk_amp(int k, int side, int h)                  /* how loud a harmonic is now */
{
    const float f = 220.f * (float)(h + 1), m = .5f + .5f * slow_(bk_t * (.6f + .11f * (float)h) + (float)(h * 37 % 63) * .1f + (float)side * 2.1f);
    switch (k) {
    case 0: return .36f * fade_(h, .85f) * ex_(f * -.00038f) * (1.f + .7f * form_(f, 900.f, 420.f)) * (.6f + .4f * m);
    case 1: return .6f * fade_(h, .8f) * ex_(f * -.00072f) * (1.f + .8f * form_(f, 430.f, 130.f) + .5f * form_(f, 1150.f, 270.f)) * (.35f + .65f * m) * (.5f + .5f * m);
    case 2: return .62f * fade_(h, .6f) * (form_(f, 520.f + 140.f * slow_(bk_t * .31f + (float)side), 190.f) + .6f * form_(f, 1000.f + 260.f * slow_(bk_t * .23f), 240.f) + .2f * form_(f, 2650.f, 330.f) + .12f) * (.6f + .4f * m);
    default: { static const float P[8] = {.2f, .5f, .17f, .36f, .09f, .13f, .05f, .08f}; return h < 8 ? .62f * P[h] * (.65f + .35f * m) : .03f * fade_(h, .85f) * m; }
    }
}
static void bank_turn(int m)                                 /* every 32 samples at most, while the pads are on it */
{
    const snd_t *s = &SND[PADS][g.sound[PADS] % SND_N]; if (s->wave != BANK) { bk_shape = -1; return; }
    const int k = (int)s->index; if (k != bk_shape) { bk_shape = k; bk_fast = 2 * BK_H; } bk_t += (float)m / rate; if (bk_t > 6283.1853f) bk_t -= 6283.1853f;
    if (bk_fast) bk_fast--; else if ((bk_wait -= m) > 0) return; bk_wait = 128;      /* another shape: into it at once */
    const int side = bk_at & 1, h = bk_at >> 1; bk_at = (bk_at + 1) % (2 * BK_H); const float a = bk_amp(k, side, h), d = a - bk_a[side][h]; if (d < 1.0e-4f && d > -1.0e-4f) return; bk_a[side][h] = a;
    float *w = bank[side]; u32 p = (u32)(h * (side ? 331 : 197)), by = (u32)(2 * (h + 1)); for (int i = 0; i < BK_N; i++) { w[i] += d * sine[p & (TAB - 1)]; p += by; } w[BK_N] = w[0];
}
IN_LINE float bk_read(const float *w, u32 p) { const u32 i = p >> 23; const float f = (float)(int)((p >> 7) & 0xFFFF) * (1.f / 65536.f); return w[i] + (w[i + 1] - w[i]) * f; }
