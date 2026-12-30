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
int main(void)
{
    unsigned i, lit = 0, r = 7; float p;
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000);
    app_boot_settings(); app_boot_state(); app_master(1024);
    ok("the identity is Strofa's", !strcmp(MELODEE_ID, "FM-1_787"));
    run_(400); for (i = 0; i < 240 * 240; i++) lit += scr[i] != 0; ok("the screen is drawn", blits > 4 && lit > 2000); ok("and silence", peak < 1e-4f);
    for (i = 0; i < 7; i++) { static const unsigned K[7] = {4, 7, 11, 9, 7, 6, 4}; key(K[i], i == 6 ? 900 : 440); } ok("the keys sound", peak > .05f);
    press(st_B_REC); ok("REC keeps the tune", st_g.s[0].p[st_LEAD].ph.n == 7 && st_run); ok("in its key", st_g.key == 9 && st_g.scale == 1);
    press(st_B_SEQ); press(st_B_SEQ); ok("SEQ grows it", st_g.s[0].bars == 8);
    press(st_B_FX); key(9, 40); ok("FX, then the ninth white key: a whole song", st_song_ && st_g.nchain == 8); peak = 0; run_(20000); p = peak; ok("it plays, and never past full", p > .2f && !over); ok("nothing was written to flash", !writes);
    press(st_B_FX); key(14, 40); ok("FX, then high G: a club track", st_song_ && st_g.nchain == 14 && st_g.loop == 4); run_(100000); ok("into its first build and drop, never past full", st_item >= 4 && !over);
    if (st_run) press(st_B_PLAY); hold(st_B_SAVE); press(st_B_ARP); let(st_B_SAVE); ok("SAVE + ARP: ANSWER", st_g.an_on == 1);
    press(st_B_HOME); for (i = 0; i < 4; i++) { static const unsigned K[4] = {7, 11, 9, 7}; key(K[i], 200); } peak = 0; for (i = 0; i < 60 && st_get(st_V_ASTATE, 0) < 2; i++) run_(40); ok("a phrase, a pause: an answer", st_get(st_V_ASTATE, 0) == 2); run_(1500); ok("that sounds", peak > .03f && !over);
    for (i = 0; i < 4; i++) { unsigned k; for (k = 0; k < st_SOUNDS; k++) { st_set(st_V_PART, 0, (int)i + 1); st_set(st_V_SOUND, 0, (int)k); key(5, 120); } } ok("every sound of every part, never past full", !over);
    hold(st_B_HOME); run_(700); ok("HOME held: the buttons and the load", st_help_); let(st_B_HOME);
    for (i = 0; i < 4000; i++) { r = r * 1103515245u + 12345u; switch (r >> 28 & 3) { case 0: { unsigned b = (r >> 8) % 14; if (fm1_in.buttons >> ID[b] & 1) let(b); else hold(b); break; } case 1: fm1_in.enc_steps[(r >> 8) % 7] = (int16_t)((int)(r >> 16 & 7) - 3); app_frame(fm1_ms += 40); break; default: { unsigned k = (r >> 8) % 27; if (fm1_in.notes >> k & 1) fm1_in.notes &= ~(1u << k); else { fm1_in.notes |= 1u << k; fm1_in.notes_pressed |= 1u << k; } app_frame(fm1_ms += 40); } } if (!(i & 3)) audio(20); }
    ok("4000 random presses, never past full", !over && !writes); puts(bad ? "FAILED" : "OK"); return bad;
}
