/* SPDX-License-Identifier: GPL-3.0-only
 * The songs' saving, through the firmware's own main loop and flash driver on a simulated chip (tests/app_host.py). Each power-on is a fresh process; the chip
 * is shared memory. After Achuma's. */
#include <stdio.h>
#include <sys/mman.h>
#include <sys/wait.h>
#define _STDINT_H 1
#define _GCC_STDINT_H 1
#define _GCC_WRAP_STDINT_H 1
extern int fork(void); extern void _exit(int);
static struct { unsigned char nor[0x100000], file[8000], song[16384]; int cut, ops, erases, bad, nfile; } *C;      /* cut: the power goes at this operation */
#define SXQ 64u                                            /* usb.c's */
unsigned sim_room = 100000; static unsigned sr = 1;
static unsigned rnd_(void) { sr ^= sr << 13; sr ^= sr >> 17; sr ^= sr << 5; return sr; }
static int dead_(void) { return C->cut && ++C->ops >= C->cut; }
int sim_erase(unsigned off) { int d = dead_(); unsigned i; if (off != 0xF9000u) C->bad++; for (i = 0; i < 4096; i++) C->nor[off + i] = d ? (unsigned char)(C->nor[off + i] | rnd_()) : 0xFF; C->erases++; if (d) _exit(99); return 0; }
int sim_prog(unsigned off, const unsigned char *p, unsigned n) { int d = dead_(); unsigned i; if (off < 0xF9000u || off + n > 0xF9F00u) C->bad++; for (i = 0; i < (d ? n / 2 : n); i++) C->nor[off + i] &= p[i]; if (d) _exit(99); return 0; }
int sim_read(unsigned off, unsigned char *p, unsigned n) { unsigned i; for (i = 0; i < n; i++) p[i] = C->nor[off + i]; return 0; }
void sim_blit(unsigned x, unsigned y, unsigned w, unsigned h, const unsigned short *px) { (void)x; (void)y; (void)w; (void)h; (void)px; }
static int fails, died, broke; static void ok(const char *n, int v) { if (!v) { fails = 1; printf("FAIL %s\n", n); } }
#define BOOT(...) do { int st_, p_; fflush(stdout); C->ops = 0; if (!(p_ = fork())) { power_on(); __VA_ARGS__; fflush(stdout); _exit(fails); } waitpid(p_, &st_, 0); died = WIFEXITED(st_) && WEXITSTATUS(st_) == 99; if (!died && !(WIFEXITED(st_) && !WEXITSTATUS(st_))) { broke = 1; printf("  (line %d: %x)\n", __LINE__, st_); } } while (0)
static void frame(void) { int o[64]; int k; for (k = 0; k < 55; k++) app_audio_block(o, 32, 0); fm1_ms += 40; app_service(fm1_ms); app_frame(fm1_ms); }
static void wait_(int ms_) { for (; ms_ > 0; ms_ -= 40) frame(); }
static void power_on(void) { fm1_ms = 1000; app_boot_settings(); app_boot_storage(); app_boot_state(); app_master(1024); usb.config = 1; wait_(400); }
static const unsigned ID[14] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
static void hold(int b) { fm1_in.pressed |= 1u << ID[b]; fm1_in.buttons |= 1u << ID[b]; frame(); }
static void let(int b) { fm1_in.buttons &= ~(1u << ID[b]); frame(); }
static void tap(int b) { hold(b); let(b); }
static void with(int b) { hold(st_B_SAVE); tap(b); let(st_B_SAVE); }
static void key(unsigned k, int ms_) { fm1_in.notes_pressed |= 1u << k; fm1_in.notes |= 1u << k; wait_(ms_); fm1_in.notes &= ~(1u << k); frame(); }
static int says(const char *s) { return st_say_t > 0 && !strcmp(st_say_, s); }
static void tune(int from) { int i; for (i = 0; i < 5; i++) key((unsigned)(from + i * 7 % 12), 200); tap(st_B_REC); tap(st_B_PLAY); wait_(2000); }
static const unsigned W[8] = {0, 2, 4, 6, 7, 9, 11, 12};                 /* the white keys */
static void keep(void) { memcpy(C->song, &st_g, sizeof st_g); }
static int same(void) { return !memcmp(C->song, &st_g, sizeof st_g); }
static void to_fm1(const unsigned char *m, int n) { int i; for (i = 0; i < n; i++) app_sysex_byte(m[i]); }
static int from_fm1(unsigned char *m) { static int at; int k; while (so_r != so_w) { unsigned q = sx_out_q[so_r++ % SXQ]; int cin = q & 15, n = cin == 4 || cin == 7 ? 3 : cin == 6 ? 2 : 1; for (k = 0; k < n; k++) m[at++] = (unsigned char)(q >> (8 + 8 * k)); if (cin != 4) { k = at; at = 0; return k; } } return 0; }
static int answer(unsigned char *m, int cmd) { int i, n; for (i = 0; i < 40; i++) { if ((n = from_fm1(m)) && m[4] == cmd) return n; if (!n) app_service(fm1_ms); } return 0; }
static int restore(int over) { unsigned char m[100], e[7] = {0xF0, 0x7D, 'S', 'T', 3, 1, 0xF7}; int at = 0; while (at < C->nfile) { to_fm1(C->file + at, 72); if (!answer(m, 0x12)) return -1; at += 72; } if (over) to_fm1(e, 7); else { e[5] = 0xF7; to_fm1(e, 6); } return answer(m, 0x13) ? m[5] : -1; }
static void other(void) { unsigned i; for (i = 0; i < 4096; i++) C->nor[0xF9000 + i] = i < 3840 ? (unsigned char)(i * 7 + 1) : 0xFF; memcpy(C->nor + 0xF9000, "RLP1", 4); }
static void blank(void) { unsigned i; for (i = 0; i < 4096; i++) C->nor[0xF9000 + i] = 0xFF; }
int main(int argc, char **argv)
{
    int k, lost = 0, whole = 0;
    if (mmap((void *)0x10000, 0x200000, 3, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED) { puts("no low memory"); return 1; }
    memset((void *)0x10000, 0xFF, 0x200000); C = mmap(0, sizeof *C, 3, MAP_SHARED | MAP_ANONYMOUS, -1, 0); memset(C->nor, 0xFF, sizeof C->nor);
    BOOT(ok("an empty chip: nothing written", !C->erases && !st_g.slot); tune(4); tap(st_B_SEQ); st_enc(5, 1); tap(st_B_SEQ); key(14, 40); tap(st_B_PLAY); wait_(1800); ok("stopped, unsaved: SAVE is lit", st_dirty); tap(st_B_SAVE); wait_(80); ok("SAVE: written, as song 1", C->erases == 1 && says("SAVED AS SONG 1") && st_g.slot == 1 && !st_dirty); keep());
    BOOT(ok("power off and on: the same song", same() && st_g.nchain == 14); ok("  and nothing to undo", !st_undos); C->erases = 0; tap(st_B_PLAY); wait_(1000); st_enc(6, 9); keep(); tap(st_B_SAVE); ok("SAVE while playing: it waits", says("SAVES ON STOP")); wait_(3000); st_enc(6, 9); ok("  and writes nothing", !C->erases); tap(st_B_PLAY); wait_(800); ok("  nor just after the stop", !C->erases); wait_(1500); ok("  then it does", C->erases == 1));
    BOOT(ok("what was saved is what there was when SAVE was pressed", same()); C->erases = 0; with(st_B_ARP); with(st_B_OCTD); wait_(2000); ok("SAVE with a button: no save", !C->erases));
    BOOT(with(st_B_SEL); ok("SAVE + SEL: the songs", st_page_ == st_PG_SONGS && st_filled(0) && !st_filled(1)); key(W[1], 40); ok("an empty one: a new song", st_g.slot == 2 && !st_g.s[0].p[st_LEAD].ph.n); tune(7); keep(); tap(st_B_SAVE); wait_(80); ok("  kept as song 2", says("SAVED AS SONG 2")); with(st_B_SEL); key(W[0], 40); ok("song 1 again", st_g.slot == 1 && st_g.nchain == 14); with(st_B_OCTD); ok("  undo goes back to 2, and to its place", same()); with(st_B_SEL); hold(st_B_SAVE); key(W[4], 40); let(st_B_SAVE); wait_(80); ok("SAVE + key: a copy, in 5", st_filled(4) && st_g.slot == 5));
    BOOT(ok("the last one open is back", st_g.slot == 5 && st_filled(0) && st_filled(1)); with(st_B_SEL); tap(st_B_REC); ok("REC asks", st_filled(4)); tap(st_B_REC); wait_(80); ok("  twice: cleared", !st_filled(4) && !st_g.slot && st_filled(1)));
    BOOT(ok("cleared for good, the others there", !st_filled(4) && st_filled(0) && st_filled(1) && !st_g.slot); unsigned char m[100]; unsigned char q[6] = {0xF0, 0x7D, 'S', 'T', 1, 0xF7}; to_fm1(q, 6); ok("a backup", answer(m, 0x10) && m[6] == 69); C->nfile = 0; for (k = 0; k < 69; k++) { int n = answer(m, 0x11); if (n != 72) { ok("  a chunk", 0); break; } m[4] = 2; memcpy(C->file + C->nfile, m, 72); C->nfile += 72; });
    blank(); BOOT(ok("restored on an empty FM-1", restore(0) == 0 && st_filled(0) && st_filled(1)); ok("  a damaged file is refused", (C->file[1000] ^= 1, restore(0) == 1)); C->file[1000] ^= 1);
    other(); C->erases = 0;
    BOOT(ok("another firmware's data: a fresh song", !st_g.slot && !st_filled(0)); ok("  a restore asks", restore(0) == 4 && !C->erases); tune(3); tap(st_B_SAVE); wait_(200); ok("  SAVE asks", st_sv_ask > 0 && !C->erases); tap(st_B_SEQ); ok("  another button leaves it, and does nothing else", st_sv_ask <= 0 && st_g.s[0].bars == 2 && !C->erases && C->nor[0xF9000] == 'R'); tap(st_B_SAVE); wait_(17000); ok("  left alone it goes away", st_sv_ask <= 0 && !C->erases); tap(st_B_SAVE); tap(st_B_SAVE); wait_(200); ok("  SAVE twice: replaced", C->erases == 1 && says("SAVED AS SONG 1")); keep());
    BOOT(ok("  and there at the next power-on", same()));
    BOOT(ok("the FM-1's own settings, as they come", st_own_accel == 1 && st_own_lights == 2 && !st_own_dark); st_own_accel = 0; st_own_lights = 5; st_own_dark = 3; st_dirty = 1; tap(st_B_SAVE); wait_(200));
    BOOT(ok("  kept", !st_own_accel && st_own_lights == 5 && st_own_dark == 3 && same()));
    other(); BOOT(ok("restored over it, with a yes", restore(1) == 0 && st_filled(1)));
    for (k = 1; k < 40; k++) {                               /* the power goes at each operation of a save over good songs */
        blank(); C->cut = 0; BOOT(tune(4); tap(st_B_SAVE); wait_(80));
        C->cut = k; BOOT(st_enc(6, 9); keep(); tap(st_B_SAVE); wait_(200)); C->cut = 0; if (!died) break;
        BOOT(if (st_g.slot) { ok("  after a cut: whole, or nothing", st_g.s[0].p[st_LEAD].ph.n == 5); } else C->bad += 0; if (!st_g.slot) C->ops = -1; tune(3); tap(st_B_SAVE); tap(st_B_SAVE); wait_(200); ok("  and it can save again", st_g.slot)); if (C->ops == -1) lost++; else whole++;
    }
    if (argc > 1) { FILE *f = fopen(argv[1], "rb"); C->nfile = f ? (int)fread(C->file, 1, 69 * 72, f) : 0; blank(); C->cut = 0; BOOT(ok("a file from the browser version", restore(0) == 0 && st_filled(0)); printf("the browser's file: song 1 %s, open now %d\n", st_line_[0], st_g.slot)); }
    printf("cut at %d points: %d lost, %d whole, never half\n", k - 1, lost, whole); ok("it wrote only in its sector", !C->bad); puts(broke || fails ? "FAILED" : "save OK"); return broke || fails;
}
