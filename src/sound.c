/* The sounds: sixteen of one kind of voice (two waves or a pair of sines, through a low-pass), a drum kit made of sines and noise,
 * an echo, Carpincho's reverb by way of Achuma, and Achuma's limiter. Part of strofa.c's unit. */
enum { TAB = 1024, VOICES = 18, DRUMV = 12, BLOCK = ST_BLOCK };
static float sine[TAB + 1], reed[TAB + 1], reed2[TAB + 1], bars_[TAB + 1], semi[140], rate = 44100.f, spb = 6615.f, out[BLOCK * 4];
#define IN_LINE static inline __attribute__((always_inline))
IN_LINE float sn(u32 p) { u32 i = p >> 22; float f = (float)((p >> 6) & 0xFFFF) * (1.f / 65536.f); return sine[i] + (sine[i + 1] - sine[i]) * f; }
static float pitch_(int n) { const int t = tun_[n < 0 ? 0 : n > 127 ? 127 : n], i = lim((t + 500) / 1000, 0, 138); const float x = (float)(t - i * 1000) * 5.7762265e-5f; return semi[i] * (1.f + x + x * x * .5f); }      /* a key as the scale and TUNE have it */
IN_LINE float tab(const float *w, u32 p) { u32 i = p >> 22; float f = (float)(int)((p >> 6) & 0xFFFF) * (1.f / 65536.f); return w[i] + (w[i + 1] - w[i]) * f; }
IN_LINE float hz(float n) { if (n < 0.f) n = 0.f; if (n > 138.f) n = 138.f; int i = (int)n; return semi[i] + (semi[i + 1] - semi[i]) * (n - (float)i); }
static u32 hs = 0x1234567u;
IN_LINE float hiss(void) { hs ^= hs << 13; hs ^= hs >> 17; hs ^= hs << 5; return (float)(int)hs * (1.f / 2147483648.f); }
static float fall(float secs) { return 1.f - 1.f / (secs * rate + 1.f); }      /* what is left each sample, so a sound falls to a third in secs */
/* The engines. The first four: two saws, two pulses, a pair of sines (FM), a soft wave. Then: a sine squeezed into each cycle (it rings like a filter and has none), a sine folded
 * over, drawbars, struck bars and bowls, a mouth, tuned breath, three saws apart, a thin pulse, and a string that is plucked. Then two
 * chips (chip.c), six sounds a part between them */
