/* Strofa: a song grown from your own phrases. Portable C11 as Tessera's family wants it: no libm, no malloc, no double,
 * no 64-bit division. GPL-3.0-only.
 *
 * You play a phrase into one of five parts and keep it. The other parts fit themselves to it. A section grows from two
 * bars to four to eight, as phrase, answer, phrase, ending. Other sections are made from the first, and a chain of them
 * is the song. What was played is never written over: everything else is worked out again from it (compose.c, bake). */
typedef unsigned char u8; typedef signed char i8; typedef unsigned short u16; typedef unsigned int u32; 
#ifndef STROFA_FM1
typedef u8 uint8_t;
#endif
#ifdef __wasm__
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = (u8)c; return d; }
#elif !defined STROFA_FM1
void *memcpy(void *, const void *, __SIZE_TYPE__); void *memset(void *, int, __SIZE_TYPE__);
#endif
#ifndef EXPORT                                               /* the FM-1's app (app/app.c) has its own of these */
#define EXPORT(n) __attribute__((export_name(#n)))
#define ST_POOL                                              /* large, in the FM-1's large memory */
#define ST_HOT                                               /* sound, run from its fast memory */
#define ST_LOCK()                                            /* between these the sound's interrupt waits */
#define ST_FREE()
#define ST_FENCE()
#define ST_SEND(st, a, b) web_send(st, a, b)
#define ST_LOOP __attribute__((noinline))                      /* a drum circuit's loop, and its tables, in what is left of the fast program memory */
#define ST_TABLE
#define ST_BLOCK 2048
#define ST_BUILD "BROWSER"
#endif
enum { DRUMS, BASS, PADS, LEAD, COUNTER, PARTS, SECS = 4, BARS = 8, NOTES = 72, BAKED = 200, CHAIN = 32, SOUNDS = 19, PADS_N = 23, SND_N = 23, KITS = 12, SYN = 20, FXS = 12, LAYERS = 3 };
enum { K_OWN, K_CONTRAST, K_LIFT, K_BREAK };                 /* how a section was made; K_OWN: played, or the first */
enum { I_WHOLE, I_INTRO, I_OUTRO, I_BEATS, I_GROOVE, I_RIDE, I_BREAK, I_BUILD, I_DROP, I_OUT, I_LIVE, HOWS };      /* how the chain plays a section: a song's three, then a track's (play.c, LAYER) */
enum { Q_OFF, Q_SNAP, Q_WHITE, Q_ALL, Q_CHRD, Q_HARM, QNTS };      /* how the keys meet the scale (keys.c) */
enum { M_SUGG, M_ALL, M_BEAT, M_NOTES };
enum { MINE = 0x80 };                                        /* in a baked note's vel: exactly as it was played */
typedef struct { u8 at : 7, ta : 1, len : 7, tb : 1, n : 7, tc : 1, vel; } ev_t;      /* sixteenths from the start; a MIDI note; 1..127. ta, tb, tc and vel's lowest bit: how far off the grid it was played (feel.c, off_) */
#define EV_(a_, l_, n_, v_) {.at = (u8)(a_) & 127u, .len = (u8)(l_) & 127u, .n = (u8)(n_) & 127u, .vel = (u8)(v_)}
typedef struct { u8 n, bars; ev_t e[NOTES]; } phrase_t;
typedef struct { u8 mine, on, stray, seed, grid; phrase_t ph; } part_t;       /* mine: what of ph is played: M_SUGG nothing (it is kept all the same), M_ALL, M_BEAT its rhythm on notes made up, M_NOTES its notes on a rhythm made up. An odd one's notes are yours. grid: which place each goes to, 0 the nearest sixteenth, 1 eighth, 2 beat (feel.c, yours) */
typedef struct { u8 used, kind, bars, cseed, bank, x, y, dens; part_t p[PARTS]; } sec_t;
enum { CELLS = SECS * PARTS * BARS, HELD = 800, BAR_N = 64, WAYS = 31, C_LOCK = 1, C_OWN = 2, CH_YOURS = 128 };
typedef struct { u8 way[CELLS], bend[CELLS], flag[CELLS], id[CELLS], ch[SECS * BARS]; u16 used; ev_t pool[HELD]; } bars_t;      /* a part's bars, one by one (bars.c) */
typedef struct { u8 ver, key, scale, own_key, cur, part, bpm, swing, nchain, chain[CHAIN], how[CHAIN], sound[PARTS], level[PARTS]; sec_t s[SECS]; u8 loop; i8 tone[PARTS], shape[PARTS], room[PARTS]; u8 an_on, an_by, an_vary, an_times, an_wait, slot, tune; i8 syn[PARTS][SYN], fx[FXS]; u8 live[4]; u8 perc[LAYERS][5], perc_miss; bars_t b; u8 play[CHAIN], span[CHAIN]; u8 hear[4]; u8 rhyme[SECS]; i8 oct[PARTS]; u8 tied; u8 pr_on, pr_n, pr_c[8], pr_t[8]; u8 riff[PARTS][4]; i8 key_by; u8 dr_way, dr_fill, dr_turn; i8 dr_lev[4]; u16 dr_own[CHAIN]; u8 dr_move; } song_t;      /* dr_move: MOVE (spot.c). dr_: the drums by groups: how they come in, the fill, the turn, each one's level from 100, and each block's own (groups.c, ways.c). key_by: how far what was played has been moved with the key (transpose.c). riff: a line's four (riff.c). pr_: the progression (prog.c): on, how many, and each one's place among the scale's chords, its type and bars. tied: the pads' shared notes are held over (tie.c). oct: how many octaves a part is moved as it is heard, its notes as they were (moved_()). rhyme: each section's (rhyme.c). hear: LISTEN's four (listen.c). play, span: of a block kept from a performance, who is heard, and which bars of its section (perform.c). live: FEEL, TOUCH, LIFE, DRIFT, 0 to 100 (feel.c). loop: 0, chords that go somewhere and come home; 1, 2, 4: so many bars of them, round and round. (New things go at the end: an older song is then this one, cut short) */
static song_t g;                                             /* the whole song: the one thing that is saved, and undone. slot: which of the eight it is, from 1; 0, none yet */
/* What is worked out from it, a block a section: its notes, its chords and their types; off, ver: the progression's bar it is for, and the state of the song (round.c). Six blocks: the four that
 * are played (rb), one for the next round of whichever section comes next (xb), and one being written (wb), the main loop's alone. A block that is whole changes places with the one it is for */
