/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/kits.py from Tessera's firmware/src/x0x/ (at e5bd1109): change it there. Tessera has it from Charles Vestal's 9W9 (fm1-x0x), which grew out of ER-99 by Matthew
 * Cieplak; all GPL-3.0. The hats and the cymbal are Tessera's own (Melodee's): made here, not the recordings of the real one. */
static void *volatile far_at;
#define FAR_(f) (far_at = (void *)(f), (__typeof__(&(f)))far_at)
static const float D9_TANH[514] ST_TABLE = {
    0.00000000f, 0.01562373f, 0.03123983f, 0.04684070f, 0.06241875f, 0.07796644f, 0.09347630f, 0.10894093f, 0.12435300f, 0.13970530f, 0.15499073f, 0.17020231f,
    0.18533320f, 0.20037672f, 0.21532634f, 0.23017571f, 0.24491866f, 0.25954921f, 0.27406159f, 0.28845021f, 0.30270973f, 0.31683500f, 0.33082112f, 0.34466340f,
    0.35835740f, 0.37189891f, 0.38528397f, 0.39850884f, 0.41157006f, 0.42446437f, 0.43718879f, 0.44974055f, 0.46211716f, 0.47431633f, 0.48633602f, 0.49817443f,
    0.50982997f, 0.52130131f, 0.53258729f, 0.54368700f, 0.55459972f, 0.56532496f, 0.57586239f, 0.58621190f, 0.59637356f, 0.60634759f, 0.61613443f, 0.62573464f,
    0.63514895f, 0.64437826f, 0.65342359f, 0.66228610f, 0.67096707f, 0.67946794f, 0.68779021f, 0.69593552f, 0.70390560f, 0.71170229f, 0.71932750f, 0.72678322f,
    0.73407152f, 0.74119454f, 0.74815447f, 0.75495357f, 0.76159416f, 0.76807856f, 0.77440919f, 0.78058845f, 0.78661881f, 0.79250275f, 0.79824275f, 0.80384135f,
    0.80930107f, 0.81462444f, 0.81981401f, 0.82487232f, 0.82980191f, 0.83460531f, 0.83928506f, 0.84384367f, 0.84828364f, 0.85260746f, 0.85681760f, 0.86091651f,
    0.86490662f, 0.86879033f, 0.87257001f, 0.87624803f, 0.87982670f, 0.88330832f, 0.88669515f, 0.88998942f, 0.89319334f, 0.89630907f, 0.89933873f, 0.90228444f,
    0.90514825f, 0.90793220f, 0.91063826f, 0.91326840f, 0.91582454f, 0.91830857f, 0.92072232f, 0.92306762f, 0.92534623f, 0.92755989f, 0.92971031f, 0.93179915f,
    0.93382804f, 0.93579859f, 0.93771234f, 0.93957083f, 0.94137554f, 0.94312793f, 0.94482944f, 0.94648143f, 0.94808529f, 0.94964232f, 0.95115382f, 0.95262106f,
    0.95404526f, 0.95542763f, 0.95676933f, 0.95807152f, 0.95933529f, 0.96056174f, 0.96175193f, 0.96290687f, 0.96402758f, 0.96511503f, 0.96617017f, 0.96719393f,
    0.96818722f, 0.96915090f, 0.97008583f, 0.97099284f, 0.97187275f, 0.97272633f, 0.97355436f, 0.97435757f, 0.97513670f, 0.97589244f, 0.97662548f, 0.97733649f,
    0.97802611f, 0.97869498f, 0.97934369f, 0.97997286f, 0.98058305f, 0.98117482f, 0.98174873f, 0.98230529f, 0.98284503f, 0.98336844f, 0.98387602f, 0.98436822f,
    0.98484552f, 0.98530835f, 0.98575714f, 0.98619232f, 0.98661430f, 0.98702346f, 0.98742020f, 0.98780488f, 0.98817786f, 0.98853951f, 0.98889015f, 0.98923012f,
    0.98955975f, 0.98987934f, 0.99018919f, 0.99048960f, 0.99078086f, 0.99106323f, 0.99133700f, 0.99160241f, 0.99185972f, 0.99210919f, 0.99235103f, 0.99258549f,
    0.99281279f, 0.99303315f, 0.99324678f, 0.99345387f, 0.99365463f, 0.99384926f, 0.99403793f, 0.99422084f, 0.99439815f, 0.99457003f, 0.99473665f, 0.99489818f,
    0.99505475f, 0.99520654f, 0.99535367f, 0.99549631f, 0.99563457f, 0.99576859f, 0.99589851f, 0.99602445f, 0.99614653f, 0.99626487f, 0.99637958f, 0.99649077f,
    0.99659856f, 0.99670303f, 0.99680431f, 0.99690248f, 0.99699764f, 0.99708987f, 0.99717928f, 0.99726595f, 0.99734996f, 0.99743138f, 0.99751031f, 0.99758682f,
    0.99766098f, 0.99773286f, 0.99780254f, 0.99787007f, 0.99793554f, 0.99799899f, 0.99806050f, 0.99812011f, 0.99817790f, 0.99823391f, 0.99828820f, 0.99834082f,
    0.99839183f, 0.99844127f, 0.99848919f, 0.99853564f, 0.99858066f, 0.99862430f, 0.99866660f, 0.99870759f, 0.99874733f, 0.99878585f, 0.99882318f, 0.99885937f,
    0.99889444f, 0.99892844f, 0.99896139f, 0.99899333f, 0.99902429f, 0.99905429f, 0.99908337f, 0.99911156f, 0.99913889f, 0.99916537f, 0.99919104f, 0.99921592f,
    0.99924003f, 0.99926340f, 0.99928606f, 0.99930802f, 0.99932930f, 0.99934993f, 0.99936992f, 0.99938930f, 0.99940809f, 0.99942629f, 0.99944394f, 0.99946104f,
    0.99947762f, 0.99949369f, 0.99950926f, 0.99952436f, 0.99953899f, 0.99955317f, 0.99956691f, 0.99958023f, 0.99959315f, 0.99960566f, 0.99961779f, 0.99962955f,
    0.99964094f, 0.99965199f, 0.99966269f, 0.99967307f, 0.99968313f, 0.99969288f, 0.99970232f, 0.99971148f, 0.99972036f, 0.99972896f, 0.99973730f, 0.99974538f,
    0.99975321f, 0.99976080f, 0.99976816f, 0.99977529f, 0.99978221f, 0.99978891f, 0.99979540f, 0.99980169f, 0.99980780f, 0.99981371f, 0.99981944f, 0.99982499f,
    0.99983038f, 0.99983560f, 0.99984065f, 0.99984556f, 0.99985031f, 0.99985491f, 0.99985938f, 0.99986370f, 0.99986790f, 0.99987196f, 0.99987590f, 0.99987972f,
    0.99988342f, 0.99988700f, 0.99989048f, 0.99989385f, 0.99989712f, 0.99990028f, 0.99990335f, 0.99990632f, 0.99990920f, 0.99991200f, 0.99991471f, 0.99991733f,
    0.99991987f, 0.99992234f, 0.99992473f, 0.99992704f, 0.99992929f, 0.99993146f, 0.99993357f, 0.99993562f, 0.99993760f, 0.99993952f, 0.99994138f, 0.99994318f,
    0.99994493f, 0.99994662f, 0.99994827f, 0.99994986f, 0.99995140f, 0.99995289f, 0.99995434f, 0.99995575f, 0.99995711f, 0.99995843f, 0.99995971f, 0.99996095f,
    0.99996215f, 0.99996331f, 0.99996444f, 0.99996554f, 0.99996660f, 0.99996762f, 0.99996862f, 0.99996959f, 0.99997052f, 0.99997143f, 0.99997231f, 0.99997316f,
    0.99997399f, 0.99997479f, 0.99997556f, 0.99997631f, 0.99997704f, 0.99997775f, 0.99997843f, 0.99997910f, 0.99997974f, 0.99998036f, 0.99998097f, 0.99998155f,
    0.99998212f, 0.99998267f, 0.99998320f, 0.99998372f, 0.99998422f, 0.99998471f, 0.99998518f, 0.99998563f, 0.99998608f, 0.99998650f, 0.99998692f, 0.99998732f,
    0.99998771f, 0.99998809f, 0.99998846f, 0.99998881f, 0.99998916f, 0.99998949f, 0.99998981f, 0.99999013f, 0.99999043f, 0.99999072f, 0.99999101f, 0.99999129f,
    0.99999155f, 0.99999181f, 0.99999207f, 0.99999231f, 0.99999255f, 0.99999278f, 0.99999300f, 0.99999321f, 0.99999342f, 0.99999362f, 0.99999382f, 0.99999401f,
    0.99999420f, 0.99999437f, 0.99999455f, 0.99999471f, 0.99999488f, 0.99999504f, 0.99999519f, 0.99999534f, 0.99999548f, 0.99999562f, 0.99999575f, 0.99999588f,
    0.99999601f, 0.99999613f, 0.99999625f, 0.99999637f, 0.99999648f, 0.99999659f, 0.99999669f, 0.99999679f, 0.99999689f, 0.99999699f, 0.99999708f, 0.99999717f,
    0.99999726f, 0.99999734f, 0.99999742f, 0.99999750f, 0.99999758f, 0.99999765f, 0.99999773f, 0.99999780f, 0.99999786f, 0.99999793f, 0.99999799f, 0.99999806f,
    0.99999812f, 0.99999817f, 0.99999823f, 0.99999828f, 0.99999834f, 0.99999839f, 0.99999844f, 0.99999849f, 0.99999853f, 0.99999858f, 0.99999862f, 0.99999866f,
    0.99999870f, 0.99999874f, 0.99999878f, 0.99999882f, 0.99999886f, 0.99999889f, 0.99999893f, 0.99999896f, 0.99999899f, 0.99999902f, 0.99999905f, 0.99999908f,
    0.99999911f, 0.99999914f, 0.99999916f, 0.99999919f, 0.99999921f, 0.99999924f, 0.99999926f, 0.99999928f, 0.99999931f, 0.99999933f, 0.99999935f, 0.99999937f,
    0.99999939f, 0.99999941f, 0.99999943f, 0.99999944f, 0.99999946f, 0.99999948f, 0.99999949f, 0.99999951f, 0.99999952f, 0.99999954f, 0.99999955f, 0.99999957f,
    0.99999958f, 0.99999959f, 0.99999960f, 0.99999962f, 0.99999963f, 0.99999964f, 0.99999965f, 0.99999966f, 0.99999967f, 0.99999968f, 0.99999969f, 0.99999970f,
    0.99999971f, 0.99999972f, 0.99999973f, 0.99999974f, 0.99999974f, 0.99999975f, 0.99999976f, 0.99999977f, 0.99999977f, 0.99999978f,
};

