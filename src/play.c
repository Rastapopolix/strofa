/* Playing it: the clock, the chain, what is heard when; the keys, and keeping what they played; and every change to the song. Part of strofa.c's unit. */
enum { UNDOS = 64, UNDO_N = 28672, CAPS = 256 };
static u8 past[UNDO_N] ST_POOL; static u16 past_n[UNDOS]; static u8 past_slot[UNDOS]; static int undos;      /* the songs before, packed as they are saved, the oldest first; how long each is, and its place among the eight | which song it was << 4 */
static u8 song_no; static volatile u8 gc_quiet;              /* which song this is, 0 to 15: another number after each one opened or begun, so a step back to another song is known. gear_cc.c: 1 wait, 2 send nothing of what has changed */
static int packed_into(u8 *to, int room); static int song_in(const u8 *d, int n, song_t *q); static song_t sv_t ST_POOL;
static int run, song_, item, at_, ended; static float left_, free_;
static u32 pr_next, pr_now; static u32 steps_, begun;                                    /* sixteenths since PLAY; and when this section, or item, began */
typedef struct { float t, len; u8 n, vel, open; } cap_t;
static cap_t cap[CAPS] ST_POOL; static int caps, cap_run, keep_ = 2; static float late;

enum { CK_OFF, CK_SOUND, CK_LIGHT, CK_BOTH, CKS };
static u8 own_click, own_count = 1;      /* CLICK and COUNT-IN, below */
static int dirty_(void); static void crow_boot(void); static void num(char *d, int n);
static int past_end(int k) { int n = 0; for (int i = 0; i < k; i++) n += past_n[i]; return n; }
/* what was undone waits at the other end of past[], the next to redo first, till something else changes (mark) */
static u16 redo_n[UNDOS]; static u8 redo_slot[UNDOS]; static int redos, redo_at = UNDO_N;
static void mark_on(void)                                    /* this song is a step of undo. No room: the oldest goes */
{
    (void)dirty_(); for (;;) {
        const int at = past_end(undos), n = undos < UNDOS ? packed_into(past + at, redo_at - at) : 0; if (n) { past_n[undos] = (u16)n; past_slot[undos++] = (u8)(g.slot | song_no << 4); return; } if (!undos) return;
        const int f = past_n[0]; for (int i = f; i < at; i++) past[i - f] = past[i]; undos--; for (int i = 0; i < undos; i++) { past_n[i] = past_n[i + 1]; past_slot[i] = past_slot[i + 1]; }
    }
}
static void mark(void) { redos = 0; redo_at = UNDO_N; mark_on(); }
static volatile int ext_;
static void tempo_(void) { if (ext_) return; spb = rate * 15.f / (float)g.bpm; }
static void there_(int slot) { sv_t.slot = (u8)(slot & 15); int c = g.cur, p = g.part; ST_LOCK(); g = sv_t; if (song_no != slot >> 4) { song_no = (u8)(slot >> 4); gc_quiet = 2; } if (item >= g.nchain) item = 0; ST_FREE(); if (g.s[c].used) g.cur = (u8)c; g.part = (u8)p; tempo_(); bake(); }      /* the song in sv_t, where you are */
EXPORT(undo) int undo(void)
{
    if (!undos) return 0; undos--; if (!song_in(past + past_end(undos), past_n[undos], &sv_t)) return 0; const int slot = past_slot[undos], at = past_end(undos), n = redos < UNDOS ? packed_into(past + at, redo_at - at) : 0;
    if (n) { redo_at -= n; for (int i = n - 1; i >= 0; i--) past[redo_at + i] = past[at + i]; redo_n[redos] = (u16)n; redo_slot[redos++] = (u8)(g.slot | song_no << 4); } else { redos = 0; redo_at = UNDO_N; }
    there_(slot); return 1;
}
EXPORT(redo) int redo(void)
{
    if (!redos) return 0; redos--; if (!song_in(past + redo_at, redo_n[redos], &sv_t)) { redos = 0; redo_at = UNDO_N; return 0; } redo_at += redo_n[redos]; mark_on(); there_(redo_slot[redos]); return 1;
}
EXPORT(undos_left) int undos_left(void) { return undos; }
EXPORT(mark_) void mark_(void) { mark(); }
static int sec_now(void) { return run && song_ && g.nchain ? g.chain[item % g.nchain] : g.cur; }
static void blank(int si, int kind)
{
    bars_drop(si); g.rhyme[si] = 0;
    static const u8 STRAY[PARTS] = {30, 40, 20, 35, 30}; sec_t *s = &g.s[si]; memset(s, 0, sizeof *s); s->used = 1; s->kind = (u8)kind; s->bars = si ? g.s[0].bars : 2;
    s->bank = si ? g.s[0].bank : 0; s->x = si ? g.s[0].x : 128; s->y = si ? g.s[0].y : 128; s->dens = si ? g.s[0].dens : 50; if (kind == K_CONTRAST) s->x = (u8)lim(s->x > 128 ? s->x - 70 : s->x + 70, 0, 255);
    for (int p = 0; p < PARTS; p++) { s->p[p].on = 1; s->p[p].stray = si ? g.s[0].p[p].stray : STRAY[p]; s->p[p].seed = si ? g.s[0].p[p].seed : 0; }
    if (kind == K_BREAK) s->p[COUNTER].on = 0; if (kind == K_CONTRAST) s->p[COUNTER].seed++;
}
EXPORT(fresh) void fresh(void)
{
    static const u8 LV[PARTS] = {80, 78, 70, 80, 60}; if (g.ver) mark(); gc_quiet = 1; song_no = (song_no + 1) & 15; memset(&g, 0, sizeof g); g.ver = 1; g.dr_way = DW_KICK; g.dr_move = 50; g.slot = 0; g.key = 0; g.scale = 1; g.part = LEAD; g.bpm = 96; g.an_vary = 40; g.an_times = 3; g.an_wait = 1; for (int p = 0; p < PARTS; p++) g.level[p] = LV[p]; gc_quiet = 2;
    { static const u8 LIVE[4] = {0, 40, 30, 20}; for (int i = 0; i < 4; i++) g.live[i] = LIVE[i]; } perc_new(&g); { static const u8 HEAR[4] = {HK_OFF, 60, COUNTER, 1}; for (int i = 0; i < 4; i++) g.hear[i] = HEAR[i]; } blank(0, K_OWN); g.nchain = 1; caps = 0; tempo_(); bake();
}
EXPORT(init) void init(float sr)
{
    rate = sr; { static int once; if (!once) { once = 1; fd_boot(); crow_boot(); } } float s = 0.f, c = 1.f; const float w = 6.2831853f / (TAB * 16.f); for (int i = 0; i <= TAB * 16; i++) { if (!(i & 15)) sine[i >> 4] = s; s += c * w; c -= s * w; }
    for (int i = 0; i <= TAB; i++) { reed[i] = sine[i] * .8f + sine[i * 2 % TAB] * .22f + sine[i * 3 % TAB] * .17f; reed2[i] = sine[i] * .2f + sine[i * 4 % TAB] * .06f; bars_[i] = sine[i * 2 % TAB] * .42f + sine[i * 3 % TAB] * .3f + sine[i * 4 % TAB] * .18f + sine[i * 6 % TAB] * .12f + sine[i * 8 % TAB] * .1f; }
    float f = 8.1757989f; for (int i = 0; i < 140; i++) { semi[i] = f; f *= 1.0594631f; } if (!g.ver) fresh(); tempo_();
}
EXPORT(song) song_t *song(void) { return &g; }
EXPORT(song_size) int song_size(void) { return (int)sizeof g; }
static int song_ok(const song_t *q)                          /* every number of it in its range */
{
    int ok = q->live[0] <= 100 && q->live[1] <= 100 && q->live[2] <= 100 && q->live[3] <= 100 && q->an_on < 2 && q->an_by < PARTS && q->an_times < 10 && q->an_wait && q->an_wait < 5 && q->ver == 1 && q->own_key < 2 * QNTS && q->own_key != 2 && q->slot <= 8 && q->an_vary <= 100 && q->key < 12 && q->scale < SCALES && q->tune < TUNES && knobs_ok(q) && perc_ok(q) && q->hear[0] <= HK_BAR && q->hear[1] <= 100 && q->hear[2] < PARTS && q->hear[3] < 5 && q->cur < SECS && q->part < PARTS && q->bpm >= 40 && q->bpm <= 220 && q->nchain >= 1 && q->nchain <= CHAIN && q->s[0].used && q->swing < 50 && (!q->loop || q->loop == 1 || q->loop == 2 || q->loop == 4);
    for (int i = 0; i < SECS && ok; i++) { const sec_t *s = &q->s[i]; if (!s->used) continue; ok = s->kind <= K_BREAK && (s->bars == 2 || s->bars == 4 || s->bars == 8) && s->bank < GEN_AB_N && s->dens <= 100; for (int p = 0; p < PARTS && ok; p++) { const phrase_t *f = &s->p[p].ph; ok = f->n <= NOTES && (f->n || !s->p[p].mine) && s->p[p].mine <= (p == DRUMS ? M_ALL : M_NOTES) && (!f->n || f->bars == 1 || f->bars == 2 || f->bars == 4 || f->bars == 8) && f->bars <= s->bars && s->p[p].stray <= 100 && s->p[p].grid <= 2; for (int k = 0; k < f->n && ok; k++) ok = f->e[k].at < f->bars * 16 && f->e[k].len && f->e[k].n < 128; } }
    for (int i = 0; i < SECS && ok; i++) ok = q->rhyme[i] < RHYMES;
    ok = ok && q->dr_way <= DW_MOST && q->dr_fill <= FL_MOST && q->dr_turn <= 2 && q->dr_move <= 100; for (int i = 0; i < DGS && ok; i++) ok = q->dr_lev[i] >= -100 && q->dr_lev[i] <= DR_MOST - 100; for (int i = 0; i < CHAIN && ok; i++) for (int k = 0; k < DGS && ok; k++) ok = (q->dr_own[i] >> (3 * k) & 7) < DOS;
    ok = ok && iabs(q->key_by) <= 6 && q->tied < 2 && q->pr_on < 2 && q->pr_n <= 8 && (!q->pr_on || q->pr_n); for (int i = 0; i < 8 && ok; i++) ok = q->pr_c[i] < 12 && (q->pr_t[i] & 7) < 6 && q->pr_t[i] < 64; for (int p = 0; p < PARTS && ok; p++) ok = iabs(q->oct[p]) <= (p == DRUMS ? 0 : OCTS) && (lines_(p) ? q->riff[p][RF_HITS] <= 16 && q->riff[p][RF_SHIFT] < 16 && q->riff[p][RF_WALK] <= 100 && q->riff[p][RF_TURN] <= 2 : !(q->riff[p][0] | q->riff[p][1] | q->riff[p][2] | q->riff[p][3]));
    for (int p = 0; p < PARTS && ok; p++) ok = q->sound[p] < sounds(p) && iabs(q->tone[p]) <= 50 && iabs(q->shape[p]) <= 50 && iabs(q->room[p]) <= 50 && q->level[p] <= 100;
    for (int i = 0; i < q->nchain && ok; i++) ok = q->chain[i] < SECS && q->s[q->chain[i]].used && q->how[i] < HOWS && q->span[i] < 64;
    return ok && q->s[q->cur].used && bars_ok(q);
}
EXPORT(loaded) int loaded(void)                              /* a song was put back from outside: whole, or not at all */
{
    if (!g.an_times) { g.an_vary = 40; g.an_times = 3; g.an_wait = 1; }      /* a song from before ANSWER */
    if (!g.perc[0][PC_STEPS]) perc_new(&g);                  /* and before the layers */
    gc_quiet = 2;
    if (!song_ok(&g)) { memset(&g, 0, sizeof g); fresh(); undos = redos = 0; redo_at = UNDO_N; return 0; }
    tempo_(); bake(); return 1;
}

