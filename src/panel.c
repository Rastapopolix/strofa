/* The FM-1's panel: 14 buttons, 7 knobs, 27 keys, and what the screen shows of them (pages.c). Part of strofa.c's unit.
 * SELECT section, ALGORITHM part, PRESETS its sound; the four knobs by page. HOME is the song; eight buttons each open a group of pages (GROUP), the same doors as Tessera's, Soft Wax's and Reel's, and
 * again the group's next page, after the last the first. SELECT turns the same pages and stops at the ends; on PART's (ARP) it picks the bar, and SAVE + SELECT turns them.
 * REC adds, PLAY the section. SAVE tapped keeps the song. SAVE held: PLAY the song, OCT- undo, FX redo, ENV the part on or off, ARP answers, REC keeps the answer, SEL the songs, GLO day or night, OCT+ the colours.
 * HOME tapped goes home, as it is let go; held, it is the settings. OCT- and OCT+ the octave; OCT+ held, help (help.c). */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, BUTTONS };
enum { PG_SONG, PG_DRUM, PG_KEY, PG_NEW, PG_SOUND, PG_ANS, PG_SONGS, PG_MIDI, PG_TUNE, PG_FILT, PG_AMP, PG_LFO1, PG_LFO2, PG_SEND, PG_ECHO, PG_VERB, PG_MIX, PG_FEEL, PG_LAND, PG_PC1, PG_PC2, PG_PC3, PG_PCM, PG_BARS, PG_PART, PG_CHRD, PG_SECT, PG_ORD, PG_PERF, PG_HEAR, PG_LEV, PG_SCL, PG_RHY, PG_DEV, PG_LANE, PG_MIN, PG_CROW, PG_MON, PG_PLACE, PG_GEAR, PG_BUILD, PG_PROG, PG_RIFF, PG_KIT, PG_FILL, PAGES };      /* from PG_FILT, synth.c's knobs, four a page */
enum { LOW_KEY = 53, ME_LIST = 1, ME_FADERS, ME_ABOUT, ME_MARK };                                       /* the lowest key, an F */
static int menu_, row_, octu_, kf_[4]; static float octu_t;      /* the settings: 0 shut, else an ME_, and the row; OCT+ is down, and for how long; how far each knob is, 0 to 100, -1 a choice */
static const char *const TITLE_[PAGES] = {"HOME", "MAP", "KEY", "NEW", "SOUND", "ANSWER", "SONGS", "MIDI OUT", "TUNING", "FILTER", "ENVELOPE", "LFO 1", "LFO 2", "SENDS", "ECHO", "REVERB", "MIX", "FEEL", "LAND", "LAYER 1", "LAYER 2", "LAYER 3", "LAYERS", "BARS", "PART", "CHORDS", "SECTION", "ORDER", "PERFORM", "LISTEN", "MIXER", "SCALE", "RHYME", "DEVICES", "LANES", "MIDI IN", "CROW", "MONITOR", "PLACE", "GEAR", "BUILD", "PROGRESSION", "RIFF", "KIT", "FILLS"};
static u8 own_accel = 1, own_lights = 2, own_dark; static int own_power = -1;      /* the FM-1's own: knobs speed up; how bright; the screen off after (0: never); the battery, as the host says: 0 to 3 bars, 4 USB, -1 not known */
static int page_, save_, home_, help_, oct_, load_, load_top, used_; static float say_t, knob_t, home_t; static char say_[24], kn_[4][6], kv_[4][8]; static u8 led_[14 + 27], down_[27], knob_;
static void copy(char *d, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static void say(const char *s) { copy(say_, s, 21); say_t = 1.6f; knob_t = 0.f; }
EXPORT(power_is) void power_is(int l) { if (!l && own_power > 0) say("BATTERY LOW"); own_power = l; }
static void num(char *d, int n) { char t[8]; int k = 0, m = n < 0 ? -n : n; do t[k++] = (char)('0' + m % 10); while ((m /= 10)); if (n < 0) t[k++] = '-'; while (k) *d++ = t[--k]; *d = 0; }
#include "save.c"
static const char *const PART_N[PARTS] = {"DRUMS", "BASS", "PADS", "LEAD", "COUNTER"};
static const char *const QNT_N[QNTS] = {"OFF", "SNAP", "WHITE", "ALL", "CHRD", "HARM"};
static const char *const BANK_N[GEN_AB_N] = {"ALL", "DUB", "REGGA", "TECHN", "HIPHP", "DNB", "HOUSE", "AMBNT", "BREAK", "ELCTR", "GARAG", "HALF", "DOWNT", "AFRO"};
static void valued(char *d, int k) { const dial_t *q = &KNOB_[k]; const int x = *knob_at(&g, g.part, k); if (q->w) copy(d, q->w[x - q->lo], 6); else num(d, x + q->base); }      /* a synth.c knob, as it is shown */
static int pc_at(int i) { return page_ == PG_PCM ? i == 3 ? PC_ALL - 1 : i * PC_SET + PC_LEVEL : (page_ - PG_PC1) * PC_SET + i; }      /* the knob's place among perc.c's settings */
static int on_bars(void); static void bars_knobs(void); static void prog_knobs(void); static void prog_turn(int i, int o); static void prog_key(int k); static int on_setup(int pg); static void setup_knobs(void); static void ps_knobs(void); static int chord_bar(void); static int ord_at(void); static const char *how_name(int k);
static const char *const RH_N[RHYMES] = {"OFF", "ABAB", "AABB", "ABBA"};
static int lev_of(int i) { return i == 3 && save_ ? COUNTER : DRUMS + i; }      /* MIXER: whose level a knob is. Five parts, four knobs: the counter's is the lead's with SAVE held */
static int sc_group(void) { int k = 0; while (g.scale >= SC_FIRST[k + 1]) k++; return k; }      /* the SCALE page's group that this one is in */
static int tn_group(void) { int k = 0; while (g.tune >= TN_FIRST[k + 1]) k++; return k; }      /* and TUNING's */
static void knobs_as(void)                                    /* their names and values, on this page */
{
    const sec_t *s = &g.s[g.cur]; const part_t *p = &s->p[g.part]; for (int i = 0; i < 4; i++) { kn_[i][0] = kv_[i][0] = 0; kf_[i] = -1; }
    if (page_ == PG_DRUM) { copy(kn_[0], "BANK", 6); copy(kn_[1], "X", 6); copy(kn_[2], "Y", 6); copy(kn_[3], "DENS", 6); copy(kv_[0], BANK_N[s->bank], 8); num(kv_[1], s->x); num(kv_[2], s->y); num(kv_[3], s->dens); kf_[1] = s->x * 100 / 255; kf_[2] = s->y * 100 / 255; kf_[3] = s->dens; }
    else if (page_ == PG_KEY) { copy(kn_[0], "KEY", 6); copy(kn_[1], "SCALE", 6); copy(kn_[2], "FIND", 6); copy(kv_[0], pc_name(g.key), 8); copy(kv_[1], SCALE_[g.scale].name, 8); copy(kv_[2], g.own_key ? "NO" : "YES", 8); copy(kn_[3], "QNT", 6); copy(kv_[3], QNT_N[qnt()], 8); }
    else if (page_ == PG_SCL) { copy(kn_[0], "GROUP", 6); copy(kn_[1], "SCALE", 6); copy(kv_[0], SC_GROUP[sc_group()], 8); copy(kv_[1], SCALE_[g.scale].name, 8); }
    else if (page_ == PG_RIFF) {
        static const char *const N[RFS] = {"HITS", "SHIFT", "WALK", "TURN"}, *const T[3] = {"OFF", "BAR 4", "BAR 2"}; const u8 *y = g.riff[g.part]; const int on = lines_(g.part); for (int i = 0; i < RFS; i++) { copy(kn_[i], N[i], 6); if (!on) copy(kv_[i], "-", 8); else num(kv_[i], y[i]); }
        if (on) { kf_[0] = y[0] * 100 / 16; kf_[1] = y[1] * 100 / 15; kf_[2] = y[2]; copy(kv_[3], T[y[3]], 8); if (!y[0]) copy(kv_[0], "OWN", 8); }
    }
    else if (page_ == PG_KIT) { static const char *const N[DGS] = {"KICK", "SNARE", "HATS", "PERC"}; for (int i = 0; i < DGS; i++) { copy(kn_[i], N[i], 6); num(kv_[i], 100 + g.dr_lev[i]); kf_[i] = (100 + g.dr_lev[i]) * 100 / DR_MOST; } }
    else if (page_ == PG_FILL) { static const char *const T[3] = {"OFF", "BAR 4", "BAR 2"}; copy(kn_[0], "FILL", 6); if (g.dr_fill < 2) copy(kv_[0], g.dr_fill ? "OFF" : "AUTO", 6); else num(kv_[0], kf_[0] = (g.dr_fill - 1) * 10); copy(kn_[1], "TURN", 6); copy(kv_[1], T[g.dr_turn], 6); copy(kn_[2], "MOVE", 6); num(kv_[2], kf_[2] = g.dr_move); }
    else if (page_ == PG_NEW) { copy(kn_[0], "DRUMS", 6); copy(kv_[0], way_name(g.dr_way), 8); }
    else if (page_ == PG_RHY) { copy(kn_[0], "RHYME", 6); copy(kv_[0], RH_N[g.rhyme[g.cur]], 8); }
    else if (on_bars()) bars_knobs();
    else if (page_ == PG_PERF) ps_knobs();
    else if (page_ == PG_BUILD) { static const char *const N[4] = {"LONG", "DRUM", "BASS", "OPEN"}; for (int i = 0; i < 4; i++) { copy(kn_[i], N[i], 6); num(kv_[i], i ? kf_[i] = lb_set[i] : 4 << lb_set[0]); } }
    else if (page_ == PG_HEAR) { static const char *const W[3] = {"OFF", "ROUND", "BAR"}, *const Q[PARTS] = {"NONE", "BASS", "PADS", "LEAD", "CNTR"}; copy(kn_[0], "WHEN", 6); copy(kv_[0], W[g.hear[0]], 6); copy(kn_[1], "PULL", 6); num(kv_[1], g.hear[1]); kf_[1] = g.hear[1]; copy(kn_[2], "BY", 6); copy(kv_[2], Q[g.hear[2]], 6); copy(kn_[3], "HOLD", 6); if (HOLDS[g.hear[3]]) num(kv_[3], HOLDS[g.hear[3]]); else copy(kv_[3], "STAY", 6); }
    else if (page_ == PG_CHRD) { const int b = chord_bar(); copy(kn_[0], "WAY", 6); num(kv_[0], s->cseed + 1); copy(kn_[1], "LOOP", 6); if (g.pr_on) copy(kv_[1], "PROG", 6); else if (g.loop) num(kv_[1], g.loop); else copy(kv_[1], "HOME", 6); copy(kn_[2], "BAR", 6); num(kv_[2], b + 1); copy(kn_[3], "CHORD", 6); copy(kv_[3], g.b.ch[g.cur * BARS + b] && started(g.cur) ? chord_name(chord(g.cur)[b]) : "AUTO", 6); }
    else if (page_ == PG_PROG) prog_knobs();
    else if (page_ == PG_SECT) { copy(kn_[0], "SECT", 6); kv_[0][0] = (char)('A' + g.cur); kv_[0][1] = 0; copy(kn_[2], "BARS", 6); num(kv_[2], s->bars); copy(kn_[1], "TEMPO", 6); if (ext_) copy(kv_[1], "SYNC", 8); else num(kv_[1], g.bpm); copy(kn_[3], "SWING", 6); num(kv_[3], g.swing); kf_[3] = g.swing * 100 / 40; }
    else if (page_ == PG_ORD && save_) { static const char *const N[DGS] = {"KICK", "SNARE", "HATS", "PERC"}; for (int i = 0; i < DGS; i++) { copy(kn_[i], N[i], 6); copy(kv_[i], DO_N[own_of(ord_at(), i)], 6); } }
    else if (page_ == PG_ORD) { const int i = ord_at(); copy(kn_[0], "AT", 6); num(kv_[0], i + 1); copy(kn_[1], "PLAYS", 6); kv_[1][0] = (char)('A' + g.chain[i]); kv_[1][1] = 0; copy(kn_[2], "AS", 6); copy(kv_[2], how_name(g.how[i]), 6); copy(kn_[3], "LONG", 6); num(kv_[3], g.nchain); }
    else if (page_ >= PG_PC1 && page_ <= PG_PCM) for (int i = 0; i < 4; i++) { const int a = pc_at(i), x = perc_get(a), k = a % PC_SET; static const char *const N[4] = {"SOUND", "HITS", "STEPS", "TURN"}, *const M[4] = {"LEV1", "LEV2", "LEV3", "ODDS"}; copy(kn_[i], (page_ == PG_PCM ? M : N)[i], 6); if (page_ != PG_PCM && k == PC_SND) copy(kv_[i], PERC_N[x], 6); else if (page_ != PG_PCM && k == PC_HITS && !x) copy(kv_[i], "OFF", 4); else num(kv_[i], x); if (page_ == PG_PCM) kf_[i] = x; }
    else if (page_ == PG_LEV) { static const char *const N[PARTS] = {"DRUM", "BASS", "PADS", "LEAD", "CNTR"}; for (int i = 0; i < 4; i++) { const int q = lev_of(i); copy(kn_[i], N[q], 6); num(kv_[i], kf_[i] = g.level[q]); } }
    else if (page_ == PG_FEEL) { static const char *const N[4] = {"FEEL", "TOUCH", "LIFE", "DRIFT"}; for (int i = 0; i < 4; i++) { copy(kn_[i], N[i], 6); num(kv_[i], kf_[i] = g.live[i]); } }
    else if (page_ >= PG_FILT && page_ <= PG_MIX) for (int i = 0; i < 4; i++) { const int k = (page_ - PG_FILT) * 4 + i; if (!none_(g.part, k)) { copy(kn_[i], KNOB_[k].name, 6); valued(kv_[i], k); if (!KNOB_[k].w) kf_[i] = (*knob_at(&g, g.part, k) - KNOB_[k].lo) * 100 / (KNOB_[k].hi - KNOB_[k].lo); } }
    else if (page_ == PG_TUNE) { copy(kn_[0], "GROUP", 6); copy(kn_[1], "TUNE", 6); copy(kv_[0], TN_GROUP[tn_group()], 8); copy(kv_[1], TUNE_[g.tune].name, 8); }
    else if (page_ == PG_SOUND) { copy(kn_[0], "SOUND", 6); copy(kn_[1], "TONE", 6); copy(kn_[2], "SHAPE", 6); copy(kn_[3], "ROOM", 6); copy(kv_[0], SND[g.part][g.sound[g.part]].name, 6); num(kv_[1], g.tone[g.part]); num(kv_[2], g.shape[g.part]); num(kv_[3], g.room[g.part]); kf_[1] = g.tone[g.part] + 50; kf_[2] = g.shape[g.part] + 50; kf_[3] = g.room[g.part] + 50; if (g.part != DRUMS) { copy(kn_[0], "OCT", 6); num(kv_[0], g.oct[g.part]); kf_[0] = 50 + g.oct[g.part] * 50 / OCTS; } }
    else if (page_ == PG_ANS) { copy(kn_[0], "BY", 6); copy(kn_[1], "VARY", 6); copy(kn_[2], "TIMES", 6); copy(kn_[3], "WAIT", 6); copy(kv_[0], g.an_by ? PART_N[g.an_by] : "SAME", 6); num(kv_[1], g.an_vary); if (!g.an_on) copy(kv_[2], "OFF", 8); else if (g.an_times > 8) copy(kv_[2], "LOOP", 8); else num(kv_[2], g.an_times); num(kv_[3], g.an_wait); kf_[1] = g.an_vary; }
    else if (on_setup(page_)) setup_knobs();
    else { copy(kn_[0], "STRAY", 6); copy(kn_[1], "LEVEL", 6); copy(kn_[2], "KEEP", 6); copy(kn_[3], "TEMPO", 6); num(kv_[0], p->stray); num(kv_[1], g.level[g.part]); num(kv_[2], keep_); if (ext_) copy(kv_[3], "SYNC", 8); else num(kv_[3], g.bpm); }
}
static int chosen_(void);
/* Tessera's short names (its ui_mono.c, mo_abbr): four letters at most; longer, the first and the consonants after it (TEMPO, TMP); fewer than three of those, the first four */
static void short_(char *d)
{
    char w[8]; int n = 0, k = 1; for (; d[n] && n < 7; n++) w[n] = d[n]; if (n <= 4) return;
    for (int i = 1; i < n && k < 4; i++) if (w[i] != 'A' && w[i] != 'E' && w[i] != 'I' && w[i] != 'O' && w[i] != 'U') d[k++] = w[i];
    if (k < 3) for (k = 1; k < 4; k++) d[k] = w[k];
    d[k] = 0;
}
static void knobs(void) { knobs_as(); for (int i = 0; i < 4; i++) short_(kn_[i]); }
static void turned(int k) { static int was = -1; int id = page_ * 8 + k + g.part * 512 + chosen_() * 4096; if (knob_t <= 0.f || id != was) mark(); was = id; knob_ = (u8)k; knob_t = 1.6f; say_t = 0.f; }      /* a knob's turn is one step of UNDO */
#include "tap.c"
static float ui_t;                                           /* seconds, by the pictures: the browser's clock; the FM-1 has its own */
#ifndef UI_MS
#define UI_MS() (u32)(ui_t * 1000.f)
#endif
static void tap_tempo(void)                                  /* SAVE + REC while no part answers (ANSWER keeps its own with it). A run of taps is one step of undo */
{
    if (ext_) { say("FOLLOWS A CLOCK"); return; } const int v = tap_(UI_MS()); say("TAP"); if (!v) return; if (tap_n == 2u) mark(); set(V_BPM, 0, v); say_[3] = ' '; num(say_ + 4, g.bpm);
}
static void sound_said(void) { say(SND[g.part][g.sound[g.part]].name); int k = 0; while (say_[k]) k++; copy(say_ + k, ", ", 3); copy(say_ + k + 2, engine_name(g.part, g.sound[g.part]), 9); }
static const char *syn_name(int p, int k);
static const char *fd_name(int to)
{
    static const char *const N[5] = {" LEVEL", " TONE", " SHAPE", " ROOM", " STRAY"}, *const Q[PARTS] = {"DRUM", "BASS", "PADS", "LEAD", "CNTR"}, *const O[FT_SYN - FT_DENS] = {"DENSITY", "MAP X", "MAP Y", "TEMPO", "SWING", "SWEEP", "VARY"}; static char b[12];
    static const char *const V_N[4] = {"FEEL", "TOUCH", "LIFE", "DRIFT"}; if (!to || to >= FD_TOP) return "OFF"; if (to >= FT_KIT) { static const char *const D[4] = {"KICK LEVEL", "SNARE LEVEL", "HATS LEVEL", "PERC LEVEL"}; return D[to - FT_KIT]; } if (to >= FT_PERF) { static const char *const P[3] = {"ENERGY", "ALL ROOM", "DIRT"}; return P[to - FT_PERF]; } if (to >= FT_PERC) { const int a = to - FT_PERC; if (a == PC_ALL - 1) return "LAYERS ODDS"; static const char *const S[PC_SET] = {" SOUND", " HITS", " STEPS", " TURN", " LEVEL"}; copy(b, "LAY1", 5); b[3] = (char)('1' + a / PC_SET); copy(b + 4, S[a % PC_SET], 8); return b; } if (to >= FT_LIVE) return V_N[to - FT_LIVE]; if (to >= FT_FX) return syn_name(0, SYN + to - FT_FX); if (to >= FT_SYN) return syn_name((to - FT_SYN) / SYN, (to - FT_SYN) % SYN); if (to >= FT_DENS) return O[to - FT_DENS]; copy(b, Q[(to - 1) % 5], 12); copy(b + 4, N[(to - 1) / 5], 8); return b;
}
static const char *syn_name(int p, int k)                    /* "BASS CUTOFF" */
{
    static const char *const Q[PARTS] = {"DRUM ", "BASS ", "PADS ", "LEAD ", "CNTR "}, *const F[3] = {"ECHO ", "RVRB ", ""}; static char b[14]; copy(b, k < SYN ? Q[p] : F[(k - SYN) / 4], 7); int n = 0; while (b[n]) n++; copy(b + n, KNOB_[k].full, 8); b[11] = 0; return b;
}
static u8 fd_knob; static int bake_due; static float fd_t;
static void fd_set(int to, int x)                            /* a fader at x, 0-127, over the setting's range. A run of moves is one step of undo */
{
    sec_t *s = &g.s[sec_now()]; const int p = (to - 1) % 5, pc = (x * 100 + 63) / 127, two = lim(pc - 50, -50, 50); if (to >= FT_PERF && to < FT_KIT) { set(V_PF, to == FT_PERF ? 0 : to - FT_PERF + 1, to == FT_PERF ? two : pc); return; } if (fd_t <= 0.f && to != FT_SWEEP) mark(); fd_t = 1.6f;
    if (to >= FT_KIT) { set(V_DRUM, 3 + to - FT_KIT, (x * DR_MOST + 63) / 127); return; }
    if (to >= FT_PERC) { const int a = to - FT_PERC, k = a % PC_SET, lo = a < PC_ALL - 1 && k == PC_STEPS ? 2 : 0; perc_set(a, lo + (x * (perc_top(a) - lo) + 63) / 127); return; }
    if (to >= FT_LIVE) { g.live[to - FT_LIVE] = (u8)pc; return; }
    if (to >= FT_SYN) { const int k = to >= FT_FX ? SYN + to - FT_FX : (to - FT_SYN) % SYN, q = to >= FT_FX ? 0 : (to - FT_SYN) / SYN, lo = KNOB_[k].lo, n = KNOB_[k].hi - lo; if (!none_(q, k)) *knob_at(&g, q, k) = (i8)(lo + (x * n + 63) / 127); return; }
    if (to < FT_TONE) g.level[p] = (u8)pc; else if (to < FT_SHAPE) g.tone[p] = (i8)two; else if (to < FT_ROOM) g.shape[p] = (i8)two; else if (to < FT_STRAY) g.room[p] = (i8)two; else if (to < FT_DENS) { s->p[p].stray = (u8)pc; bake_due = 1; }
    else switch (to) { case FT_DENS: s->dens = (u8)pc; bake_due = 1; break; case FT_X: s->x = (u8)(x * 2); bake_due = 1; break; case FT_Y: s->y = (u8)(x * 2); bake_due = 1; break; case FT_TEMPO: set(V_BPM, 0, 60 + x); break; case FT_SWING: g.swing = (u8)(x * 40 / 127); break; case FT_SWEEP: hand_to = (float)(x > 60 && x < 68 ? 0 : x - 64) * .7f; pf_k[PK_SWEEP] = (i8)lim((int)(hand_to * 1.14f), -50, 50); break; default: g.an_vary = (u8)pc; break; }
}
static int fader_of(int i)                                   /* this page's knob, as something a fader can set; 0 none */
{
    const int p = g.part; if (page_ == PG_LEV) return FT_LEVEL + lev_of(i); if (page_ == PG_FEEL) return FT_LIVE + i; if (page_ >= PG_PC1 && page_ <= PG_PCM) return FT_PERC + pc_at(i); if (page_ >= PG_FILT && page_ <= PG_MIX) { const int k = (page_ - PG_FILT) * 4 + i; return k >= SYN ? FT_FX + k - SYN : none_(p, k) ? 0 : FT_SYN + p * SYN + k; }
    if (page_ == PG_KIT) return FT_KIT + i;
    if (page_ == PG_PERF) return i == 1 ? FT_SWEEP : FT_PERF + (i ? i - 1 : 0);
    switch (page_) { case PG_SONG: return i == 0 ? FT_STRAY + p : i == 1 ? FT_LEVEL + p : i == 3 ? FT_TEMPO : 0; case PG_SOUND: return i == 1 ? FT_TONE + p : i == 2 ? FT_SHAPE + p : i == 3 ? FT_ROOM + p : 0; case PG_DRUM: return i ? FT_X + (i == 3 ? -1 : i - 1) : 0; case PG_SECT: return i == 1 ? FT_TEMPO : i == 3 ? FT_SWING : 0; case PG_ANS: return i == 1 ? FT_VARY : 0; default: return 0; }
}
EXPORT(faders) int faders(float dt)                          /* each picture: what the faders did. Answers an FD_ */
{
    if (fd_t > 0.f) fd_t -= dt; const int f = fd_frame(save_, menu_ == ME_FADERS, fd_knob); if (bake_due) { bake_due = 0; bake(); } return f;
}
/* The groups: which button, and its pages in order. 255: no more */
typedef struct { u8 b, pg[7]; } group_t; enum { GROUPS = 9, NO_PG = 255, GR_SETUP = 8 };
static const group_t GROUP[GROUPS] = {{B_SEL, {PG_KEY, PG_SCL, PG_CHRD, PG_PROG, PG_TUNE, NO_PG}}, {B_ENV, {PG_AMP, PG_KIT, NO_PG}}, {B_LFO, {PG_LFO1, PG_LFO2, NO_PG}}, {B_FX, {PG_SEND, PG_ECHO, PG_VERB, PG_MIX, NO_PG}}, {B_SEQ, {PG_SECT, PG_NEW, PG_ORD, PG_RHY, NO_PG}},
    {B_ARP, {PG_BARS, PG_PART, PG_PLACE, PG_ANS, PG_HEAR, PG_RIFF, PG_FILL}}, {B_EDIT, {PG_DRUM, PG_PC1, PG_PC2, PG_PC3, PG_PCM, PG_SOUND, PG_FILT}}, {B_GLO, {PG_PERF, PG_BUILD, PG_FEEL, PG_LAND, NO_PG}}, {B_HOME, {PG_DEV, PG_MIDI, PG_GEAR, PG_LANE, PG_MIN, PG_CROW, PG_MON}}};      /* (the last is MIDI SETUP, which the settings open) */
static const char *tab_name(int pg) { static const char *const T[PAGES] = {[PG_DRUM] = "MAP", [PG_KEY] = "KEY", [PG_NEW] = "NEW", [PG_SOUND] = "SND", [PG_ANS] = "ANSW", [PG_MIDI] = "OUT", [PG_TUNE] = "TUNE", [PG_FILT] = "FILT", [PG_AMP] = "ENV", [PG_LFO1] = "LFO1", [PG_LFO2] = "LFO2", [PG_SEND] = "SEND", [PG_ECHO] = "ECHO", [PG_VERB] = "RVRB", [PG_MIX] = "MIX", [PG_FEEL] = "FEEL", [PG_LAND] = "LAND", [PG_PC1] = "LAY1", [PG_PC2] = "LAY2", [PG_PC3] = "LAY3", [PG_PCM] = "LAYS", [PG_BARS] = "BARS", [PG_PART] = "PART", [PG_CHRD] = "CHRD", [PG_SECT] = "SECT", [PG_ORD] = "ORDR", [PG_PERF] = "PERF", [PG_HEAR] = "HEAR", [PG_SCL] = "SCALE", [PG_RHY] = "RHYM", [PG_DEV] = "DEV", [PG_LANE] = "LANE", [PG_MIN] = "IN", [PG_CROW] = "CROW", [PG_MON] = "MON", [PG_PLACE] = "PLCE", [PG_GEAR] = "GEAR", [PG_BUILD] = "BLD", [PG_PROG] = "PROG", [PG_RIFF] = "RIFF", [PG_KIT] = "KIT", [PG_FILL] = "FILL"}; return T[pg]; }
static int beats_(int pg) { return pg == PG_DRUM || (pg >= PG_PC1 && pg <= PG_PCM) || pg == PG_KIT || pg == PG_FILL; }      /* the drums' own pages */
static int has_pg(int pg) { return g.part == DRUMS ? pg != PG_AMP && pg != PG_RIFF : !beats_(pg); }      /* this part has it */
static int group_of(int pg) { for (int i = 0; i < GROUPS; i++) for (int k = 0; k < 7 && GROUP[i].pg[k] != NO_PG; k++) if (GROUP[i].pg[k] == pg) return i; return -1; }
static int group_pages(int gr, u8 *pg) { int n = 0; for (int k = 0; k < 7 && GROUP[gr].pg[k] != NO_PG; k++) if (has_pg(GROUP[gr].pg[k])) pg[n++] = GROUP[gr].pg[k]; return n; }      /* those there are for this part */
#include "pages.c"
#include "setup.c"
#include "bpage.c"
#include "place.c"
static int ord_at(void) { return lim(ord_, 0, g.nchain - 1); }
static const char *how_name(int k) { return HOW_N[lim(k, 0, HOWS - 1)]; }
static void to_page(int p) { page_ = p; if (on_setup(p)) setup_ = p; knob_t = say_t = 0.f; if (!on_bars()) all_ = 0; }
static void page_step(int o, int round) { const int gr = group_of(page_); if (gr < 0) return; u8 pg[7]; const int n = group_pages(gr, pg); int at = 0; for (int i = 0; i < n; i++) if (pg[i] == page_) at = i; at += o; if (round) at = (at + n) % n; if (at >= 0 && at < n && pg[at] != page_) to_page(pg[at]); }
#include "boot.c"
#define TOUCHED() do { if (boot_t < 9.f) boot_t = 9.f; } while (0)
static void section_step(int o) { int c = g.cur; for (int k = 0; k < SECS; k++) { c = (c + o + SECS) % SECS; if (g.s[c].used) break; } if (run && song_) say("STOP THE SONG FIRST"); else set(V_CUR, 0, c); }
static void song_long(int o)                                 /* one more at the end, like the last; or one fewer */
{
    if (o > 0) { if (g.nchain == CHAIN) { say("32 IS THE MOST"); return; } item_copy(g.nchain, g.nchain - 1); g.nchain++; }
    else if (g.nchain > 1) { ST_LOCK(); g.nchain--; if (item >= g.nchain) item = 0; ST_FREE(); } ord_ = g.nchain - 1;
}
EXPORT(enc) void enc(int i, int d)                           /* 0 SELECT, 1 ALGORITHM, 2 PRESETS, 3 to 6 the knobs */
{
    TOUCHED(); if (octu_) { help_ = i + 1; octu_t = 1.f; return; }
    if (menu_) {
        const int k = d > 0 ? 1 : -1; if (menu_ == ME_FADERS) { if (i == 0 || i == 2 || i == 3) fd_turn(0, k); else if (i > 3) { fd_turn(i - 3, k); dirty = 1; } }
        else if (menu_ >= ME_ABOUT) { if (i == 0 || i == 2 || i == 3) { menu_ = k > 0 ? ME_MARK : ME_ABOUT; say_t = 0.f; } }
        else if (menu_ == ME_LIST && (i == 0 || i == 2 || i == 3)) { row_ = lim(row_ + k, 0, ROWS - 1); say_t = 0.f; } else if (menu_ == ME_LIST && i == 4) row_set(d); return;
    }
    sec_t *s = &g.s[g.cur]; const int o = d > 0 ? 1 : -1;
    if (i == 0 && on_bars() && save_) { used_ = 1; bar_c = lim(bar_now() + o, 0, s->bars); knob_t = say_t = 0.f; return; }
    if (i == 0 && group_of(page_) >= 0) { if (save_) used_ = 1; page_step(o, 0); return; }
    if (i == 0) { section_step(o); return; }
    if (i == 1 && on_bars()) { const int q = ((all_ ? PARTS : g.part) + o + PARTS + 1) % (PARTS + 1); all_ = q == PARTS; if (!all_) set(V_PART, 0, q); knob_t = say_t = 0.f; return; }
    if (i == 1) { set(V_PART, 0, (g.part + o + PARTS) % PARTS); if (!has_pg(page_)) page_ = page_ == PG_AMP ? PG_KIT : page_ == PG_KIT ? PG_AMP : page_ == PG_RIFF ? PG_FILL : page_ == PG_FILL ? PG_RIFF : PG_SOUND; say(PART_N[g.part]); knob_t = 0.f; return; }
    if (i == 2) { if (all_) return; mark(); g.sound[g.part] = (u8)((g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); sound_said(); return; }
    i -= 3; if (save_) used_ = 1; if ((page_ == PG_NEW && i) || page_ == PG_SONGS || ((page_ == PG_SCL || page_ == PG_TUNE) && i > 1) || (page_ == PG_RHY && i)) return;      /* (SAVE let go after a knob: nothing is saved) */
    if (on_setup(page_)) { setup_turn(i, d, o); return; }
    if (page_ == PG_PLACE && !i) { knob_ = 0; knob_t = 1.6f; say_t = 0.f; if (save_) place_note(o); else place_pick(o); return; }
    if (page_ == PG_PERF) { knob_ = (u8)i; knob_t = 1.6f; say_t = 0.f; fd_knob = (u8)fader_of(i); set(V_PF, i, pf_k[i] + 2 * d); return; }      /* (the hands, not the song: no step of undo) */
    if (page_ == PG_BUILD) { knob_ = (u8)i; knob_t = 1.6f; say_t = 0.f; dirty = 1; set(V_LB, i, lb_set[i] + (i ? d : o)); return; }
    if (page_ == PG_LEV) { const int q = lev_of(i); turned(i + (q == COUNTER)); knob_ = (u8)i; fd_knob = (u8)fader_of(i); g.level[q] = (u8)lim(g.level[q] + d, 0, 100); return; }
    turned(i); fd_knob = (u8)fader_of(i);
    if (page_ == PG_DRUM) set(i == 0 ? V_BANK : i == 1 ? V_X : i == 2 ? V_Y : V_DENS, 0, (i == 0 ? s->bank + o : i == 1 ? s->x + 3 * d : i == 2 ? s->y + 3 * d : s->dens + d));
    else if (page_ == PG_KEY) { if (i == 0) { if (save_) { used_ = 1; say("KEY ONLY"); } set(V_KEY, save_, (g.key + o + 12) % 12); } else if (i == 1) { set(V_SCALE, 0, (g.scale + o + SCALES) % SCALES); } else if (i == 2) set(V_OWNKEY, 0, o < 0); else set(V_QNT, 0, lim(qnt() + o, 0, QNTS - 1)); }
    else if (page_ == PG_SCL) set(V_SCALE, 0, i ? (g.scale + o + SCALES) % SCALES : SC_FIRST[(sc_group() + o + SC_GROUPS) % SC_GROUPS]);      /* past a group's end: into the next */
    else if (on_bars()) bars_turn(i, d, o);
    else if (page_ == PG_RIFF) { if (lines_(g.part)) set(V_RIFF, i, g.riff[g.part][i] + (i == 2 ? d : o)); else say("BASS, LEAD, COUNTER"); }
    else if (page_ == PG_RHY) { set(V_RHYME, 0, g.rhyme[g.cur] + o); if (g.rhyme[g.cur]) { const int w = rh_why(); if (w) say(w == 1 ? "PLAY SOMETHING FIRST" : w == 2 ? "NEEDS FOUR PHRASES" : "STRAY 0: AS PLAYED"); } }
    else if (page_ == PG_HEAR) set(V_HEAR, i, g.hear[i] + (i == 1 ? d : o));
    else if (page_ == PG_CHRD) { if (i == 0) set(V_CSEED, 0, s->cseed + o); else if (i == 1) set(V_LOOP, 0, g.pr_on ? o > 0 ? 8 : 4 : o > 0 ? g.loop ? g.loop * 2 : 1 : g.loop / 2); else if (i == 2) ch_bar = lim(chord_bar() + o, 0, s->bars - 1); else if (g.pr_on) say("LOOP IS AT PROG"); else if (!started(g.cur)) say("PLAY SOMETHING FIRST"); else if (!chord_turn(o)) say("LOCKED NOTES HOLD IT"); }
    else if (page_ == PG_PROG) prog_turn(i, o);
    else if (page_ == PG_SECT) { if (i == 0) section_step(o); else if (i == 2) { if (!(o > 0 ? grow_() : shrink_())) say(o > 0 ? "8 BARS IS THE MOST" : s->bars > 2 ? "YOURS IS THIS LONG" : "2 IS THE LEAST"); } else if (i == 1) set(V_BPM, 0, g.bpm + d); else set(V_SWING, 0, g.swing + d); }
    else if (page_ == PG_KIT) set(V_DRUM, 3 + i, 100 + g.dr_lev[i] + d);
    else if (page_ == PG_FILL) { if (i < 2) set(V_DRUM, 1 + i, (i ? g.dr_turn : g.dr_fill) + o); else if (i == 2) set(V_DRUM, 8, g.dr_move + d); }
    else if (page_ == PG_NEW) { set(V_DRUM, 0, g.dr_way + o); say(way_name(g.dr_way)); }
    else if (page_ == PG_ORD && save_) set(V_DRUM, 16 + 4 * ord_at() + i, own_of(ord_at(), i) + o);
    else if (page_ == PG_ORD) { const int at = ord_at(); if (i == 0) ord_ = lim(at + o, 0, g.nchain - 1); else if (i == 1) { int c = g.chain[at]; do c += o; while (c >= 0 && c < SECS && !g.s[c].used); set(V_CHAIN, at, c); } else if (i == 2) set(V_HOW, at, g.how[at] == I_LIVE ? o < 0 ? I_OUT : I_LIVE : g.how[at] + o); else song_long(o); }
    else if (page_ >= PG_PC1 && page_ <= PG_PCM) { const int a = pc_at(i); set(V_PERC, a, perc_get(a) + (page_ == PG_PCM ? d : o)); }
    else if (page_ == PG_FEEL) set(V_LIVE, i, g.live[i] + d);
    else if (page_ >= PG_FILT && page_ <= PG_MIX) { const int k = (page_ - PG_FILT) * 4 + i; set(V_KNOB, k, *knob_at(&g, g.part, k) + (KNOB_[k].w ? o : d)); }
    else if (page_ == PG_TUNE) set(V_TUNE, 0, i ? (g.tune + o + TUNES) % TUNES : TN_FIRST[(tn_group() + o + TN_GROUPS) % TN_GROUPS]);
    else if (page_ == PG_SOUND) { if (i == 0 && g.part != DRUMS) set(V_OCT, 0, g.oct[g.part] + o); else if (i == 0) set(V_SOUND, 0, (g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); else set(i == 1 ? V_TONE : i == 2 ? V_SHAPE : V_ROOM, 0, (i == 1 ? g.tone : i == 2 ? g.shape : g.room)[g.part] + d); }
    else if (page_ == PG_ANS) { if (i == 0) set(V_ABY, 0, g.an_by + o); else if (i == 1) set(V_AVARY, 0, g.an_vary + d); else if (i == 2) { if (!g.an_on) { if (o > 0) { g.an_times = 1; set(V_ANS, 0, 1); } } else if (o < 0 && g.an_times == 1) set(V_ANS, 0, 0); else set(V_ATIMES, 0, g.an_times + o); } else set(V_AWAIT, 0, g.an_wait + o); }
    else if (i == 0) set(V_STRAY, 0, s->p[g.part].stray + d); else if (i == 1) set(V_LEVEL, 0, g.level[g.part] + d); else if (i == 2) keep_ = o > 0 ? lim(keep_ * 2, 1, 8) : lim(keep_ / 2, 1, 8); else set(V_BPM, 0, g.bpm + d);
}
static void ps_rec(void);
EXPORT(btn) void btn(int b, int on)
{
    static int clr; TOUCHED();
    if (on && b != B_SAVE && sv_ask > 0.f) { sv_ask = 0.f; used_ = 1; say("LEFT AS IT WAS"); return; }
    if (octu_ && on && b != B_OCTU) { help_ = 10 + b; octu_t = 1.f; return; }      /* help: what this button does, and it does nothing */
    if (b == B_OCTU) {
        if (on) { if (save_) { used_ = 1; look_step(1); dirty = 1; say(look_name()); } else { octu_ = 1; octu_t = 0.f; help_ = 0; } return; }
        if (!octu_) return; octu_ = 0; if (octu_t >= .4f) return;
        if (menu_) { if (menu_ == ME_LIST) row_set(0); } else { oct_ = lim(oct_ + 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); } return;
    }
    if (b == B_SAVE) { if (!on && !save_) return; save_ = on; if (on) used_ = 0; else if (!used_ && !save_as(-1, 0) && !g.slot && sv_host) { menu_ = 0; page_ = PG_SONGS; } return; }      /* (all eight used: choose) */
    if (b == B_HOME) { if (on) { home_ = 1; home_t = 0.f; } else if (home_) { const int to = page_ == PG_SONG && !menu_ ? PG_LEV : PG_SONG; home_ = menu_ = 0; to_page(to); } return; }
    if (!on) return;
    if (menu_ && !save_) { if (b == B_OCTD) { menu_ = menu_ == ME_LIST ? 0 : ME_LIST; say_t = 0.f; return; } if (b != B_PLAY) menu_ = 0; }
    part_t *p = &g.s[g.cur].p[g.part]; if (save_) used_ = 1; if (b != B_REC || say_t <= 0.f) clr = 0;
    switch (b) {
    case B_PLAY: { const int whole = save_ || page_ == PG_ORD, on_ = save_ ? !(run && song_) : !run, at = page_ == PG_ORD && !save_ ? ord_at() : 0; if (on_ && !run) play_(whole, at); else go(on_, whole, at); } break;
    case B_REC: if (page_ == PG_SONGS && !save_) { if (!g.slot || !filled(g.slot - 1)) say("NOTHING KEPT HERE"); else if (!clr) { clr = 1; say("REC AGAIN: CLEAR IT"); } else { clr = 0; song_clear(g.slot - 1); } break; }
        if (save_ && !g.an_on) { tap_tempo(); break; }
        if (save_) { say(keep_answer() ? "THE ANSWER IS KEPT" : "NO ANSWER TO KEEP"); if (!run && any_mine(&g.s[g.cur])) go(1, 0, 0); break; } if (page_ == PG_PERF) { ps_rec(); break; } if (page_ == PG_HEAR && hk.on) { const int n = hk_keep(); if (n < 0) say("NO ROOM: UNLOCK SOME"); else { copy(say_, "KEPT: ", 8); num(say_ + 6, n); int k = 6; while (say_[k]) k++; copy(say_ + k, n == 1 ? " BAR" : " BARS", 8); say_t = 1.6f; knob_t = 0.f; } break; } if (bars_rec()) break; { int n = add(); if (n) { if (g.s[sec_now()].p[g.part].mine > M_ALL) say(g.s[sec_now()].p[g.part].mine == M_BEAT ? "KEPT: YOUR RHYTHM" : "KEPT: YOUR NOTES"); else { say("KEPT AS THE "); copy(say_ + 12, PART_N[g.part], 9); } if (!run) go(1, 0, 0); } else say("PLAY SOMETHING FIRST"); } break;
    case B_SEL: case B_ENV: case B_LFO: case B_FX: case B_SEQ: case B_ARP: case B_EDIT: case B_GLO:
        if (save_ && b == B_ARP) { if (g.an_on && page_ == PG_ANS) { set(V_ANS, 0, 0); page_ = PG_SONG; say("ANSWER OFF"); } else { set(V_ANS, 0, 1); to_page(PG_ANS); say("PLAY, THEN PAUSE"); } break; }
        if (save_ && b == B_ENV) { mark(); p->on = !p->on; say(PART_N[g.part]); int k = 0; while (say_[k]) k++; copy(say_ + k, p->on ? " ON" : " OFF", 5); break; }
        if (save_ && b == B_SEL) { to_page(page_ == PG_SONGS ? PG_SONG : PG_SONGS); break; }
        if (save_ && b == B_GLO) { day_ ^= 1; dirty = 1; say(day_ ? "DAY" : "NIGHT"); break; }
        if (save_ && b == B_FX) { say(redo() ? "REDONE" : "NOTHING TO REDO"); break; }
        if (save_) break;
        { int gr = 0; while (GROUP[gr].b != b) gr++; if (group_of(page_) == gr) page_step(1, 1); else { u8 pg[7]; group_pages(gr, pg); to_page(pg[0]); } } break;
    case B_OCTD: if (save_) say(undo() ? "UNDONE" : "NOTHING TO UNDO"); else { oct_ = lim(oct_ - 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); } break;
    default: break;
    }
}
static int white(int k) { static const i8 W[12] = {-1, -1, -1, -1, -1, 0, -1, 1, -1, 2, -1, 3}; int n = LOW_KEY + k, o = n / 12 - 4; static const i8 C[12] = {4, -1, 5, -1, 6, 7, -1, 8, -1, 9, -1, 10}; return !o ? W[n % 12] : C[n % 12] < 0 ? -1 : (o - 1) * 7 + C[n % 12]; }      /* its number among the white keys, from 0; -1: a black one */
static int key_note(int k)                                   /* what it plays on this part, -1 nothing */
{
    const int up = 12 * (oct_ + (g.part == BASS ? -2 : 0)); return g.part == DRUMS ? lim(LOW_KEY + k + up, 0, 127) : key_plays(LOW_KEY + k, up);
}
static int key_shines(int k)                                 /* its keynotes: with CHRD and HARM, the root of the chord there is now */
{
    const int n = key_note(k), c = qnt() >= Q_CHRD ? song_chord() : -1; return n >= 0 && (n - g.key - (c < 0 ? 0 : sc.key[c]) + 240) % 12 == 0;
}
#include "ppage.c"
EXPORT(key_) void key_(int k, int on)
{
    static const u8 KIND[4] = {K_CONTRAST, K_LIFT, K_BREAK, K_OWN}; if (k < 0 || k > 26) return; TOUCHED(); if (!on && ps_up(k)) return;
    if (octu_ && on) { help_ = 8; help_key = k; octu_t = 1.f; return; }
    if (on && sv_ask > 0.f) { sv_ask = 0.f; used_ = 1; say("LEFT AS IT WAS"); return; }
    if (!menu_ && page_ == PG_PERF && on) { ps_down(k); return; }
    if (!menu_ && page_ == PG_PROG) { if (on) { prog_key(k); return; } }
    if (!menu_ && page_ == PG_SONGS && on) {                           /* a white key is a song: opened, or with SAVE held kept there */
        int w = white(k); if (w < 0 || w >= SLOTS) return; if (save_) { used_ = 1; save_as(w, 0); return; }
        int r = song_open(w); page_ = PG_SONG; say(r > 0 ? "SONG " : r ? "DAMAGED" : "NEW SONG "); if (r >= 0) { int n = 0; while (say_[n]) n++; say_[n] = (char)('1' + w); say_[n + 1] = 0; } return;
    }
    if (!menu_ && page_ == PG_NEW && on) {
        int w = white(k); if (w < 0 || w > 9) return; page_ = PG_SONG;
        if (w < 4) { int i = next(KIND[w]); if (!i) { say("ALL FOUR ARE USED"); return; } to_page(PG_SONG); say("SECTION "); say_[8] = (char)('A' + i); say_[9] = 0; } else { shape(w - 4); go(1, 1, 0); say(w < 7 ? "A WHOLE SONG" : "A WHOLE TRACK"); }
        return;
    }
    if (on) { const int n = key_note(k); if (n < 0) return; down_[k] = (u8)(n + 1); down(n, 100); } else if (down_[k]) { const int n = down_[k]; int more = 0; down_[k] = 0; for (int i = 0; i < 27; i++) more |= down_[i] == n; if (!more) up(n - 1); }      /* (two keys may play one note: it ends with the last) */
}
static float ck_t; static int ck_k;                          /* how long the light of a beat still is on, and which: 2 the bar's first */
EXPORT(load_is) void load_is(int pct) { load_ = pct; if (pct > load_top) load_top = pct; }
EXPORT(lights) const u8 *lights(void)                        /* 0 off, 1 dim, 2 lit */
{
    for (int i = 0; i < 14; i++) led_[i] = 1; led_[B_PLAY] = run && own_click & CK_LIGHT ? ck_t > 0.f ? 2 : 1 : run ? 2 : 1; led_[B_REC] = pf_rec ? (steps_ & 2 ? 1 : 2) : caps ? 2 : 1; { const int gr = group_of(page_); if (gr >= 0) led_[GROUP[gr].b] = 2; } if (g.an_on) led_[B_ARP] = 2; led_[B_SAVE] = save_ || (dirty && any_mine(&g.s[0])) ? 2 : 1; led_[B_HOME] = menu_ || on_setup(page_) || page_ == PG_SONG || page_ == PG_LEV ? 2 : 1; led_[B_OCTU] = octu_ ? 2 : 1; if (menu_) for (int i = 0; i < GROUPS; i++) led_[GROUP[i].b] = 1;
    for (int k = 0; k < 27; k++) { int w = white(k); led_[14 + k] = page_ == PG_PERF && !menu_ ? ps_light(k) : page_ == PG_SONGS ? w < 0 || w >= SLOTS ? 0 : w + 1 == g.slot ? 2 : filled(w) : page_ == PG_NEW ? w >= 0 && w < 10 ? 1 : 0 : down_[k] ? 2 : g.part != DRUMS && (started(g.cur) || qnt()) && key_shines(k) ? 1 : g.part == DRUMS && w >= 0 ? 1 : 0; }
    return led_;
}
static int tabs_of(const char **t, int *n)                   /* this page's group: its tabs, and which this one is. Whole words if they fit; else the longest is cut short, the later of two, until they do */
{
    u8 pg[7]; int at = 0; *n = group_pages(group_of(page_), pg);
    for (int i = 0; i < *n; i++) { t[i] = TITLE_[pg[i]]; if (pg[i] == page_) at = i; }
    while (tabs_w(t, *n) > 119) { int q = -1; for (int i = 0; i < *n; i++) if (wide(tab_name(pg[i])) < wide(t[i]) && (q < 0 || wide(t[i]) >= wide(t[q]))) q = i; if (q < 0) break; t[q] = tab_name(pg[q]); }
    return at;
}
static void songs_page(void)
{
    char b[8]; head_("SONGS", -1, 0, 0); num(b, sv_full); if (say_t <= 0.f) { const int x = text(SW - wide(b) - 36, 1, b, INK_W | MID); text(x, 1, "% FULL", INK_W | MID); }
    for (int i = 0; i < SLOTS; i++) { const int y = 15 + i * 12, me = g.slot == i + 1; if (me) rect(0, y - 2, SW, 11, INK_W); b[0] = (char)('1' + i); b[1] = 0; text(2, y, b, me ? 0 : INK_W | MID); if (line_[i][0]) { text(16, y, line_[i], me ? 0 : INK_W); if (me && dirty) text(112, y, "*", 0); } else rect(16, y + 3, 5, 1, me ? 0 : INK_W | FAINT); }
    foot_(save_ ? "WHITE KEY: KEEP IT" : "WHITE KEY: OPEN IT");
}
static void new_page(void)
{
    static const char *const N[10] = {"F CONTRAST", "G LIFT", "A BREAKDOWN", "B EMPTY", "C SHORT", "D FULL", "E SLOW", "F LAYERS", "G CLUB", "A DROPS"};      /* the white keys, from the left */
    const char *t[7]; int n, at = tabs_of(t, &n); head_("NEW", -1, 0, 0); if (say_t <= 0.f) text(SW - 54, 1, "WHITE KEY", INK_W | MID); text(1, 14, "LOW: A NEW SECTION", INK_W | MID); dotted(66, INK_W | FAINT); text(1, 70, "HIGH: SONG", INK_W | MID); text(64, 70, "TRACK", INK_W | MID);
    for (int i = 0; i < 10; i++) { int x = i > 6 ? 65 : 2, y = i < 4 ? 25 + i * 10 : 81 + (i - (i > 6 ? 7 : 4)) * 10; char k[2] = {N[i][0], 0}; inv_(x, y, k, INK_W); text(x + 10, y, N[i] + 2, INK_W); }
    text(84, 25, "DRUMS", INK_W | MID); { const char *w = way_name(g.dr_way); inv_(119 - wide(w), 35, w, INK_W); } text(84, 46, "KNOB 1", INK_W | MID);
    tabs_(t, at, n);
}
static float dt_;
static void list_(const char *const *group, const u8 *first, int gr, const char *const *name, int now, const char *title)      /* SCALE and TUNING, after Tessera's list: the groups, this one's names, and under them the whole name. The line between is solid beside the part of a long group that shows */
{
    const int f = first[gr], n = first[gr + 1] - f, top = n > 7 ? lim(now - f - 3, 0, n - 7) : 0, gs = group == SC_GROUP ? SC_GROUPS : TN_GROUPS; char b[24];
    for (int i = 0; i < gs; i++) if (i == gr) inv_(2, 13 + i * 9, group[i], INK_W); else text(2, 13 + i * 9, group[i], INK_W | MID);
    for (int y = 11; y < 76; y += 2) dot(46, y, INK_W | FAINT);
    if (n > 7) rect(46, 11 + top * 65 / n, 1, 7 * 65 / n, INK_W | MID);
    for (int i = 0; i < 7 && i < n; i++) { const int k = f + top + i, me = k == now; if (me) rect(48, 12 + i * 9, SW - 48, 9, INK_W); text(49, 13 + i * 9, name[k], me ? 0 : INK_W); }
    dotted(77, INK_W | FAINT); copy(b, title, 21); for (int i = 0; b[i]; i++) if (b[i] >= 'a' && b[i] <= 'z') b[i] = (char)(b[i] - 32);
    mid_(80, b, INK_W);
}
static void dial_page(void)                                  /* every other page: the four knobs, their picture, the tabs */
{
    const char *t[7]; int n = 0; const int at = page_ == PG_LEV ? 0 : tabs_of(t, &n), all = page_ == PG_HEAR || (page_ >= PG_ECHO && page_ <= PG_MIX) || page_ == PG_KEY || (page_ >= PG_CHRD && page_ != PG_RHY && page_ != PG_GEAR && page_ != PG_RIFF && page_ != PG_KIT && page_ != PG_FILL), c = page_ == PG_RHY ? LEAD + 1 : all ? INK_W : g.part + 1;
    if (page_ == PG_LEV) { static const char *const T[2] = {"HOME", "MIXER"}; head_("MIXER", -1, 1, 2); knobs(); dials(INK_W); picture(INK_W); tabs_(T, 1, 2); return; }
    if (page_ == PG_LAND) { land_page(dt_); head_("LAND", -1, at, n); parts_("LAND", -1); if (knob_t > 0.f) { knobs(); rect(0, 11, SW, 40, 0); dials(INK_W); } tabs_(t, at, n); return; }
    if (page_ == PG_SCL) { head_("SCALE", -1, at, n); parts_("SCALE", -1); list_(SC_GROUP, SC_FIRST, sc_group(), SC_LIST, g.scale, SCALE_[g.scale].title); note_bars(106); tabs_(t, at, n); return; }
    if (page_ == PG_TUNE) { head_("TUNING", -1, at, n); parts_("TUNING", -1); list_(TN_GROUP, TN_FIRST, tn_group(), TN_LIST, g.tune, TUNE_[g.tune].title); tune_bars(98); tabs_(t, at, n); return; }
    if (page_ == PG_MON) { head_("MONITOR", -1, at, n); mon_view(); tabs_(t, at, n); return; }
    if (on_bars()) {
        char b[20]; const int q = bar_now(); copy(b, q ? "BAR 0" : "ALL BARS", 12); if (q) b[4] = (char)('0' + q); if (all_) { int k = 0; while (b[k]) k++; copy(b + k, q ? ", ALL PARTS" : ", PARTS", 12); }
        head_(b, all_ ? -1 : g.part, at, n); parts_(b, all_ ? -1 : g.part); knobs(); dials(all_ ? INK_W : g.part + 1); if (page_ == PG_PLACE) place_picture(); else bars_picture(); tabs_(t, at, n); return;
    }
    { const int p_ = page_ == PG_RHY ? LEAD : all ? -1 : g.part; head_(TITLE_[page_], p_, at, n); parts_(TITLE_[page_], p_); } knobs(); dials(c); picture(c); setup_picture(); song_pictures(); if (page_ == PG_PERF) { ps_picture(); if (ps_foot()) { foot_(ps_foot()); return; } } tabs_(t, at, n);
}
static const u8 *panel_(float dt)
{
    draw(); { const char *w = host_news(usb_host); if (w) say(w); } { const int f = faders(dt); if (f) { if (f != FD_MOVED) { used_ = 1; dirty = 1; } if (menu_ != ME_FADERS || f != FD_MOVED) say(fd_say); } }
    ui_t += dt; if (run) sv_quiet = 0.f; else sv_quiet += dt; if (sv_ask > 0.f) sv_ask -= dt; if (say_t > 0.f) say_t -= dt; if (knob_t > 0.f) knob_t -= dt; if (octu_) octu_t += dt;
    if (home_ && (home_t += dt) >= .4f) { home_ = 0; menu_ = menu_ ? 0 : ME_LIST; say_t = 0.f; }
    if (sv_ask > 0.f) { card_page(H_ASK, "SAVE", "SAVE: REPLACE IT"); return fb; }
    if (boot_t * 100.f < BOOT_END) { boot_t += dt; if (boot_t * 100.f < BOOT_END && !run) { boot_page(); return fb; } boot_t = 9.f; }
    if (octu_ && octu_t >= .4f) { card_page(card(help_), "OCT+", help_ ? "LET GO TO GO BACK" : "TOUCH A CONTROL"); return fb; }
    ps_frame(); zoom_ = on_bars() && !menu_ ? bar_now() - 1 : -1;
    if (menu_) { wiped(); menu_page(); return fb; }
    if (page_ != PG_SONG) { wiped(); if (page_ == PG_SONGS) songs_page(); else if (page_ == PG_NEW) new_page(); else { dt_ = dt; dial_page(); } return fb; }
    if (knob_t > 0.f) { rect(0, 101, SW, 19, 0); knobs(); for (int i = 0; i < 4; i++) { const int cx = 15 + 30 * i, x = cx - wide(kv_[i]) / 2; text(cx - wide(kn_[i]) / 2, 102, kn_[i], i == knob_ ? INK_W : INK_W | MID); if (i == knob_) inv_(x, 112, kv_[i], INK_W); else text(x, 112, kv_[i], INK_W); } }
    return fb;
}
EXPORT(panel) const u8 *panel(float dt)                      /* the screen; and over it a beat's light, and the count-in */
{
    if (ck_lit) { ck_k = ck_lit; ck_lit = 0; ck_t = ck_k == 2 ? .14f : .09f; } else if (ck_t > 0.f) ck_t -= dt; if (!run || !(own_click & CK_LIGHT)) ck_t = 0.f;
    { const int c = count_; if (c > 0) { copy(say_, "1 2 3 4", 2 * lim((16 - c) / 4 + 1, 1, 4)); say_t = .1f; } }
    (void)panel_(dt); if (ck_t > 0.f && boot_t > 8.f && !(octu_ && octu_t >= .4f) && sv_ask <= 0.f) { rect(0, 0, 4, SW, INK_W); rect(SW - 4, 0, 4, SW, INK_W); if (ck_k == 2) { rect(0, 0, SW, 4, INK_W); rect(0, SW - 4, SW, 4, INK_W); } } return fb;
}
#ifndef STROFA_FM1
/* for the tests: what is wrong with the words on the screen (1 off it, 2 touching), and whether a card's words fit */
EXPORT(last_note) int last_note(void) { return caps ? cap[caps - 1].n : -1; }
EXPORT(live_notes) int live_notes(void) { int n = 0; for (int i = 0; i < VOICES; i++) n += v[i].on && v[i].live && v[i].left < 0.f; return n; }
EXPORT(lint) int lint(void) { int bad = 0; for (int i = 0; i < txn; i++) { const int x = tx_[i].x, y = tx_[i].y, w = tx_[i].n * 6 - 1; if (x < 0 || y < 0 || x + w > SW || y + 7 > SW) bad |= 1; for (int j = 0; j < i; j++) if (x <= tx_[j].x + tx_[j].n * 6 - 1 && tx_[j].x <= x + w && y < tx_[j].y + 8 && tx_[j].y < y + 8) bad |= 2; } return bad; }
EXPORT(card_fits) int card_fits(int id) { return card_page(card(id), "OCT+", ""); }
EXPORT(page_now) int page_now(void) { return page_ + 100 * menu_; }
EXPORT(row_now) int row_now(void) { return row_; }
EXPORT(page_to) void page_to(int p) { to_page(lim(p, 0, PAGES - 1)); }
EXPORT(ask_fits) int ask_fits(void) { return card_page(H_ASK, "SAVE", "SAVE: REPLACE IT"); }
#endif
EXPORT(boxes_bad) int boxes_bad(void) { const int b = box_bad; box_bad = 0; return b; }
