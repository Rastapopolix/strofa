/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/kits.py from Tessera's firmware/src/drum_808.c (at e5bd1109): change it there. */
enum { CTL = 32, CTL_LOG2 = 5, FS = 44100, P_E1 = 0, P_E2, P_E3, P_E4, P_E5, P_E6, P_N };      /* the kit's knobs: TUNE, TONE, DECAY, SNAP, ACCENT, ROUND */
IN_LINE int clamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
IN_LINE u32 noise32(int *st) { u32 s = (u32)*st; s ^= s << 13; s ^= s >> 17; s ^= s << 5; *st = (int)s; return s; }
#define FM_PI 3.14159265358979f
#define FM_TWO_PI 6.28318530717959f
#define FM_LN2 0.693147180559945f
#define FM_LOG2E 1.44269504088896f
typedef union { float f; u32 u; int i; } fm_bits_t;
IN_LINE float fm_fabsf(float x) { fm_bits_t b; b.f = x; b.u &= 0x7FFFFFFFu; return b.f; }
IN_LINE float fm_clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
IN_LINE float fm_floorf(float x)
{
    int i = (int)x;
    float f = (float)i;
    return f > x ? f - 1.0f : f;
}
IN_LINE float fm_exp2_nf(int n, float f)
{
    fm_bits_t b;
    float p;
    if (n < -126)
        return 0.0f;                 /* flush instead of a denormal */
    p = 1.534580891e-04f;            /* 2^f on [-0.5, 0.5]: degree 6, fitted (tools/fit_fastmath.py) */
    p = p * f + 1.339993158e-03f;
    p = p * f + 9.618488972e-03f;
    p = p * f + 5.550328776e-02f;
    p = p * f + 2.402264689e-01f;
    p = p * f + 6.931472057e-01f;
    p = p * f + 1.0f;
    b.f = p;
    b.u += (u32)n << 23;
    return b.f;
}
IN_LINE float fm_exp2f(float x)
{
    float fl;
    if (x < -126.0f)
        return 0.0f;
    if (x > 127.0f)
        x = 127.0f;
    fl = fm_floorf(x + 0.5f);
    return fm_exp2_nf((int)fl, x - fl);
}
IN_LINE float fm_expf(float x)
{
    float n;
    if (x < -87.3f)
        return 0.0f;
    if (x > 88.7f)
        x = 88.7f;
    n = fm_floorf(x * FM_LOG2E + 0.5f);
    x = (x - n * 0.693145752f) - n * 1.42860677e-6f;      /* ln2 split: hi has 16 bits */
    return fm_exp2_nf((int)n, x * FM_LOG2E);            /* |x log2e| <= 0.5 */
}
IN_LINE float fm_log2f(float x)
{
    fm_bits_t b;
    float m, t, t2, p;
    int e;
    b.f = x;
    if (b.i <= 0)
        return -127.0f;
    e = ((b.i >> 23) & 0xFF) - 127;
    b.i = (b.i & 0x007FFFFF) | 0x3F800000;     /* mantissa in [1, 2) */
    m = b.f;
    if (m > 1.41421356f) {                     /* centre on 1: m in [0.707, 1.414) */
        m *= 0.5f;
        e += 1;
    }
    /* log2(m) = 2/ln2 * atanh(t), t = (m-1)/(m+1), |t| <= 0.1716 */
    t = (m - 1.0f) / (m + 1.0f);
    t2 = t * t;
    p = 3.428278367e-01f;                       /* odd polynomial in t, fitted */
    p = p * t2 + 4.115337810e-01f;
    p = p * t2 + 5.770866525e-01f;
    p = p * t2 + 9.617966483e-01f;
    p = p * t2 + 2.885390082e+00f;
    return (float)e + p * t;
}
IN_LINE float fm_sin_pi(float x)
{
    float x2 = x * x, p;
    p = 1.345176048e-10f;                      /* degree 13, fitted */
    p = p * x2 - 2.467706523e-08f;
    p = p * x2 + 2.752946668e-06f;
    p = p * x2 - 1.984015614e-04f;
    p = p * x2 + 8.333310417e-03f;
    p = p * x2 - 1.666666459e-01f;
    p = p * x2 + 9.999999946e-01f;
    return p * x;
}
IN_LINE float fm_wrap_pi(float x)                /* to [-pi, pi), 2pi in three parts */
{
    float k = fm_floorf(x * (1.0f / FM_TWO_PI) + 0.5f);
    return ((x - k * 6.28125f) - k * 1.9353071693331003e-3f) - k * 1.0253131561401567e-11f;
}
IN_LINE float fm_sinf(float x) { return fm_sin_pi(fm_wrap_pi(x)); }
IN_LINE float fm_cosf(float x)
{
    float r = fm_wrap_pi(x) + 0.5f * FM_PI;          /* reduce first: adding pi/2 to a big x loses bits */
    if (r >= FM_PI)
        r -= FM_TWO_PI;
    return fm_sin_pi(r);
}
static u32 pow2_q16(int d) { return (u32)(fm_exp2f((float)d * (1.0f / 192.0f)) * 65536.0f + 0.5f); }
static const short TANH_Q15[257] ST_TABLE = {
    0, 255, 511, 767, 1023, 1279, 1534, 1790, 2045, 2300, 2554, 2809, 3062, 3316, 3569, 3822,
    4074, 4326, 4577, 4828, 5078, 5328, 5577, 5825, 6072, 6319, 6565, 6811, 7055, 7299, 7542, 7784,
    8025, 8265, 8504, 8742, 8980, 9216, 9451, 9685, 9918, 10150, 10381, 10611, 10840, 11067, 11293, 11518,
    11742, 11964, 12186, 12405, 12624, 12841, 13057, 13272, 13485, 13697, 13908, 14117, 14325, 14531, 14736, 14940,
    15142, 15342, 15541, 15739, 15935, 16130, 16323, 16515, 16705, 16894, 17081, 17267, 17451, 17633, 17814, 17994,
    18172, 18349, 18524, 18697, 18869, 19039, 19208, 19375, 19541, 19705, 19868, 20029, 20188, 20346, 20503, 20658,
    20811, 20963, 21114, 21263, 21410, 21556, 21701, 21844, 21985, 22125, 22264, 22401, 22536, 22670, 22803, 22935,
    23064, 23193, 23320, 23445, 23570, 23693, 23814, 23934, 24053, 24170, 24286, 24401, 24514, 24626, 24737, 24847,
    24955, 25062, 25167, 25271, 25375, 25476, 25577, 25676, 25775, 25872, 25967, 26062, 26156, 26248, 26339, 26429,
    26518, 26606, 26692, 26778, 26862, 26946, 27028, 27109, 27190, 27269, 27347, 27424, 27500, 27576, 27650, 27723,
    27795, 27867, 27937, 28006, 28075, 28142, 28209, 28275, 28340, 28404, 28467, 28529, 28591, 28652, 28712, 28771,
    28829, 28886, 28943, 28999, 29054, 29108, 29162, 29215, 29267, 29318, 29369, 29419, 29468, 29517, 29565, 29612,
    29658, 29704, 29750, 29794, 29838, 29882, 29925, 29967, 30008, 30049, 30090, 30130, 30169, 30208, 30246, 30283,
    30320, 30357, 30393, 30428, 30463, 30498, 30532, 30565, 30598, 30631, 30663, 30694, 30726, 30756, 30786, 30816,
    30846, 30874, 30903, 30931, 30959, 30986, 31013, 31039, 31065, 31091, 31116, 31141, 31166, 31190, 31214, 31238,
    31261, 31284, 31306, 31328, 31350, 31371, 31393, 31413, 31434, 31454, 31474, 31494, 31513, 31532, 31551, 31570,
    31588,
};
/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Modifications Copyright (C) 2026 Kerem Kilic (Ellic Studio) */
/* DRUM's KIT 808 (eng_drum.c): an analog kit modelled on the TR-808's voice circuits. A lane plays one circuit at a
 * time (dr8_t, in each lane): the instrument of the note struck, from the 808's own
 * General MIDI map (DR_GM: three toms and three congas, maracas, claves, cowbell, cymbal), else the 808's nearest to
 * the drum the other kits play there. A hit kicks the circuit again while it may still ring; a closed hat chokes
 * the open one.
 *
 * The models follow the circuits (K. J. Werner et al., "A physically-informed, circuit-bendable, digital model of
 * the Roland TR-808 bass drum circuit", DAFx-14, and "The TR-808 cymbal", ICMC-SMC 2014; the service notes'
 * frequencies and decay times):
 *   bridged-T voices (BD, SD, toms, congas, rim shot, claves): a resonator (Chamberlin state variable, Q30) kicked
 *     by the trigger pulse through the BD's pulse shaper (a low shelf, its falling edge clipped at a diode drop).
 *     BD: 49.4 Hz; for the first ~6 ms (the attack envelope grounds R165) it rings near 130 Hz, and while the
 *     network swings far one way (Q43 leaks) it rings higher: the "pitch sigh" of loud hits. TONE is a passive
 *     low-pass, the output a 6.8 Hz high-pass. SD: 173 + 336 Hz (the revised board), TONE mixes them, SNAPPY is
 *     the level of high-passed (2.7 kHz) noise. Toms and congas fall slightly in pitch as they decay (the toms add
 *     a little low-passed noise). Rim shot: 455 + 1667 Hz through a swing VCA; claves 2.5 kHz.
 *   noise voices: clap (1.1 kHz band-pass, a sawtooth envelope's three fast bursts and a longer last one, plus
 *     the "reverb" envelope), maracas (high-passed, a short rise and fall).
 *   metal voices: six free-running square oscillators (205.3 .. 800 Hz, one HD14584; each lane its own) for the
 *     cowbell (540 + 800 Hz, 880 Hz band-pass) and, through band-passes at 3.44 and 7.1 kHz, the cymbal (two
 *     bands, each its envelope and high-pass, then the output's +6 dB / octave) and the hi-hats. Their swing-type
 *     VCAs clip the band-passed squares hard, the envelope sets how far: the metallic fizz.
 * Velocity is the trigger level (velocity 127 = 13.5 V, the accent's top): the shaper, the sigh and the swing VCAs
 * make loud hits brighter, not only louder. DRUM's knobs, read every block, are the 808's: TUNE the BD and the
 * toms and congas (at the hit: SD, rim shot, claves), TONE the BD's and SD's tone, DECY the BD's, the open hat's
 * and the cymbal's decay, SNAP the snappy, ACC how far velocity moves the level too (drum_amp; the circuits alone
 * make a hit at 127 only ~2 dB louder than at 64), KICK ROUND the BD without its attack, DRV as on every kit. Ported from Melodee's drum part of before 1.0 (drums.c). */