#define D9_SR ((float)FS)
#define D9_MS (0.001f * D9_SR)                 /* samples per ms, as 9W9's `ms` */
#define D9_MIN_EXP 1.0e-9f
#define D9_PHASE_PER_HZ ((float)(4294967296.0 / FS))   /* 2^32 / FS: 97391.548752834467 at 44.1 kHz */

/* ---- exp(x) to about an ulp for |x| < 0.35 (envelope and detector rates) ---- */
IN_LINE float d9_exp_small(float x)
{
    if (x < -0.35f || x > 0.35f)
        return fm_expf(x);
    float p = 1.0f + x * (1.0f / 8.0f);
    p = 1.0f + x * (1.0f / 7.0f) * p;
    p = 1.0f + x * (1.0f / 6.0f) * p;
    p = 1.0f + x * (1.0f / 5.0f) * p;
    p = 1.0f + x * (1.0f / 4.0f) * p;
    p = 1.0f + x * (1.0f / 3.0f) * p;
    p = 1.0f + x * 0.5f * p;
    return 1.0f + x * p;
}

/* ceil for 0 <= x < 2^31 */
IN_LINE int d9_ceil(float x)
{
    int i = (int)x;
    return (float)i < x ? i + 1 : i;
}

/* ===================================================================== */
/* Envelope: Web Audio AudioParam with setValueAtTime and                 */
/* exponentialRampToValueAtTime (the only two automation calls 9W9 makes) */
/* ===================================================================== */
typedef struct {
    float v;        /* value the next tick returns           */
    float cur;      /* value the last tick returned (9W9's p->value; a new
                       ramp starts from it)                  */
    float r;        /* per-sample ratio while ramping        */
    float v0, v1;   /* ramp start / end                      */
    float l2r;      /* log2(v1 / v0)                         */
    float t1;       /* ramp length in samples (9W9's t1)     */
    int k;      /* ramp length in ticks before v1        */
    int left;   /* ticks of ramp left (0 = constant)     */
} d9_env_t;

