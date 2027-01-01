/* SPDX-License-Identifier: GPL-3.0-only
 * The whole FM-1 firmware on the PC (tests/app_host.py): booted, played from the matrix, its sound and screen read back. After Achuma's. */
#include <stdio.h>
#include <sys/mman.h>
#define _STDINT_H 1
#define _GCC_STDINT_H 1
#define _GCC_WRAP_STDINT_H 1
static unsigned writes; unsigned sim_room = 100000;
int sim_erase(unsigned o) { (void)o; writes++; return 0; }
int sim_prog(unsigned o, const unsigned char *s, unsigned n) { (void)o; (void)s; (void)n; writes++; return 0; }
int sim_read(unsigned o, unsigned char *d, unsigned n) { unsigned i; (void)o; for (i = 0; i < n; i++) d[i] = 0xFF; return 0; }
static unsigned short scr[240 * 240]; static unsigned blits;
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px) { unsigned i, j; blits++; for (j = 0; j < h; j++) for (i = 0; i < w; i++) scr[(y + j) * 240 + x + i] = px[j * w + i]; }
static int bad; static void ok(const char *n, int v) { printf("%s %s\n", v ? "ok  " : "FAIL", n); if (!v) bad = 1; }
static float peak; static unsigned over; enum { N_ = 32 };
static void audio(unsigned ms_) { int32_t o[2 * N_]; unsigned n = ms_ * 441u / (10u * N_), i, k; for (k = 0; k < n; k++) { app_audio_block(o, N_, 0); for (i = 0; i < 2 * N_; i++) { float a = (float)o[i] / 32768.f; if (a < 0) a = -a; if (a > peak) peak = a; if (!(a < 1.f)) over++; } } fm1_ms += ms_; }
static void run_(unsigned ms_) { unsigned k; for (k = 0; k < ms_; k += 40) { audio(40); app_frame(fm1_ms); } }
static const unsigned ID[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
static void hold(unsigned b) { fm1_in.pressed |= 1u << ID[b]; fm1_in.buttons |= 1u << ID[b]; app_frame(fm1_ms += 40); }
static void let(unsigned b) { fm1_in.buttons &= ~(1u << ID[b]); app_frame(fm1_ms += 40); }
static void press(unsigned b) { hold(b); let(b); }
static void key(unsigned k, unsigned ms_) { fm1_in.notes_pressed |= 1u << k; fm1_in.notes |= 1u << k; app_frame(fm1_ms); run_(ms_); fm1_in.notes &= ~(1u << k); app_frame(fm1_ms); audio(20); }
typedef struct { int bpm, key, stray, slot, n; } hc_t;
#define HC_T hc_t
#define HC_GET(q_) do { (q_)->bpm = st_g.bpm; (q_)->key = st_g.key; (q_)->stray = st_g.s[0].p[3].stray; (q_)->slot = st_g.slot; (q_)->n = st_g.nchain; } while (0)
#define HC_EDIT(r) do { st_mark(); st_g.bpm = (uint8_t)(40 + (r) % 180); st_g.key = (uint8_t)((r) / 7 % 12); st_g.s[0].p[3].stray = (uint8_t)((r) / 11 % 100); } while (0)
#define HC_CLEAR() (st_g.an_on = 0, st_undos = st_redos = 0, st_redo_at = st_UNDO_N)
#define HC_UNDO() do { hold(st_B_SAVE); press(st_B_OCTD); let(st_B_SAVE); } while (0)
#define HC_REDO() do { hold(st_B_SAVE); press(st_B_FX); let(st_B_SAVE); } while (0)
#define HC_DEPTH st_UNDOS
#define HC_TAP() do { fm1_in.buttons |= 1u << ID[st_B_SAVE]; fm1_in.pressed |= 1u << ID[st_B_SAVE]; press(st_B_REC); fm1_in.buttons &= ~(1u << ID[st_B_SAVE]); app_frame(fm1_ms); } while (0)
#define HC_BPM st_g.bpm
#define HC_EXT(x) (st_ext_ = (x))
#include "hist_check.h"
int main(void)
{
    unsigned i, lit = 0, r = 7; float p;
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000);
    app_boot_settings(); app_boot_state(); app_master(1024);
    ok("the identity is Strofa's", !strcmp(MELODEE_ID, "FM-1_787"));
    run_(400); ok("the power-on plays", st_boot_t > .3f && st_boot_t < 2.3f && blits > 4); run_(2200); ok("and is over", st_boot_t > 2.3f); for (i = 0; i < 240 * 240; i++) lit += scr[i] != 0; ok("the screen is drawn", blits > 4 && lit > 2000); ok("and silence", peak < 1e-4f);
    for (i = 0; i < 7; i++) { static const unsigned K[7] = {4, 7, 11, 9, 7, 6, 4}; key(K[i], i == 6 ? 900 : 440); } ok("the keys sound", peak > .05f);
    press(st_B_REC); ok("REC keeps the tune", st_g.s[0].p[st_LEAD].ph.n == 7 && st_run); ok("in its key", st_g.key == 9 && st_g.scale == 1);
    press(st_B_SEQ); for (i = 0; i < 2; i++) { fm1_in.enc_steps[4] = 1; app_frame(fm1_ms += 40); } ok("SEQ, KNOB 3 grows it", st_g.s[0].bars == 8);
    press(st_B_SEQ); key(9, 40); ok("SEQ again, then the ninth white key: a whole song", st_song_ && st_g.nchain == 8); peak = 0; run_(20000); p = peak; ok("it plays, and never past full", p > .2f && !over); ok("nothing was written to flash", !writes);
    press(st_B_SEQ); press(st_B_SEQ); key(14, 40); ok("SEQ twice, then high G: a club track", st_song_ && st_g.nchain == 14 && st_g.loop == 4); run_(100000); ok("into its first build and drop, never past full", st_item >= 4 && !over);
    { int was; press(st_B_ARP); hold(st_B_SAVE); fm1_in.enc_steps[0] = 3; app_frame(fm1_ms += 40); let(st_B_SAVE); was = (int)st_g.b.used; fm1_in.enc_steps[5] = 1; app_frame(fm1_ms += 40); ok("ARP, a bar, KNOB 4: locked", (int)st_g.b.used > was); for (i = 0; i < 12; i++) { fm1_in.enc_steps[1] = (int16_t)(i % 3 ? 1 : 0); fm1_in.enc_steps[2] = 1; app_frame(fm1_ms += 40); audio(40); } ok("  and other versions, never past full", !over); press(st_B_HOME); }
    press(st_B_GLO); ok("GLO: PERFORM", st_page_ == st_PG_PERF); press(st_B_REC); run_(3000); key(0, 40); ok("a key takes the drums out", st_pf_out == 1); run_(9000); fm1_in.notes_pressed |= 1u << 26; fm1_in.notes |= 1u << 26; app_frame(fm1_ms); run_(5000); ok("a build while it is held", st_pf_build == 1); fm1_in.notes = 0; app_frame(fm1_ms); run_(5000); ok("  and the drop brings them back", !st_pf_out && !st_pf_build && !over); press(st_B_REC); ok("REC again: it is the song's order", !st_pf_rec && st_g.how[0] == st_I_LIVE && st_g.nchain > 1); press(st_B_HOME);
    if (st_run) press(st_B_PLAY); hold(st_B_SAVE); press(st_B_ARP); let(st_B_SAVE); ok("SAVE + ARP: ANSWER", st_g.an_on == 1);
    press(st_B_HOME); for (i = 0; i < 4; i++) { static const unsigned K[4] = {7, 11, 9, 7}; key(K[i], 200); } peak = 0; for (i = 0; i < 60 && st_get(st_V_ASTATE, 0) < 2; i++) run_(40); ok("a phrase, a pause: an answer", st_get(st_V_ASTATE, 0) == 2); run_(1500); ok("that sounds", peak > .03f && !over);
    for (i = 0; i < 4; i++) { unsigned k; for (k = 0; k < (unsigned)st_sounds((int)i + 1); k++) { st_set(st_V_PART, 0, (int)i + 1); st_set(st_V_SOUND, 0, (int)k); key(5, 120); } } ok("every sound of every part, never past full", !over);
    st_go(0, 0, 0); usb.config = 1; run_(200); { unsigned w = mo_w, c = 0, n = 0; mo_r = mo_w; for (i = 0; i < 5; i++) st_set(st_V_PLAYS, (int)i, 1); st_set(st_V_CLOCK, 0, 1); press(st_B_PLAY); for (i = 0; i < 50; i++) { run_(40); while (mo_r != mo_w) { unsigned q = midi_out_q[mo_r++ % 64u] >> 8 & 255u; c += q == 0xF8u; n += (q & 0xF0u) == 0x90u; } } (void)w; ok("a computer gets the notes and the clock", n > 10 && c > 40); press(st_B_PLAY); mo_r = mo_w; st_set(st_V_CLOCK, 0, 0); }
    midi_enqueue(0xFu | 0xFAu << 8, 2u); audio(5); for (i = 0; i < 24; i++) { midi_enqueue(0xFu | 0xF8u << 8, 2u); audio(20); mo_r = mo_w; } ok("a clock by TRS starts it", st_run && st_ext_ && st_at_ > 1); midi_enqueue(0xFu | 0xFCu << 8, 2u); run_(80); ok("  and stops it", !st_run);
    st_set(st_V_PART, 0, 3); midi_enqueue(9u | 0x90u << 8 | 64u << 16 | 100u << 24, 2u); audio(40); { int on = 0; for (i = 0; i < st_VOICES; i++) on |= st_v[i].on && st_v[i].live == 2 && st_v[i].n == 64; ok("a keyboard by TRS plays", on); } midi_enqueue(8u | 0x80u << 8 | 64u << 16, 2u); run_(200); ok("  and is heard as your playing", st_caps == 1 && !st_cap[0].open);
    hold(st_B_HOME); run_(500); let(st_B_HOME); ok("HOME held: the settings", st_menu_ == st_ME_LIST); st_row_ = st_ROW_USB; fm1_in.enc_steps[3] = 2; app_frame(fm1_ms += 40); app_usb_host(); ok("USB as a host is asked for", uh.want); fm1_in.enc_steps[3] = -2; app_frame(fm1_ms += 40); app_usb_host(); ok("  and given back", !uh.want); { unsigned short was = scr[0]; hold(st_B_SAVE); press(st_B_GLO); let(st_B_SAVE); run_(2000); ok("SAVE + GLO: day, the paper is light", st_day_ && scr[239 * 240 + 239] != 0); (void)was; hold(st_B_SAVE); press(st_B_GLO); let(st_B_SAVE); } press(st_B_HOME); ok("HOME tapped: home", !st_menu_ && st_page_ == st_PG_SONG); for (i = 0; i < 5; i++) st_set(st_V_PLAYS, (int)i, 0);
    st_crow_is(1, 1); st_set(st_V_PLAYS, 1, 3); { uint8_t b[256]; uint32_t n, all = 0; press(st_B_PLAY); for (i = 0; i < 60; i++) { audio(20); if (crow_wants()) { n = crow_take(b, 255); b[n < 255 ? n : 255] = 0; if (!all) ok("crow is reset first", !strncmp((char *)b, "crow.reset()", 12)); all += n; } } ok("and plays the bass", all > 60); press(st_B_PLAY); } st_set(st_V_PLAYS, 1, 0); st_crow_is(0, 0);
    midi_enqueue(11u | 0xB0u << 8 | 35u << 16 | 0u << 24, 2u); run_(80); ok("a 16n by TRS: the lead's level", st_g.level[3] == 0); midi_enqueue(11u | 0xB0u << 8 | 35u << 16 | 100u << 24, 2u); run_(80); ok("  and up again", st_g.level[3] == 79);
    { int o = st_oct_; hold(st_B_OCTU); run_(700); ok("OCT+ held: help", st_octu_ && st_octu_t >= .4f); let(st_B_OCTU); ok("  and no octave", st_oct_ == o); press(st_B_OCTU); ok("  tapped, an octave", st_oct_ == o + 1); }
    {   /* the FM-1's own settings, on the settings list, and kept */
        #define ROW_TO(r, d) do { st_row_ = (r); fm1_in.enc_steps[3] = (int16_t)(d); app_frame(fm1_ms += 200); } while (0)
        int k; hold(st_B_HOME); run_(500); let(st_B_HOME); ok("the settings again", st_menu_ == st_ME_LIST);
        ROW_TO(st_ROW_ACCEL, -1); ok("KNOB ACCEL off", !st_own_accel); ROW_TO(st_ROW_ACCEL, 1); ok("  and on", st_own_accel); ROW_TO(st_ROW_LIGHTS, 1); ok("LIGHTS: HIGH", st_own_lights == 3); ROW_TO(st_ROW_DARK, 1); ok("SCREEN OFF: 5 MIN", st_own_dark == 1);
        ROW_TO(st_ROW_POWER, 1); ok("BATTERY is only to read", st_own_lights == 3 && st_own_dark == 1); for (k = 0; k < 6 && dev_st == DEV_ON; k++) app_frame(fm1_ms += 60000u); ok("  untouched for five minutes: dark", dev_st == DEV_OFF && k == 5);
        { int was = st_row_; for (k = 0; k < 5; k++) app_frame(fm1_ms += 40); fm1_in.enc_steps[0] = 1; for (k = 0; k < 20; k++) app_frame(fm1_ms += 40); ok("  a knob wakes it, and does nothing else", dev_st == DEV_ON && st_row_ == was); }
        ROW_TO(st_ROW_DARK, -1); ROW_TO(st_ROW_LIGHTS, -1); ok("  and back", !st_own_dark && st_own_lights == 2); press(st_B_HOME); run_(200);
    }
    #define STEP_ ((int)st_steps_)
    {   /* one clock at a time, and in step after a Stop inside a 16th (the audit of 2026-12-31) */
        #define RT_(st, from) midi_enqueue(0xFu | (unsigned)(st) << 8, from)
        #define PULSES_(n, both) do { int z_; for (z_ = 0; z_ < (n); z_++) { RT_(0xF8, 2u); audio(10), fm1_ms += 10; if (both) RT_(0xF8, 1u); audio(10), fm1_ms += 10; if (STEP_ != was_) { was_ = STEP_; got_++; } } } while (0)
        int was_, got_ = 0, cut; audio(1000); RT_(0xFA, 2u); was_ = STEP_; PULSES_(48, 0); got_ = 0; PULSES_(96, 0); ok("a clock by TRS: 16 steps in 96 pulses", got_ == 16);
        got_ = 0; PULSES_(96, 1); ok("  one by USB as well: still 16", got_ == 16); RT_(0xFA, 1u); RT_(0xFC, 1u); audio(5); got_ = 0; PULSES_(96, 0); ok("  its Start and Stop change nothing meanwhile", got_ == 16);
        for (cut = 1; cut < 6; cut++) { int k, at = -1; RT_(0xFA, 2u); audio(5); PULSES_(48 + cut, 0); RT_(0xFC, 2u); audio(10), fm1_ms += 10; was_ = STEP_; RT_(0xFB, 2u); for (k = 0; k < 12 && at < 0; k++) { got_ = 0; PULSES_(1, 0); if (got_) at = k; } if (at != 6 - cut) { printf("     cut at %d: the next step on pulse %d\n", cut, at); break; } } ok("  Continue after a Stop inside a 16th: in step", cut == 6);
        midi_enqueue(0x3u | 0xF2u << 8 | 37u << 16, 2u); audio(5); ok("  Song Position: 37 sixteenths in", st_steps_ == 37); RT_(0xFB, 2u); audio(5); was_ = STEP_; got_ = 0; PULSES_(96, 0); ok("  and Continue goes on from there", got_ == 16 && st_steps_ == 37 + 16);
        RT_(0xFC, 2u); audio(2000);
    }
    {   /* the travelling phrase, through the platform's own SysEx (src/travel.c): taken, asked for again, and two in one go: the second is let be */
        static const unsigned char IN_[] = {240, 125, 84, 80, 2, 0, 1, 1, 0, 20, 2, 41, 5, 3, 0, 62, 2, 40, 6, 65, 2, 80, 9, 69, 3, 120, 247}, ASK_[] = {240, 125, 84, 80, 1, 247}; unsigned char m_[200]; unsigned k_, n_; int t_;
        #define WIRE_(b, n) for (k_ = 0; k_ < (n); k_++) app_sysex_byte((b)[k_])
        #define BACK_() do { n_ = 0; for (t_ = 0; t_ < 6; t_++) app_service(fm1_ms); while (so_r != so_w) { const unsigned q_ = sx_out_q[so_r++ % 64u], c_ = q_ & 15u, w_ = c_ == 4 || c_ == 7 ? 3 : c_ == 6 ? 2 : 1; for (k_ = 0; k_ < w_; k_++) m_[n_++] = (unsigned char)(q_ >> (8 + 8 * k_)); } } while (0)
        usb.config = 1; if (st_run) st_go(0, 0, 0); st_pf_rec = 0; st_sv_ask = 0.f; st_page_ = st_PG_SONG; st_menu_ = 0; st_g.part = st_LEAD; so_r = so_w; WIRE_(IN_, sizeof IN_); WIRE_(ASK_, sizeof ASK_); BACK_();
        ok("a phrase by SysEx: part 0 arrived, taken; what came before it was read is dropped", n_ == 14 && m_[4] == 0x12 && !m_[5] && m_[11] == 0x13 && !m_[12] && st_g.s[st_g.cur].p[st_g.part].ph.n == 3 && st_g.s[st_g.cur].p[st_g.part].ph.e[2].at == 9 && st_g.s[st_g.cur].p[st_g.part].ph.e[2].n == 69);
        WIRE_(ASK_, sizeof ASK_); BACK_(); ok("  and sent back", n_ == sizeof IN_ && m_[4] == 0x11 && m_[14] == 0 && m_[15] == 62 && m_[18] == 6 && m_[22] == 9 && m_[23] == 69);
        { static unsigned char big_[100]; big_[0] = 0xF0; big_[1] = 0x7D; big_[2] = 'T'; big_[3] = 'P'; big_[4] = 2; big_[99] = 0xF7; WIRE_(big_, sizeof big_); BACK_(); ok("  one too long for the buffer: let be", !n_); }
    }
    hist_check();
    for (i = 0; i < 4000; i++) { r = r * 1103515245u + 12345u; switch (r >> 28 & 3) { case 0: { unsigned b = (r >> 8) % 14; if (fm1_in.buttons >> ID[b] & 1) let(b); else hold(b); break; } case 1: fm1_in.enc_steps[(r >> 8) % 7] = (int16_t)((int)(r >> 16 & 7) - 3); app_frame(fm1_ms += 40); break; default: { unsigned k = (r >> 8) % 27; if (fm1_in.notes >> k & 1) fm1_in.notes &= ~(1u << k); else { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; } app_frame(fm1_ms += 40); } } if (!(i & 3)) audio(20); }
    ok("4000 random presses, never past full", !over && !writes); puts(bad ? "FAILED" : "OK"); return bad;
}