enum { DR_BD, DR_SD, DR_LT, DR_MT, DR_HT, DR_LC, DR_MC, DR_HC, DR_RS, DR_CL, DR_CP, DR_MA, DR_CB, DR_CY,
       DR_OH, DR_CH, DR_N };
#define DR_X 0xFFu
#define DR8_OUT 6800                             /* the kit's output into DRUM's (Q12): the 808 BD as loud as PUNCH */
#define DR_V1 16384                              /* 1 V of the trigger and the pulse shaper */
#define DR_P1 (FS / 1000u)                       /* the trigger pulse: 1 ms */
#define DR_PEND 200u                             /* the shaped pulse has settled */
#define DR_MS(ms) ((u32)(ms) * (FS / 100u) / 10u)  /* ms -> samples */
#define DR_TAU(ms) (DR_MS(ms) * 10u / 46u)       /* time constant of a decay reaching -40 dB at ms */
#define DR_LVL(vel) ((int)(vel) * 132104)    /* envelope level, Q24 (velocity 127 = 1.0) */
#define DR_NOISY ((1u << DR_SD) | (1u << DR_LT) | (1u << DR_MT) | (1u << DR_HT) | (1u << DR_CP) | (1u << DR_MA))
#define DR_BANDS ((1u << DR_CY) | (1u << DR_OH) | (1u << DR_CH))
#define DR_METAL (DR_BANDS | (1u << DR_CB))