IN_LINE void d9_env_set(d9_env_t *e, float v)
{
    e->v = v;
    e->cur = v;
    e->v1 = v;
    e->left = 0;
}

/* exponentialRampToValueAtTime(v1, now + t1 samples). Tick k (k = 0 the first
 * tick after this call) returns v0 * (v1/v0)^(k/t1) while k + 1 < t1, then v1.
 * Out of line: it runs a few times per note, never per sample. */
static __attribute__((noinline)) void d9_env_exp(d9_env_t *e, float v1, float t1)
{
    float v0 = e->cur < D9_MIN_EXP ? D9_MIN_EXP : e->cur;
    if (v1 < D9_MIN_EXP)
        v1 = D9_MIN_EXP;
    if (!(t1 > 0.0f))
        t1 = 1.0f;
    e->v0 = v0;
    e->v1 = v1;
    e->t1 = t1;
    e->k = d9_ceil(t1) - 1;
    e->left = e->k;
    if (e->k <= 0) {
        e->left = 0;
        e->v = v1;
        e->cur = v0;
        return;
    }
    e->l2r = fm_log2f(v1 / v0);
    e->r = d9_exp_small(e->l2r * FM_LN2 / t1);
    e->v = v0;
    e->cur = v0;
}

IN_LINE float d9_env_tick(d9_env_t *e)
{
    const float o = e->v;
    e->cur = o;
    if (e->left) {
        if (--e->left)
            e->v *= e->r;
        else
            e->v = e->v1;
    }
    return o;
}

/* back onto the closed form; once per block */
IN_LINE void d9_env_anchor(d9_env_t *e)
{
    if (e->left)
        e->v = e->v0 * fm_exp2f(e->l2r * ((float)(e->k - e->left) / e->t1));
}

/* ===================================================================== */
/* Biquad (Web Audio / RBJ), direct form 1 as 9W9                         */
/* ===================================================================== */
enum { D9_LP = 0, D9_HP, D9_BP };

typedef struct {
    float b0, b1, b2, a1, a2;
    float x1, x2, y1, y2;
} d9_biquad_t;

/* (noinline: a set-up, called from about twenty places; one copy saves flash, the result is the same) */
static __attribute__((noinline)) void d9_biquad_set(d9_biquad_t *f, int type, float freq, float q)
{
    float fc = freq / (D9_SR * 0.5f);
    if (fc >= 1.0f) fc = 0.9999f;
    if (fc <= 0.0f) fc = 0.0001f;
    const float w0 = FM_PI * fc;
    const float sh = fm_sinf(0.5f * w0);
    const float cosw0 = 1.0f - 2.0f * sh * sh;
    const float sinw0 = fm_sinf(w0);
    if (q < 0.0001f) q = 0.0001f;
    const float alpha = sinw0 / (2.0f * q);
    float b0, b1, b2;
    const float a0 = 1.0f + alpha, a1 = -2.0f * cosw0, a2 = 1.0f - alpha;
    if (type == D9_LP) {
        b0 = (1.0f - cosw0) * 0.5f; b1 = 1.0f - cosw0; b2 = (1.0f - cosw0) * 0.5f;
    } else if (type == D9_HP) {
        b0 = (1.0f + cosw0) * 0.5f; b1 = -(1.0f + cosw0); b2 = (1.0f + cosw0) * 0.5f;
    } else {
        b0 = alpha; b1 = 0.0f; b2 = -alpha;
    }
    const float inv = 1.0f / a0;
    f->b0 = b0 * inv; f->b1 = b1 * inv; f->b2 = b2 * inv;
    f->a1 = a1 * inv; f->a2 = a2 * inv;
}

IN_LINE void d9_biquad_reset(d9_biquad_t *f) { f->x1 = f->x2 = f->y1 = f->y2 = 0.0f; }

IN_LINE float d9_biquad_tick(d9_biquad_t *f, float in)
{
    const float y = f->b0 * in + f->b1 * f->x1 + f->b2 * f->x2 - f->a1 * f->y1 - f->a2 * f->y2;
    f->x2 = f->x1; f->x1 = in;
    f->y2 = f->y1; f->y1 = y;
    return y;
}

/* ===================================================================== */
/* Oscillator: Web Audio triangle on a uint32 phase                       */
/* ===================================================================== */
IN_LINE u32 d9_inc(float hz) { return (u32)(hz * D9_PHASE_PER_HZ); }

/* 4p - 1 rising over the first half, 3 - 4p falling over the second */
IN_LINE float d9_tri(u32 ph)
{
    const u32 u = ph ^ (u32)((int)ph >> 31);
    return (float)(int)u * (1.0f / 1073741824.0f) - 1.0f;
}

/* ===================================================================== */
/* tanh from the table                                                    */
/* ===================================================================== */
IN_LINE float d9_tanh(float u)
{
    const float a = fm_fabsf(u) * 64.0f;
    float t;
    if (a >= 512.0f) {
        t = 1.0f;
    } else {
        const int i = (int)a;
        const float fr = a - (float)i;
        t = D9_TANH[i] + (D9_TANH[i + 1] - D9_TANH[i]) * fr;
    }
    return u < 0.0f ? -t : t;
}