typedef struct { ev_t e[PARTS][BAKED]; u8 n[PARTS], c[BARS], t[BARS], dr; int off; u32 ver; } baked_t;      /* (dr: which groups of drums it has) */
static baked_t six_[SECS + 2] ST_POOL; static baked_t *volatile rb[SECS] = {&six_[0], &six_[1], &six_[2], &six_[3]}, *volatile xb = &six_[4], *wb = &six_[5]; static volatile int xb_of = -1; static int wb_of = -1;      /* xb_of, wb_of: which section's */
#define baked_of(s) ((s) == wb_of ? wb : rb[s])
#define bk(s) baked_of(s)->e
#define bn(s) baked_of(s)->n
#define chord(s) baked_of(s)->c
#define ctype(s) baked_of(s)->t

static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static int iabs(int v) { return v < 0 ? -v : v; }
static u32 rng = 1;
static u32 rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static int pick(int n) { return (int)((rnd() >> 8) % (u32)n); }
static int chance(int pct) { return pick(100) < pct; }
static void seed(u32 a, u32 b, u32 c) { rng = (a * 0x9E3779B1u) ^ (b * 0x2C1B3C6Du + 77u) ^ (c * 0x85EBCA6Bu + 1u); if (!rng) rng = 1; for (int i = 0; i < 6; i++) rnd(); }

#ifndef STROFA_FM1
static void web_send(int st, int a, int b);
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "host.c"
#include "gear.h"
#include "faders.c"
#pragma clang diagnostic pop
#include "feel.c"
#include "compose.c"
#include "sound.c"
#include "play.c"
#include "look.c"
#include "screen.c"
#include "mark.h"
#include "panel.c"
#include "phrase.c"
static int dirty_(void) { return dirty = 1; }