typedef struct { int e, k; } dre_t;          /* decay: value Q24, factor per block Q16 */
typedef struct { short a1, a2, a3, k; } drf_t; /* trapezoidal SVF (A. Simper), Q13 */

typedef struct {
    u32 t;                  /* samples since the hit */
    int v;                   /* its trigger level (DR_V1 units) */
    int px;                  /* pulse shaper state */
    int f, q;                /* resonator: 2 sin(pi fc / FS) and damping, Q30 */
    int f2, q2;              /* the second resonator (SD, RS) */
    int lp, bp, lp2, bp2;    /* their states */
    int s[4];                /* filter / envelope states */
    int x[5];                /* the metal voices' output filters (cymbal: two high-passes, its level buffer) */
    int m1[2], m2[2];        /* the metal band-passes */
    dre_t e[2];                  /* envelopes */
    int color;               /* edited timbre low-pass; neutral path bypasses it */
    u32 ph[6];              /* the six square oscillators (running while the lane sounds) */
    int decay;               /* decay offset, zero preserves original circuit constants */
    int pitch;               /* per-sound/per-hit pitch in semitones / 16 */
    int cache_tune, cache_decay, cache_tone, cache_f, cache_q, cache_g, cache_c;
    u8 cache_valid;
    int nst;                 /* the noise generator */
    u8 ins;                 /* DR_*: the circuit struck */
    u8 on;                  /* it sounds */
    u8 choke;               /* the open hat is being discharged by a closed one */
    u8 pad;
} dr8_t;

/* the lane's scratch: its noise, the oscillators' sum (band 1), band 2 through its swing VCA, the cowbell's two */
typedef struct {
    int nz[CTL], m1[CTL], m2[CTL], cbx[CTL];
    u32 inc[6];
} dr_scratch_t;
static dr_scratch_t dr_scratch;

/* ------------------------------------------------------------ helpers --- */
/* Keep these inside the RAM sample loops even with the old target compiler.
 * Their arithmetic is identical to dsp.c's shared integer helpers. */
IN_LINE int dr_clamp(int v, int lo, int hi)
{ return v < lo ? lo : v > hi ? hi : v; }
IN_LINE int dr_softclip(int x)
{
    int a = x < 0 ? -x : x, i = a >> 8, y;
    if (i >= 256) y = TANH_Q15[256];
    else y = TANH_Q15[i] + (((TANH_Q15[i + 1] - TANH_Q15[i]) * (a & 255)) >> 8);
    return x < 0 ? -y : y;
}
#define DR_PI_FS 4781u                           /* pi / FS per 1/16 Hz, Q30 */
#define DR_2PI_FS 2390u                          /* 2 pi / FS, Q24 */
#define DR_STEP44(x) (x)
#define DR_LEN44(n) (n)
#define DR_SHR44(v, sh) ((v) >> (sh))
#define DR_SHR44_OR(v, c, sa, sb) ((v) >> ((c) ? (sa) : (sb)))
IN_LINE int dr_freq(u32 hz16) /* 2 sin(pi fc / FS), Q30 */
{
    int x = (int)(hz16 * DR_PI_FS);      /* pi fc / FS, Q30 */
    int x3 = (int)(((((long long)x * x) >> 30) * x) >> 30);
    return 2 * x - x3 / 3;                       /* 2 sin x ~ 2 x - x^3 / 3 */
}
#define DR_F(hz) dr_freq((u32)((hz) * 16))

/* damping of a resonator ringing with time constant tau samples: f q = 2 / tau, q = 2^61 / (f tau) in
 * Q30. No 64-bit division on the target: f tau normalized to m 2^e (m in [2^30, 2^31)), 2^47 / m */
IN_LINE int dr_damp(int f, u32 tau)
{
    unsigned long long p = (unsigned long long)(u32)f * (tau ? tau : 1u);
    int e = 0;
    u32 r;
    if (!p)
        return 3 << 29;
    while (p >= (1u << 31)) {
        p >>= 1;
        e++;
    }
    while (p < (1u << 30)) {
        p <<= 1;
        e--;
    }
    r = 0xFFFFFFFFu / (u32)(p >> 15);       /* 2^47 / m */
    if (e >= 14)
        return (int)(r >> (e - 14));
    return r >= (3u << 29) >> (14 - e) ? 3 << 29 : (int)(r << (14 - e));
}

IN_LINE int dr_lp1(u32 hz) /* one-pole coefficient, Q14 */
{
    int w = (int)((hz * DR_2PI_FS) >> 10);   /* 2 pi fc / FS, Q14 */
    return w * 16384 / (16384 + w / 2);
}

/* Block-rate pitch setup may use XIP; the sample loops below stay in RAM.
 * Use a far call for this shared helper, outside every sample loop. */
IN_LINE u32 dr_pow2(int pitch)
{
    u32 (*volatile ratio)(int) = pow2_q16;
    return ratio(pitch);
}
IN_LINE u32 dr_exp(u32 base, int v, int oct) /* base * 2^(v / oct) */
{
    return (u32)(((unsigned long long)base * dr_pow2(v * 192 / oct)) >> 16);
}