/* ===================================================================== */
/* The voice / master distortion stage (er99_shape_st), 7 types           */
/* ===================================================================== */
typedef struct {
    int type;
    float k;       /* drive, floored at 0.01            */
    float g;       /* diode: 1/tanh(k); others: 1/k when k < 1 else 1 */
    float c1, c2;  /* type-specific constants (see prep) */
} d9_shape_t;

static __attribute__((noinline)) void d9_shape_prep(d9_shape_t *s, float drive, int type)   /* (noinline: as d9_biquad_set) */
{
    const float k = drive > 0.01f ? drive : 0.01f;
    s->type = type;
    s->k = k;
    s->g = k < 1.0f ? 1.0f / k : 1.0f;
    s->c1 = s->c2 = 0.0f;
    s->g = 1.0f / d9_tanh(k);
}

IN_LINE float d9_shape(const d9_shape_t *s, float x, float *st)
{
    (void)st; return d9_tanh(s->k * x) * s->g;      /* (Diode, every voice's own) */
}

/* ===================================================================== */
/* White noise: xorshift32, uniform [-1, 1) (9W9's wa_noise)              */
/* ===================================================================== */
IN_LINE float d9_noise(u32 *s)
{
    u32 x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return (float)x * (1.0f / 2147483648.0f) - 1.0f;
}
enum { D9_BD, D9_SD, D9_LT, D9_MT, D9_HT, D9_RS, D9_CP, D9_CH, D9_OH, D9_CR, D9_RD, D9_NUM, D9_KIT = D9_NUM };

/* BD and SD: 9W9's er99_bt_t */
typedef struct {
    /* panel values (engineering units) */
    float tune, sweep_depth, sweep_time, decay, attack, click_tone, level;
    float tune2, osc2_mix, snappy, noise_decay, noise_hp, amp_hold, pitch_mod;
    float drive;
    int dist_type;
    d9_shape_t shape;
    /* runtime */
    u32 ph, ph2;
    d9_env_t pitch, amp, click_env, noise_env;
    d9_biquad_t click_lp, noise_hpf, noise_lpf, dc_block;
    int noise_hold, noise_gated, amp_hold_left, bd_phold, impulse, mute;
    int click_stale, click_warm;   /* skipped click filter: see d9_render_bd */
    float bd_df, bd_mult, bd_base, out_gain;
    float crush_st[2];
} d9_bt_t;

/* LT/MT/HT: 9W9's er99_tom_t (three VCOs); reads the panel from a d9_bt_t */
typedef struct {
    u32 ph[3];
    d9_env_t env[3], pitch, noise_env;
    d9_biquad_t noise_bp, dc_block;
    float out_gain, noise_level;
    float crush_st[2];
    int mute;
    int stick_stale, stick_warm;   /* skipped stick filter: see d9_render_tom */
} d9_tom_t;

typedef struct {
    float tune, tune2, res, decay, noise_mix, drive, level, accent;
    int dist_type;
    d9_shape_t shape;
    d9_biquad_t bp1, bp2, hp;
    d9_env_t amp;
    float crush_st[2];
    int impulse, mute;
} d9_rim_t;

typedef struct {
    float tune, res, spread, burst_decay, tail_decay, tail_level, drive, level, accent;
    int dist_type;
    d9_shape_t shape;
    d9_biquad_t bp, hp;
    d9_env_t burst, tail;
    float crush_st[2];
    float next_pulse;
    int pulse_index, mute;
} d9_clap_t;

typedef struct {
    float decay, volume, pitch, drive;
    int dist_type;
    d9_shape_t shape;
    /* Melodee: synthesized metal, no recorded cymbal buffers. */
    u32 ph[6], noise;
    d9_biquad_t bp, hp;
    int playing, kind;
    d9_env_t out;
    float crush_st[2];
    int mute;
} d9_smp_t;

struct drum909 {
    d9_bt_t bt[5];                /* BD SD LT MT HT panels; BD and SD voices */
    d9_tom_t tom[3];              /* LT MT HT voices */
    d9_rim_t rim;
    d9_clap_t clap;
    d9_smp_t smp[4];              /* CH OH CR RD */
    float accent, vel_depth;      /* kit */
    u32 noise;
};
typedef struct drum909 drum909_t;

#define D9_VCA_VT 0.0002f
#define D9_VCA_NORM (1.0f / (1.0f - D9_VCA_VT))
#define D9_SNAPPY_MIX 1.95f
#define D9_BD_BASE_HZ 49.0f
#define D9_BD_DF_PER_MS 4.6f
#define D9_BD_PHOLD_MS 16.0f
#define D9_INV_TANH_1_6 1.0849887132644653f    /* 1 / tanhf(1.6f) */
#define D9_INV_TANH_2_0 1.037314772605896f     /* 1 / tanhf(2.0f) */
#define D9_PH_QUARTER 0x40000000u              /* 9W9 starts every hit at phase 0.25 */

/* 9W9's back-to-back diode rounding at the two fixed drives the circuits use */
IN_LINE float d9_diode16(float x) { return d9_tanh(1.6f * x) * D9_INV_TANH_1_6; }
IN_LINE float d9_diode20(float x) { return d9_tanh(2.0f * x) * D9_INV_TANH_2_0; }

/* ===================================================================== */
/* Rim and clap filter setup (er99_rim909_retune, er99_clap909_retune)    */
/* ===================================================================== */
static void d9_rim_retune(d9_rim_t *v)
{
    d9_biquad_set(&v->bp1, D9_BP, v->tune, v->res);
    d9_biquad_set(&v->bp2, D9_BP, v->tune2, v->res * 1.1f);
}

static void d9_clap_retune(d9_clap_t *v) { d9_biquad_set(&v->bp, D9_BP, v->tune, v->res); }

static void d9_smp_rate(d9_smp_t *s)
{
    float pitch = s->pitch > 0.0f ? s->pitch : 1.0f;
    d9_biquad_set(&s->bp, D9_BP, (s->kind < 2 ? 9000.0f : 6200.0f) * pitch, 1.3f);
    d9_biquad_set(&s->hp, D9_HP, s->kind < 2 ? 6800.0f : 4000.0f, 0.7071f);
}