/* ---- keys ---- */
#include "keys.c"
static void midi_keep(void); static void out_up(int n);
#include "answer.c"
static void taken(int n, int vel, float t)                   /* a note of yours, kept until ADD, and heard by ANSWER */
{
    if (run && count_ && t < -1.f) return;                   /* (in the count-in: only to play along) */
    if (!run && cap_run) { caps = 0; cap_run = 0; } if (run && !cap_run) { caps = 0; cap_run = 1; }
    if (caps == CAPS) { for (int i = 1; i < CAPS; i++) cap[i - 1] = cap[i]; caps--; }
    if (t < -1.f) t = -1.f; cap[caps++] = (cap_t){t, 1.f, (u8)n, (u8)vel, 1}; call_down(n, vel, t < 0.f ? 0.f : t);
}
static void let_go(int n, float t) { if (calln) call_up(n, t); for (int i = caps - 1; i >= 0; i--) if (cap[i].open && cap[i].n == n) { cap[i].len = t - cap[i].t; cap[i].open = 0; break; } }
static float when_(void) { return run ? now_() - late * rate / spb : free_; }
EXPORT(down) void down(int n, int vel) { ST_LOCK(); note(g.part, n, vel, -1.f, 1); ST_FREE(); taken(n, vel, when_()); }
EXPORT(up) void up(int n) { ST_LOCK(); for (int i = 0; i < VOICES; i++) if (v[i].on && v[i].live == 1 && v[i].left < 0.f && v[i].n == n) v[i].left = 0.f; out_up(n); ST_FREE(); let_go(n, when_()); }
EXPORT(lag) void lag(float s) { late = s; }
EXPORT(keep) void keep(int bars) { keep_ = bars; }
EXPORT(heard_you) int heard_you(void) { return caps; }
/* ADD: the last bars you played go into the part, at the places in the loop where you played them. Not playing: from your first note, as long as it was.
 * Which sixteenth each is on: if all of it was early, or late, that is taken off first; a note between two that is nearly on a beat nobody else is on goes there, sooner if it is the take's first and a bar begins there; and the first
 * note of a take, struck just before the first bar, is on the one. When each was struck is kept all the same (FEEL) */
static int step_near(float x) { return (int)(x + 1024.5f) - 1024; }
static float all_late(float w, float end)                    /* how late all of it was, in sixteenths, below 0 early: what puts the notes nearest to sixteenths, and most of them on beats and eighths. Nought unless that is plainly better, and all of it about as late */
{
    float best = 0.f, least = 0.f; for (int k = 0; k < 25; k++) {
        const float s = (float)(k & 1 ? (k + 1) / 2 : -k / 2) * .0625f; float q = 0.f, z = 0.f; int n = 0;      /* from nought outwards */
        for (int i = 0; i < caps; i++) { const float y = cap[i].t - s; if (cap[i].t < w - .5f || cap[i].t >= end) continue; const int at = step_near(y), m = (at + 1024) & 3; const float r = y - (float)at; q += r * r + (m == 0 ? 0.f : m == 2 ? .01f : .05f); n++; z += r * r; }
        if (n < 4) return 0.f; q = q / (float)n + .1f * s * s; if (!k) least = q - .01f; else if (q < least && z < .02f * (float)n) { least = q; best = s; }
    }
    return best;
}
static int caught(phrase_t *f_, int p, int one)              /* what was played last, as a phrase; one: only a bar of it */
{
    midi_keep(); if (!caps) return 0; int bars = one ? 1 : keep_, from = 0; float w, end = 1.0e9f; static phrase_t f; memset(&f, 0, sizeof f); static float off[NOTES]; const int line = p == LEAD || p == COUNTER || p == BASS;
    if (!cap_run) { int a = caps - 1; while (a && cap[a].t - cap[a - 1].t < 32.f) a--; w = cap[a].t; float span = cap[caps - 1].t - w, lng = cap[caps - 1].len * .6f; if (span < 63.5f && !cap[caps - 1].open && lng > 1.f) span += lng; bars = one || span < 15.5f ? 1 : span < 31.5f ? 2 : span < 63.5f ? 4 : 8; }
    else { from = ((step_near(cap[caps - 1].t) < 0 ? 0 : step_near(cap[caps - 1].t)) / 16 + 1 - bars) * 16; w = (float)from; }
    float s = all_late(w - .5f, end); if (cap_run) { const int l = step_near(cap[caps - 1].t - s); from = ((l < 0 ? 0 : l) / 16 + 1 - bars) * 16; w = (float)from; }
    if (cap[caps - 1].open) cap[caps - 1].len = 2.f;
    for (int go_ = 0; go_ < 2; go_++) for (int i = 0; i < caps; i++) {      /* first those that are plainly somewhere, then those that lean to a beat. At its place in the loop, counted from PLAY */
        const float x = cap[i].t - w, y = x - s; int at = step_near(y), to = at; const float r = y - (float)at; if (y < -1.f || at >= bars * 16 || (!cap_run && cap[i].t < w)) continue;
        if (at < 0) { if (!cap_run) at = to = 0; else { if (i && cap[i - 1].t > cap[i].t - 3.5f) continue; to = 0; } } else if ((at & 3) == 3 && r >= (cap_run && (at & 15) == 15 && (!i || cap[i - 1].t < cap[i].t - 3.5f) ? .2f : .35f)) to = at + 1; else if ((at & 3) == 1 && r <= -.35f) to = at - 1;
        if ((to != at) != go_) continue; const int n = p == DRUMS ? as_drum(cap[i].n) : cap[i].n, l = lim((int)(cap[i].len + .5f), 1, lim(bars * 16, 1, 127));
        if (go_) { const int q = (to + from + 1024) % (bars * 16); int full = 0; for (int k = 0; k < f.n; k++) full |= f.e[k].at == q && (line || f.e[k].n == n); if (full) { if (at < 0) continue; to = at; } }
        if (f.n == NOTES) continue; int dup = 0; const int q = (to + from + 1024) % (bars * 16);
        for (int k = 0; k < f.n; k++) if (f.e[k].at == q && (f.e[k].n == n || line)) { dup = 1; if (p == BASS ? n < f.e[k].n : n > f.e[k].n) f.e[k].n = (u8)n; }
        if (!dup) { off[f.n] = x - (float)to; f.e[f.n++] = (ev_t)EV_((u8)q, (u8)(p == DRUMS ? 1 : l), (u8)n, (u8)lim(cap[i].vel, 1, 127)); }
    }
    if (!f.n) return 0;
    f.bars = (u8)bars; timed_by(&f, off, !cap_run); sort(f.e, f.n); if (p != PADS && p != DRUMS) tight(&f);
    for (int i = 0; i < f.n; i++) if (f.e[i].at + f.e[i].len > bars * 16) f.e[i].len = (u8)(bars * 16 - f.e[i].at);
    *f_ = f; return f.n;
}
EXPORT(add) int add(void)
{
    static phrase_t f; const int si = sec_now(), p = g.part; if (!caught(&f, p, 0)) return 0; const int bars = f.bars;
    mark(); g.s[si].p[p].ph = f; if (g.s[si].p[p].mine < M_BEAT) g.s[si].p[p].mine = M_ALL; g.s[si].p[p].on = 1; if (g.s[si].bars < bars) g.s[si].bars = (u8)bars; caps = 0; hush(); bake(); return f.n;
}