IN_LINE int dr_tuned(int f, int tune) { return (int)(((long long)f * dr_pow2(tune)) >> 16); }

/* one Chamberlin state-variable step, band-pass out; f, q Q30, rounded (no DC creep) */
IN_LINE int dr_res(int *lp, int *bp, int f, int q, int x)
{
    int b = *bp, l = *lp + (int)(((long long)f * b + (1 << 29)) >> 30), h;
    h = x - l - (int)(((long long)q * b + (1 << 29)) >> 30);
    *lp = l;
    *bp = b + (int)(((long long)f * h + (1 << 29)) >> 30);
    return *bp;
}

/* trapezoidal SVF: band-pass (gain Q at fc) or high-pass; signals within +-2^16 */
IN_LINE int drf_bp(const drf_t *c, int x, int *s)
{
    int v3 = x - s[1], v1 = (c->a1 * s[0] + c->a2 * v3) >> 13, v2 = s[1] + ((c->a2 * s[0] + c->a3 * v3) >> 13);
    s[0] = 2 * v1 - s[0];
    s[1] = 2 * v2 - s[1];
    return v1;
}
IN_LINE int drf_hp(const drf_t *c, int x, int *s)
{
    int v3 = x - s[1], v1 = (c->a1 * s[0] + c->a2 * v3) >> 13, v2 = s[1] + ((c->a2 * s[0] + c->a3 * v3) >> 13);
    s[0] = 2 * v1 - s[0];
    s[1] = 2 * v2 - s[1];
    return x - ((c->k * v1) >> 13) - v2;
}
/* the fixed filters: g = tan(pi fc / FS), k = 1 / Q, a1 = 1 / (1 + g (g + k)), a2 = g a1, a3 = g a2; their
 * frequencies and Qs are in tools/gen_tables.py (DRF), which works the numbers out at FS */
static const drf_t DRF_SDN = {6206, 1231, 244, 11587};                        /* SD noise high-pass 2749 Hz, Q 0.71 */
static const drf_t DRF_CP = {7814, 636, 52, 4201};                          /* clap band-pass 1140 Hz, Q 1.95 */
static const drf_t DRF_MA = {4921, 1831, 681, 11587};                          /* maracas high-pass 5 kHz */
static const drf_t DRF_CB = {8055, 506, 32, 1707};                          /* cowbell band-pass 880 Hz, Q 4.8 */
static const drf_t DRF_M1 = {7149, 1788, 447, 2731};                          /* metal band-pass 1: 3440 Hz, Q 3 */
static const drf_t DRF_M2 = {5360, 2969, 1644, 3277};                          /* metal band-pass 2: 7100 Hz, Q 2.5 */
static const drf_t DRF_CYA = {6050, 1313, 285, 11587};                        /* cymbal band 1 high-pass 3 kHz */
static const drf_t DRF_CYB = {3110, 2886, 2677, 6827};                        /* cymbal band 2 high-pass 10.5 kHz, Q 1.2 */
static const drf_t DRF_HAT = {4449, 2423, 1320, 8192};                        /* hi-hat high-pass 7 kHz, Q 1 */
static const drf_t DRF_RS = {7558, 431, 25, 11587};                          /* rim shot high-pass 800 Hz */

IN_LINE int dr_blk(u32 tau) /* exp(-CTL / tau), Q16 */
{
    u32 x, x2;
    if (tau < 2u * CTL)
        tau = 2u * CTL;
    x = ((u32)CTL << 16) / tau;             /* <= 0.5 */
    x2 = (x * x) >> 16;
    return (int)(65536u - x + (x2 >> 1) - ((x2 * x) >> 16) / 6u);
}
static void dre_hit(dre_t *e, int level, u32 tau)   /* charged to level (Q24) unless above */
{
    if (level > e->e)
        e->e = level;
    e->k = dr_blk(tau);
}
IN_LINE int dre_next(dre_t *e, int *e0) /* start and step */
{
    int a = e->e;
    e->e = (int)(((long long)a * e->k) >> 16);
    *e0 = a;
    return e->e - a;
}
#define DRE_AT(e0, de, i) (((e0) + (((de) * (int)(i)) >> CTL_LOG2)) >> 9)   /* Q15 */
#define DRE_LOW (1 << 11)                        /* an envelope below -78 dB: done */
#define DR_QUIET 8                               /* a block peak below -72 dB (after the hit): done */
#define DR_LIFE DR_MS(6000)                      /* and no hit longer than this (rounding limit cycles) */

/* the trigger pulse (1 ms at the trigger level) through the BD's pulse shaper: a low shelf passes
 * the edges and 0.044 of the level; D53 keeps the falling edge above a diode drop (0.71 V) */
IN_LINE int dr_pulse(dr8_t *d)
{
    int p = d->t < DR_P1 ? d->v : 0, s;
    d->px += ((p - d->px) * (int)DR_STEP44(6650)) >> 15;   /* 0.1 ms */
    s = p - d->px + ((p * 1442) >> 15);
    if (s < 0)                                   /* -> -0.71 V (727 = 0.71 V / 16) */
        s = s * 727 / (727 - (s >> 4));
    return s;
}

IN_LINE u32 dr8_tau(const dr8_t *d,u32 tau)
{return d->decay?(u32)(((unsigned long long)tau*(u32)dr_pow2(d->decay*192/24))>>16):tau;}
static drf_t dr8_filter(const drf_t *base,int pitch)
{
    if(!pitch)return *base;
    float g=(float)base->a2/(float)base->a1;
    g=fm_clampf(g*fm_exp2f((float)pitch/192.0f),0.001f,8.0f);
    float k=(float)base->k/8192.0f,a1=1.0f/(1.0f+g*(g+k));
    drf_t c={(short)(a1*8192.0f),(short)(g*a1*8192.0f),(short)(g*g*a1*8192.0f),base->k};return c;
}