/* ===================================================================== */
/* Init (er99_engine_init)                                                */
/* ===================================================================== */
static void d9_bt_init(d9_bt_t *v)
{
    d9_biquad_set(&v->dc_block, D9_HP, 20.0f, 0.7071f);
    d9_env_set(&v->pitch, v->tune);
    d9_env_set(&v->amp, 0.0f);
    d9_env_set(&v->click_env, 0.0f);
    d9_env_set(&v->noise_env, 0.0f);
    d9_biquad_set(&v->click_lp, D9_LP, v->click_tone > 0.0f ? v->click_tone : 3000.0f, 0.7071f);
    d9_biquad_set(&v->noise_hpf, D9_HP, v->noise_hp > 0.0f ? v->noise_hp : 800.0f, 0.7071f);
    d9_biquad_set(&v->noise_lpf, D9_LP, 6500.0f, 0.7071f);
    if (v->pitch_mod <= 0.0f)
        v->pitch_mod = 1.0f;
    d9_shape_prep(&v->shape, v->drive, v->dist_type);
}

static void drum909_init(drum909_t *d)
{
    u8 *p = (u8 *)d;
    for (unsigned i = 0; i < sizeof(*d); ++i)
        p[i] = 0;
    d->noise = 0xC0FFEEu;

    for (int i = 0; i < 5; ++i) {
        d9_bt_t *b = &d->bt[i];
        b->drive = 2.0f; b->level = 0.8f; b->click_tone = 3000.0f;
        switch (i) {
        case 0:
            b->tune = 13.0f; b->sweep_depth = 0.0f; b->pitch_mod = 1.0f;
            b->decay = 1380.0f; b->amp_hold = 40.0f;
            b->attack = 0.10f; b->click_tone = 2500.0f;
            b->drive = 0.2f; b->level = 1.0f;
            break;
        case 1:
            b->tune = 205.0f; b->tune2 = 325.0f; b->osc2_mix = 0.40f;
            b->sweep_depth = 1.045f; b->sweep_time = 30.0f;
            b->decay = 320.0f; b->attack = 0.15f;
            b->snappy = 0.5f; b->noise_decay = 1200.0f; b->noise_hp = 1000.0f;
            b->drive = 1.8f; b->level = 0.62f;
            break;
        case 2:
            b->tune = 68.0f; b->sweep_depth = 1.12f; b->sweep_time = 200.0f;
            b->decay = 1700.0f; b->attack = 0.18f; b->level = 0.55f;
            break;
        case 3:
            b->tune = 102.0f; b->sweep_depth = 1.12f; b->sweep_time = 180.0f;
            b->decay = 1050.0f; b->attack = 0.18f; b->level = 0.55f;
            break;
        default:
            b->tune = 132.0f; b->sweep_depth = 1.12f; b->sweep_time = 160.0f;
            b->decay = 1100.0f; b->attack = 0.18f; b->level = 0.55f;
            break;
        }
        d9_bt_init(b);
    }
    for (int i = 0; i < 3; ++i) {
        d9_tom_t *t = &d->tom[i];
        for (int j = 0; j < 3; ++j)
            d9_env_set(&t->env[j], 0.0f);
        d9_env_set(&t->pitch, 100.0f);
        d9_env_set(&t->noise_env, 0.0f);
        d9_biquad_set(&t->noise_bp, D9_BP, 1200.0f, 1.2f);
        d9_biquad_set(&t->dc_block, D9_HP, 20.0f, 0.7071f);
    }

    d9_rim_t *r = &d->rim;
    r->tune = 210.0f; r->tune2 = 480.0f; r->res = 10.0f;
    r->decay = 200.0f; r->noise_mix = 0.35f;
    r->drive = 1.4f; r->dist_type = 0; r->level = 1.1f;
    d9_biquad_set(&r->bp1, D9_BP, r->tune, r->res);
    d9_biquad_set(&r->bp2, D9_BP, r->tune2, r->res * 1.1f);
    d9_biquad_set(&r->hp, D9_HP, 120.0f, 0.7071f);
    d9_env_set(&r->amp, 0.0f);
    r->accent = 1.0f;
    d9_shape_prep(&r->shape, r->drive, r->dist_type);

    d9_clap_t *c = &d->clap;
    c->tune = 950.0f; c->res = 2.0f;
    c->spread = 12.0f; c->burst_decay = 50.0f;
    c->tail_decay = 345.0f; c->tail_level = 0.58f;
    c->drive = 1.6f; c->dist_type = 0; c->level = 1.3f;
    d9_biquad_set(&c->bp, D9_BP, c->tune, c->res);
    d9_biquad_set(&c->hp, D9_HP, 400.0f, 0.7071f);
    d9_env_set(&c->burst, 0.0f);
    d9_env_set(&c->tail, 0.0f);
    c->pulse_index = 4;
    c->accent = 1.0f;
    d9_shape_prep(&c->shape, c->drive, c->dist_type);

    /* CH OH CR RD (9W9 orders them ohh rc cr chh) */
    static const float vols[4] = { 0.95f, 0.85f, 0.5f, 0.45f };
    static const float decs[4] = { 110.0f, 450.0f, 1800.0f, 1800.0f };
    for (int i = 0; i < 4; ++i) {
        d9_smp_t *s = &d->smp[i];
        s->volume = vols[i];
        s->decay = decs[i];
        s->drive = 0.2f;
        s->dist_type = 0;
        s->pitch = 1.0f;
        s->kind = i;
        s->noise = 0x9E3779B9u + (u32)i;
        d9_smp_rate(s);
        d9_env_set(&s->out, 0.0f);
        d9_shape_prep(&s->shape, s->drive, s->dist_type);

    }

    d->accent = 2.0f;
    d->vel_depth = 1.0f;

}