EXPORT(add_bar) int add_bar(int b)                           /* what you just played is this bar of the part, and stays */
{
    static phrase_t f; const int si = g.cur, p = g.part; if (b < 0 || b >= g.s[si].bars || !caught(&f, p, 1)) return 0; if (f.n > BAR_N) f.n = BAR_N; for (int i = 0; i < f.n; i++) f.e[i].vel |= MINE;
    mark(); g.s[si].p[p].on = 1; caps = 0; hush(); if (!yours_(si, p, b, f.e, f.n, C_LOCK)) return -1; bake(); return f.n;
}

#include "transpose.c"
#include "mon.c"
#include "crow.c"
#include "midi.c"
#include "move.c"
#include "perform.c"
/* What is heard of a section in a track, its first half and its second: a bit a part, the drums the lowest */
static const u8 LAYER[HOWS - I_BEATS][2] = {{1, 1 | 16}, {1 | 2, 1 | 2 | 16}, {1 | 2 | 4 | 16, 1 | 2 | 4 | 16}, {4, 4 | 8}, {4 | 8, 4 | 8 | 16}, {31, 31}, {1 | 2 | 16, 1}};
#include "ways.c"
#include "listen.c"
static void pr_seed(void); static void pr_set(int k, int root, int type, int bars);
/* ---- changes ---- */
static int grow_(void) { sec_t *s = &g.s[g.cur]; if (s->bars >= 8) return 0; s->bars *= 2; bake(); return s->bars; }
EXPORT(grow) int grow(void) { if (g.s[g.cur].bars >= 8) return 0; mark(); return grow_(); }
static int shrinks(void) { const sec_t *s = &g.s[g.cur]; if (s->bars <= 2) return 0; for (int p = 0; p < PARTS; p++) if (s->p[p].mine && s->p[p].ph.bars > s->bars / 2) return 0; return 1; }
static int shrink_(void) { sec_t *s = &g.s[g.cur]; if (!shrinks()) return 0; s->bars /= 2; for (int p = 0; p < PARTS; p++) if (s->p[p].ph.bars > s->bars) s->p[p].ph.n = 0, s->p[p].ph.bars = 0; bake(); return s->bars; }      /* (what was kept of the bars past the end is there again if it grows) */
EXPORT(shrink) int shrink(void) { if (!shrinks()) return 0; mark(); return shrink_(); }
static int make(int kind) { for (int i = 1; i < SECS; i++) if (!g.s[i].used) { blank(i, kind); return i; } return 0; }
EXPORT(next) int next(int kind) { int i = 1; while (i < SECS && g.s[i].used) i++; if (i == SECS) return 0; mark(); make(kind); if (g.nchain < CHAIN) { item_set(g.nchain, i, I_WHOLE, 0, 0); g.nchain++; } g.cur = (u8)i; bake(); if (!song_) begun = steps_ - (u32)(at_ % 16); return i; }
EXPORT(drop) int drop(int i) { if (i < 1 || i >= SECS || !g.s[i].used) return 0; mark(); g.s[i].used = 0; g.rhyme[i] = 0; bars_drop(i); if (hk.si == i) hk_clear(); int k = 0; for (int j = 0; j < g.nchain; j++) if (g.chain[j] != i) item_copy(k++, j); if (!k) { item_set(0, 0, 0, 0, 0); k = 1; } g.nchain = (u8)k; if (g.cur == i) g.cur = 0; bake(); return 1; }
EXPORT(other) void other(void) { part_t *p = &g.s[g.cur].p[g.part]; mark(); p->seed++; bake(); }      /* another suggestion; or, of your own phrase, another way to grow it */
EXPORT(rechord) void rechord(void) { mark(); g.s[g.cur].cseed++; bake(); }
EXPORT(shape) int shape(int k)                               /* the whole song at once. What isn't there yet is made; what is there stays */
{
    /* the songs: a letter a section, a and z the first and last time round. The tracks: a section and what is heard of it (t beats, g groove, r ride, k break, b build, d drop, o out) */
    static const char *const S[3] = {"AABA", "aABABCBz", "aACBABBz"}, *const T[3] = {"AtAgArAdCkArAdBdArAo", "AtAgArCkAbAdBdAgCkAbAdBdArAo", "AkAbAdBdArCkAbAdBdAo"}, HL[] = "tgrkbdo"; static const u8 BK[3] = {3, 6, 5};
    mark();
    if (k >= 3) {                                            /* a track: eight bars at a time, one loop of chords under all of it */
        k = lim(k - 3, 0, 2); if (!g.loop) g.loop = 4; if (!g.s[1].used) blank(1, K_LIFT); if (!g.s[2].used) blank(2, K_BREAK); int n = 0;
        for (int i = 0; i < 3; i++) { sec_t *s = &g.s[i]; s->bars = BARS; if (!s->bank && s->x == 128 && s->y == 128) s->bank = BK[k]; }      /* (drums nobody has touched: techno, house, drum and bass) */
        for (const char *c = T[k]; *c; c += 2) { int h = 0; while (HL[h] != c[1]) h++; item_set(n++, *c - 'A', I_BEATS + h, 0, 0); }
        g.nchain = (u8)n; if (item >= n) item = 0; bake(); return n;
    }
    g.loop = g.pr_on = 0; if (!g.s[1].used) blank(1, K_LIFT); if (k && !g.s[2].used) blank(2, K_BREAK);
    int n = 0; for (const char *c = S[lim(k, 0, 2)]; *c; c++) { item_set(n, *c == 'a' || *c == 'z' ? 0 : *c - 'A', *c == 'a' ? I_INTRO : *c == 'z' ? I_OUTRO : I_WHOLE, 0, 0); n++; }
    g.nchain = (u8)n; bake(); return n;
}
EXPORT(link) int link(int si) { if (g.nchain == CHAIN || !g.s[si].used) return 0; mark(); item_set(g.nchain, si, I_WHOLE, 0, 0); g.nchain++; return 1; }
EXPORT(unlink) int unlink_(int i) { if (g.nchain < 2 || i >= g.nchain) return 0; mark(); for (; i + 1 < g.nchain; i++) item_copy(i, i + 1); g.nchain--; if (item >= g.nchain) item = 0; return 1; }
enum { V_KEY, V_SCALE, V_CUR, V_PART, V_BPM, V_SWING, V_SOUND, V_LEVEL, V_ON, V_MINE, V_STRAY, V_BANK, V_X, V_Y, V_DENS, V_BARS, V_KIND, V_USED, V_NCHAIN, V_CHAIN, V_HOW, V_CHORD, V_DIM, V_HAS, V_OWNKEY, V_ITEM, V_AT, V_RUN, V_SONG, V_SEC, V_LOOP, V_TONE, V_SHAPE, V_ROOM, V_ANS, V_ABY, V_AVARY, V_ATIMES, V_AWAIT, V_ASTATE, V_PLAYS, V_CHAN, V_TO, V_CLOCK, V_KEYS, V_KCH, V_USB, V_SYNC, V_CWCLK, V_CWIN, V_ZERO, V_GLIDE, V_TUNE, V_KNOB, V_LIVE, V_PERC, V_CSEED, V_WAY, V_BUSY, V_REACH, V_ENDS, V_LOCK, V_HELD, V_PF, V_HEAR, V_HK, V_QNT, V_GRID, V_RHYME, V_MVCC, V_MVCW, V_CLICK, V_GEAR, V_LB, V_NOTE, V_OCT, V_TIED, V_PROG, V_RIFF, V_DRUM };      /* (from V_WAY: a is the bar, of this section's part) */
EXPORT(get) int get(int id, int a)
{
    const sec_t *s = &g.s[g.cur]; const part_t *p = &s->p[g.part];
    switch (id) {
    case V_LIVE: return a >= 0 && a < 4 ? g.live[a] : 0; case V_PERC: return perc_get(a); case V_KEY: return g.key; case V_SCALE: return g.scale; case V_TUNE: return g.tune; case V_KNOB: return a >= 0 && a < SYN + FXS ? *knob_at(&g, g.part, a) : 0; case V_CUR: return g.cur; case V_PART: return g.part; case V_BPM: return g.bpm; case V_SWING: return g.swing; case V_SOUND: return g.sound[g.part]; case V_OCT: return g.oct[g.part]; case V_RIFF: return a >= 0 && a < RFS ? g.riff[g.part][a] : 0; case V_LEVEL: return g.level[g.part];
    case V_CLICK: return a == 2 ? count_ : a ? own_count : own_click;
    case V_ON: return s->p[a].on; case V_MINE: return s->p[a].mine; case V_GRID: return s->p[a].grid; case V_RHYME: return a == 2 ? rh_why() : a ? rh_n[g.cur] : g.rhyme[g.cur];      /* 1: how many lines there are; 2: why none rhyme */
    case V_HAS: return s->p[a].ph.n; case V_STRAY: return p->stray; case V_BANK: return s->bank; case V_X: return s->x; case V_Y: return s->y; case V_DENS: return s->dens; case V_BARS: return g.s[a].bars; case V_KIND: return g.s[a].kind; case V_USED: return g.s[a].used;
    case V_NCHAIN: return g.nchain; case V_CHAIN: return g.chain[a]; case V_HOW: return g.how[a]; case V_CHORD: return started(g.cur) ? chord(g.cur)[a] : -1; case V_DIM: return dim(a); case V_OWNKEY: return g.own_key & 1; case V_QNT: return qnt(); case V_ITEM: return item; case V_AT: return at_; case V_RUN: return run; case V_SONG: return song_; case V_SEC: return sec_now(); case V_LOOP: return g.pr_on ? 8 : g.loop; case V_PROG: return a < 0 ? 0 : a < 8 ? g.pr_c[a] : a < 16 ? pr_type(a - 8) : a < 24 ? pr_bars(a - 16) : a == 24 ? g.pr_n : a == 25 ? g.pr_on : a == 26 ? pr_slot((int)pr_now) : pr_total(); case V_TONE: return g.tone[g.part]; case V_SHAPE: return g.shape[g.part]; case V_ROOM: return g.room[g.part];
    case V_PLAYS: return mi_.out[a]; case V_CHAN: return mi_.chan[a]; case V_TO: return mi_.dev[a]; case V_GEAR: return gc_gear[a]; case V_NOTE: return ii_how[a]; case V_TIED: return g.tied; case V_CLOCK: return mi_.clk; case V_KEYS: return mi_.kin; case V_KCH: return mi_.kch; case V_USB: return usb_host; case V_SYNC: return ext_ != 0; case V_CWCLK: return cw_clk; case V_CWIN: return cw_in[a & 1]; case V_ZERO: return cw_zero; case V_GLIDE: return cw_glide; case V_MVCC: return mv_cc; case V_MVCW: return cw_mv; case V_LB: return a >= 0 && a < 4 ? lb_set[a] : a == 4 ? lb_on : a == 5 ? lb_at : lb_len;
    case V_ANS: return g.an_on; case V_ABY: return g.an_by; case V_AVARY: return g.an_vary; case V_ATIMES: return g.an_times; case V_AWAIT: return g.an_wait; case V_ASTATE: return !g.an_on || !calln ? 0 : call_done ? 1 + ans_k : 1;      /* 0 nobody, 1 you, 2 on: which answer */
    case V_DRUM: return a == 0 ? g.dr_way : a == 1 ? g.dr_fill : a == 2 ? g.dr_turn : a < 7 ? 100 + g.dr_lev[a - 3] : a == 7 ? kit_of(g.cur) : a == 8 ? g.dr_move : a == 9 ? spot_(g.cur)->x : a == 10 ? spot_(g.cur)->y : a >= 16 && a < 16 + CHAIN * 4 ? own_of((a - 16) / 4, a & 3) : a >= 256 && a < 256 + CHAIN * 2 ? kit_shown((a - 256) / 2, a & 1) : 0;      /* 16 on: a block's groups, as set; 256 on: its halves, as heard */
    case V_CSEED: return s->cseed; case V_WAY: return g.b.way[cell_(g.cur, g.part, a & 7)]; case V_BUSY: return busy_(g.b.bend[cell_(g.cur, g.part, a & 7)]); case V_REACH: return reach_(g.b.bend[cell_(g.cur, g.part, a & 7)]); case V_ENDS: return ends_(g.b.bend[cell_(g.cur, g.part, a & 7)]); case V_LOCK: return g.b.flag[cell_(g.cur, g.part, a & 7)]; case V_HELD: return g.b.used; case V_HEAR: return a >= 0 && a < 4 ? g.hear[a] : 0; case V_HK: return a < 0 ? hk.on : a < BARS ? hk.n[a] : a < 2 * BARS ? hk.ch[a - BARS] : a == 16 ? hk.age : a == 17 ? hk_by(g.cur) : 0; case V_PF: return a >= 0 && a < 4 ? pf_k[a] : a == 4 ? pf_out : a == 5 ? pf_next : a == 6 ? pf_rec : a == 7 ? rbn : a >= 32 && a < 64 ? g.play[a - 32] : a >= 64 && a < 96 ? g.span[a - 64] : 0;
    default: return 0; }
}
EXPORT(set) void set(int id, int a, int x)                   /* (undo: the page calls mark_() once, before a run of these) */
{
    sec_t *s = &g.s[g.cur]; part_t *p = &s->p[g.part];
    switch (id) {
    case V_LIVE: if (a >= 0 && a < 4) g.live[a] = (u8)lim(x, 0, 100); return; case V_PERC: perc_set(a, x); return; case V_KEY: if (a) key_is(x); else key_to(x); break;      /* (a: the key alone) */ case V_SCALE: g.scale = (u8)lim(x, 0, SCALES - 1); g.own_key |= 1; break; case V_TUNE: g.tune = (u8)lim(x, 0, TUNES - 1); tune_in(); return; case V_KNOB: if (a >= 0 && a < SYN + FXS && !none_(g.part, a)) *knob_at(&g, g.part, a) = (i8)lim(x, KNOB_[a].lo, KNOB_[a].hi); return; case V_QNT: g.own_key = (u8)(x > 0 ? lim(x, 0, QNTS - 1) << 1 | 1 : g.own_key & 1); return; case V_OWNKEY: g.own_key = (u8)(x ? g.own_key | 1 : 0); break;
    case V_CUR: if (x >= 0 && x < SECS && g.s[x].used) { ST_LOCK(); g.cur = (u8)x; if (!song_) { begun = steps_ - (u32)(at_ % 16); pr_from = (int)pr_now; } ST_FREE(); } return;
    case V_CLICK: if (a) own_count = x != 0; else own_click = (u8)lim(x, 0, CKS - 1); return;
    case V_PART: g.part = (u8)lim(x, 0, PARTS - 1); caps = 0; return; case V_BPM: g.bpm = (u8)lim(x, 40, 220); tempo_(); return; case V_SWING: g.swing = (u8)lim(x, 0, 40); return; case V_SOUND: g.sound[g.part] = (u8)lim(x, 0, sounds(g.part) - 1); return; case V_LEVEL: g.level[g.part] = (u8)lim(x, 0, 100); return;
    case V_CHAIN: if (a >= 0 && a < g.nchain && x >= 0 && x < SECS && g.s[x].used) g.chain[a] = (u8)x; return; case V_HOW: if (a >= 0 && a < g.nchain && x != I_LIVE) { const u16 own = g.dr_own[a]; item_set(a, g.chain[a], lim(x, 0, I_OUT), 0, 0); g.dr_own[a] = own; } return; case V_HEAR: { static const u8 TOP[4] = {HK_BAR, 100, COUNTER, 4}; if (a < 0 || a > 3) return; g.hear[a] = (u8)lim(x, 0, TOP[a]); if (hk.on) { if (!g.hear[HL_WHEN]) hk_drop(); else break; } return; } case V_PF: if (a == PK_SWEEP) { pf_k[1] = (i8)lim(x, -50, 50); hand_to = (float)pf_k[1] * .88f; mv_src = 0; } else if (a >= 0 && a < 4) pf_k[a] = (i8)lim(x, a ? 0 : -50, a ? 100 : 50); return;
    case V_OCT: if (g.part != DRUMS) g.oct[g.part] = (i8)lim(x, -OCTS, OCTS); return; case V_TONE: g.tone[g.part] = (i8)lim(x, -50, 50); return; case V_SHAPE: g.shape[g.part] = (i8)lim(x, -50, 50); return; case V_ROOM: g.room[g.part] = (i8)lim(x, -50, 50); return;
    case V_PLAYS: if (a >= 0 && a < PARTS) { const int o = lim(x, 0, OUTS - 1); static const u8 M[PARTS] = {9, 0, 1, 2, 3}; if (uses_crow(o) != uses_crow(mi_.out[a]) || (uses_crow(o) && o != mi_.out[a])) mi_.chan[a] = (u8)(o == O_CROW ? a == DRUMS ? 0 : a == LEAD || a == PADS : uses_crow(o) ? 0 : M[a]); mi_.out[a] = (u8)o; } return; case V_CHAN: if (a >= 0 && a < PARTS) mi_.chan[a] = (u8)lim(x, 0, chan_top(a, mi_.out[a])); return; case V_TO: if (a >= 0 && a < PARTS) mi_.dev[a] = (u8)lim(x, 0, HOST_PORTS); return; case V_TIED: g.tied = x != 0; return; case V_NOTE: if (a >= 0 && a < PARTS) ii_how[a] = (u8)(x & 3); return; case V_GEAR: if (a > DRUMS && a < PARTS) gc_gear[a] = (u8)lim(x, 0, GEARS - 1); return;
    case V_CLOCK: mi_.clk = (u8)(x != 0); return; case V_KEYS: mi_.kin = (u8)lim(x, 0, KINS - 1); return; case V_KCH: mi_.kch = (u8)lim(x, 0, 16); return; case V_USB: usb_host = x != 0; return; case V_CWCLK: cw_clk = (u8)lim(x, 0, 4); return; case V_CWIN: if (a >= 0 && a < 2) cw_in[a] = (u8)lim(x, 0, INS - 1); return; case V_ZERO: cw_zero = (u8)lim(x, 24, 84); return; case V_GLIDE: cw_glide = (u8)lim(x, 0, 100); return; case V_MVCC: mv_cc = (u8)lim(x, 0, 119); return; case V_MVCW: cw_mv = (u8)lim(x, 0, 4); return; case V_LB: if (a >= 0 && a < 4) lb_set[a] = (u8)lim(x, 0, a ? 100 : LB_LONGS - 1); return;
    case V_ANS: g.an_on = (u8)(x != 0); if (!x) hush(); return; case V_ABY: g.an_by = (u8)lim(x, 0, PARTS - 1); hush(); return; case V_AVARY: g.an_vary = (u8)lim(x, 0, 100); return; case V_ATIMES: g.an_times = (u8)lim(x, 1, 9); return; case V_AWAIT: g.an_wait = (u8)lim(x, 1, 4); return;
    case V_PROG: pr_set(a, x < 0 ? -1 : x & 15, x >> 4 & 15, x >> 8); return;      /* its place, its type << 4, its bars << 8; -1: it goes */
    case V_LOOP: if (x >= 8) { if (!g.pr_n) pr_seed(); g.pr_on = 1; g.own_key |= 1; break; } g.pr_on = 0; g.loop = (u8)(x >= 4 ? 4 : lim(x, 0, 2)); break;
    case V_ON: s->p[a].on = (u8)(x != 0); return; case V_MINE: if (s->p[a].ph.n) s->p[a].mine = (u8)lim(x, M_SUGG, a == DRUMS ? M_ALL : M_NOTES); break; case V_GRID: s->p[a].grid = (u8)lim(x, 0, 2); break; case V_RHYME: g.rhyme[g.cur] = (u8)lim(x, 0, RHYMES - 1); break;
    case V_RIFF: { static const u8 MOST[RFS] = {16, 15, 100, 2}; if (a < 0 || a >= RFS || !lines_(g.part)) return; g.riff[g.part][a] = (u8)lim(x, 0, MOST[a]); break; }
    case V_DRUM: if (a == 0) g.dr_way = (u8)lim(x, 0, DW_MOST); else if (a == 1 || a == 2) { if (a == 1) g.dr_fill = (u8)lim(x, 0, FL_MOST); else g.dr_turn = (u8)lim(x, 0, 2); break; } else if (a == 8) { g.dr_move = (u8)lim(x, 0, 100); break; } else if (a < 7) g.dr_lev[a - 3] = (i8)(lim(x, 0, DR_MOST) - 100); else if (a >= 16 && a < 16 + CHAIN * 4) own_set((a - 16) / 4, a & 3, x); return;
    case V_CSEED: s->cseed = (u8)lim(x, 0, 99); break;
    case V_WAY: case V_BUSY: case V_REACH: case V_ENDS: case V_LOCK: { if (a < 0 || a >= s->bars) return; const int c = cell_(g.cur, g.part, a); if (id == V_LOCK) { (void)lock_(g.cur, g.part, a, x); break; } if (g.b.flag[c] & C_LOCK) return; const u8 q = g.b.bend[c]; if (id == V_WAY) g.b.way[c] = (u8)lim(x, 0, WAYS); else g.b.bend[c] = bent(id == V_BUSY ? lim(x, -3, 3) : busy_(q), id == V_REACH ? lim(x, -3, 3) : reach_(q), id == V_ENDS ? lim(x, 0, 2) : ends_(q)); break; }
    case V_STRAY: p->stray = (u8)lim(x, 0, 100); break; case V_BANK: s->bank = (u8)lim(x, 0, GEN_AB_N - 1); break; case V_X: s->x = (u8)lim(x, 0, 255); break; case V_Y: s->y = (u8)lim(x, 0, 255); break; case V_DENS: s->dens = (u8)lim(x, 0, 100); break; default: return; }
    bake();
}