enum { SAW, SQUARE, SINES, SOFT, PHASE, FOLD, ORGAN, MODAL, VOX, AIR, SWARM, CHIP, STRING, NES, SID, BANK, WAVES };
static const char *const WAVE_N[WAVES] = {"SAW", "PULSE", "FM", "SOFT", "PHASE", "FOLD", "DRAWBAR", "MODAL", "MOUTH", "BREATH", "SWARM", "CHIP", "STRING", "NES", "SID", "BANK"};
typedef struct { const char *name; u8 wave; float apart, sub, cut, open, fdec, res, att, dec, sus, rel, ratio, index, idec, echo, verb, gain; } snd_t;      /* cut: a note's pitch; open: how many semitones the filter opens on each note (a mouth: how far). ratio, index, idec by engine: voices_out() */
static const snd_t SND[PARTS][SND_N] = {
 {{.name = "TIGHT"}, {.name = "DEEP"}, {.name = "DUSTY"}, {.name = "CRISP"}, {.name = "BOOM"}, {.name = "PUNCH"}, {.name = "BRUSH"}, {.name = "TIN"}, {.name = "808"}, {.name = "909"}, {.name = "NES"}, {.name = "SID"}},
 {{"ROUND", SOFT, 0.f, .5f, 70.f, 10.f, .12f, .9f, .004f, .5f, .55f, .06f, 0,0,0, 0.f, .02f, .36f}, {"SAW", SAW, .06f, .45f, 58.f, 26.f, .14f, .55f, .003f, .4f, .5f, .05f, 0,0,0, 0.f, .02f, .86f}, {"PLUCK", SQUARE, 0.f, .4f, 52.f, 38.f, .09f, .5f, .002f, .25f, .15f, .05f, 0,0,0, .05f, .03f, .95f}, {"RUBBER", SINES, 0.f, .4f, 96.f, 0.f, .1f, 1.f, .003f, .45f, .45f, .06f, 1.f, 1.6f, .12f, 0.f, .02f, .34f},
  {"ACID", PHASE, 0.f, 0.3f, 138.f, 0.f, 0.1f, 1.f, 0.003f, 0.35f, 0.45f, 0.06f, 1.f, 8.f, 0.13f, 0.f, 0.03f, 0.639f},
  {"FOLD", FOLD, 0.03f, 0.3f, 138.f, 0.f, 0.1f, 1.f, 0.003f, 0.4f, 0.5f, 0.06f, 0.7f, 3.f, 0.16f, 0.f, 0.03f, 0.384f},
  {"PEDAL", ORGAN, 0.03f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.008f, 0.5f, 0.85f, 0.07f, 0.f, 0.f, 0.f, 0.f, 0.03f, 0.611f},
  {"LOG", MODAL, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.003f, 0.45f, 0.05f, 0.09f, 3.9f, 0.5f, 0.06f, 0.f, 0.03f, 0.571f},
  {"GROWL", VOX, 0.f, 0.f, 138.f, 1.f, 0.16f, 1.f, 0.006f, 0.4f, 0.7f, 0.06f, 0.f, 0.f, 0.f, 0.f, 0.03f, 0.649f},
  {"RUMBL", AIR, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.01f, 0.6f, 0.6f, 0.1f, 0.f, 0.9f, 0.f, 0.f, 0.03f, 0.523f},
  {"REESE", SWARM, 0.32f, 0.f, 56.f, 12.f, 0.25f, 0.8f, 0.006f, 0.6f, 0.75f, 0.07f, 0.f, 0.f, 0.f, 0.f, 0.03f, 0.713f},
  {"CHIP", CHIP, 0.f, 0.f, 112.f, 0.f, 0.1f, 1.f, 0.001f, 0.3f, 0.6f, 0.02f, 0.5f, 0.f, 0.f, 0.f, 0.03f, 0.673f},
  {"GUT", STRING, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.001f, 2.f, 0.7f, 0.08f, 0.45f, 0.994f, 0.f, 0.f, 0.03f, 1.05f},
  {"STAIR", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.5f, 1.0f, 0.03f, 0.0f, 0.0f, 0.0f, 0.0f, 0.03f, 0.396f},
  {"BRICK", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.35f, 0.5f, 0.03f, 0.5f, 0.0f, 0.0f, 0.0f, 0.03f, 0.610f},
  {"WIDTH", SID, 0.f, 0.f, 66.0f, 26.0f, 0.14f, 0.5f, 0.002f, 0.4f, 0.55f, 0.05f, 1.0f, 0.0f, 0.0f, 0.0f, 0.03f, 0.540f},
  {"GRIT", SID, 0.f, 0.f, 56.0f, 36.0f, 0.1f, 0.35f, 0.002f, 0.3f, 0.4f, 0.05f, 2.0f, 0.0f, 0.0f, 0.0f, 0.03f, 0.339f},
  {"HARD", SID, 0.f, 0.f, 92.0f, 16.0f, 0.16f, 0.8f, 0.002f, 0.35f, 0.45f, 0.05f, 5.0f, 0.0f, 1.5f, 0.0f, 0.03f, 0.567f},
  {"HOPS", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.3f, 0.35f, 0.03f, 0.25f, 1.0f, 0.0f, 0.0f, 0.03f, 0.793f}},
 {{"WARM", SAW, .14f, 0.f, 72.f, 8.f, .7f, .95f, .12f, 1.5f, .7f, .5f, 0,0,0, .06f, .35f, .25f}, {"GLASS", SINES, .05f, 0.f, 110.f, 0.f, .5f, 1.f, .03f, 1.2f, .5f, .7f, 2.f, .55f, .8f, .12f, .45f, .19f}, {"ORGAN", SOFT, .05f, .35f, 92.f, 0.f, .5f, 1.f, .015f, 1.f, .85f, .12f, 0,0,0, .05f, .25f, .17f}, {"KEYS", SINES, .03f, 0.f, 104.f, 0.f, .4f, 1.f, .003f, .9f, .22f, .25f, 1.f, 1.1f, .3f, .12f, .3f, .22f},
  {"COMET", PHASE, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.12f, 1.5f, 0.6f, 0.6f, 1.5f, 6.f, 1.6f, 0.08f, 0.38f, 0.221f},
  {"SILK", FOLD, 0.08f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.15f, 1.5f, 0.7f, 0.6f, 0.5f, 2.2f, 1.2f, 0.08f, 0.38f, 0.185f},
  {"CHAPL", ORGAN, 0.06f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.04f, 1.f, 0.9f, 0.25f, 0.f, 0.f, 0.f, 0.08f, 0.38f, 0.21f},
  {"BOWLS", MODAL, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.004f, 1.6f, 0.12f, 0.9f, 2.76f, 0.45f, 0.9f, 0.08f, 0.38f, 0.173f},
  {"CHOIR", VOX, 0.f, 0.f, 138.f, 1.f, 0.9f, 1.f, 0.14f, 1.2f, 0.8f, 0.45f, 0.f, 0.f, 0.f, 0.08f, 0.38f, 0.295f},
  {"MIST", AIR, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.25f, 1.5f, 0.8f, 0.8f, 0.f, 0.25f, 0.f, 0.08f, 0.38f, 0.537f},
  {"HIVE", SWARM, 0.26f, 0.f, 74.f, 8.f, 0.8f, 0.95f, 0.08f, 1.4f, 0.7f, 0.45f, 0.f, 0.f, 0.f, 0.08f, 0.38f, 0.267f},
  {"ARCAD", CHIP, 0.f, 0.f, 100.f, 0.f, 0.1f, 1.f, 0.004f, 0.6f, 0.4f, 0.1f, 0.25f, 0.f, 0.f, 0.08f, 0.38f, 0.347f},
  {"HARP", STRING, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.001f, 2.5f, 0.6f, 0.35f, 0.3f, 0.997f, 0.f, 0.08f, 0.38f, 0.693f},
  {"TRIPL", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.9f, 0.55f, 0.06f, 0.25f, 3.0f, 0.0f, 0.08f, 0.3f, 0.443f},
  {"SPARK", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.35f, 0.2f, 0.06f, 0.125f, 3.0f, 0.0f, 0.08f, 0.3f, 0.800f},
  {"LOAD", SID, 0.f, 0.f, 88.0f, 14.0f, 0.5f, 0.7f, 0.002f, 1.0f, 0.6f, 0.1f, 1.0f, 3.0f, 0.0f, 0.08f, 0.3f, 0.436f},
  {"DRIFT", SID, 0.f, 0.f, 74.0f, 10.0f, 0.9f, 0.7f, 0.08f, 1.4f, 0.7f, 0.45f, 1.0f, 0.0f, 0.0f, 0.08f, 0.3f, 0.232f},
  {"TAPE", SID, 0.f, 0.f, 66.0f, 16.0f, 0.8f, 0.5f, 0.03f, 1.2f, 0.6f, 0.35f, 2.0f, 0.0f, 0.0f, 0.08f, 0.3f, 0.152f},
  {"RINGS", SID, 0.f, 0.f, 110.0f, 0.0f, 0.5f, 1.0f, 0.01f, 1.2f, 0.35f, 0.5f, 4.0f, 0.0f, 4.01f, 0.08f, 0.3f, 0.201f},
  {"HARMO", BANK, 0.07f, 0.f, 92.f, 4.f, 1.2f, 0.9f, 0.16f, 1.5f, 0.85f, 0.6f, 0.f, 0.f, 0.f, 0.05f, 0.42f, 0.31f},
  {"BOWED", BANK, 0.10f, 0.f, 84.f, 8.f, 1.6f, 0.9f, 0.34f, 1.8f, 0.85f, 0.9f, 0.f, 1.f, 0.f, 0.06f, 0.5f, 0.26f},
  {"CHANT", BANK, 0.08f, 0.f, 96.f, 0.f, 1.f, 1.f, 0.26f, 1.5f, 0.9f, 0.8f, 0.f, 2.f, 0.f, 0.06f, 0.5f, 0.22f},
  {"SHO", BANK, 0.05f, 0.f, 104.f, 0.f, 1.f, 1.f, 0.22f, 1.5f, 0.95f, 0.5f, 0.f, 3.f, 0.f, 0.04f, 0.45f, 0.27f}},
 {{"REED", SOFT, .04f, 0.f, 88.f, 14.f, .2f, .8f, .015f, .6f, .65f, .12f, 0,0,0, .28f, .22f, .36f}, {"BELL", SINES, .02f, 0.f, 120.f, 0.f, .3f, 1.f, .002f, .7f, .15f, .4f, 3.f, 1.1f, .22f, .35f, .3f, .32f}, {"WIRE", SAW, .09f, 0.f, 76.f, 22.f, .22f, .55f, .006f, .5f, .55f, .1f, 0,0,0, .3f, .2f, .38f}, {"GLOW", SQUARE, .05f, 0.f, 78.f, 10.f, .4f, .7f, .03f, .8f, .6f, .2f, 0,0,0, .3f, .28f, .31f},
  {"LASER", PHASE, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.004f, 0.5f, 0.55f, 0.1f, 1.f, 5.f, 0.22f, 0.3f, 0.24f, 0.402f},
  {"BRASS", FOLD, 0.03f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.03f, 0.5f, 0.65f, 0.1f, 0.6f, 2.4f, 0.3f, 0.3f, 0.24f, 0.297f},
  {"PIPES", ORGAN, 0.05f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.02f, 0.6f, 0.8f, 0.12f, 0.f, 0.f, 0.f, 0.3f, 0.24f, 0.398f},
  {"MARIM", MODAL, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.002f, 0.4f, 0.05f, 0.25f, 3.9f, 0.6f, 0.05f, 0.3f, 0.24f, 0.368f},
  {"VOICE", VOX, 0.f, 0.f, 138.f, 1.f, 0.25f, 1.f, 0.04f, 0.6f, 0.75f, 0.14f, 0.f, 0.f, 0.f, 0.3f, 0.24f, 0.522f},
  {"WHISL", AIR, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.04f, 0.8f, 0.8f, 0.15f, 0.f, 0.8f, 0.f, 0.3f, 0.24f, 0.355f},
  {"HORDE", SWARM, 0.3f, 0.f, 82.f, 18.f, 0.3f, 0.7f, 0.008f, 0.5f, 0.65f, 0.12f, 0.f, 0.f, 0.f, 0.3f, 0.24f, 0.44f},
  {"PIXEL", CHIP, 0.f, 0.f, 118.f, 0.f, 0.1f, 1.f, 0.001f, 0.35f, 0.5f, 0.05f, 0.25f, 0.f, 0.f, 0.3f, 0.24f, 0.498f},
  {"KOTO", STRING, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.001f, 1.6f, 0.5f, 0.2f, 0.2f, 0.996f, 0.f, 0.3f, 0.24f, 1.25f},
  {"HERO", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.5f, 0.6f, 0.05f, 0.25f, 0.0f, 0.0f, 0.3f, 0.2f, 0.451f},
  {"NASAL", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.5f, 0.55f, 0.05f, 0.125f, 0.0f, 0.0f, 0.3f, 0.2f, 0.604f},
  {"JUMP", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.4f, 0.45f, 0.05f, 0.5f, 1.0f, 0.0f, 0.3f, 0.2f, 0.432f},
  {"GLIDE", SID, 0.f, 0.f, 80.0f, 22.0f, 0.25f, 0.45f, 0.004f, 0.6f, 0.6f, 0.09f, 1.0f, 0.0f, 0.0f, 0.3f, 0.2f, 0.364f},
  {"SPLIT", SID, 0.f, 0.f, 108.0f, 8.0f, 0.35f, 0.9f, 0.004f, 0.5f, 0.6f, 0.08f, 5.0f, 0.0f, 1.6f, 0.3f, 0.2f, 0.352f},
  {"CHORD", SID, 0.f, 0.f, 92.0f, 10.0f, 0.3f, 0.7f, 0.002f, 0.6f, 0.55f, 0.07f, 1.0f, 2.0f, 0.0f, 0.3f, 0.2f, 0.405f}},
 {{"PLUCK", SQUARE, .03f, 0.f, 70.f, 30.f, .08f, .7f, .002f, .22f, .08f, .15f, 0,0,0, .4f, .25f, .36f}, {"MALLET", SINES, 0.f, 0.f, 120.f, 0.f, .1f, 1.f, .002f, .28f, .04f, .2f, 4.f, .8f, .05f, .32f, .3f, .28f}, {"BREATH", SOFT, .07f, 0.f, 76.f, 0.f, .1f, 1.f, .07f, 1.f, .7f, .3f, 0,0,0, .3f, .4f, .25f}, {"TINY", SINES, 0.f, 0.f, 124.f, 0.f, .1f, 1.f, .002f, .4f, .06f, .3f, 7.f, .35f, .1f, .45f, .35f, .24f},
  {"ZAP", PHASE, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.002f, 0.2f, 0.06f, 0.12f, 1.f, 7.f, 0.06f, 0.38f, 0.32f, 0.476f},
  {"SHELL", FOLD, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.002f, 0.3f, 0.1f, 0.2f, 0.4f, 2.6f, 0.1f, 0.38f, 0.32f, 0.311f},
  {"FLUTE", ORGAN, 0.04f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.05f, 0.6f, 0.7f, 0.2f, 0.f, 0.f, 0.f, 0.38f, 0.32f, 0.292f},
  {"KALIM", MODAL, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.002f, 0.5f, 0.04f, 0.3f, 5.4f, 0.35f, 0.04f, 0.38f, 0.32f, 0.242f},
  {"OOH", VOX, 0.f, 0.f, 138.f, 0.3f, 0.4f, 1.f, 0.06f, 0.6f, 0.6f, 0.25f, 0.f, 0.f, 0.f, 0.38f, 0.32f, 0.379f},
  {"BREEZ", AIR, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.05f, 0.6f, 0.5f, 0.3f, 0.f, 0.3f, 0.f, 0.38f, 0.32f, 0.616f},
  {"CLOUD", SWARM, 0.22f, 0.f, 72.f, 22.f, 0.12f, 0.8f, 0.004f, 0.3f, 0.15f, 0.2f, 0.f, 0.f, 0.f, 0.38f, 0.32f, 0.436f},
  {"BLIP", CHIP, 0.f, 0.f, 116.f, 0.f, 0.1f, 1.f, 0.001f, 0.14f, 0.05f, 0.06f, 0.5f, 0.f, 0.f, 0.38f, 0.32f, 0.551f},
  {"PLINK", STRING, 0.f, 0.f, 138.f, 0.f, 0.1f, 1.f, 0.001f, 1.f, 0.4f, 0.25f, 0.15f, 0.993f, 0.f, 0.38f, 0.32f, 1.14f},
  {"COIN", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.16f, 0.05f, 0.05f, 0.5f, 1.0f, 0.0f, 0.38f, 0.28f, 0.516f},
  {"STEPS", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.3f, 0.9f, 0.03f, 0.0f, 0.0f, 0.0f, 0.38f, 0.28f, 0.188f},
  {"TICKS", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.1f, 0.03f, 0.04f, 0.125f, 0.0f, 0.0f, 0.38f, 0.28f, 0.701f},
  {"CLANG", SID, 0.f, 0.f, 122.0f, 0.0f, 0.1f, 1.0f, 0.002f, 0.3f, 0.06f, 0.2f, 4.0f, 0.0f, 6.01f, 0.38f, 0.28f, 0.365f},
  {"SHINE", SID, 0.f, 0.f, 84.0f, 24.0f, 0.1f, 0.6f, 0.002f, 0.25f, 0.12f, 0.15f, 1.0f, 0.0f, 0.0f, 0.38f, 0.28f, 0.421f},
  {"TWIRL", NES, 0.f, 0.f, 138.0f, 0.0f, 0.1f, 1.0f, 0.001f, 0.3f, 0.15f, 0.06f, 0.25f, 2.0f, 0.0f, 0.38f, 0.28f, 0.432f}}};
