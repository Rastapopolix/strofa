/* Two kits that are circuits: Tessera's 808 and 909 (kit808.h, kit909.h, made by tools/kits.py). Part of strofa.c's unit. They run in blocks of 32 at 44.1 kHz, one ahead of what is
 * heard, and are read at the browser's own rate; on the FM-1 that is the same. The kick apart, as it has no echo or reverb of its own. */
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-function"
#include "kit808.h"
#include "kit909.h"
#pragma clang diagnostic pop
enum { KIT_808 = 8, KIT_909 = 9, SL_BD = 0, SL_SD, SL_CP, SL_RS, SL_TOM, SL_CH, SL_OH, SL_CY, SL_P1, SL_P2, SLOTS_8 };
static dr8_t d8_[SLOTS_8]; static dr_scratch_t d8_s; static drum909_t d9_; static float g8_[SLOTS_8], kb_[2][CTL + 1], kb_at; static u8 d9_on, kits_on;      /* g8_: how loud each hit is, ACCENT */
static int kit_plays(int k, int n) { if (k == KIT_808) return n == 36 || n == 38 || n == 39 || n == 37 || n == 45 || n == 42 || n == 46 || n == 49 || n == 75 || n == 56 || n == 70 || n == 63 || n == 60; return k == KIT_909 && (n == 36 || n == 38 || n == 39 || n == 37 || n == 45 || n == 42 || n == 46 || n == 49); }
static void kit_hit(int k, int n, int vel, float lively)     /* TONE tunes, SHAPE is the decay: half an octave, and four times as long, at the ends */
{
    const int tone = g.tone[DRUMS], shape = g.shape[DRUMS]; if (!kits_on) kb_at = (float)CTL; kits_on = 1;
    if (k == KIT_808) {
        int s, q; switch (n) { case 36: s = SL_BD; q = DR_BD; break; case 38: s = SL_SD; q = DR_SD; break; case 39: s = SL_CP; q = DR_CP; break; case 37: s = SL_RS; q = DR_RS; break; case 45: s = SL_TOM; q = DR_MT; break; case 46: s = SL_OH; q = DR_OH; break; case 49: s = SL_CY; q = DR_CY; break;
            case 75: s = SL_P1; q = DR_CL; break; case 56: s = SL_P2; q = DR_CB; break; case 70: s = SL_P1; q = DR_MA; break; case 63: s = SL_P2; q = DR_LC; break; case 60: s = SL_P1; q = DR_HC; break; default: s = SL_CH; q = DR_CH; break; }
        dr8_t *d = &d8_[s]; d->pitch = tone * 2 + (int)(lively * 3.f); d->decay = shape * 48 / 50; const short p[P_N] = {64, 64, 64, 64, 100, 0}; dr8_hit(d, (u32)q, (u32)vel, p); if (s == SL_CH) d8_[SL_OH].choke = 1; { static const float LEV[SLOTS_8] = {1.35f, 1.35f, 1.35f, 1.f, 1.15f, .42f, .60f, .75f, .8f, .8f}; g8_[s] = LEV[s] * (1.f - (float)(127 - vel) * (100.f / 16129.f)); } return;
    }
    static u8 made; if (!made) { made = 1; drum909_init(&d9_); d9_.accent = 1.6f; d9_.bt[1].snappy = .8f; }
    const float up = two_to((float)tone * .12f + lively * .2f), l = two_to((float)shape * .48f); int v_;
    switch (n) {
    case 36: v_ = D9_BD; d9_.bt[0].decay = 1380.f * l; d9_.bt[0].attack = .35f; break; case 38: v_ = D9_SD; d9_.bt[1].tune = 205.f * up; d9_.bt[1].noise_decay = 1200.f * l; break;
    case 39: v_ = D9_CP; d9_.clap.tune = 950.f * up; d9_.clap.tail_decay = 345.f * l; d9_clap_retune(&d9_.clap); break; case 37: v_ = D9_RS; d9_.rim.tune = 210.f * up; break; case 45: v_ = D9_MT; d9_.bt[3].tune = 102.f * up; d9_.bt[3].decay = 1050.f * l; break;
    case 46: v_ = D9_OH; d9_.smp[1].pitch = up; d9_.smp[1].decay = 450.f * l; d9_smp_rate(&d9_.smp[1]); break; case 49: v_ = D9_CR; d9_.smp[2].pitch = up; d9_.smp[2].decay = 1800.f * l; d9_smp_rate(&d9_.smp[2]); break;
    default: v_ = D9_CH; d9_.smp[0].pitch = up; d9_.smp[0].decay = 110.f * l; d9_smp_rate(&d9_.smp[0]); break; }
    drum909_trigger(&d9_, v_, (float)vel * (1.f / 127.f)); if (v_ == D9_BD) d9_.bt[0].bd_base *= up; d9_on = 1;
}
static void kits_block(void)
{
    static const float LEV9[D9_NUM] = {.56f, .40f, .4f, .40f, .4f, .30f, .50f, .36f, .40f, .60f, .5f}; static int y[CTL]; static float z[CTL], nz[CTL]; int any = 0; for (int c = 0; c < 2; c++) { kb_[c][0] = kb_[c][CTL]; for (int i = 1; i <= CTL; i++) kb_[c][i] = 0.f; }
    const int dc = g.shape[DRUMS]; const short p[P_N] = {(short)(64 + g.tone[DRUMS] * 2 / 3), 64, (short)lim(64 + dc, 0, 127), 64, 100, 0};
    for (int s = 0; s < SLOTS_8; s++) if (d8_[s].on) { any = 1; dr8_run_into(&d8_[s], p, y, CTL, &d8_s); float *to = kb_[s != SL_BD] + 1; const float q = g8_[s] * (.52f / 32768.f); for (int i = 0; i < CTL; i++) to[i] += (float)y[i] * q; }
    if (d9_on) {
        d9_on = 0; for (int i = 0; i < CTL; i++) nz[i] = d9_noise(&d9_.noise);
        for (int v_ = 0; v_ < D9_NUM; v_++) { const int m = v_ < 2 ? d9_.bt[v_].mute : v_ == D9_MT ? d9_.tom[1].mute : v_ == D9_RS ? d9_.rim.mute : v_ == D9_CP ? d9_.clap.mute : v_ >= D9_CH && v_ <= D9_CR ? d9_.smp[v_ - D9_CH].mute : 0; if (m <= 0) continue;
            d9_on = 1; for (int i = 0; i < CTL; i++) z[i] = 0.f; drum909_render_voice(&d9_, v_, nz, z, CTL); float *to = kb_[v_ != D9_BD] + 1; for (int i = 0; i < CTL; i++) to[i] += z[i] * LEV9[v_]; }
        any |= d9_on;
    }
    if (!any) { float e = 0.f; for (int c = 0; c < 2; c++) for (int i = 0; i <= CTL; i++) e += kb_[c][i] < 0.f ? -kb_[c][i] : kb_[c][i]; if (e == 0.f) kits_on = 0; }
}