/* ---- the clock ---- */
/* Notes on their way: struck a little after the step they belong to (FEEL, a strum). A sixteenth's worth at most, and the last ones never wait if there is no room */
enum { LATER = 48 }; static struct { float in, secs; u8 p, n, vel; } lt_[LATER]; static int ltn;
static int lap_, early_si; static u32 early_; static int you_, you_p;      /* how often the section has come round; what has been struck already, ahead of its step; how long ago you played, and which part */
static void heard_play(int p) { you_ = (int)(spb * 5.f); you_p = p; }
static void strike_(int p, int n, int vel, float secs) { tying = p == PADS && g.tied && tie_gen; note(p, n, vel, secs, 0); tying = 0; }
static void later(int p, int n, int vel, float secs, float in) { if (in < 1.f || ltn == LATER) { strike_(p, n, vel, secs); return; } lt_[ltn].in = in; lt_[ltn].secs = secs; lt_[ltn].p = (u8)p; lt_[ltn].n = (u8)n; lt_[ltn++].vel = (u8)vel; }
static void later_out(int m)
{
    you_ -= you_ > 0 ? m : 0; if (!run) ltn = 0; for (int i = 0; i < ltn; i++) lt_[i].in -= (float)m;
    for (int i = 0; i < ltn;) { if (lt_[i].in > 0.f) { i++; continue; } const int p = lt_[i].p, n = lt_[i].n, vl = lt_[i].vel; const float s = lt_[i].secs; lt_[i] = lt_[--ltn]; strike_(p, n, vl, s); }
}
/* CLICK: a metronome, in the settings. After Tessera's (Felucca's): a beat, the bar's first higher, added to the sound after everything else, so it is in no part and goes out by no
 * MIDI; and, or, a light: the screen's edge and PLAY. COUNT-IN: a bar of it before PLAY begins. Not while another clock is followed */