static int sounds(int p) { return p == DRUMS ? KITS : p == PADS ? PADS_N : SOUNDS; }
typedef struct { u8 on, part, live, gen, hn; int n; u32 a, b, c, ia, ib, ic; float left, amp, env, att, da, sus, dr, lo, bp, f1, f2, open, df, ix, dix, vib, r1, r2, fr; int len, pos, full, on_wire; const snd_t *s; int age; } voice_t;
static voice_t v[VOICES]; enum { WIRES = 8, WIRE = 1472 }; static short wire[WIRES][WIRE] ST_POOL; static u8 wired[WIRES];      /* the strings, each a turn of the lowest note at 48 kHz, and the voice on each (the FM-1 has room for eight) */
typedef struct { u8 on, n; u32 a, ia, a2, ia2; float amp, da, bend, db, base, noise, dn, lo, lo2, was, tone, cut, low, two; } drum_t;
static float hand_, hand_to, gear_; static volatile u8 mv_src; static float sweep_, rise_, rise_to, rise_f, rise_lo, rise_b;    /* a track's movement: semitones on the filters, and the noise that climbs into a drop. gear_: the same for what plays outside, -1 to 1; mv_src: whose CC SWEEP is, if it is the one sent (move.c) */
static drum_t dv[DRUMV]; static int nextd; static float duck = 1.f; static u8 lit[PARTS];
IN_LINE float lim_f(float x) { return x < 0.f ? 0.f : x > .95f ? .95f : x; }
static float two_to(float n) { return hz(60.f + n) * (1.f / 261.62557f); }      /* n semitones, as a factor */