/* ===================================================================== */
/* Triggers (er99_engine_trigger and the voices' *_trigger)                */
/* ===================================================================== */
static void d9_bt_trigger(d9_bt_t *v, int bd, float accent)
{
    if (v->click_stale && v->mute > 0)
        v->click_warm = 1;
    v->click_stale = 0;
    v->ph = v->ph2 = D9_PH_QUARTER;
    d9_biquad_reset(&v->dc_block);
    if (bd) {
        const float tau = v->tune < 6.0f ? 6.0f : (v->tune > 32.0f ? 32.0f : v->tune);
        const float m = v->sweep_depth < 0.0f ? 0.0f : (v->sweep_depth > 1.0f ? 1.0f : v->sweep_depth);
        const float pm = v->pitch_mod > 0.0f ? v->pitch_mod : 1.0f;
        v->bd_base = D9_BD_BASE_HZ * (1.0f + m * (pm - 1.0f));
        v->bd_df = D9_BD_DF_PER_MS * tau * (1.0f + 1.2f * m);
        v->bd_mult = d9_exp_small(-1.0f / (tau * D9_MS));
        v->bd_phold = (int)(D9_BD_PHOLD_MS * D9_MS);
        d9_env_set(&v->pitch, v->bd_base);
    } else {
        d9_env_set(&v->pitch, v->tune * v->sweep_depth);
        d9_env_exp(&v->pitch, v->tune, v->sweep_time * D9_MS);
    }
    d9_env_set(&v->amp, 1.0f);
    v->amp_hold_left = (int)(v->amp_hold * D9_MS);
    if (v->amp_hold_left <= 0)
        d9_env_exp(&v->amp, 0.00001f, v->decay * D9_MS);
    d9_env_set(&v->click_env, 1.0f);
    d9_env_exp(&v->click_env, 0.00001f, 3.0f * D9_MS);
    if (v->snappy > 0.0f) {
        d9_env_set(&v->noise_env, 1.0f);
        v->noise_hold = (int)(24.0f * D9_MS);
        v->noise_gated = 0;
    }
    v->impulse = 2;
    v->out_gain = v->level * accent;
    const float longest = v->decay > v->noise_decay ? v->decay : v->noise_decay;
    v->mute = d9_ceil((longest + 20.0f) * D9_MS);
}

static void d9_tom_trigger(d9_tom_t *t, const d9_bt_t *p, float accent)
{
    if (t->stick_stale && t->mute > 0)
        t->stick_warm = 1;
    t->stick_stale = 0;
    for (int i = 0; i < 3; ++i)
        t->ph[i] = D9_PH_QUARTER;
    d9_biquad_reset(&t->dc_block);
    d9_env_set(&t->pitch, p->tune * p->sweep_depth);
    d9_env_exp(&t->pitch, p->tune, p->sweep_time * D9_MS);
    const float d1 = p->decay;
    d9_env_set(&t->env[0], 1.0f);
    d9_env_exp(&t->env[0], 0.00001f, d1 * D9_MS);
    d9_env_set(&t->env[1], 0.55f);
    d9_env_exp(&t->env[1], 0.00001f, 110.0f * D9_MS);
    d9_env_set(&t->env[2], 0.45f);
    d9_env_exp(&t->env[2], 0.00001f, 70.0f * D9_MS);
    t->noise_level = p->attack;
    d9_env_set(&t->noise_env, 1.0f);
    d9_env_exp(&t->noise_env, 0.00001f, 8.0f * D9_MS);
    t->out_gain = p->level * accent;
    t->mute = d9_ceil((d1 + 60.0f) * D9_MS);
}

static void drum909_trigger(drum909_t *d, int voice, float vel)
{
    if (voice < 0 || voice >= D9_NUM)
        return;
    if (!(vel >= 0.0f)) vel = 0.0f;
    if (vel > 1.0f) vel = 1.0f;
    const float vgain = d->accent * (1.0f - d->vel_depth * (1.0f - vel));

    switch (voice) {
    case D9_BD: {
        d9_bt_t *b = &d->bt[D9_BD];
        b->tune2 = 0.0f; b->osc2_mix = 0.0f;
        b->click_tone = 2500.0f;
        b->amp_hold = 40.0f;
        d9_bt_trigger(b, 1, vgain);
        break;
    }
    case D9_SD: {
        d9_bt_t *b = &d->bt[D9_SD];
        b->tune2 = b->tune * 1.585f;
        b->osc2_mix = 0.40f;
        b->sweep_depth = 1.045f;
        b->sweep_time = 30.0f;
        b->decay = 340.0f;
        b->attack = 0.0f;
        if (b->noise_hp < 990.0f || b->noise_hp > 1010.0f) {
            b->noise_hp = 1000.0f;
            d9_biquad_set(&b->noise_hpf, D9_HP, 1000.0f, 0.7071f);
        }
        d9_bt_trigger(b, 0, vgain);
        break;
    }
    case D9_LT: case D9_MT: case D9_HT:
        d9_tom_trigger(&d->tom[voice - D9_LT], &d->bt[voice], vgain);
        break;
    case D9_RS: {
        d9_rim_t *r = &d->rim;
        const float t2 = r->tune * 2.286f, q = 10.0f;
        if (r->tune2 != t2 || r->res != q) {
            r->tune2 = t2; r->res = q;
            d9_rim_retune(r);
        }
        r->noise_mix = 0.35f;
        r->decay = 200.0f;
        d9_env_set(&r->amp, 1.0f);
        d9_env_exp(&r->amp, 0.00001f, r->decay * D9_MS);
        r->impulse = 2;
        r->accent = vgain;
        r->mute = d9_ceil((r->decay + 20.0f) * D9_MS);
        break;
    }
    case D9_CP: {
        d9_clap_t *c = &d->clap;
        c->pulse_index = 0;
        c->next_pulse = 0.0f;
        d9_env_set(&c->tail, 0.0f);
        c->accent = vgain;
        c->mute = d9_ceil((c->tail_decay + c->spread * 4.0f + 40.0f) * D9_MS);
        break;
    }
    default: {
        d9_smp_t *s = &d->smp[voice - D9_CH];
        if (voice == D9_CH || voice == D9_OH) {
            /* one pair of cymbals: each choke the other with a 3 ms fade */
            d9_smp_t *o = &d->smp[voice == D9_CH ? D9_OH - D9_CH : 0];
            d9_env_exp(&o->out, 0.00001f, 3.0f * 0.001f * D9_SR);
            o->mute = d9_ceil(6.0f * 0.001f * D9_SR);
        }
        d9_env_set(&s->out, s->volume * vgain);
        d9_env_exp(&s->out, 0.00001f, s->decay * 0.001f * D9_SR);
        /* Oscillators free-run between retriggers; only envelopes restart. */
        s->playing = 1;
        s->mute = d9_ceil(s->decay * 0.001f * D9_SR);
        break;
    }
    }
}

