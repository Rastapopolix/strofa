/* What can be turned of a sound beyond TONE, SHAPE and ROOM: a filter, an envelope, two LFOs and sends for each part; then the echo, the reverb and the whole mix. Part of
 * strofa.c's unit. Every setting is kept as how far it is from the sound as it comes, so all noughts (a new song, or an older one) sound as before, and cost nothing.
 * FIXED: the numbers of the settings, and of each one's words, are saved: only add to the end of a list */
typedef struct { char name[6], full[8]; i8 lo, hi, base; const char *const *w; } dial_t;      /* base: what nought is shown as. w: its words, if it has them */
static const char *const TYPE_W[] = {"LOW", "BAND", "HIGH", "NOTCH"}, *const TO_W[] = {"OFF", "CUT", "RES", "PITCH", "TONE", "LEVEL", "PAN", "DRIVE", "ECHO", "RVRB", "SPEED"}, *const WAVE_W[] = {"SINE", "TRI", "RAMP", "SAW", "SQR", "STEPS", "DRIFT"},
    *const RATE_W[] = {"8BAR", "4BAR", "2BAR", "1BAR", "1/2D", "1/2", "1/4D", "1/4", "1/8D", "1/4T", "1/8", "1/8T", "1/16", ".1HZ", ".2HZ", ".5HZ", "1HZ", "2HZ", "3HZ", "4HZ", "5HZ", "6HZ", "8HZ", "12HZ"}, *const TIME_W[] = {"1/32", "1/16", "1/8T", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2"};
static const float RATE_[24] = {128.f, 64.f, 32.f, 16.f, 12.f, 8.f, 6.f, 4.f, 3.f, 2.6666667f, 2.f, 1.3333333f, 1.f, .1f, .2f, .5f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 8.f, 12.f};      /* sixteenths; from RATE_HZ on, turns a second */
enum { RATE_HZ = 13 };
enum { SY_TYPE, SY_CUT, SY_RES, SY_ENV, SY_ATK, SY_DEC, SY_SUS, SY_REL, SY_TO, SY_RATE, SY_DEP, SY_WAVE, SY_TO2, SY_RATE2, SY_DEP2, SY_WAVE2, SY_DRIVE, SY_ECHO, SY_VERB, SY_PAN };
enum { FX_TIME, FX_FEED, FX_TONE, FX_ECHO, FX_DECAY, FX_DAMP, FX_VERB, FX_FROM, FX_SAT, FX_PUMP, FX_LOCUT, FX_WOBBLE };
enum { TO_OFF, TO_CUT, TO_RES, TO_PITCH, TO_TONE, TO_LEVEL, TO_PAN, TO_DRIVE, TO_ECHO, TO_VERB, TO_SPEED };
#define LFO_(n) {"TO", "L" n " TO", 0, 10, 0, TO_W}, {"RATE", "L" n " RATE", -3, 20, 3, RATE_W}, {"DEPTH", "L" n " DEP", -125, 75, 25, 0}, {"WAVE", "L" n " WAVE", 0, 6, 0, WAVE_W}
static const dial_t KNOB_[SYN + FXS] = {
    {"TYPE", "FILTER", 0, 3, 0, TYPE_W}, {"CUT", "CUTOFF", -50, 50, 0, 0}, {"RES", "RESO", 0, 100, 0, 0}, {"ENV", "FLT ENV", -50, 50, 0, 0}, {"ATK", "ATTACK", -50, 50, 0, 0}, {"DECAY", "DECAY", -50, 50, 0, 0}, {"SUST", "SUSTAIN", -50, 50, 0, 0}, {"REL", "RELEASE", -50, 50, 0, 0},
    LFO_("1"), LFO_("2"), {"DRIVE", "DRIVE", 0, 100, 0, 0}, {"ECHO", "ECHO", -50, 50, 0, 0}, {"RVRB", "REVERB", -50, 50, 0, 0}, {"PAN", "PAN", -50, 50, 0, 0},
    {"TIME", "TIME", -5, 3, 5, TIME_W}, {"FDBK", "FEEDBK", -42, 63, 42, 0}, {"TONE", "TONE", -50, 50, 0, 0}, {"LEVEL", "LEVEL", -50, 50, 50, 0}, {"DECAY", "DECAY", -50, 50, 50, 0}, {"DAMP", "DAMP", -50, 50, 50, 0}, {"LEVEL", "LEVEL", -50, 50, 50, 0}, {"ECHO", "FR ECHO", -12, 88, 12, 0},
    {"SAT", "SATUR", 0, 100, 0, 0}, {"PUMP", "PUMP", -50, 50, 50, 0}, {"LOW", "LO CUT", 0, 100, 0, 0}, {"WOW", "WOW", 0, 100, 0, 0}};
static int none_(int p, int i) { return p == DRUMS && i >= SY_ENV && i <= SY_REL; }      /* the drums have no such thing */
static i8 *knob_at(song_t *q, int p, int i) { return i < SYN ? &q->syn[p][i] : &q->fx[i - SYN]; }
static int knobs_ok(const song_t *q)
{
    for (int p = 0; p < PARTS; p++) for (int i = 0; i < SYN; i++) if (q->syn[p][i] < KNOB_[i].lo || q->syn[p][i] > KNOB_[i].hi || (none_(p, i) && q->syn[p][i])) return 0;
    for (int i = 0; i < FXS; i++) if (q->fx[i] < KNOB_[SYN + i].lo || q->fx[i] > KNOB_[SYN + i].hi) return 0;
    return 1;
}

/* ---- worked out for each part, every 32 samples ---- */
IN_LINE float soft_(float x) { return x > 1.5f ? 1.f : x < -1.5f ? -1.f : x * (1.f - x * x * .14814815f); }      /* straight when quiet, bent when loud, never past 1 */
typedef struct { float cut, q, pit, semi, tone, lev, pan, echo, verb, drive, ease; u8 type, filt; } now_t;      /* q: how much resonance, 0 to 1; filt: the filter is wanted even on an engine without one */
static now_t nw[PARTS]; static float lph[PARTS][2], lsp[PARTS][2]; static u32 lturn[PARTS][2];
static float dice_(u32 a) { a *= 0x9E3779B1u; a ^= a >> 15; a *= 0x85EBCA6Bu; a ^= a >> 13; return (float)(int)(a >> 1) * (1.f / 1073741824.f) - 1.f; }
static float wave_(int w, float x, u32 k)                    /* -1 to 1, at x (0 to 1) of its turn number k */
{
    switch (w) {
    case 0: return sn((u32)(x * 4294967040.f)); case 1: return x < .25f ? x * 4.f : x < .75f ? 2.f - x * 4.f : x * 4.f - 4.f; case 2: return x + x - 1.f; case 3: return 1.f - x - x; case 4: return x < .5f ? 1.f : -1.f;
    case 5: return dice_(k); default: { const float a = dice_(k), b = dice_(k + 1u); return a + (b - a) * x * x * (3.f - x - x); } }
}
static void lfo_start(void) { for (int p = 0; p < PARTS; p++) for (int i = 0; i < 2; i++) { lph[p][i] = lsp[p][i] = 0.f; lturn[p][i] = (u32)(p * 64 + i * 7); } }      /* PLAY: they begin together, the same way each time */
static float wn_[PARTS]; static u32 wk_[PARTS];               /* DRIFT: where each part is on its way, and which way it is on */
static i8 pf_k[4];                                           /* (perform.c) */
/* lsp: SPEED, as Unari's second LFO on its filter's: one LFO makes the other up to eight times as fast, and as slow */
static ST_HOT void turn_(int m)
{
    const float dr_ = (float)g.live[L_DRIFT] * .01f, sp_ = (float)pf_k[2] * .01f, di_ = (float)pf_k[3] * .003f; static const float SP[PARTS] = {.45f, .2f, 1.f, 1.f, 1.f};      /* PERFORM's ROOM and DIRT */
    for (int p = 0; p < PARTS; p++) {
        const i8 *y = g.syn[p]; now_t *o = &nw[p]; float dr = (float)y[SY_DRIVE] * .01f + di_; o->type = (u8)y[SY_TYPE]; o->cut = (float)y[SY_CUT] * 1.2f; o->q = (float)y[SY_RES] * .01f; o->filt = (u8)(y[SY_TYPE] || y[SY_CUT] || y[SY_RES] || y[SY_ENV]);
        o->semi = o->tone = 0.f; o->pit = o->lev = 1.f; o->pan = (float)y[SY_PAN] * .01f; o->echo = (float)y[SY_ECHO] * .02f + sp_ * SP[p] * .6f; o->verb = (float)y[SY_VERB] * .02f + sp_ * SP[p] * .8f;
        for (int i = 0; i < 2; i++) {
            const i8 *l = y + SY_TO + 4 * i; if (!l[0]) continue;
            const int r = l[1] + 3; float x = lph[p][i] + (float)m / (r < RATE_HZ ? RATE_[r] * spb : rate / RATE_[r]) * (y[SY_TO + 4 * !i] == TO_SPEED && l[0] != TO_SPEED && lsp[p][i] != 0.f ? two_to(lsp[p][i] * 36.f) : 1.f); while (x >= 1.f) { x -= 1.f; lturn[p][i]++; } lph[p][i] = x;
            const float d = (float)(l[2] + 25) * .01f, z = wave_(l[3], x, lturn[p][i]), a = z * d;
            switch (l[0]) { case TO_CUT: o->cut += a * 48.f; o->filt = 1; break; case TO_RES: o->q += a; o->filt = 1; break; case TO_PITCH: o->semi += a * (d < 0.f ? -d : d) * 12.f; break; case TO_TONE: o->tone += a * 50.f; break;
            case TO_LEVEL: o->lev *= 1.f - (d < 0.f ? -d : d) * .5f * (1.f - (d < 0.f ? -z : z)); break; case TO_PAN: o->pan += a * .5f; break; case TO_DRIVE: dr += a; break; case TO_ECHO: o->echo += a; break; case TO_SPEED: lsp[p][!i] = a; break; default: o->verb += a; break; }
        }
        if (dr_ > 0.f) { wn_[p] += (float)m / (rate * (13.f + 3.f * (float)p)); while (wn_[p] >= 1.f) { wn_[p] -= 1.f; wk_[p]++; } const u32 k = wk_[p] + (u32)p * 997u; o->tone += wave_(6, wn_[p], k) * dr_ * 26.f; const float w = wave_(6, wn_[p], k + 5003u) * dr_; o->verb += w * .35f; o->echo += wave_(6, wn_[p], k + 9001u) * dr_ * .2f; o->lev *= 1.f + w * .12f; }
        if (o->semi != 0.f) o->pit = two_to(o->semi); o->q = o->q < 0.f ? 0.f : o->q > 1.f ? 1.f : o->q; o->drive = dr < .005f ? 0.f : 1.f + dr * dr * 30.f + dr * 2.f; o->ease = 1.f / (1.f + dr * .8f);
    }
}
IN_LINE float tame_(float b) { b *= b * .12f; return b > 1.f ? 1.f : b; }      /* a filter that rings holds itself back the louder it gets */
IN_LINE float open_(const now_t *z) { return z->type ? 76.f + z->cut : 128.f + z->cut * 1.6f; }      /* where the filter is on a sound that has none of its own, and on the drums: LOW starts wide open and reaches all the way down, the others in the middle */
IN_LINE float sent_(float as, float k) { return k < 0.f ? k < -1.f ? 0.f : as * (1.f + k) : as + k * .7f; }      /* a send: down to none, or up from what the sound has */