IN_LINE float saw(u32 p, u32 inc)                            /* its corner rounded (polyBLEP): only next to it is there anything to work out */
{
    float y = (float)(int)(p ^ 0x80000000u) * (1.f / 2147483648.f);
    if (p < inc) { float t = (float)(int)(p >> 1) / (float)(int)(inc >> 1); y -= t + t - t * t - 1.f; } else if (0u - p < inc) { float t = (float)(int)((0u - p) >> 1) / (float)(int)(inc >> 1); y -= 1.f - t - t + t * t; }
    return y;
}
IN_LINE u32 inc_of(float f) { f = f / rate * 4294967296.f; return f > 1.9e9f ? 1900000000u : (u32)f; }
#include "synth.c"
#include "perc.c"
#include "kits.c"
static int as_drum(int n);
#include "chip.c"
static void drum(int n, int vel)
{
    static const float K[KITS][8] = {      /* kick: pitch, its fall, its bend; hat: length, how thin; the open one; clap: length, how dark */
        {52.f, .11f, 150.f, .022f, .30f, .14f, .070f, .22f}, {41.f, .30f, 110.f, .030f, .35f, .20f, .110f, .16f}, {56.f, .09f, 90.f, .018f, .62f, .10f, .045f, .34f}, {50.f, .13f, 230.f, .028f, .12f, .16f, .060f, .28f},
        {46.f, .55f, 60.f, .035f, .20f, .22f, .090f, .20f}, {54.f, .16f, 300.f, .040f, .24f, .18f, .080f, .30f}, {62.f, .06f, 40.f, .045f, .50f, .12f, .055f, .12f}, {74.f, .05f, 260.f, .012f, .08f, .08f, .030f, .45f}},
      S_[8][11] = {                        /* snare: its body's level, pitch, bend, how fast that falls, length; a second ring's level, and how far above; the noise's level, length, how much low is cut, how much high is let through */
        {.29f, 188.f, 90.f, .010f, .045f, .45f, 1.62f, .42f, .042f, .10f, .75f}, {.30f, 142.f, 40.f, .020f, .070f, .15f, 1.50f, .40f, .075f, .03f, .16f}, {.12f, 230.f, 0.f, .010f, .020f, .60f, 2.10f, .74f, .019f, .32f, .95f}, {.30f, 215.f, 190.f, .012f, .050f, .30f, 1.80f, .46f, .030f, .16f, .85f},
        {.17f, 176.f, 60.f, .030f, .150f, .80f, 1.47f, .30f, .130f, .08f, .40f}, {.40f, 168.f, 320.f, .007f, .035f, .10f, 1.60f, .42f, .055f, .05f, .55f}, {.05f, 320.f, 0.f, .010f, .012f, .00f, 1.00f, .56f, .085f, .06f, .34f}, {.26f, 420.f, 500.f, .005f, .022f, .70f, 2.76f, .52f, .013f, .45f, .98f}};
    const int kit = g.sound[DRUMS] % KITS; if (n == 36) duck = 1.f - .75f * (float)vel * (1.f / 127.f);
    if (kit >= KIT_NES) { lit[DRUMS] = 6; chip_hit(kit, n, vel); return; }
    if (kit_plays(kit, n)) { static u32 hits_; hits_ += 7u; lit[DRUMS] = 6; kit_hit(kit, n, vel, dice_(hits_) * (float)g.live[L_TOUCH] * .01f); return; }
    const float *k = K[kit], *q_ = S_[kit < 8 ? kit : 0], tn = two_to((float)g.tone[DRUMS] * .24f), sh = two_to((float)g.shape[DRUMS] * .4f), a = (float)vel * (1.f / 127.f); drum_t *o = &dv[nextd]; nextd = (nextd + 1) % DRUMV; memset(o, 0, sizeof *o);
    if (n == 42) for (int i = 0; i < DRUMV; i++) if (dv[i].n == 46) dv[i].dn = fall(.004f);                /* the closed hat shuts the open one */
    o->n = (u8)n; o->on = 1; o->da = o->dn = .99f; o->cut = .3f; lit[DRUMS] = 6;
    switch (n) {
    case 36: o->amp = .95f * a; o->da = fall(k[1]); o->base = k[0]; o->bend = k[2]; o->db = fall(.016f); o->noise = .10f * a; o->dn = fall(.002f); break;
    case 38: o->amp = q_[0] * a; o->base = q_[1]; o->bend = q_[2]; o->db = fall(q_[3]); o->da = fall(q_[4]); o->two = q_[5]; o->ia2 = inc_of(q_[1] * q_[6] * tn); o->noise = q_[7] * a; o->dn = fall(q_[8]); o->low = q_[9]; o->cut = q_[10]; o->tone = 3.f; break;
    case 39: o->noise = .5f * a; o->dn = fall(k[6]); o->cut = k[7]; o->tone = 1.f; break;                   /* clap: three quick ones */
    case 37: o->amp = .4f * a; o->da = fall(.012f); o->base = 840.f; o->db = .9f; o->noise = .2f * a; o->dn = fall(.004f); break;
    case 45: o->amp = .6f * a; o->da = fall(.11f); o->base = 105.f; o->bend = 60.f; o->db = fall(.03f); o->noise = .04f * a; o->dn = fall(.01f); break;
    case 46: o->noise = .24f * a; o->dn = fall(k[5]); o->cut = k[4]; o->tone = 2.f; break;
    case 49: o->noise = .30f * a; o->dn = fall(.55f); o->cut = .4f; o->tone = 2.f; break;
    case 76: o->amp = .34f * a; o->da = fall(.022f); o->base = 640.f; o->bend = 120.f; o->db = fall(.004f); break;                        /* perc.c's */
    case 75: o->amp = .26f * a; o->da = fall(.026f); o->base = 1950.f; break;
    case 31: o->amp = .22f * a; o->da = fall(.008f); o->base = 1250.f; o->noise = .16f * a; o->dn = fall(.007f); o->cut = .35f; break;
    case 33: o->noise = .42f * a; o->dn = fall(.004f); o->cut = .25f; o->tone = 2.f; break;
    case 70: o->noise = .26f * a; o->dn = fall(.032f); o->cut = .45f; o->tone = 2.f; break;
    case 54: o->noise = .22f * a; o->dn = fall(.075f); o->cut = .60f; o->tone = 2.f; o->amp = .035f * a; o->da = fall(.05f); o->base = 6400.f; break;
    case 56: o->amp = .20f * a; o->da = fall(.075f); o->base = 845.f; o->noise = .05f * a; o->dn = fall(.004f); break;
    case 63: o->amp = .36f * a; o->da = fall(.085f); o->base = 185.f; o->bend = 70.f; o->db = fall(.010f); o->noise = .05f * a; o->dn = fall(.005f); break;
    case 60: o->amp = .34f * a; o->da = fall(.055f); o->base = 330.f; o->bend = 110.f; o->db = fall(.008f); o->noise = .05f * a; o->dn = fall(.004f); break;
    case 81: o->amp = .12f * a; o->da = fall(.22f); o->base = 4200.f; break;
    default: o->noise = .26f * a; o->dn = fall(k[3]); o->cut = k[4]; o->tone = 2.f; break;
    }
    { const float t = (float)g.live[L_TOUCH] * .01f; static u32 hits; hits += 3u; if (t > 0.f) { const float r = 1.f + dice_(hits) * t * .16f; o->amp *= r; o->noise *= r; o->cut *= 1.f + dice_(hits + 1u) * t * .2f; o->base *= 1.f + dice_(hits + 2u) * t * .012f; } }
    o->base *= tn; o->bend *= tn; o->da = 1.f - (1.f - o->da) / sh; o->dn = 1.f - (1.f - o->dn) / sh;       /* TONE: how high; SHAPE: how long */
}
static int as_drum(int n) { static const u8 D[12] = {36, 37, 38, 39, 42, 46, 42, 45, 39, 39, 49, 37}; return D[n % 12]; }      /* the drums under the keys: C kick, D snare, E and F the hats, G tom, A clap, B rim */
enum { OCTS = 2 };                                           /* OCT: so many octaves, down and up */
static int moved_(int p, int n, int by) { if (p == DRUMS) return n; n += 12 * by; while (n > 127) n -= 12; while (n < 0) n += 12; return n; }      /* a note of the part's, where it is heard */
static int out_note(int p, int n, int key, int vel, float secs, int live); static void heard_play(int p);
#include "tie.c"
static voice_t *note(int part, int n, int vel, float secs, int live)      /* secs < 0: until the key comes up. live: 1 a key, 2 by MIDI */
{
    const int key = n; if (live) heard_play(part); n = moved_(part, n, g.oct[part]);      /* key: as written or played, which is how it is let go */
    if (part == DRUMS && !(vel = dr_level(live ? as_drum(n) : n, vel))) return 0;
    if (out_note(part, n, key, vel, secs, live)) { lit[part] = 6; return 0; }
    if (part == DRUMS) { drum(live ? as_drum(n) : n, vel); return 0; }
    if (tying && tie_here(n, secs)) { lit[part] = 6; return 0; }
    static int age; int at = 0; for (int i = 0; i < VOICES; i++) { if (!v[i].on) { at = i; break; } if (v[i].env * (v[i].live && v[i].left < 0.f ? 9.f : 1.f) < v[at].env * (v[at].live && v[at].left < 0.f ? 9.f : 1.f)) at = i; }
    if (part == BASS || part == LEAD) for (int i = 0; i < VOICES; i++) if (v[i].on && v[i].part == part && !v[i].live == !live && (v[i].left < 0.f ? !live : 1)) { v[i].left = 0.f; v[i].dr = fall(.012f); }      /* one line: the last note makes way */
    if (part == PADS && secs > 0.f) for (int i = 0; i < VOICES; i++) if (v[i].on && v[i].part == PADS && v[i].left == 0.f) { const float q = fall(.09f); if (v[i].dr > q) v[i].dr = q; }      /* the last chord goes as the next one comes: two at once are twice the work */
    float bright = 1.f; voice_t *o = &v[at]; const snd_t *s = &SND[part][g.sound[part] % sounds(part)]; const float sh = two_to((float)g.shape[part] * .42f); const u32 a0 = (u32)++age * 0x51234567u; const float f = pitch_(n); memset(o, 0, sizeof *o);
    o->on = 1; o->part = (u8)part; o->live = (u8)live; o->gen = tying ? tie_gen : 0; o->hn = (u8)n; o->n = key; o->s = s; o->age = age; o->left = secs < 0.f ? -1.f : secs * rate; lit[part] = 6;
    o->ia = inc_of(f * (1.f - s->apart * .0289f)); o->ib = inc_of(f * (1.f + s->apart * .0289f) * (s->wave == SINES || s->wave == MODAL ? s->ratio : 1.f)); o->ic = inc_of(f * .5f); if (s->wave < SINES || s->wave == SOFT || s->wave == ORGAN || s->wave == SWARM || s->wave == CHIP || s->wave == BANK) { o->a = a0; o->b = a0 * 3u; }
    if (s->wave == SWARM) { o->ic = inc_of(f); o->c = a0 * 7u; } if (s->wave == MODAL) { const float hi = f * s->ratio; o->ic = hi * 2.2f < rate * .42f ? inc_of(hi * 2.2f) : 0; if (hi > rate * .42f) o->ib = 0; } if (s->wave == STRING) { float l = rate / f - .5f; if (l > (float)(WIRE - 2)) l = (float)(WIRE - 2); o->len = (int)l; o->fr = l - (float)o->len;
        int w = -1; float q = 9.f; for (int i = 0; i < WIRES; i++) { const voice_t *z = &v[wired[i]]; const float a = z->on && z != o && z->s->wave == STRING && z->on_wire == i ? z->env * (z->live && z->left < 0.f ? 4.f : 1.f) : -1.f; if (a < q) { q = a; w = i; } }
        if (q >= 0.f) v[wired[w]].on = 0; wired[w] = (u8)at; o->on_wire = w; }      /* all in use: the faintest string is taken */
    if (chip_(s->wave)) { o->a = a0; o->b = o->c = 0; chip_arp(o, s, n); }
    o->amp = (.25f + .75f * (float)vel * (1.f / 127.f)) * s->gain; o->open = 1.f; { const i8 *y = g.syn[part]; const float ya = (float)y[SY_ATK] * .02f, yr = (float)y[SY_REL] * .02f, yd = y[SY_DEC] ? two_to((float)y[SY_DEC] * .96f) : 1.f, su = s->sus + (float)y[SY_SUS] * .02f; float a_ = s->att * (sh > 1.f ? sh : 1.f), r_ = s->rel * sh; if (ya < 0.f) a_ *= two_to(ya * 50.f); else a_ += ya * ya * 2.5f; if (yr < 0.f) r_ *= two_to(yr * 50.f); else r_ += yr * yr * 4.f; if (a_ < .001f) a_ = .001f; if (r_ < .004f) r_ = .004f;      /* the envelope as AMP has it: quicker than the sound, or seconds more */
        o->att = 1.f / (a_ * rate); o->da = fall(s->dec * sh * yd); o->sus = su < 0.f ? 0.f : su > 1.f ? 1.f : su; o->dr = fall(r_); o->df = fall(s->fdec * yd); }
    { const float t = (float)g.live[L_TOUCH] * .01f; if (t > 0.f) {      /* no two alike */
        const u32 r = (u32)age * 5u; const float cents = 1.f + dice_(r) * t * .0032f; o->ia = (u32)((float)o->ia * cents); o->ib = (u32)((float)o->ib * (1.f + (cents - 1.f) * .6f)); o->ic = (u32)((float)o->ic * cents); o->open *= 1.f + dice_(r + 1u) * t * .3f; o->amp *= 1.f + dice_(r + 2u) * t * .12f; o->att *= 1.f + dice_(r + 3u) * t * .45f; bright = 1.f + dice_(r + 4u) * t * .3f; } }
    o->ix = bright * s->index * (.6f + .5f * (float)vel * (1.f / 127.f)) * (n > 84 ? .5f : 1.f); o->dix = s->idec > 0.f ? fall(s->idec) : 1.f; return o;
}
IN_LINE float sweep_w(float at, int fine) { float w = fine ? 2.f * sn((u32)(hz(at) / rate * 2147483648.f)) : 2.f * sine[lim((int)(hz(at) / rate * .5f * (float)TAB), 1, 150)]; return w > .85f ? .85f : w; }      /* a cutoff, as a pitch, for the filters. fine: without the table's steps of 86 Hz, for a filter that is swept or rings */
static ST_HOT void drums_out(int i0, int m, float lev)
{
    const now_t *z = &nw[DRUMS]; const float wet = sent_(.10f + (float)g.room[DRUMS] * (g.room[DRUMS] < 0 ? .002f : .008f), z->verb); static float b_[32], w_b[32], df1, df2; const int bus = z->filt || z->drive > 0.f || z->echo > 0.f || z->pan != 0.f || z->lev != 1.f;
    float *l = out + i0, *r = out + BLOCK + i0, *c = out + 3 * BLOCK + i0; if (bus) { for (int j = 0; j < m; j++) b_[j] = w_b[j] = 0.f; l = b_; r = 0; c = w_b; }
    for (int k = 0; k < DRUMV; k++) if (dv[k].on) {
        drum_t *o = &dv[k]; o->ia = inc_of((o->base + o->bend) * z->pit); if (o->tone == 1.f) { o->was += (float)m; float ms = o->was / rate; if (ms < .024f && (int)(ms * 95.f) != (int)((ms - (float)m / rate) * 95.f)) o->noise = .5f * o->noise + .22f; }
        for (int j = 0; j < m; j++) {
            float h = hiss(), s; o->lo += (h - o->lo) * o->cut; if (o->tone == 3.f) { o->lo2 += (o->lo - o->lo2) * o->low; s = (o->lo - o->lo2) * 1.5f; o->a2 += o->ia2; } else s = o->tone == 2.f ? h - o->lo : o->lo * 1.6f; s *= o->noise; s += sn(o->a) * o->amp; if (o->two > 0.f) s += sn(o->a2) * o->amp * o->two;
            o->a += o->ia; o->amp *= o->da; o->noise *= o->dn; o->bend *= o->db; s *= lev; l[j] += s; if (r) r[j] += s; c[j] += s * (o->n == 36 ? .01f : wet);
        }
        if (o->amp < 1.0e-4f && o->noise < 1.0e-4f) o->on = 0;
    }
    chips_out(l, r, c, m, lev, wet, z->pit);
    if (kits_on) {                                           /* the circuits (kits.c), a block of 32 at a time */
        const float step = 44100.f / rate; for (int j = 0; j < m; j++) { while (kb_at >= (float)CTL) { kb_at -= (float)CTL; kits_block(); } const int i = (int)kb_at; const float f = kb_at - (float)i, a = (kb_[0][i] + (kb_[0][i + 1] - kb_[0][i]) * f) * lev, b = (kb_[1][i] + (kb_[1][i + 1] - kb_[1][i]) * f) * lev, s = a + b; kb_at += step; l[j] += s; if (r) r[j] += s; c[j] += a * .01f + b * wet; }
    }
    if (!bus) return;
    const float at = open_(z), w = sweep_w(at, 1), q = 1.f - z->q * .95f, in = 1.f - z->q * .5f, dg = z->drive, inv = dg > 0.f ? .5f / soft_(.5f * dg) * z->ease : 1.f, pa = z->pan < -.5f ? -.5f : z->pan > .5f ? .5f : z->pan, L = (1.f - (pa > 0.f ? pa * 2.f : 0.f)) * z->lev, R = (1.f + (pa < 0.f ? pa * 2.f : 0.f)) * z->lev, ec = z->echo > 0.f ? z->echo * .5f : 0.f;
    for (int j = 0; j < m; j++) {
        float x = b_[j]; if (z->filt) { x *= in; df1 += w * df2; const float h = x - df1 - (q + tame_(df2)) * df2; df2 += w * h; x = z->type == 0 ? df1 : z->type == 1 ? df2 : z->type == 2 ? h : h + df1; }
        if (dg > 0.f) x = soft_(x * dg) * inv; out[i0 + j] += x * L; out[BLOCK + i0 + j] += x * R; out[2 * BLOCK + i0 + j] += x * ec; out[3 * BLOCK + i0 + j] += w_b[j];
    }
    if (df1 < 1.0e-9f && df1 > -1.0e-9f) df1 = 0.f; if (df2 < 1.0e-9f && df2 > -1.0e-9f) df2 = 0.f;
}
static ST_HOT void riser_out(int i0, int m, float lev)
{
    const float d = (rise_to - rise_) * (rise_to > rise_ ? .02f : .12f), w = rise_f; if (rise_to <= 0.f && rise_ < 1.0e-4f) { rise_ = rise_lo = rise_b = 0.f; return; }
    const float a0 = rise_ * lev, st = d * lev / (float)m; float a = a0;
    for (int j = i0; j < i0 + m; j++) { rise_lo += w * rise_b; const float h = hiss() - rise_lo - .7f * rise_b; rise_b += w * h; const float s = rise_b * a; a += st; out[j] += s; out[BLOCK + j] += s; out[3 * BLOCK + j] += s * .5f; }
    rise_ += d;
}
IN_LINE float lim_1(float x) { return x < 0.f ? 0.f : x > 1.f ? 1.f : x; }
IN_LINE float dip_(int p, float d)                           /* how far a part is let down under the kick: d is duck, 1 at rest. The pads most (in a track, nearly all the way), the bass a little; PUMP at 100 is twice this, at 0 none */
{
    const float k = 1.f + (float)g.fx[FX_PUMP] * .02f, x = 1.f - (1.f - d) * (p == PADS ? loop_() ? .95f : .6f : p == BASS ? .225f : 0.f) * k; return x < 0.f ? 0.f : x;
}
#include "bank.c"
static ST_HOT void voices_out(int i0, int m)
{
    static const float PAN[PARTS] = {.5f, .5f, .5f, .47f, .68f}; const u32 dv_ = inc_of(5.2f);
    static float x_[32], sd_[32];
    const u32 gate_ = chip_gate(m);
    for (int k = 0; k < VOICES; k++) if (v[k].on) {
        voice_t *o = &v[k]; const snd_t *s = o->s; const int p = o->part, e = s->wave; const now_t *z = &nw[p]; const float lev = (float)g.level[p] * .01f * z->lev, pd = dip_(p, duck), pan = lim_1((p == PADS ? (o->n & 1 ? .3f : .7f) : PAN[p]) + z->pan);
        const float tone = (float)g.tone[p] + z->tone, sw = (o->live || p == BASS ? 0.f : sweep_) + hand_, room = g.room[p] < 0 ? 1.f + (float)g.room[p] * .02f : 1.f + (float)g.room[p] * .05f, ec = sent_((s->echo + (g.room[p] > 0 ? (float)g.room[p] * .003f : 0.f)) * room, z->echo) * lev, ve = sent_((s->verb + (g.room[p] > 0 ? (float)g.room[p] * .004f : 0.f)) * room, z->verb) * lev;
        float mo = 1.f + tone * .017f + sw * .035f; if (mo < .05f) mo = .05f;                      /* TONE and a track's sweep, on the engines with no filter to turn */
        const int filt = e == SAW || e == SQUARE || e == SOFT || e == SWARM || e == CHIP || e == SID || e == BANK; const float at = (filt ? s->cut + s->open * o->open + z->cut : open_(z)) + sw + tone * .6f + (float)g.syn[p][SY_ENV] * 1.2f * o->open + (float)(o->n - 60) * .45f, wf = filt || z->filt ? sweep_w(at, z->filt) : 0.f, w = e == AIR ? 6.2831853f * pitch_(o->n) * z->pit / rate : 0.f;
        const float L = (1.f - pan) * 1.4f * lev, R = pan * 1.4f * lev, vibr = o->vib > .35f * rate && (p == LEAD || p == COUNTER) ? 1.f + sn((u32)((u32)o->age * dv_ + (u32)(o->vib) * dv_)) * .0028f : 1.f; const float vp_ = vibr * z->pit; const u32 ia = (u32)((float)o->ia * vp_), ib = (u32)((float)o->ib * vp_), ic = z->pit == 1.f ? o->ic : (u32)((float)o->ic * z->pit);
        switch (e) {                                         /* the engine: m samples of it, before the filter and the envelope */
        case SAW: for (int j = 0; j < m; j++) { x_[j] = (saw(o->a, ia) + saw(o->b, ib)) * .5f; o->a += ia; o->b += ib; } break;
        case SQUARE: for (int j = 0; j < m; j++) { x_[j] = (saw(o->a, ia) - saw(o->a + 0x70000000u, ia) + (saw(o->b, ib) - saw(o->b + 0x80000000u, ib)) * .5f) * .5f; o->a += ia; o->b += ib; } break;
        case SOFT: for (int j = 0; j < m; j++) { x_[j] = tab(reed, o->a) + tab(reed2, o->b); o->a += ia; o->b += ib; } break;
        case SINES: for (int j = 0; j < m; j++) { x_[j] = sn(o->a + ((u32)(int)(sn(o->b) * o->ix * mo * 2.67e6f) << 8)); o->ix *= o->dix; o->a += ia; o->b += ib; } break;
        case PHASE: for (int j = 0; j < m; j++) {            /* a faster sine, begun again each cycle and faded out over it: ratio and index say how much faster */
            if (o->a < ia || o->r1 == 0.f) { float q = 1.f + (s->ratio + o->ix) * mo, top = rate * .3f / ((float)ia * rate * (1.f / 4294967296.f)); if (q > top) q = top; o->r1 = q < 1.f ? 1.f : q; }
            x_[j] = sn((o->a >> 10) * (u32)(o->r1 * 1024.f)) * (1.f - (float)(int)(o->a >> 1) * (1.f / 2147483648.f)); o->ix *= o->dix; o->a += ia; } break;
        case FOLD: for (int j = 0; j < m; j++) { const float d = (s->ratio + o->ix) * mo * 2.67e6f; x_[j] = sn((u32)(int)(sn(o->a) * d) << 8) * .7f + sn((u32)(int)(sn(o->b) * d * .7f) << 8) * .3f; o->ix *= o->dix; o->a += ia; o->b += ib; } break;
        case ORGAN: { const float hi = lim_f(mo * .5f); for (int j = 0; j < m; j++) { const float lo = sn(o->a); x_[j] = lo * .6f + (tab(bars_, o->a) + tab(bars_, o->b) * .6f) * hi; o->a += ia; o->b += ib; } } break;
        case MODAL: { const float q = o->env; for (int j = 0; j < m; j++) { x_[j] = sn(o->a) + (sn(o->b) + sn(o->c) * o->ix) * o->ix * q * mo; o->ix *= o->dix; o->a += ia; o->b += ib; o->c += ic; } } break;
        case VOX: for (int j = 0; j < m; j++) {              /* two rings a cycle, where a mouth has them: from "ah" to "oo" as it closes */
            if (o->a < ia || o->r1 == 0.f) { const float f = (float)ia * rate * (1.f / 4294967296.f), op = o->open * s->open; o->r1 = (330.f + 420.f * op) * mo / f; o->r2 = (800.f + 500.f * op) * mo / f; if (o->r1 < 1.f) o->r1 = 1.f; if (o->r2 < 2.f) o->r2 = 2.f; }
            const float y = 1.f - (float)(int)(o->a >> 1) * (1.f / 2147483648.f); x_[j] = (sn((o->a >> 10) * (u32)(o->r1 * 1024.f)) + sn((o->a >> 10) * (u32)(o->r2 * 1024.f)) * .6f) * y * y; o->a += ia; } break;
        case AIR: for (int j = 0; j < m; j++) { const float h = hiss() * .55f - o->lo - .035f * o->bp; o->bp += w * h; o->lo += w * o->bp; x_[j] = o->bp * .32f * mo + sn(o->a) * s->index; o->a += ia; } break;
        case SWARM: for (int j = 0; j < m; j++) { x_[j] = (saw(o->a, ia) + saw(o->b, ib) + saw(o->c, ic)) * .42f; o->a += ia; o->b += ib; o->c += ic; } break;
        case BANK: for (int j = 0; j < m; j++) { const float a = bk_read(bank[0], o->a), b = bk_read(bank[1], o->b), c = bk_read(bank[1], o->a + 0x50000000u), d = bk_read(bank[0], o->b + 0x90000000u); x_[j] = (a + b + (c + d) * .7f) * .5f; sd_[j] = (a - b + (d - c) * .7f) * .5f; o->a += ia; o->b += ib; } break;      /* the middle, and how far the sides are from it */
        case NES: case SID: chip_run(o, s, x_, m, ia, ib, ic, tone, gate_ >> k & 1u); break;
        case CHIP: { const u32 d = (u32)(s->ratio * 4294967040.f); for (int j = 0; j < m; j++) { x_[j] = (saw(o->a, ia) - saw(o->a + d, ia)) * .5f; o->a += ia; } } break;
        default: { short *q = wire[o->on_wire]; const float soft = lim_f(s->ratio - tone * .008f), keep = o->left == 0.f ? (g.syn[p][SY_REL] > 0 ? .97f + (s->index - .97f) * (float)(g.syn[p][SY_REL] < 10 ? g.syn[p][SY_REL] : 10) * .1f : .97f) : s->index; int len = o->len; float fr = o->fr; if (z->pit != 1.f) { float q_ = ((float)o->len + o->fr + .5f) / z->pit - .5f; q_ = q_ > (float)(WIRE - 2) ? (float)(WIRE - 2) : q_ < 4.f ? 4.f : q_; len = (int)q_; fr = q_ - (float)len; }      /* a string: noise goes round a loop as long as the note, a little duller each time */
            for (int j = 0; j < m; j++) { float y; if (o->full < o->len + 2) { y = hiss() * .8f; o->full++; } else { int i = o->pos - len; if (i < 0) i += WIRE; int i1 = i ? i - 1 : WIRE - 1; y = ((float)q[i] + ((float)q[i1] - (float)q[i]) * fr) * (1.f / 24000.f); y = (y + (o->lo - y) * soft) * keep; } o->lo = y; q[o->pos] = (short)(y * 24000.f); if (++o->pos == WIRE) o->pos = 0; x_[j] = y; } } break;
        }
        if (s->sub > 0.f) { if (p == BASS || e == SINES) { u32 a = o->a - ia * (u32)m; for (int j = 0; j < m; j++) { x_[j] += sn(a) * s->sub; a += ia; } } else for (int j = 0; j < m; j++) { x_[j] += sn(o->c) * s->sub; o->c += ic; } }
        const int fl = filt || z->filt, plain = !z->type && z->q <= 0.f, ty = z->type; const float fq = s->res + (.05f - s->res) * z->q, in = 1.f - z->q * .5f, dg = z->drive, inv = dg > 0.f ? s->gain * .6f / soft_(s->gain * .6f * dg) * z->ease : 1.f; float lo = filt ? o->lo : o->f1, bp = filt ? o->bp : o->f2; float *l = out + i0, *r = out + BLOCK + i0, *ce = out + 2 * BLOCK + i0, *cv = out + 3 * BLOCK + i0;
        if (e == BANK) { float lo2 = o->f1, bp2 = o->f2; for (int j = 0; j < m; j++) { const float x = sd_[j]; if (plain) { lo2 += wf * bp2; bp2 += wf * (x - lo2 - s->res * bp2); sd_[j] = lo2; } else { lo2 += wf * bp2; const float h = x * in - lo2 - (fq + tame_(bp2)) * bp2; bp2 += wf * h; sd_[j] = ty == 0 ? lo2 : ty == 1 ? bp2 : ty == 2 ? h : h + lo2; } } o->f1 = lo2; o->f2 = bp2; }      /* the sides, through the same filter */
        const float sw_ = pd * lev * .5f; const int wide_ = e == BANK;
        for (int j = 0; j < m; j++) {
            float x = x_[j]; if (fl) { if (plain) { lo += wf * bp; bp += wf * (x - lo - s->res * bp); x = lo; } else { x *= in; lo += wf * bp; const float h = x - lo - (fq + tame_(bp)) * bp; bp += wf * h; x = ty == 0 ? lo : ty == 1 ? bp : ty == 2 ? h : h + lo; } }
            if (o->att > 0.f) { o->env += o->att; if (o->env >= 1.f) { o->env = 1.f; o->att = 0.f; } } else if (o->left != 0.f) o->env = o->sus + (o->env - o->sus) * o->da;
            if (o->left > 0.f) { o->left -= 1.f; if (o->left <= 0.f) o->left = 0.f; } else if (o->left == 0.f) { o->env *= o->dr; o->att = 0.f; }
            x *= o->env * o->amp; if (dg > 0.f) x = soft_(x * dg) * inv; const float y = x * pd; l[j] += y * L; r[j] += y * R; if (wide_) { const float q = sd_[j] * o->env * o->amp * sw_; l[j] += q; r[j] -= q; } ce[j] += x * ec; cv[j] += x * ve;
        }
        if (filt) { o->lo = lo; o->bp = bp; } else { o->f1 = lo; o->f2 = bp; }
        for (int j = 0; j < m; j++) o->open *= o->df;
        o->vib += (float)m; if (o->left == 0.f && o->env < 2.0e-4f) o->on = 0;
    }
}
/* 16-bit, so that they fit the FM-1's audio arena, as Achuma's */
enum { RING = 50000, VERB = 4096, AHEAD = 32, WET = RING + 4 * VERB };
#ifdef STROFA_FM1
static short *ring;                                          /* the app gives it its memory, cleared, before the sound starts */
#else
static short ring[WET];
#endif
static float vd[4], elp, ah[2][AHEAD], pk; static int rp, ap; static u32 vp;
IN_LINE short s16_(float x) { x *= 16000.f; return (short)(x > 32767.f ? 32767.f : x < -32767.f ? -32767.f : x); }      /* (room for twice full) */
static float tone_w(float w, float k) { w *= two_to(k * .8f); return w < .015f ? .015f : w > .95f ? .95f : w; }
static ST_HOT void room_out(int n)
{
    static const u16 LN[4] = {1801, 2399, 3109, 4051}; const float back = 1.f / 16000.f; short *vb = ring + RING; static const float TM[9] = {.5f, 1.f, 1.3333333f, 2.f, 2.6666667f, 3.f, 4.f, 6.f, 8.f}; const i8 *y = g.fx; static float dd = -1.f, w1, w2, lc[2]; int d = (int)(spb * TM[y[FX_TIME] + 5]); while (d > RING - 2) d >>= 1;
    const float fb = .42f + (float)y[FX_FEED] * .01f, et = y[FX_TONE] ? tone_w(.3f, (float)y[FX_TONE]) : .3f, el = .7f * (1.f + (float)y[FX_ECHO] * .02f), rg = .86f + (float)y[FX_DECAY] * (y[FX_DECAY] < 0 ? .0072f : .0026f), rd = y[FX_DAMP] ? tone_w(.55f, (float)-y[FX_DAMP] * .8f) : .55f, rl = .5f * (1.f + (float)y[FX_VERB] * .02f), rf = .12f + (float)y[FX_FROM] * .01f, cut = (float)y[FX_LOCUT] * (float)y[FX_LOCUT] * 7.0e-6f;
    const float sat = 1.f + (float)y[FX_SAT] * .05f, so = 1.f / (1.f + (float)y[FX_SAT] * .04f / (1.f + (float)y[FX_SAT] * .008f)), wob = (float)y[FX_WOBBLE] * (float)y[FX_WOBBLE] * .012f; const int hot = y[FX_FEED] > 0; if (dd < 0.f) dd = (float)d;      /* (a new TIME slides there, as tape does) */
    for (int i = 0; i < n; i++) {
        float e; if (dd == (float)d && wob <= 0.f) { int q = rp - d; if (q < 0) q += RING; e = (float)ring[q] * back; }
        else {
            const float gap = (float)d - dd; dd = gap < .5f && gap > -.5f ? (float)d : dd + gap * 1.5e-4f; w1 += .8f / rate; if (w1 >= 1.f) w1 -= 1.f; w2 += 5.7f / rate; if (w2 >= 1.f) w2 -= 1.f;
            float at = dd + wob * (1.f + sn((u32)(w1 * 4294967040.f)) + .12f * sn((u32)(w2 * 4294967040.f))); if (at > (float)(RING - 2)) at = (float)(RING - 2); const int k = (int)at; const float f = at - (float)k; int q = rp - k; if (q < 0) q += RING; int q1 = q ? q - 1 : RING - 1; e = ((float)ring[q] + ((float)ring[q1] - (float)ring[q]) * f) * back;
        }
        elp += (e - elp) * et; if (cut > 0.f) { lc[0] += (elp - lc[0]) * cut; } const float ek = cut > 0.f ? elp - lc[0] : elp; { const float x = out[2 * BLOCK + i] + ek * fb; ring[rp] = s16_(hot ? soft_(x * .7f) * 1.4285714f : x); } if (++rp == RING) rp = 0;
        for (int k = 0; k < 4; k++) vd[k] += rd * ((float)vb[k * VERB + (int)((vp - LN[k]) & (VERB - 1u))] * back - vd[k]);
        const float h = (vd[0] + vd[1] + vd[2] + vd[3]) * .5f, in0 = out[3 * BLOCK + i] + ek * rf; float in = in0; if (cut > 0.f) { lc[1] += (in0 - lc[1]) * cut; in -= lc[1]; } for (int k = 0; k < 4; k++) vb[k * VERB + (int)(vp & (VERB - 1u))] = s16_(in + (vd[k] - h) * rg);
        vp++;
        float a = out[i] + ek * el + (vd[0] + vd[1]) * rl, b = out[BLOCK + i] + ek * el + (vd[0] + vd[2]) * rl; if (y[FX_SAT]) { a = soft_(a * sat) * so; b = soft_(b * sat) * so; } const float aa = a < 0.f ? -a : a, ab = b < 0.f ? -b : b, top = aa > ab ? aa : ab;
        pk += (top - pk) * (top > pk ? .15f : 1.1e-4f); const float gn = pk > .8f ? .8f / pk : 1.f, was[2] = {ah[0][ap], ah[1][ap]}; ah[0][ap] = a; ah[1][ap] = b; if (++ap == AHEAD) ap = 0;
        for (int c = 0; c < 2; c++) { float y = was[c] * gn; if (y > .85f) y = .85f + (y - .85f) / (1.f + (y - .85f) * 7.f); else if (y < -.85f) y = -.85f + (y + .85f) / (1.f - (y + .85f) * 7.f); out[c * BLOCK + i] = y; }
    }
    for (int k = 0; k < 4; k++) if (vd[k] < 1.0e-9f && vd[k] > -1.0e-9f) vd[k] = 0.f;
    if (elp < 1.0e-9f && elp > -1.0e-9f) elp = 0.f; if (pk < 1.0e-9f) pk = 0.f;
}