/* ===================================================================== */
/* Rendering                                                              */
/* ===================================================================== */
typedef struct { float *dry; } d9_bus_t;
IN_LINE void d9_emit(const d9_bus_t *b, int i, float y) { b->dry[i] += y; }

/* Kick (er99_bt_render with the stock sweep, one shell) */
static ST_LOOP void d9_render_bd(d9_bt_t *v, const float *nz, const d9_bus_t *bus, int n)
{
    const int m = n < v->mute ? n : v->mute;
    v->mute -= m;
    d9_env_anchor(&v->amp);
    d9_env_anchor(&v->click_env);
    const float attack = v->attack;
    if (v->click_warm) {                 /* retriggered while its click filter was skipped */
        d9_biquad_reset(&v->click_lp);
        v->click_warm = 0;
    }
    for (int i = 0; i < m; ++i) {
        const float f = v->bd_base + v->bd_df;
        if (v->bd_phold > 0)
            --v->bd_phold;
        else
            v->bd_df *= v->bd_mult;
        if (v->amp_hold_left > 0 && --v->amp_hold_left == 0)
            FAR_(d9_env_exp)(&v->amp, 0.00001f, v->decay * 0.001f * D9_SR);
        const float amp = d9_env_tick(&v->amp);

        v->ph += d9_inc(f);
        float o = d9_diode16(d9_tri(v->ph));
        o += 0.05f * o * o;
        o = d9_biquad_tick(&v->dc_block, o);
        const float body = d9_shape(&v->shape, o, v->crush_st) * amp;

        /* the beater click; once its 3 ms envelope has run out it sits at -100 dB
         * for the rest of the note, and is skipped */
        float click = 0.0f;
        if (v->impulse > 0 || v->click_env.left) {
            if (v->impulse > 0) { click += 1.0f; v->impulse--; }
            click += d9_biquad_tick(&v->click_lp, nz[i]);
            click *= d9_env_tick(&v->click_env) * attack;
        }
        d9_emit(bus, i, (body + click) * v->out_gain);
    }
    if (!(v->impulse > 0 || v->click_env.left))
        v->click_stale = 1;
    if (v->click_stale && v->mute == 0) {  /* note over: freeze where 9W9's froze */
        d9_biquad_reset(&v->click_lp);
        v->click_stale = 0;
    }
}

/* Snare (er99_bt_render, two shells + ENV4 noise). Its click path is pinned
 * off (attack 0 at every trigger), so it is not computed: 0 either way. */
static ST_LOOP void d9_render_sd(d9_bt_t *v, const float *nz, const d9_bus_t *bus, int n)
{
    const int m = n < v->mute ? n : v->mute;
    v->mute -= m;
    d9_env_anchor(&v->pitch);
    d9_env_anchor(&v->amp);
    d9_env_anchor(&v->noise_env);
    const float ratio = v->tune > 1.0f ? v->tune2 / v->tune : 1.0f;
    const float mix2 = v->osc2_mix, inv_mix = 1.0f / (1.0f + v->osc2_mix);
    for (int i = 0; i < m; ++i) {
        const float f = d9_env_tick(&v->pitch);
        float amp = d9_env_tick(&v->amp);
        amp = amp > D9_VCA_VT ? (amp - D9_VCA_VT) * D9_VCA_NORM : 0.0f;

        v->ph += d9_inc(f);
        v->ph2 += d9_inc(f * ratio);
        float o = d9_diode20(d9_tri(v->ph));
        o += d9_diode20(d9_tri(v->ph2)) * mix2;
        o *= inv_mix;
        float y = d9_shape(&v->shape, o, v->crush_st) * amp;

        if (v->snappy > 0.0f && !v->noise_gated) {
            if (v->noise_hold > 0 && --v->noise_hold == 0)
                FAR_(d9_env_exp)(&v->noise_env, 0.00001f,
                           (v->noise_decay > 0.0f ? v->noise_decay : 120.0f) * 0.7f * 0.001f * D9_SR);
            float env = d9_env_tick(&v->noise_env);
            if (v->noise_hold <= 0) {
                env = env > D9_VCA_VT ? (env - D9_VCA_VT) * D9_VCA_NORM : 0.0f;
                if (env <= 0.0f)
                    v->noise_gated = 1;
            }
            y += d9_biquad_tick(&v->noise_lpf, d9_biquad_tick(&v->noise_hpf, nz[i])) * env * v->snappy
               * D9_SNAPPY_MIX;
        }
        d9_emit(bus, i, y * v->out_gain);
    }
}

/* Toms (er99_tom909_render): three VCOs on their own envelopes + stick noise.
 * The two upper partials and the stick are attack features (110 / 70 / 8 ms);
 * once their envelopes have run out (-100 dB) they are skipped. */