IN_LINE void dr_off(dr8_t *d) /* silent: the circuit back to rest (the oscillators and the
                                                  * noise run on) */
{
    __typeof__(&memset) volatile clear = memset;
    clear(d, 0, (u32)((u8 *)d->ph - (u8 *)d));
    d->on = d->choke = 0;
}

/* ---------------------------------------------------- bridged-T voices --- */
#define DR_BD_G 6570                             /* output gains (Q16) */
#define DR_SIGH0 4000                            /* the sigh: above this swing the network rings higher, */
#define DR_SIGHS 1                               /* by (swing - DR_SIGH0) >> DR_SIGHS (Q15) */
#define DR_LEAK 7                                /* the shaped pulse past the network (the click) >> */

static ST_LOOP void dr_bd(dr8_t *d, const short *p, int *acc, u32 n, dr_scratch_t *scratch)
{
    int f0, q, g, c, tune = (p[P_E1] - 64) * 3 + d->pitch, pk = 0, round = p[P_E6] > 0;
    u32 i;
    if(!d->cache_valid || d->cache_tune!=tune || d->cache_decay!=p[P_E3] || d->cache_tone!=p[P_E2]){
        d->cache_tune=tune;d->cache_decay=p[P_E3];d->cache_tone=p[P_E2];d->cache_valid=1;
        d->cache_f=dr_tuned(DR_F(49.4),tune);
        d->cache_q=dr_damp(d->cache_f,DR_TAU(dr_exp(300u,p[P_E3]-64,24)));
        d->cache_g=(int)(((long long)DR_BD_G*dr_pow2(-tune))>>16);
        d->cache_c=dr_lp1(dr_exp(1000u,p[P_E2]-64,21));
    }
    f0=d->cache_f;q=d->cache_q;g=d->cache_g;c=d->cache_c;                       /* TONE: 120 Hz .. 8 kHz, 1 kHz */
    for (i = 0; i < n; i++) {
        int x = 0, m, y;
        if (d->t < DR_PEND) {
            x = dr_pulse(d) * 16;                /* 1 V = 2^18 in the network */
            if (d->t < DR_P1 && !round)
                d->s[0] = 32767;
        }
        d->s[0] -= DR_SHR44(d->s[0], 6) + (d->s[0] > 0);   /* attack envelope: ~5 ms after the pulse */
        m = (d->s[0] * 53412) >> 15;             /* the attack: x 2.63, 130 Hz */
        if (d->s[3] > DR_SIGH0)
            m += (d->s[3] - DR_SIGH0) >> DR_SIGHS;
        y = dr_res(&d->lp, &d->bp, f0 + (int)(((long long)f0 * m) >> 15), q, x);
        y = dr_clamp((int)(((long long)y * g) >> 16), -65535, 65535);
        d->s[3] = y;
        y += x >> DR_LEAK;
        d->s[1] += ((y - d->s[1]) * c) >> 14;    /* TONE */
        d->s[2] += DR_SHR44(d->s[1] * 256 - d->s[2], 10);   /* output high-pass 6.8 Hz, Q8 */
        y = d->s[1] - (d->s[2] >> 8);
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_PEND && pk < DR_QUIET)
        dr_off(d);
}

#define DR_SD_G 1950                             /* tone */
#define DR_SD_N 18000                            /* noise at SNAP 64, Q15 */
static ST_LOOP void dr_sd(dr8_t *d, const short *p, int *acc, u32 n, dr_scratch_t *scratch)
{
    int m = p[P_E2] * 256, sn = p[P_E4] * DR_SD_N / 64;              /* TONE: 173 -> 336 Hz; SNAP */
    int gl = (int)(((long long)DR_SD_G * 2 * (32768 - m)) >> 15), gh = (int)(((long long)DR_SD_G * m) >> 15);
    int e0, de = dre_next(&d->e[0], &e0), pk = 0;
    u32 i;
    for (i = 0; i < n; i++) {
        int x = 0, y, a, b, w;
        if (d->t < DR_PEND)
            x = dr_pulse(d) * 16;
        a = dr_res(&d->lp, &d->bp, d->f, d->q, x);
        b = dr_res(&d->lp2, &d->bp2, d->f2, d->q2, x);
        y = (int)(((long long)a * gl + (long long)b * gh) >> 16);
        w = (DRE_AT(e0, de, i) * sn) >> 15;
        y += (drf_hp(&DRF_SDN, scratch->nz[i], d->s) * w) >> 15;
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_PEND && pk < DR_QUIET && d->e[0].e < DRE_LOW)
        dr_off(d);
}