static int ck_new; static volatile int ck_lit; static u32 ck_ph, ck_up; static float ck_env, ck_by;
static void tock_(int first) { if (own_click & CK_SOUND) ck_new = first ? 2 : 1; if (own_click & CK_LIGHT) ck_lit = first ? 2 : 1; }
static void click_out(int from, int n)                       /* into what the two sides have by now: out[] and out[n] */
{
    for (int i = from; i < n && ck_env > .001f; i++) { const float y = sn(ck_ph) * ck_env; ck_ph += ck_up; ck_env *= ck_by; for (int c = 0; c < 2; c++) { float *o = &out[c * n + i]; *o += y; *o = *o > 1.f ? 1.f : *o < -1.f ? -1.f : *o; } }
}
static int item_from(int i);
static void start_(int whole, int from) { count_ = ck_lit = 0; pr_next = pr_now = 0; ltn = lap_ = 0; lb_on = 0; early_ = ~0u; for (int i = 0; i < VOICES; i++) if (v[i].left > 0.f) v[i].left = 1.f; run = 1; song_ = whole; item = lim(from, 0, g.nchain - 1); steps_ = begun = 0; left_ = 0.f; at_ = 0; ended = 0; caps = 0; cap_run = 1; again_ = 1; due_ = 0; lfo_start(); }
EXPORT(go) void go(int on, int whole, int from) { if (on && g.pr_on) { ST_LOCK(); pr_from = whole ? -item_from(lim(from, 0, g.nchain - 1)) : 0; ST_FREE(); if (rb[whole ? g.chain[lim(from, 0, g.nchain - 1)] : g.cur]->off != pr_mod(pr_from) || (whole && !run)) bake(); } ST_LOCK(); if (on) start_(whole, from); else { for (int i = 0; i < VOICES; i++) if (v[i].left > 0.f) v[i].left = 1.f; run = count_ = 0; song_ = whole; ltn = 0; } ST_FREE(); hush(); }
EXPORT(play_) void play_(int whole, int from) { ST_LOCK(); start_(whole, from); if (own_click && own_count && !ext_) count_ = 17; ST_FREE(); hush(); }      /* PLAY, from stopped: with the count-in */
EXPORT(ended_) int ended_(void) { int e = ended; ended = 0; return e; }
static int heard_in(int item, int si, int p, int at)         /* the chain's own arranging: who waits */
{
    const sec_t *s = &g.s[si]; if (!s->p[p].on || resting(p) || !pf_hears(p)) return 0; if (!song_) return 1; const int half = at >= s->bars * 8;
    if (p == DRUMS && g.how[item] != I_LIVE) return g.how[item] == I_BUILD && at >= s->bars * 16 - 4 ? 0 : kit_now(item, si, at) != 0;
    if (g.how[item] == I_LIVE) { const int y = g.play[item]; return p == DRUMS && (y & P_BUILD || (y & P_FILL && at - item_at(item) >= item_len(item) * 16 - 4)) ? 0 : y >> p & 1; }
    if (g.how[item] >= I_BEATS) { if (g.how[item] == I_BUILD && p != LEAD && at >= s->bars * 16 - 4) return 0; return LAYER[g.how[item] - I_BEATS][half] >> p & 1; }      /* (the breath before the drop) */
    if (g.how[item] == I_INTRO) return p == PADS || (p == COUNTER) || ((p == DRUMS || p == BASS) && half);
    if (g.how[item] == I_OUTRO) return p == PADS || p == BASS || (p == LEAD && !half) || (p == DRUMS && !half);
    if (p == COUNTER) { int more = 0, was = 0; for (int i = 0; i < g.nchain; i++) if (g.chain[i] == g.chain[item] && g.how[i] == I_WHOLE) { if (i < item) was = 1; if (i > item) more = 1; } if (more && !was) return 0; }      /* the first time round without it, so the second has something new */
    return 1;
}
static int heard(int p, int at) { return heard_in(item, sec_now(), p, at); }
static void build_drums(int at, int len)                     /* a build's: the kick on the beat, and a snare that comes twice as often, and again */
{
    const int q = at * 4 / len, every = q < 2 ? 4 : q == 2 ? 2 : 1; if (at >= len - 4) return;
    if (q < 3 && at % 4 == 0) note(DRUMS, 36, 100, 0.f, 0); if (at % every == 0) note(DRUMS, 38, 44 + at * 60 / len + (at % 4 ? 0 : 12), 0.f, 0);
}
static void moving(void)                                     /* where in the item we are, on the filters and the riser */
{
    hand_ += (hand_to + (float)pf_k[PK_ENERGY] * .16f - hand_) * .04f; sweep_ = rise_to = gear_ = 0.f; if (run && pf_build) { float x = (float)pf_since * (1.f / 64.f); if (x > 1.f) x = 1.f; sweep_ = -12.f + 26.f * x; gear_ = -.625f + 1.625f * x; rise_to = .02f + .16f * x * x; rise_f = .04f + .5f * x * x; return; }
    if (run && lb_on > 1) {                                  /* the long one: the filters over all of it, the noise only under its roll */
        const float on = (float)lb_at + 1.f - left_ / spb, o = (float)lb_set[LB_OPEN] * .01f; float x = on / (float)lb_len, r = (on - (float)(lb_len - lb_roll())) / (float)lb_roll(); x = x < 0.f ? 0.f : x > 1.f ? 1.f : x; sweep_ = (-12.f + 26.f * x) * o; gear_ = (-.625f + 1.625f * x) * o;
        if (r > 0.f) { r = r > 1.f ? 1.f : r; rise_to = .02f + .16f * r * r; rise_f = .04f + .5f * r * r; } return;
    }
    if (!run || !song_ || g.how[item] < I_BEATS) return; const sec_t *s = &g.s[sec_now()]; float x = ((float)(at_ - item_at(item)) + 1.f - left_ / spb) / (float)(item_len(item) * 16); x = x < 0.f ? 0.f : x > 1.f ? 1.f : x;
    switch (g.how[item] != I_LIVE ? g.how[item] : g.play[item] & P_BUILD ? I_BUILD : I_LIVE) { case I_RIDE: sweep_ = -9.f * (1.f - x); gear_ = -.625f * (1.f - x); break; case I_BREAK: sweep_ = -20.f * (1.f - x); gear_ = x - 1.f; break; case I_BUILD: sweep_ = -12.f + 26.f * x; gear_ = -.625f + 1.625f * x; if (s->p[DRUMS].on) { rise_to = .02f + .16f * x * x; rise_f = .04f + .5f * x * x; } break; default: break; }
}
static void last_chord(void) { if (g.how[g.nchain - 1] >= I_BEATS) return; int c = 0, lo = root_note(c, 36 + g.key_by); note(BASS, lo, 100, 2.4f, 0); for (int i = 0; i < 3; i++) { int n = note_of(4 * sc.n + tone_(c, i)); while (n > 74 + g.key_by) n -= 12; note(PADS, n, 84, 2.6f, 0); } note(DRUMS, 36, 105, 0.f, 0); note(LEAD, note_of(5 * sc.n + c), 84, 1.6f, 0); }
static int lap_of(int it) { int n = 0; for (int i = 0; i < it; i++) n += g.chain[i] == g.chain[it]; return n; }      /* in a song: how often this section has been heard before */
static float swell_(int at, int len) { const int q = len < 64 ? len : 64; return sn((u32)((float)(at % q) / (float)q * 2147483648.f)); }      /* over four bars: up, and down again */
static void tie_chord(int it, int si, int at, int lap)       /* TIED: which chord the pads' note is of. Its notes may be struck in two steps, if some were played early */
{
    const int id = ((it * 8 + si) * 256 + at) * 64 + (lap & 63); const u32 sig = (u32)(g.oct[PADS] + 8) | (u32)g.sound[PADS] << 8 | (u32)g.tune << 16 | (u32)g.key << 24; if (tie_gen && id == tie_id && steps_ - tie_step < 2u) return;
    tie_id = id; tie_step = steps_; tie_gen = tie_gen == 255 ? 1 : (u8)(tie_gen + 1); tie_n = 0; if (sig != tie_sig) { tie_sig = sig; tie_off(); }
    for (int j = 0; j < bn(si)[PADS] && tie_n < TIES; j++) if (bk(si)[PADS][j].at == at) tie_set[tie_n++] = (u8)moved_(PADS, bk(si)[PADS][j].n, g.oct[PADS]);
}
static void strike(int it, int si, int p, int i, int at, int lap, float in)
{
    const ev_t *e = &bk(si)[p][i]; const int n = bn(si)[p], len = g.s[si].bars * 16, mine = (e->vel & MINE) || g.b.flag[cell_(si, p, at >> 4)], life = g.live[L_LIFE]; int nn = e->n, how = N_SAME, tk = -1; float vel = (float)(e->vel & 127), secs = (float)e->len * spb / rate * (p == PADS ? .98f : .9f); if (turn_note(si, p, at >> 4, &tk) >= 0 && tk == i && (at & 15) + e->len > 15) secs = ((float)(15 - (at & 15)) + .45f) * spb / rate;      /* (it makes way for its turn) */ const float t = (float)g.live[L_TOUCH] * .01f;
    if (!mine) {
        how = new_this(lap, si, p, i, n, g.s[si].bars);
        if (p == PADS && how != N_SAME) how = N_SAME;        /* (a chord is one thing: see below) */
        if (how == N_REST && at % (p == DRUMS && nn == 36 ? 4 : 8)) return;      /* (never the strong beats) */
        if (how == N_REST) how = N_SAME;
        if (life && you_ > 0 && you_p != p) {                /* you are playing: room for you */
            if (p == COUNTER && life >= 10 && you_p != DRUMS && !(hk_here(si) && hk_by(si) == p)) return;      /* (unless it is what takes you up) */
            if (p == BASS || p == LEAD) vel *= 1.f - (float)life * .0035f;
        }
    }
    int k = 0; if (p == PADS) {                              /* which note of its chord, from the lowest */
        if (g.tied) { tie_chord(it, si, at, lap); secs += .35f * spb / rate + .06f; }
        int top = 0; for (int j = 0; j < n; j++) if (bk(si)[PADS][j].at == e->at) { if (bk(si)[PADS][j].n < nn) k++; top++; }
        const int you = you_ > 0 && you_p != PADS && you_p != DRUMS; if (!mine && life && k == top - 1 && top > (you ? 2 : 3)) { int busy = you ? 8 : 0; if (heard_in(it, si, LEAD, at)) for (int j = 0; j < bn(si)[LEAD]; j++) busy += bk(si)[LEAD][j].at / 16 == at / 16; if (busy * life >= 240) return; }      /* the chord's top note stands aside for you; its fourth, for a busy tune */
        if (t > 0.f) in += (float)(at & 16 ? top - 1 - k : k) * t * rate * .016f;      /* strummed: up, and in the next bar down */
    }
    if (p == DRUMS) {
        if (how == N_TURN) { if (nn == 42) nn = 46; else if (nn == 46) nn = 42; else if (nn == 45) nn = 38; }
        if (t > 0.f && at >= len - 8 && song_ && it + 1 < g.nchain) { const int to = g.how[it + 1], up = to == I_DROP || (to == I_WHOLE && g.s[g.chain[it + 1]].kind == K_LIFT), dn = to == I_BREAK || (to == I_WHOLE && g.s[g.chain[it + 1]].kind == K_BREAK); const float x = (float)(at - len + 9) * .125f; if (up) vel *= 1.f + .3f * t * x; if (dn) vel *= 1.f - .4f * t * x; }
    } else {
        if (how == N_TURN && !(at % 16 == 0 && p == BASS)) { const int d = deg_of(nn, 0), up = (at + lap) & 1; nn = note_of(e->at % 4 ? d + (up ? 1 : -1) : to_chord(d + (up ? 2 : -2), chord_at(si, at), up)); if (iabs(nn - e->n) > 9) nn = e->n; }
        if (t > 0.f && !mine) vel *= 1.f + t * (.34f * swell_(at, len) - .2f);
    }
    if (pf_k[PK_ENERGY]) vel *= 1.f + (float)pf_k[PK_ENERGY] * .006f;
    const int vl = lim((int)(vel + .5f), 1, 127);
    if (how == N_TWICE && e->len >= 2) { const int h = e->len / 2; later(p, nn, vl, secs * .5f, in); if (at + h < len) later(p, p == DRUMS ? nn : note_of(deg_of(nn, 0) + (at & 4 ? 1 : -1)), vl * 3 / 4, secs * .45f, in + (float)h * spb); return; }
    if (how == N_TWICE && p == DRUMS && nn != 36) { later(p, nn, vl, 0.f, in); later(p, nn, vl / 2, 0.f, in + spb * .5f); return; }      /* a ghost of it, half a step on */
    later(p, nn, vl, secs, in);
}
static void strikes(int it, int si, int at, int lap, int early, float in)      /* a step's notes: those struck early, or the others. in: samples to the step */
{
    const float f = (float)g.live[L_FEEL] * .01f * spb * (1.f / 16.f);
    for (int p = 0; p < PARTS; p++) if (heard_in(it, si, p, at)) { const ev_t *e = bk(si)[p]; const int n = bn(si)[p]; const int kit = p == DRUMS ? kit_now(it, si, at) : 15; for (int i = 0; i < n; i++) if (e[i].at == at && (p != DRUMS || kit >> dg_(e[i].n) & 1 || (e[i].n == 49 && kit)) && !(p == DRUMS && calmer(it, si, at, e[i].n))) { const int o = off_(&e[i]), ahead = o < 0 && f > 0.f; if (early == 2 || ahead == early) strike(it, si, p, i, at, lap, in + (float)o * f); } }
}
static void turns_(int it, int si, int at)                   /* in the last sixteenth of a bar: its second half is RIFF's turn (riff.c), where there is one */
{
    if ((at & 15) != 15) return; const float half = spb * (1.f - (float)g.swing * .01f) * .5f;
    for (int p = BASS; p < PARTS; p++) { int k; const int n = turn_note(si, p, at >> 4, &k); if (n >= 0 && heard_in(it, si, p, at)) later(p, n, lim((bk(si)[p][k].vel & 127) * 7 / 8, 1, 127), half * .9f / rate, half); }
}
static void percs(int it, int si, int at)                    /* the layers' step (perc.c) */
{
    if (!heard_in(it, si, DRUMS, at) || !(kit_now(it, si, at) >> DG_PERC & 1)) return;
    for (int l = 0; l < LAYERS; l++) {
        const u8 *y = g.perc[l]; const int h = perc_hit(y, (int)(steps_ % 5765760u)); if (!h || !y[PC_LEVEL]) continue;      /* (that many steps are whole rounds of every length) */
        if (g.perc_miss && (int)(stir_(steps_, (u32)l, 91u) % 100u) < g.perc_miss) continue; later(DRUMS, PERC_K[y[PC_SND]], lim(y[PC_LEVEL] * (h > 1 ? 127 : 98) / 100, 1, 127), .9f * spb / rate, 0.f);
    }
}
#include "build.c"
static volatile int zoom_ = -1;                              /* the bar chosen on PART's pages goes round alone; -1: the section does */
static int zoomed(int len) { return !song_ && zoom_ >= 0 && zoom_ * 16 < len; }
#include "round.c"
static void tick(void)
{
    if (count_) { if (--count_) { if (!(count_ & 3)) tock_(count_ == 16); return; } began_out(); }
    crow_step();
    int si = sec_now(), len = song_ ? item_len(item) * 16 : g.s[si].bars * 16, raw = (int)(steps_ - begun), fresh = 0;
    if (pf_next >= 0 && raw && ((lb_on > 1 ? lb_ends(raw) : raw >= len) || (pf_soon && !(raw & 15)))) { g.cur = (u8)pf_next; pf_next = -1; pf_soon = 0; song_ = 0; begun = steps_; raw = lap_ = 0; si = g.cur; len = g.s[si].bars * 16; }      /* PERFORM: the section asked for */
    if (raw >= len) { begun = steps_; raw = 0; if (song_) { if (++item >= g.nchain) { item = 0; run = 0; ended = 1; last_chord(); return; } si = sec_now(); len = item_len(item) * 16; } else lap_++; }
    const int off = song_ ? item_at(item) : 0, z = zoomed(len), live = song_ && g.how[item] == I_LIVE ? g.play[item] : 0; at_ = off + raw; if (z) at_ = zoom_ * 16 + (raw & 15);
    if (!(raw & 15)) { pr_now = pr_next++; if (!raw) pr_begin(si, off >> 4); }
    const int lp = pf_loop; if (lp != pf_looped) { pf_looped = lp; pf_base = at_ & ~(lp - 1); } if (lp) at_ = (pf_base < off + len ? pf_base : off) + (raw & (lp - 1));
    if (pf_build == 2 && !(raw & 15)) { pf_build = pf_out = 0; fresh = 1; } if (!pf_build) pf_since = raw & 3; else pf_since++;
    if (lb_step(raw)) fresh = 1;
    const int roll = lb_rolls();
    if (own_click && !(raw & 3)) tock_(!(raw & 15));
    const int drums = g.s[si].p[DRUMS].on && !(pf_out & 1) && (!pf_solo || pf_solo & 1);
    if (drums && (fresh || (live & P_DROP && !raw))) note(DRUMS, 49, 112, 0.f, 0);
    if (pf_build) { if (drums) build_drums(pf_since < 48 ? pf_since : 48 + (pf_since & 7), 64); } else if (pf_fill) { if (drums) fill_hits(raw); } else if (roll >= 0) { if (drums) build_drums(roll, lb_roll()); } else if (live & P_BUILD) { if (drums) build_drums(raw, len); } else if (live & P_FILL && raw >= len - 4 && drums) fill_hits(raw);
    if (song_ && g.how[item] == I_BUILD && drums && roll < 0) build_drums(at_, len);
    if (song_ && g.how[item] == I_DROP && !at_ && drums) note(DRUMS, 49, 112, 0.f, 0);
    const int hats = pf_k[PK_ENERGY]; if (hats > 8 && raw & 1 && heard_in(item, si, DRUMS, at_) && kit_now(item, si, at_) >> DG_HATS & 1 && (int)(stir_(steps_, 3u, 17u) % 100u) < hats * 2) later(DRUMS, 42, 40 + hats / 2, 0.f, 0.f);
    strikes(item, si, at_, song_ ? lap_of(item) : z ? 0 : lap_, early_ == steps_ && early_si == si ? 0 : 2, 0.f); percs(item, si, at_); if (song_ && heard_in(item, si, DRUMS, at_)) busier(item, si, at_, kit_now(item, si, at_)); turns_(item, si, at_); lb_more(item, si, at_);
    if (pf_rec) { int on = 0; for (int p = 0; p < PARTS; p++) if (heard_in(item, si, p, at_)) on |= 1 << p; const int bl = pf_build || roll >= 0 || (live & P_BUILD), fl = pf_fill || (live & P_FILL && raw >= len - 4); if (drums && (bl || fl)) on |= 1; pf_heard(si, raw, on | (bl ? P_BUILD : 0) | (fl ? P_FILL : 0), fresh || (live & P_DROP && !raw)); }
    steps_++;
    if (g.live[L_FEEL]) {                                    /* what comes early in the next step goes out during this one */
        int at = at_ + 1, it = item, s2 = si, lap = z ? 0 : lap_; if (z && !(at & 15)) at -= 16; if (lp) at = at_ - (raw & (lp - 1)) + ((raw + 1) & (lp - 1)); else if (raw + 1 >= len) { lap++; at = 0; if (song_ && ++it < g.nchain) { s2 = g.chain[it]; at = item_at(it); } if (!song_ && pf_next >= 0 && lb_on < 2) s2 = pf_next; } if (song_ && it >= g.nchain) return;
        const int ahead = g.pr_on && !lp && raw + 1 >= len && xb_of == s2 && xb->ver == bake_ver; if (ahead) pr_swap(s2);      /* (they are the next round's) */
        early_ = steps_; early_si = s2; strikes(it, s2, at, song_ ? lap_of(it) : lap, 1, spb * (steps_ & 1 ? 1.f + (float)g.swing * .01f : 1.f - (float)g.swing * .01f)); if (ahead) pr_swap(s2);
    }
}
EXPORT(mix) ST_HOT float *mix(int n)
{
    if (n > BLOCK) n = BLOCK; midi_block(n);
    for (int c = 0; c < 4; c++) for (int i = 0; i < n; i++) out[c * BLOCK + i] = 0.f;
    int ck_at = ck_env > .001f ? 0 : n;
    for (int i = 0; i < n;) {
        if (ext_) { if (run && due_ && hold_ <= 0.f) { due_ = 0; tick(); left_ = spb; } } else if (run && left_ <= 0.f) { tick(); left_ += step_len(); }
        if (ck_new) { if (ck_at == n) ck_at = i; ck_ph = 0; ck_up = (u32)((ck_new == 2 ? 1760.f : 1320.f) / rate * 4294967296.f); ck_env = ck_new == 2 ? .4f : .22f; ck_by = 1.f - 180.f / rate; ck_new = 0; }
        int m = n - i; if (m > 32) m = 32; if (run && !ext_ && (float)m > left_) { m = (int)left_; if (m < 1) m = 1; }
        turn_(m); bank_turn(m); pulses_out(m); answers_out(); later_out(m); duck += (1.f - duck) * (float)m / (rate * .11f); drums_out(i, m, (float)g.level[DRUMS] * .01f); moving(); riser_out(i, m, (float)g.level[DRUMS] * .01f); voices_out(i, m); i += m; hold_ -= (float)m; if (run) { left_ -= (float)m; if (ext_ && left_ < 0.f) left_ = 0.f; } else free_ += (float)m / spb;
    }
    room_out(n); for (int i = 0; i < n; i++) out[n + i] = out[BLOCK + i]; if (ck_at < n) click_out(ck_at, n); return out;
}
EXPORT(notes) const ev_t *notes(int si, int p) { return bk(si)[p]; }
EXPORT(count) int count(int si, int p) { return bn(si)[p]; }
EXPORT(sound_name) const char *sound_name(int p, int i) { return i < sounds(p) ? SND[p][i].name : ""; }
EXPORT(engine_name) const char *engine_name(int p, int i) { return p == DRUMS ? "KIT" : WAVE_N[SND[p][lim(i, 0, sounds(p) - 1)].wave]; }
/* a note played by the page's sample tunes: kept as if from the keys, not sounding; add() after the last */
EXPORT(sample) void sample(int first, int at, int len, int n) { if (first) { caps = 0; cap_run = 0; } if (caps < CAPS) cap[caps++] = (cap_t){(float)at, (float)len, (u8)n, 96, 0}; }
EXPORT(scale_title) const char *scale_title(int i) { return SCALE_[lim(i, 0, SCALES - 1)].title; }
EXPORT(tune_title) const char *tune_title(int i) { return TUNE_[lim(i, 0, TUNES - 1)].title; }
EXPORT(scales) int scales(int tunes) { return tunes ? TUNES : SCALES; }
EXPORT(scale_key) int scale_key(int i, int k) { const scale_t *c = &SCALE_[lim(i, 0, SCALES - 1)]; return k < 0 ? c->n : c->key[k % c->n]; }
EXPORT(pitch_at) int pitch_at(int n) { return tun_[n & 127]; }                     /* tenths of a cent */
/* the knobs, for the page: what of one. name, words (0 past the last), or 0 lowest, 1 highest, 2 what nought is shown as, 3 whether this part has it */
EXPORT(knob_name) const char *knob_name(int i) { return KNOB_[lim(i, 0, SYN + FXS - 1)].full; }
EXPORT(knob_word) const char *knob_word(int i, int k) { const dial_t *q = &KNOB_[lim(i, 0, SYN + FXS - 1)]; return !q->w || k < 0 || k > q->hi - q->lo ? 0 : q->w[k]; }
EXPORT(knob_is) int knob_is(int i, int what) { const dial_t *q = &KNOB_[lim(i, 0, SYN + FXS - 1)]; return what == 0 ? q->lo : what == 1 ? q->hi : what == 2 ? q->base : !none_(g.part, i); }
/* the layers, for the page */
EXPORT(perc_name) const char *perc_name(int i) { return PERC_N[lim(i, 0, PERCS - 1)]; }
EXPORT(perc_hits) int perc_hits(int l, int step) { return perc_hit(g.perc[lim(l, 0, LAYERS - 1)], step); }
EXPORT(slot_now) int slot_now(void) { return g.slot; }
EXPORT(slot_at) int slot_at(void) { return (int)((u8 *)&g.slot - (u8 *)&g); }
/* Song Position, before a Continue: that many 16ths from the top, in the song or round the section, whichever PLAY last played */
EXPORT(song_at) void song_at(int n)
{
    int all = 0; steps_ = (u32)n; pr_next = ((u32)n + 15u) / 16u; pr_now = (u32)n / 16u; cut16_ = pulse_ = 0; ended = lap_ = 0; early_ = ~0u; if (song_) for (int i = 0; i < g.nchain; i++) all += item_len(i) * 16;
    if (all) { int r = n % all; for (item = 0; r >= item_len(item) * 16; item++) r -= item_len(item) * 16; begun = steps_ - (u32)r; }
    else { const int len = g.s[g.cur].bars * 16; lap_ = len ? n / len : 0; begun = steps_ - (u32)(len ? n % len : 0); }
    pr_from = (n - (int)(steps_ - begun)) / 16 - (song_ ? item_from(item) : 0);
}