static ST_LOOP void d9_render_tom(d9_tom_t *t, const d9_bt_t *p, const float *nz, const d9_bus_t *bus, int n)
{
    const int m = n < t->mute ? n : t->mute;
    t->mute -= m;
    d9_env_anchor(&t->pitch);
    d9_env_anchor(&t->env[0]);
    d9_env_anchor(&t->env[1]);
    d9_env_anchor(&t->env[2]);
    d9_env_anchor(&t->noise_env);
    const float stick_g = t->noise_level * 1.5f;
    if (t->stick_warm) {
        d9_biquad_reset(&t->noise_bp);
        t->stick_warm = 0;
    }
    for (int i = 0; i < m; ++i) {
        const float f = d9_env_tick(&t->pitch);
        float o = 0.0f;
        t->ph[0] += d9_inc(f);
        o += d9_diode20(d9_tri(t->ph[0])) * d9_env_tick(&t->env[0]);
        if (t->env[1].left) {
            t->ph[1] += d9_inc(f * 1.50f);
            o += d9_diode20(d9_tri(t->ph[1])) * d9_env_tick(&t->env[1]);
        }
        if (t->env[2].left) {
            t->ph[2] += d9_inc(f * 2.75f);
            o += d9_diode20(d9_tri(t->ph[2])) * d9_env_tick(&t->env[2]);
        }
        o *= 0.55f;
        float stick = 0.0f;
        if (t->noise_env.left)
            stick = d9_biquad_tick(&t->noise_bp, nz[i]) * d9_env_tick(&t->noise_env) * stick_g;
        float y = d9_shape(&p->shape, o + stick, t->crush_st);
        y = d9_biquad_tick(&t->dc_block, y);
        d9_emit(bus, i, y * t->out_gain);
    }
    if (!t->noise_env.left)
        t->stick_stale = 1;
    if (t->stick_stale && t->mute == 0) {
        d9_biquad_reset(&t->noise_bp);
        t->stick_stale = 0;
    }
}

/* Rim shot (er99_rim909_render) */
static ST_LOOP void d9_render_rim(d9_rim_t *v, const float *nz, const d9_bus_t *bus, int n)
{
    const int m = n < v->mute ? n : v->mute;
    v->mute -= m;
    d9_env_anchor(&v->amp);
    const float g = v->level;
    for (int i = 0; i < m; ++i) {
        float exc = 0.0f;
        if (v->impulse > 0) {
            exc += 1.0f + nz[i] * v->noise_mix;
            v->impulse--;
        }
        const float a = d9_env_tick(&v->amp);
        float y = d9_biquad_tick(&v->bp1, exc) * 60.0f + d9_biquad_tick(&v->bp2, exc) * 32.0f;
        y = d9_shape(&v->shape, y * a, v->crush_st);
        y = d9_biquad_tick(&v->hp, y);
        d9_emit(bus, i, y * g * v->accent);
    }
}

/* Hand clap (er99_clap909_render) */
static ST_LOOP void d9_render_clap(d9_clap_t *v, const float *nz, const d9_bus_t *bus, int n)
{
    static const float amp[4] = { 1.22f, 1.35f, 1.68f, 1.0f };
    const int m = n < v->mute ? n : v->mute;
    v->mute -= m;
    d9_env_anchor(&v->burst);
    d9_env_anchor(&v->tail);
    for (int i = 0; i < m; ++i) {
        if (v->pulse_index < 4) {
            if (v->next_pulse <= 0.0f) {
                d9_env_set(&v->burst, amp[v->pulse_index]);
                FAR_(d9_env_exp)(&v->burst, 0.00001f, v->burst_decay * D9_MS);
                if (v->pulse_index == 3) {
                    d9_env_set(&v->tail, v->tail_level);
                    FAR_(d9_env_exp)(&v->tail, 0.00001f, v->tail_decay * D9_MS);
                }
                v->pulse_index++;
                v->next_pulse = v->spread * D9_MS;
            }
            v->next_pulse -= 1.0f;
        }
        const float env = d9_env_tick(&v->burst) + d9_env_tick(&v->tail);
        float y = d9_biquad_tick(&v->bp, nz[i]) * env;
        y = d9_shape(&v->shape, y, v->crush_st);
        y = d9_biquad_tick(&v->hp, y);
        d9_emit(bus, i, y * v->level * v->accent);
    }
}

/* Sample-free metallic voices: six detuned pulse oscillators, band/high-pass
 * filtering and white-noise excitation. These are Melodee approximations,
 * not the sampled 909 cymbals in x0x/9W9. Phase stays integer. */
static ST_LOOP void d9_render_smp(d9_smp_t *s, const d9_bus_t *bus, int n)
{
    static const float hz[6] = {205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f};
    int m = n < s->mute ? n : s->mute;
    u32 inc[6];
    for (int k = 0; k < 6; k++) inc[k] = d9_inc(hz[k] * s->pitch * (s->kind == 3 ? 1.48f : 1.0f));
    s->mute -= m;
    d9_env_anchor(&s->out);
    for (int i = 0; i < m; i++) {
        float metal = 0.0f;
        for (int k = 0; k < 6; k++) {
            s->ph[k] += inc[k];
            metal += s->ph[k] & 0x80000000u ? 0.16f : -0.16f;
        }
        float nz = d9_noise(&s->noise);
        float exc = s->kind == 2 ? metal * 0.6f + nz * 0.4f : metal;
        float y = d9_biquad_tick(&s->hp, d9_biquad_tick(&s->bp, exc));
        y = d9_shape(&s->shape, y * 2.0f, s->crush_st) * d9_env_tick(&s->out);
        d9_emit(bus, i, y);
    }
    if (!s->mute) s->playing = 0;
}

static void drum909_render_voice(drum909_t *d, int voice, const float *nz, float *dry, int n)
{
    d9_bus_t bus = {0}; bus.dry = dry;
    switch (voice) {
    case D9_BD: FAR_(d9_render_bd)(&d->bt[0], nz, &bus, n); break;
    case D9_SD: FAR_(d9_render_sd)(&d->bt[1], nz, &bus, n); break;
    case D9_LT: case D9_MT: case D9_HT: FAR_(d9_render_tom)(&d->tom[voice-D9_LT], &d->bt[voice], nz, &bus, n); break;
    case D9_RS: FAR_(d9_render_rim)(&d->rim, nz, &bus, n); break;
    case D9_CP: FAR_(d9_render_clap)(&d->clap, nz, &bus, n); break;
    default: if (voice >= D9_CH && voice <= D9_RD) FAR_(d9_render_smp)(&d->smp[voice-D9_CH], &bus, n); break;
    }
}