/* toms and congas: Hz, the -40 dB time (ms), noise */
static const struct { u16 hz, ms; u8 nz, g; } DR_TOM[6] = {   /* g: level / 256 */
    {90, 200, 1, 255}, {135, 130, 1, 255}, {185, 100, 1, 255}, {185, 180, 0, 205}, {280, 100, 0, 205}, {400, 80, 0, 205},
};
#define DR_TOM_G 5700                            /* at 100 Hz (Q16; congas 0.8 of it), the same level at any pitch */
#define DR_TOM_N 2400                            /* toms' noise, Q15 */
#define DR_TOM_DROP 3932                         /* pitch at the hit: + 12 %, falling with the level */
static ST_LOOP void dr_tom(dr8_t *d, const short *p, int *acc, u32 n, dr_scratch_t *scratch)
{
    u32 k = (u32)(d->ins - DR_LT), i;
    int tune = (p[P_E1] - 64) * 3 + d->pitch, f0, f, q, g, e0, n0, dn, pk = 0;
    if(!d->cache_valid || d->cache_tune!=tune || d->cache_decay!=d->decay){
        d->cache_tune=tune;d->cache_decay=d->decay;d->cache_valid=1;
        d->cache_f=dr_tuned(DR_F(DR_TOM[k].hz),tune);
        d->cache_q=dr_damp(d->cache_f,dr8_tau(d,DR_TAU(DR_TOM[k].ms)));
        d->cache_g=(int)(((DR_TOM_G*DR_TOM[k].g>>8)*100/DR_TOM[k].hz*dr_pow2(-tune))>>16);
    }
    f0=d->cache_f;q=d->cache_q;g=d->cache_g;
    dre_next(&d->e[0], &e0);                     /* the pitch follows the level (the diodes starve it) */
    f = f0 + (int)(((long long)f0 * ((e0 >> 9) * DR_TOM_DROP >> 15)) >> 15);
    dn = dre_next(&d->e[1], &n0);
    for (i = 0; i < n; i++) {
        int x = 0, y;
        if (d->t < DR_PEND)
            x = dr_pulse(d) * 16;
        y = (int)(((long long)dr_res(&d->lp, &d->bp, f, q, x) * g) >> 16);
        if (DR_TOM[k].nz) {
            d->s[0] += ((scratch->nz[i] - d->s[0]) * (int)DR_STEP44(2700)) >> 14;   /* ~1 kHz low-pass */
            y += (d->s[0] * ((DRE_AT(n0, dn, i) * DR_TOM_N) >> 15)) >> 15;
        } else {
            y += x >> (DR_LEAK + 2);             /* the congas' click */
        }
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_PEND && pk < DR_QUIET)
        dr_off(d);
}

#define DR_RS_G 5000
#define DR_RS_V 24                               /* into the swing VCA (Q4) */
#define DR_RS_O 15200                            /* out, Q15 */
static ST_LOOP void dr_rs(dr8_t *d, int *acc, u32 n, dr_scratch_t *scratch)
{
    int e0, de = dre_next(&d->e[0], &e0), pk = 0;
    u32 i;
    for (i = 0; i < n; i++) {
        int x = 0, y;
        if (d->t < DR_PEND)
            x = dr_pulse(d) * 16;
        y = dr_res(&d->lp, &d->bp, d->f, d->q, x) + (dr_res(&d->lp2, &d->bp2, d->f2, d->q2, x) >> 1);
        y = dr_softclip(dr_clamp((int)(((long long)y * DR_RS_G) >> 16) * DR_RS_V >> 4, -200000, 200000));
        y = (drf_hp(&DRF_RS, (y * DRE_AT(e0, de, i)) >> 15, d->s) * DR_RS_O) >> 15;
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_PEND && d->e[0].e < DRE_LOW)
        dr_off(d);
}

#define DR_CL_G 414
static ST_LOOP void dr_cl(dr8_t *d, int *acc, u32 n, dr_scratch_t *scratch)
{
    int pk = 0;
    u32 i;
    for (i = 0; i < n; i++) {
        int x = 0, y;
        if (d->t < DR_PEND)
            x = dr_pulse(d) * 16;
        y = (int)(((long long)dr_res(&d->lp, &d->bp, d->f, d->q, x) * DR_CL_G) >> 16);
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_PEND && pk < DR_QUIET)
        dr_off(d);
}

/* -------------------------------------------------------- noise voices --- */
#define DR_CP_GAP (FS / 100u)                    /* the sawtooth: a burst every 10 ms, */
#define DR_CP_N 3u                               /* this many fast ones, then a slower last one */
#define DR_CP_REV 9000                           /* the reverb envelope, Q15 */
#define DR_CP_G 10445                            /* out, Q12 */
static ST_LOOP void dr_cp(dr8_t *d, int *acc, u32 n, dr_scratch_t *scratch)
{
    int e0, de = dre_next(&d->e[0], &e0), pk = 0;
    const drf_t filter={(short)d->f,(short)d->f2,(short)d->q,DRF_CP.k};
    u32 i;
    for (i = 0; i < n; i++) {
        int y, w;
        if (d->t <= DR_CP_N * DR_CP_GAP && d->t == (u32)d->s[3]) {   /* the next burst */
            d->s[2] = (d->v * 151) >> 10;         /* Q15 of the trigger level (13.5 V -> 1.0) */
            d->s[3] += (int)DR_CP_GAP;
        }
        d->s[2] -= DR_SHR44_OR(d->s[2], d->t < DR_CP_N * DR_CP_GAP, 7, 8) + (d->s[2] > 0);   /* 2.9 ms, the last 5.8 ms */
        w = d->s[2] + ((DRE_AT(e0, de, i) * DR_CP_REV) >> 15);
        y = (((drf_bp(&filter, scratch->nz[i], d->s) * w) >> 15) * DR_CP_G) >> 12;
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_CP_N * DR_CP_GAP && d->s[2] < 8 && d->e[0].e < DRE_LOW)
        dr_off(d);
}

#define DR_MA_RISE DR_LEN44(662u)                /* 15 ms */
#define DR_MA_G 23900                            /* out, Q15 */
static ST_LOOP void dr_ma(dr8_t *d, int *acc, u32 n, dr_scratch_t *scratch)
{
    int step = ((d->v * 151) >> 10) / (int)DR_MA_RISE, pk = 0;
    u32 i;
    for (i = 0; i < n; i++) {
        int y;
        if (d->t < DR_MA_RISE)
            d->s[2] += step;
        else
            d->s[2] -= DR_SHR44(d->s[2], 7) + (d->s[2] > 0);   /* 2.9 ms */
        y = (((drf_hp(&DRF_MA, scratch->nz[i], d->s) * d->s[2]) >> 15) * DR_MA_G) >> 15;
        acc[i] += y;
        if (y > pk || -y > pk)
            pk = y < 0 ? -y : y;
        d->t++;
    }
    if (d->t > DR_MA_RISE && d->s[2] < 8)
        dr_off(d);
}

/* -------------------------------------------------------- metal voices --- */
#define DR_DUTY 2060725309u                      /* 47.98 % (the HD14584 at 5 V) */
static const u32 DR_OSC[6] = {              /* phase increments: 205.3, 369.6, 304.4, 522.7, */
    DR_STEP44(19994485u), DR_STEP44(35995916u), DR_STEP44(29645987u),   /* 800 (#5), 540 Hz (#6) */
    DR_STEP44(50906562u), DR_STEP44(77913239u), DR_STEP44(52591436u),
};

/* Block setup stays outside the six-oscillator sample loop. */
static __attribute__((noinline)) void dr_metal_tune(const dr8_t *d,dr_scratch_t *scratch)
{
    u32 ratio=(u32)pow2_q16(d->pitch);
    for(u32 k=0;k<6;k++)scratch->inc[k]=d->pitch?(u32)(((unsigned long long)DR_OSC[k]*ratio)>>16):DR_OSC[k];
}
#define DR_MV 6                                  /* the swing VCAs' input gain (x) */
/* the oscillators and what the lane's voice takes from them: the cowbell's two, band 1 (3.44 kHz, the cymbal)
 * and band 2 (7.1 kHz, cymbal and hats) through the clipping of its swing VCAs */
static ST_LOOP void dr_metal(dr8_t *d, u32 n,dr_scratch_t *scratch)
{
    u32 i, k, ph[6];
    for (k = 0; k < 6u; k++)
        ph[k] = d->ph[k];
    for (i = 0; i < n; i++) {                    /* the six; their sum in dr_m1 */
        int sum = 0;
        for (k = 0; k < 6u; k++) {
            ph[k] += scratch->inc[k];
            sum += ph[k] < DR_DUTY ? 2048 : -2048;
        }
        scratch->cbx[i] = (ph[4] < DR_DUTY ? 8192 : -8192) + (ph[5] < DR_DUTY ? 8192 : -8192);
        scratch->m1[i] = sum;
    }
    for (k = 0; k < 6u; k++)
        d->ph[k] = ph[k];
    if ((DR_BANDS >> d->ins) & 1u)
        for (i = 0; i < n; i++)
            scratch->m2[i] = dr_softclip(dr_clamp(drf_bp(&DRF_M2, scratch->m1[i], d->m2) * DR_MV, -200000, 200000));
    if (d->ins == DR_CY)
        for (i = 0; i < n; i++)
            scratch->m1[i] = drf_bp(&DRF_M1, scratch->m1[i], d->m1);
}

#define DR_CB_G 26000
#define DR_CB_FAST 24576                         /* the two envelopes: 50 ms and 500 ms, Q15 */
static ST_LOOP void dr_cb(dr8_t *d, int *acc, u32 n, dr_scratch_t *scratch)
{
    int e0, de = dre_next(&d->e[0], &e0), t0, dt = dre_next(&d->e[1], &t0);
    u32 i;
    for (i = 0; i < n; i++) {
        int y = dr_softclip(dr_clamp(drf_bp(&DRF_CB, scratch->cbx[i], d->x), -200000, 200000));
        int w = ((DRE_AT(e0, de, i) * DR_CB_FAST) >> 15) + ((DRE_AT(t0, dt, i) * (32767 - DR_CB_FAST)) >> 15);
        acc[i] += (((y * w) >> 15) * DR_CB_G) >> 15;
    }
    d->t += n;
    if (d->e[0].e < DRE_LOW && d->e[1].e < DRE_LOW)
        dr_off(d);
}

#define DR_CY_G 50000
static ST_LOOP void dr_cy(dr8_t *d, const short *p, int *acc, u32 n, dr_scratch_t *scratch)
{
    int a0, da, b0, db;
    int *s = d->x;
    u32 i;
    d->e[0].k = dr_blk(DR_TAU(dr_exp(650u, p[P_E3] - 64, 50)));   /* DECY: 270 ms .. 1.5 s, 650 ms */
    da = dre_next(&d->e[0], &a0);
    db = dre_next(&d->e[1], &b0);
    for (i = 0; i < n; i++) {
        int a = dr_softclip(dr_clamp(scratch->m1[i] * DR_MV, -200000, 200000));
        int b = scratch->m2[i], y;
        a = drf_hp(&DRF_CYA, (a * DRE_AT(a0, da, i)) >> 15, s);
        b = drf_hp(&DRF_CYB, (b * DRE_AT(b0, db, i)) >> 15, s + 2);
        y = (a * 5 + b * 4) >> 3;
        acc[i] += ((y - s[4]) * DR_CY_G) >> 15;  /* the level buffer: + 6 dB / octave */
        s[4] = y;
    }
    d->t += n;
    if (d->e[0].e < DRE_LOW && d->e[1].e < DRE_LOW)
        dr_off(d);
}

#define DR_HAT_G 27000
static ST_LOOP void dr_hat(dr8_t *d, const short *p, int *acc, u32 n, dr_scratch_t *scratch)   /* open or closed: band 2, a VCA, a high-pass */
{
    int e0, de;
    u32 i;
    if (d->ins == DR_OH)                          /* DECY: 76 .. 690 ms, 230 ms; a closed hat's choke */
        d->e[0].k = d->choke ? dr_blk(64u) : dr_blk(DR_TAU(dr_exp(230u, p[P_E3] - 64, 40)));
    de = dre_next(&d->e[0], &e0);
    for (i = 0; i < n; i++) {
        int y = (scratch->m2[i] * (DRE_AT(e0, de, i) >> 1)) >> 14;
        acc[i] += (drf_hp(&DRF_HAT, y, d->x) * DR_HAT_G) >> 15;
    }
    d->t += n;
    if (d->e[0].e < DRE_LOW)
        dr_off(d);
}

/* ---------------------------------------------------------- the hits --- */
/* lane d struck: instrument ins at velocity vel (its trigger level), TUNE for the voices tuned at the hit. Another
 * instrument than the one ringing starts from rest */
static void dr8_hit(dr8_t *d, u32 ins, u32 vel, const short *p)
{
    int tune = (p[P_E1] - 64) * 3 + d->pitch, lv;
    if (!d->nst)
        d->nst = 0x2F6E2B1 + (int)((ins * 0x9E3779B9u) & 0x0FFFFFFFu);
    if (d->ins != ins)
        dr_off(d);
    lv = DR_LVL(vel);
    d->cache_valid=0;
    d->ins = (u8)ins;
    d->t = 0;
    d->v = (int)vel * 1742;                  /* 13.5 V at 127 */
    switch (ins) {
    case DR_SD:
        d->f = dr_tuned(DR_F(173.3), tune);
        d->q = dr_damp(d->f, dr8_tau(d,DR_MS(18)));         /* Q 10 */
        d->f2 = dr_tuned(DR_F(336.0), tune);
        d->q2 = dr_damp(d->f2, dr8_tau(d,DR_MS(9)));        /* Q 9.9 */
        dre_hit(&d->e[0], lv, dr8_tau(d,DR_MS(45)));
        break;
    case DR_LT: case DR_MT: case DR_HT: case DR_LC: case DR_MC: case DR_HC: {
        u32 tau = dr8_tau(d,DR_TAU(DR_TOM[ins - DR_LT].ms));
        dre_hit(&d->e[0], lv, tau);
        dre_hit(&d->e[1], lv, tau * 7u / 10u);
        break;
    }
    case DR_RS:
        d->f = dr_tuned(DR_F(455), tune);
        d->q = dr_damp(d->f, dr8_tau(d,DR_MS(12)));
        d->f2 = dr_tuned(DR_F(1667), tune);
        d->q2 = dr_damp(d->f2, dr8_tau(d,DR_MS(6)));
        dre_hit(&d->e[0], lv, dr8_tau(d,DR_TAU(12)));
        break;
    case DR_CL:
        d->f = dr_tuned(DR_F(2500), tune);
        d->q = dr_damp(d->f, dr8_tau(d,DR_MS(9)));
        break;
    case DR_CP: {
        drf_t filter=dr8_filter(&DRF_CP,d->pitch);d->f=filter.a1;d->f2=filter.a2;d->q=filter.a3;
        d->s[2] = 0;
        d->s[3] = 0;                              /* the first burst now */
        dre_hit(&d->e[0], lv, dr8_tau(d,DR_MS(25)));
        break;
    }
    case DR_MA:
        d->s[2] = 0;
        break;
    case DR_CB:
        dre_hit(&d->e[0], lv, dr8_tau(d,DR_TAU(50)));
        dre_hit(&d->e[1], lv, dr8_tau(d,DR_TAU(500)));
        break;
    case DR_CY:
        dre_hit(&d->e[0], lv, 64u);              /* (dr_cy: DECY) */
        dre_hit(&d->e[1], lv, dr8_tau(d,DR_MS(40)));
        break;
    case DR_OH:
        d->choke = 0;
        dre_hit(&d->e[0], lv, 64u);              /* (dr_hat: DECY) */
        break;
    case DR_CH:
        dre_hit(&d->e[0], lv * 3 / 2, dr8_tau(d,DR_TAU(50)));   /* (its level knob above the open hat's) */
        break;
    }
    d->on = 1;
}

/* the lane's block into y (n <= CTL): its circuit, the knobs of the part (p) as they are now, at DRUM's level */
static __attribute__((noinline)) void dr8_run_into(dr8_t *d, const short *p, int *y, u32 n,dr_scratch_t *scratch)
{
    u32 i;
    for (i = 0; i < n; i++)
        y[i] = 0;
    if (!d->on)
        return;
    if ((DR_NOISY >> d->ins) & 1u)
        for (i = 0; i < n; i++)
            scratch->nz[i] = (int)(noise32(&d->nst) >> 17) - 16384;
    if ((DR_METAL >> d->ins) & 1u) {
        dr_metal_tune(d,scratch);
        void (*volatile metal)(dr8_t *, u32,dr_scratch_t *) = dr_metal;
        metal(d,n,scratch);
    }
    /* Both signatures cross the XIP/RAM distance through a register call. */
#define DR8_KNOBS(fn) do { void (*volatile run)(dr8_t *,const short *,int *,u32,dr_scratch_t *) = fn; run(d,p,y,n,scratch); } while (0)
#define DR8_HIT(fn) do { void (*volatile run)(dr8_t *,int *,u32,dr_scratch_t *) = fn; run(d,y,n,scratch); } while (0)
    switch (d->ins) {
    case DR_BD: DR8_KNOBS(dr_bd); break;
    case DR_SD: DR8_KNOBS(dr_sd); break;
    case DR_RS: DR8_HIT(dr_rs); break;
    case DR_CL: DR8_HIT(dr_cl); break;
    case DR_CP: DR8_HIT(dr_cp); break;
    case DR_MA: DR8_HIT(dr_ma); break;
    case DR_CB: DR8_HIT(dr_cb); break;
    case DR_CY: DR8_KNOBS(dr_cy); break;
    case DR_OH: case DR_CH: DR8_KNOBS(dr_hat); break;
    default: DR8_KNOBS(dr_tom); break;
    }
#undef DR8_KNOBS
#undef DR8_HIT
    for (i = 0; i < n; i++)
        y[i] = (y[i] * DR8_OUT) >> 12;
    if (d->t > DR_LIFE)
        dr_off(d);
}

