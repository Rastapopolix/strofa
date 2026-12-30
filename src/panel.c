/* The FM-1's panel: 14 buttons, 7 knobs, 27 keys, and what the screen shows of them (pages.c). Part of strofa.c's unit.
 * SELECT section, ALGORITHM part, PRESETS its sound; the four knobs by page: HOME (stray, level, keep, tempo), EDIT (the part's sound; the drums: their map first; then synth.c's pages), GLO (key; the tuning; the part's MIDI; FEEL; LAND), SAVE + ARP (ANSWER),
 * SAVE + SEL (the songs). A button again is its group's next page, after the last the first; SELECT turns the same pages and stops at the ends.
 * REC adds, SEQ grows, ARP another way, LFO other chords, ENV the part on or off, SEL how much of yours, FX a new section, PLAY the section. SAVE tapped keeps the song. SAVE held: PLAY the song, OCT- undo, SEQ shorter, LFO how the
 * chords go, ARP answers, REC keeps the answer, GLO day or night, OCT+ the colours. HOME tapped goes home, as it is let go; held, it is the settings. OCT- and OCT+ the octave; OCT+ held, help (help.c). */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, BUTTONS };
enum { PG_SONG, PG_DRUM, PG_KEY, PG_NEW, PG_SOUND, PG_ANS, PG_SONGS, PG_MIDI, PG_TUNE, PG_FILT, PG_AMP, PG_LFO1, PG_LFO2, PG_SEND, PG_ECHO, PG_VERB, PG_MIX, PG_FEEL, PG_LAND, PG_PC1, PG_PC2, PG_PC3, PG_PCM, PAGES };      /* from PG_FILT, synth.c's knobs, four a page */
enum { LOW_KEY = 53, ME_LIST = 1, ME_FADERS, ME_ABOUT, ME_MARK };                                       /* the lowest key, an F */
static int menu_, row_, octu_, kf_[4]; static float octu_t;      /* the settings: 0 shut, else an ME_, and the row; OCT+ is down, and for how long; how far each knob is, 0 to 100, -1 a choice */
static const char *const TITLE_[PAGES] = {"HOME", "MAP", "KEY", "NEW", "SOUND", "ANSWER", "SONGS", "MIDI", "TUNING", "FILTER", "ENVELOPE", "LFO 1", "LFO 2", "SENDS", "ECHO", "REVERB", "MIX", "FEEL", "LAND", "LAYER 1", "LAYER 2", "LAYER 3", "LAYERS"};
static int page_, save_, home_, help_, oct_, load_, load_top, used_; static float say_t, knob_t, home_t; static char say_[24], kn_[4][6], kv_[4][8]; static u8 led_[14 + 27], down_[27], knob_;
static void copy(char *d, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static void say(const char *s) { copy(say_, s, 21); say_t = 1.6f; knob_t = 0.f; }
static void num(char *d, int n) { char t[8]; int k = 0, m = n < 0 ? -n : n; do t[k++] = (char)('0' + m % 10); while ((m /= 10)); if (n < 0) t[k++] = '-'; while (k) *d++ = t[--k]; *d = 0; }
#include "save.c"
static const char *const PART_N[PARTS] = {"DRUMS", "BASS", "PADS", "LEAD", "COUNTER"};
static const char *const BANK_N[GEN_AB_N] = {"ALL", "DUB", "REGGA", "TECHN", "HIPHP", "DNB", "HOUSE", "AMBNT", "BREAK", "ELCTR", "GARAG", "HALF", "DOWNT", "AFRO"};
static void valued(char *d, int k) { const dial_t *q = &KNOB_[k]; const int x = *knob_at(&g, g.part, k); if (q->w) copy(d, q->w[x - q->lo], 6); else num(d, x + q->base); }      /* a synth.c knob, as it is shown */
static int pc_at(int i) { return page_ == PG_PCM ? i == 3 ? PC_ALL - 1 : i * PC_SET + PC_LEVEL : (page_ - PG_PC1) * PC_SET + i; }      /* the knob's place among perc.c's settings */
static void knobs(void)                                      /* their names and values, on this page */
{
    const sec_t *s = &g.s[g.cur]; const part_t *p = &s->p[g.part]; for (int i = 0; i < 4; i++) { kn_[i][0] = kv_[i][0] = 0; kf_[i] = -1; }
    if (page_ == PG_DRUM) { copy(kn_[0], "BANK", 6); copy(kn_[1], "X", 6); copy(kn_[2], "Y", 6); copy(kn_[3], "DENS", 6); copy(kv_[0], BANK_N[s->bank], 8); num(kv_[1], s->x); num(kv_[2], s->y); num(kv_[3], s->dens); kf_[1] = s->x * 100 / 255; kf_[2] = s->y * 100 / 255; kf_[3] = s->dens; }
    else if (page_ == PG_KEY) { copy(kn_[0], "KEY", 6); copy(kn_[1], "SCALE", 6); copy(kn_[2], "FIND", 6); copy(kn_[3], "SWING", 6); copy(kv_[0], pc_name(g.key), 8); copy(kv_[1], SCALE_[g.scale].name, 8); copy(kv_[2], g.own_key ? "NO" : "YES", 8); num(kv_[3], g.swing); kf_[3] = g.swing * 100 / 40; }
    else if (page_ >= PG_PC1 && page_ <= PG_PCM) for (int i = 0; i < 4; i++) { const int a = pc_at(i), x = perc_get(a), k = a % PC_SET; static const char *const N[4] = {"SOUND", "HITS", "STEPS", "TURN"}, *const M[4] = {"LEV1", "LEV2", "LEV3", "ODDS"}; copy(kn_[i], (page_ == PG_PCM ? M : N)[i], 6); if (page_ != PG_PCM && k == PC_SND) copy(kv_[i], PERC_N[x], 6); else if (page_ != PG_PCM && k == PC_HITS && !x) copy(kv_[i], "OFF", 4); else num(kv_[i], x); if (page_ == PG_PCM) kf_[i] = x; }
    else if (page_ == PG_FEEL) { static const char *const N[4] = {"FEEL", "TOUCH", "LIFE", "DRIFT"}; for (int i = 0; i < 4; i++) { copy(kn_[i], N[i], 6); num(kv_[i], kf_[i] = g.live[i]); } }
    else if (page_ >= PG_FILT && page_ <= PG_MIX) for (int i = 0; i < 4; i++) { const int k = (page_ - PG_FILT) * 4 + i; if (!none_(g.part, k)) { copy(kn_[i], KNOB_[k].name, 6); valued(kv_[i], k); if (!KNOB_[k].w) kf_[i] = (*knob_at(&g, g.part, k) - KNOB_[k].lo) * 100 / (KNOB_[k].hi - KNOB_[k].lo); } }
    else if (page_ == PG_TUNE) { copy(kn_[0], "TUNE", 6); copy(kv_[0], TUNE_[g.tune].name, 8); }
    else if (page_ == PG_SOUND) { copy(kn_[0], "SOUND", 6); copy(kn_[1], "TONE", 6); copy(kn_[2], "SHAPE", 6); copy(kn_[3], "ROOM", 6); copy(kv_[0], SND[g.part][g.sound[g.part]].name, 6); num(kv_[1], g.tone[g.part]); num(kv_[2], g.shape[g.part]); num(kv_[3], g.room[g.part]); kf_[1] = g.tone[g.part] + 50; kf_[2] = g.shape[g.part] + 50; kf_[3] = g.room[g.part] + 50; }
    else if (page_ == PG_ANS) { copy(kn_[0], "BY", 6); copy(kn_[1], "VARY", 6); copy(kn_[2], "TIMES", 6); copy(kn_[3], "WAIT", 6); copy(kv_[0], g.an_by ? PART_N[g.an_by] : "SAME", 6); num(kv_[1], g.an_vary); if (g.an_times > 8) copy(kv_[2], "LOOP", 8); else num(kv_[2], g.an_times); num(kv_[3], g.an_wait); kf_[1] = g.an_vary; }
    else if (page_ == PG_MIDI) { copy(kn_[0], "PLAYS", 6); copy(kn_[1], "CHAN", 6); copy(kn_[2], "TO", 6); copy(kn_[3], "KEYS", 6); static const char *const O[OUTS] = {"FM-1", "BOTH", "MIDI", "CROW", "JF", "W/"}, *const K[KINS] = {"OFF", "HERE", "CHANS"}; const int q = mi_.out[g.part]; copy(kv_[0], O[q], 8); copy(kv_[1], chan_name(g.part), 8); if (q == O_CROW) { copy(kn_[1], "OUTS", 6); copy(kn_[2], "GLIDE", 6); num(kv_[2], cw_glide); kf_[2] = cw_glide; } else copy(kv_[2], q == O_BOTH || q == O_MIDI ? host_to4(mi_.dev[g.part]) : "-", 6); if (q > O_CROW) copy(kn_[1], "VOICE", 6); copy(kv_[3], K[mi_.kin], 8); }
    else { copy(kn_[0], "STRAY", 6); copy(kn_[1], "LEVEL", 6); copy(kn_[2], "KEEP", 6); copy(kn_[3], "TEMPO", 6); num(kv_[0], p->stray); num(kv_[1], g.level[g.part]); num(kv_[2], keep_); if (ext_) copy(kv_[3], "SYNC", 8); else num(kv_[3], g.bpm); }
}
static void turned(int k) { static int was = -1; int id = page_ * 8 + k + g.part * 64; if (knob_t <= 0.f || id != was) mark(); was = id; knob_ = (u8)k; knob_t = 1.6f; say_t = 0.f; }      /* a knob's turn is one step of UNDO */
static void sound_said(void) { say(SND[g.part][g.sound[g.part]].name); int k = 0; while (say_[k]) k++; copy(say_ + k, ", ", 3); copy(say_ + k + 2, engine_name(g.part, g.sound[g.part]), 9); }
static const char *syn_name(int p, int k);
static const char *fd_name(int to)
{
    static const char *const N[5] = {" LEVEL", " TONE", " SHAPE", " ROOM", " STRAY"}, *const Q[PARTS] = {"DRUM", "BASS", "PADS", "LEAD", "CNTR"}, *const O[FT_SYN - FT_DENS] = {"DENSITY", "MAP X", "MAP Y", "TEMPO", "SWING", "SWEEP", "VARY"}; static char b[12];
    static const char *const V_N[4] = {"FEEL", "TOUCH", "LIFE", "DRIFT"}; if (!to || to >= FD_TOP) return "OFF"; if (to >= FT_PERC) { const int a = to - FT_PERC; if (a == PC_ALL - 1) return "LAYERS ODDS"; static const char *const S[PC_SET] = {" SOUND", " HITS", " STEPS", " TURN", " LEVEL"}; copy(b, "LAY1", 5); b[3] = (char)('1' + a / PC_SET); copy(b + 4, S[a % PC_SET], 8); return b; } if (to >= FT_LIVE) return V_N[to - FT_LIVE]; if (to >= FT_FX) return syn_name(0, SYN + to - FT_FX); if (to >= FT_SYN) return syn_name((to - FT_SYN) / SYN, (to - FT_SYN) % SYN); if (to >= FT_DENS) return O[to - FT_DENS]; copy(b, Q[(to - 1) % 5], 12); copy(b + 4, N[(to - 1) / 5], 8); return b;
}
static const char *syn_name(int p, int k)                    /* "BASS CUTOFF" */
{
    static const char *const Q[PARTS] = {"DRUM ", "BASS ", "PADS ", "LEAD ", "CNTR "}, *const F[3] = {"ECHO ", "VERB ", ""}; static char b[14]; copy(b, k < SYN ? Q[p] : F[(k - SYN) / 4], 7); int n = 0; while (b[n]) n++; copy(b + n, KNOB_[k].full, 8); b[11] = 0; return b;
}
static u8 fd_knob; static int bake_due; static float fd_t;
static void fd_set(int to, int x)                            /* a fader at x, 0-127, over the setting's range. A run of moves is one step of undo */
{
    sec_t *s = &g.s[sec_now()]; const int p = (to - 1) % 5, pc = (x * 100 + 63) / 127, two = lim(pc - 50, -50, 50); if (fd_t <= 0.f && to != FT_SWEEP) mark(); fd_t = 1.6f;
    if (to >= FT_PERC) { const int a = to - FT_PERC, k = a % PC_SET, lo = a < PC_ALL - 1 && k == PC_STEPS ? 2 : 0; perc_set(a, lo + (x * (perc_top(a) - lo) + 63) / 127); return; }
    if (to >= FT_LIVE) { g.live[to - FT_LIVE] = (u8)pc; return; }
    if (to >= FT_SYN) { const int k = to >= FT_FX ? SYN + to - FT_FX : (to - FT_SYN) % SYN, q = to >= FT_FX ? 0 : (to - FT_SYN) / SYN, lo = KNOB_[k].lo, n = KNOB_[k].hi - lo; if (!none_(q, k)) *knob_at(&g, q, k) = (i8)(lo + (x * n + 63) / 127); return; }
    if (to < FT_TONE) g.level[p] = (u8)pc; else if (to < FT_SHAPE) g.tone[p] = (i8)two; else if (to < FT_ROOM) g.shape[p] = (i8)two; else if (to < FT_STRAY) g.room[p] = (i8)two; else if (to < FT_DENS) { s->p[p].stray = (u8)pc; bake_due = 1; }
    else switch (to) { case FT_DENS: s->dens = (u8)pc; bake_due = 1; break; case FT_X: s->x = (u8)(x * 2); bake_due = 1; break; case FT_Y: s->y = (u8)(x * 2); bake_due = 1; break; case FT_TEMPO: set(V_BPM, 0, 60 + x); break; case FT_SWING: g.swing = (u8)(x * 40 / 127); break; case FT_SWEEP: hand_to = (float)(x > 60 && x < 68 ? 0 : x - 64) * .7f; break; default: g.an_vary = (u8)pc; break; }
}
static int fader_of(int i)                                   /* this page's knob, as something a fader can set; 0 none */
{
    const int p = g.part; if (page_ == PG_FEEL) return FT_LIVE + i; if (page_ >= PG_PC1 && page_ <= PG_PCM) return FT_PERC + pc_at(i); if (page_ >= PG_FILT && page_ <= PG_MIX) { const int k = (page_ - PG_FILT) * 4 + i; return k >= SYN ? FT_FX + k - SYN : none_(p, k) ? 0 : FT_SYN + p * SYN + k; }
    switch (page_) { case PG_SONG: return i == 0 ? FT_STRAY + p : i == 1 ? FT_LEVEL + p : i == 3 ? FT_TEMPO : 0; case PG_SOUND: return i == 1 ? FT_TONE + p : i == 2 ? FT_SHAPE + p : i == 3 ? FT_ROOM + p : 0; case PG_DRUM: return i ? FT_X + (i == 3 ? -1 : i - 1) : 0; case PG_KEY: return i == 3 ? FT_SWING : 0; case PG_ANS: return i == 1 ? FT_VARY : 0; default: return 0; }
}
EXPORT(faders) int faders(float dt)                          /* each picture: what the faders did. Answers an FD_ */
{
    if (fd_t > 0.f) fd_t -= dt; const int f = fd_frame(save_, menu_ == ME_FADERS, fd_knob); if (bake_due) { bake_due = 0; bake(); } return f;
}
/* EDIT's pages: this part's sound, then the echo, the reverb and the mix, which all the parts share. GLO's: the song's key and tuning, and where a part plays */
enum { ED_N = 14 };
static const u8 ED_P[ED_N] = {PG_DRUM, PG_PC1, PG_PC2, PG_PC3, PG_PCM, PG_SOUND, PG_FILT, PG_AMP, PG_LFO1, PG_LFO2, PG_SEND, PG_ECHO, PG_VERB, PG_MIX}, GLO_P[5] = {PG_KEY, PG_TUNE, PG_MIDI, PG_FEEL, PG_LAND};
static int ed_at(void) { for (int i = 0; i < ED_N; i++) if (page_ == ED_P[i]) return i; return -1; }
static int beats_(int pg) { return pg == PG_DRUM || (pg >= PG_PC1 && pg <= PG_PCM); }      /* the drums' own pages */
static int ed_step(int at, int o) { do at += o; while (at >= 0 && at < ED_N && (g.part == DRUMS ? ED_P[at] == PG_AMP : beats_(ED_P[at]))); return at; }      /* the next there is for this part */
static int glo_at(void) { for (int i = 0; i < 5; i++) if (page_ == GLO_P[i]) return i; return -1; }
static void to_page(int p) { page_ = p; knob_t = say_t = 0.f; }
#include "pages.c"
#include "boot.c"
#define TOUCHED() do { if (boot_t < 9.f) boot_t = 9.f; } while (0)
EXPORT(enc) void enc(int i, int d)                           /* 0 SELECT, 1 ALGORITHM, 2 PRESETS, 3 to 6 the knobs */
{
    TOUCHED(); if (octu_) { help_ = i + 1; octu_t = 1.f; return; }
    if (menu_) {
        const int k = d > 0 ? 1 : -1; if (menu_ == ME_FADERS) { if (i == 0 || i == 2 || i == 3) fd_turn(0, k); else if (i > 3) { fd_turn(i - 3, k); dirty = 1; } }
        else if (menu_ >= ME_ABOUT) { if (i == 0 || i == 2 || i == 3) { menu_ = k > 0 ? ME_MARK : ME_ABOUT; say_t = 0.f; } }
        else if (menu_ == ME_LIST && (i == 0 || i == 2 || i == 3)) { row_ = lim(row_ + k, 0, ROWS - 1); say_t = 0.f; } else if (menu_ == ME_LIST && i == 4) row_set(d); return;
    }
    sec_t *s = &g.s[g.cur]; const int o = d > 0 ? 1 : -1;
    if (i == 0 && glo_at() >= 0) { to_page(GLO_P[lim(glo_at() + o, 0, 4)]); return; }
    if (i == 0 && ed_at() >= 0) { const int at = ed_step(ed_at(), o); if (at >= 0 && at < ED_N) to_page(ED_P[at]); return; }
    if (i == 0) { int c = g.cur; for (int k = 0; k < SECS; k++) { c = (c + o + SECS) % SECS; if (g.s[c].used) break; } if (run && song_) say("STOP THE SONG FIRST"); else set(V_CUR, 0, c); return; }
    if (i == 1) { set(V_PART, 0, (g.part + o + PARTS) % PARTS); if (beats_(page_) && g.part != DRUMS) page_ = PG_SOUND; if (page_ == PG_AMP && g.part == DRUMS) page_ = PG_FILT; say(PART_N[g.part]); knob_t = 0.f; return; }
    if (i == 2) { mark(); g.sound[g.part] = (u8)((g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); sound_said(); return; }
    i -= 3; if (page_ == PG_NEW || page_ == PG_SONGS) return;
    if (page_ == PG_MIDI) {                                  /* the FM-1's settings: no step of undo */
        const int p = g.part; knob_ = (u8)i; knob_t = 1.6f; say_t = 0.f; dirty = 1;
        if (i == 0) set(V_PLAYS, p, mi_.out[p] + o); else if (i == 1) set(V_CHAN, p, mi_.chan[p] + o); else if (i == 2 && mi_.out[p] == O_CROW) set(V_GLIDE, 0, cw_glide + d); else if (i == 2 && (mi_.out[p] == O_BOTH || mi_.out[p] == O_MIDI)) { const int to = host_step(mi_.dev[p], o); if (to >= 0) set(V_TO, p, to); } else if (i == 3) set(V_KEYS, 0, mi_.kin + o);
        return;
    }
    turned(i); fd_knob = (u8)fader_of(i);
    if (page_ == PG_DRUM) set(i == 0 ? V_BANK : i == 1 ? V_X : i == 2 ? V_Y : V_DENS, 0, (i == 0 ? s->bank + o : i == 1 ? s->x + 3 * d : i == 2 ? s->y + 3 * d : s->dens + d));
    else if (page_ == PG_KEY) { if (i == 0) set(V_KEY, 0, (g.key + o + 12) % 12); else if (i == 1) { set(V_SCALE, 0, (g.scale + o + SCALES) % SCALES); } else if (i == 2) set(V_OWNKEY, 0, o < 0); else set(V_SWING, 0, g.swing + d); }
    else if (page_ >= PG_PC1 && page_ <= PG_PCM) { const int a = pc_at(i); set(V_PERC, a, perc_get(a) + (page_ == PG_PCM ? d : o)); }
    else if (page_ == PG_FEEL) set(V_LIVE, i, g.live[i] + d);
    else if (page_ >= PG_FILT && page_ <= PG_MIX) { const int k = (page_ - PG_FILT) * 4 + i; set(V_KNOB, k, *knob_at(&g, g.part, k) + (KNOB_[k].w ? o : d)); }
    else if (page_ == PG_TUNE) { if (i == 0) { set(V_TUNE, 0, (g.tune + o + TUNES) % TUNES); } }
    else if (page_ == PG_SOUND) { if (i == 0) set(V_SOUND, 0, (g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); else set(i == 1 ? V_TONE : i == 2 ? V_SHAPE : V_ROOM, 0, (i == 1 ? g.tone : i == 2 ? g.shape : g.room)[g.part] + d); }
    else if (page_ == PG_ANS) { if (i == 0) set(V_ABY, 0, g.an_by + o); else if (i == 1) set(V_AVARY, 0, g.an_vary + d); else if (i == 2) set(V_ATIMES, 0, g.an_times + o); else set(V_AWAIT, 0, g.an_wait + o); }
    else if (i == 0) set(V_STRAY, 0, s->p[g.part].stray + d); else if (i == 1) set(V_LEVEL, 0, g.level[g.part] + d); else if (i == 2) keep_ = o > 0 ? lim(keep_ * 2, 1, 8) : lim(keep_ / 2, 1, 8); else set(V_BPM, 0, g.bpm + d);
}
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
    if (b == B_HOME) { if (on) { home_ = 1; home_t = 0.f; } else if (home_) { home_ = menu_ = 0; to_page(PG_SONG); } return; }
    if (!on) return;
    if (menu_ && !save_) { if (b == B_OCTD) { menu_ = menu_ == ME_LIST ? 0 : ME_LIST; say_t = 0.f; return; } if (b != B_PLAY) menu_ = 0; }
    part_t *p = &g.s[g.cur].p[g.part]; if (save_) used_ = 1; if (b != B_REC || say_t <= 0.f) clr = 0;
    switch (b) {
    case B_PLAY: if (save_) go(!(run && song_), 1, 0); else go(!run, 0, 0); break;
    case B_REC: if (page_ == PG_SONGS && !save_) { if (!g.slot || !filled(g.slot - 1)) say("NOTHING KEPT HERE"); else if (!clr) { clr = 1; say("REC AGAIN: CLEAR IT"); } else { clr = 0; song_clear(g.slot - 1); } break; }
        if (save_) { say(keep_answer() ? "THE ANSWER IS KEPT" : "NO ANSWER TO KEEP"); if (!run && any_mine(&g.s[g.cur])) go(1, 0, 0); break; } { int n = add(); if (n) { if (g.s[sec_now()].p[g.part].mine > M_ALL) say(g.s[sec_now()].p[g.part].mine == M_BEAT ? "KEPT: YOUR RHYTHM" : "KEPT: YOUR NOTES"); else { say("KEPT AS THE "); copy(say_ + 12, PART_N[g.part], 9); } if (!run) go(1, 0, 0); } else say("PLAY SOMETHING FIRST"); } break;
    case B_SEQ: if (save_) say(shrink() ? "SHORTER" : "AS SHORT AS IT GOES"); else say(grow() ? "GROWN" : "8 BARS IS THE MOST"); break;
    case B_ARP: if (save_) { if (g.an_on && page_ == PG_ANS) { set(V_ANS, 0, 0); page_ = PG_SONG; say("ANSWER OFF"); } else { set(V_ANS, 0, 1); page_ = PG_ANS; say("PLAY, THEN PAUSE"); } break; } other(); say("ANOTHER WAY"); break;
    case B_LFO: if (save_) { mark(); set(V_LOOP, 0, g.loop == 4 ? 0 : g.loop ? g.loop * 2 : 1); say(!g.loop ? "CHORDS COME HOME" : g.loop == 1 ? "ONE CHORD, HELD" : g.loop == 2 ? "CHORDS LOOP: 2 BARS" : "CHORDS LOOP: 4 BARS"); } else { rechord(); say("OTHER CHORDS"); } break;
    case B_ENV: mark(); p->on = !p->on; say(PART_N[g.part]); { int k = 0; while (say_[k]) k++; copy(say_ + k, p->on ? " ON" : " OFF", 5); } break;
    case B_SEL: if (save_ || page_ == PG_SONGS) { to_page(page_ == PG_SONGS ? PG_SONG : PG_SONGS); break; } if (!p->ph.n) say("NOTHING OF YOURS YET"); else { static const char *const W[4] = {"A SUGGESTION", "ALL YOURS", "YOUR RHYTHM", "YOUR NOTES"}; mark(); set(V_MINE, g.part, g.part == DRUMS ? !p->mine : (p->mine + 1) & 3); say(W[p->mine]); } break;
    case B_FX: to_page(page_ == PG_NEW ? PG_SONG : PG_NEW); break;
    case B_EDIT: { const int at = ed_step(ed_at(), 1); to_page(ED_P[at >= ED_N ? ed_step(-1, 1) : at]); } break;
    case B_GLO: if (save_) { day_ ^= 1; dirty = 1; say(day_ ? "DAY" : "NIGHT"); } else to_page(GLO_P[(glo_at() + 1) % 5]); break;
    case B_OCTD: if (save_) say(undo() ? "UNDONE" : "NOTHING TO UNDO"); else { oct_ = lim(oct_ - 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); } break;
    default: break;
    }
}
static int white(int k) { static const i8 W[12] = {-1, -1, -1, -1, -1, 0, -1, 1, -1, 2, -1, 3}; int n = LOW_KEY + k, o = n / 12 - 4; static const i8 C[12] = {4, -1, 5, -1, 6, 7, -1, 8, -1, 9, -1, 10}; return o ? (o - 1) * 7 + C[n % 12] : W[n % 12]; }      /* its number among the white keys, from 0; -1: a black one */
EXPORT(key_) void key_(int k, int on)
{
    static const u8 KIND[4] = {K_CONTRAST, K_LIFT, K_BREAK, K_OWN}; if (k < 0 || k > 26) return; TOUCHED();
    if (octu_ && on) { help_ = 8; octu_t = 1.f; return; }
    if (on && sv_ask > 0.f) { sv_ask = 0.f; used_ = 1; say("LEFT AS IT WAS"); return; }
    if (!menu_ && page_ == PG_SONGS && on) {                           /* a white key is a song: opened, or with SAVE held kept there */
        int w = white(k); if (w < 0 || w >= SLOTS) return; if (save_) { used_ = 1; save_as(w, 0); return; }
        int r = song_open(w); page_ = PG_SONG; say(r > 0 ? "SONG " : r ? "DAMAGED" : "NEW SONG "); if (r >= 0) { int n = 0; while (say_[n]) n++; say_[n] = (char)('1' + w); say_[n + 1] = 0; } return;
    }
    if (!menu_ && page_ == PG_NEW && on) {
        int w = white(k); if (w < 0 || w > 9) return; page_ = PG_SONG;
        if (w < 4) { int i = next(KIND[w]); if (!i) { say("ALL FOUR ARE USED"); return; } say("SECTION "); say_[8] = (char)('A' + i); say_[9] = 0; } else { shape(w - 4); go(1, 1, 0); say(w < 7 ? "A WHOLE SONG" : "A WHOLE TRACK"); }
        return;
    }
    if (on) { int n = lim(LOW_KEY + k + 12 * (oct_ + (g.part == BASS ? -2 : g.part == PADS ? 0 : g.part == LEAD ? 0 : 0)), 0, 127); down_[k] = (u8)(n + 1); down(n, 100); } else if (down_[k]) { up(down_[k] - 1); down_[k] = 0; }
}
EXPORT(load_is) void load_is(int pct) { load_ = pct; if (pct > load_top) load_top = pct; }
EXPORT(lights) const u8 *lights(void)                        /* 0 off, 1 dim, 2 lit */
{
    for (int i = 0; i < 14; i++) led_[i] = 1; led_[B_PLAY] = run ? 2 : 1; led_[B_REC] = caps ? 2 : 1; led_[B_SEL] = !g.s[g.cur].p[g.part].ph.n ? 0 : g.s[g.cur].p[g.part].mine ? 2 : 1; led_[B_ENV] = g.s[g.cur].p[g.part].on ? 2 : 1; led_[B_SEQ] = g.s[g.cur].bars < 8 ? 1 : 0;
    led_[B_FX] = page_ == PG_NEW ? 2 : 1; led_[B_EDIT] = ed_at() >= 0 ? 2 : 1; led_[B_ARP] = g.an_on ? 2 : 1; led_[B_GLO] = glo_at() >= 0 ? 2 : 1; led_[B_SAVE] = save_ || (dirty && any_mine(&g.s[0])) ? 2 : 1; led_[B_HOME] = menu_ || page_ == PG_SONG ? 2 : 1; led_[B_OCTU] = octu_ ? 2 : 1; if (menu_) led_[B_EDIT] = led_[B_GLO] = 1;
    for (int k = 0; k < 27; k++) { int w = white(k); led_[14 + k] = page_ == PG_SONGS ? w < 0 || w >= SLOTS ? 0 : w + 1 == g.slot ? 2 : filled(w) : page_ == PG_NEW ? w >= 0 && w < 10 ? 1 : 0 : down_[k] ? 2 : g.part != DRUMS && started(g.cur) && (LOW_KEY + k - g.key + 120) % 12 == 0 ? 1 : g.part == DRUMS && w >= 0 ? 1 : 0; }
    return led_;
}
static void songs_page(void)
{
    char b[8]; head_("SONGS", -1, 0, 0); num(b, sv_full); int x = text(SW - wide(b) - 36, 1, b, INK_W | MID); text(x, 1, "% FULL", INK_W | MID);
    for (int i = 0; i < SLOTS; i++) { const int y = 15 + i * 12, me = g.slot == i + 1; if (me) rect(0, y - 2, SW, 11, INK_W); b[0] = (char)('1' + i); b[1] = 0; text(2, y, b, me ? 0 : INK_W | MID); if (line_[i][0]) { text(16, y, line_[i], me ? 0 : INK_W); if (me && dirty) text(112, y, "*", 0); } else rect(16, y + 3, 5, 1, me ? 0 : INK_W | FAINT); }
    foot_(save_ ? "WHITE KEY: KEEP IT" : "WHITE KEY: OPEN IT");
}
static void new_page(void)
{
    static const char *const N[10] = {"F CONTRAST", "G LIFT", "A BREAKDOWN", "B EMPTY", "C SHORT", "D FULL", "E SLOW", "F LAYERS", "G CLUB", "A DROPS"};      /* the white keys, from the left */
    head_("NEW", -1, 0, 0); text(1, 14, "LOW: A NEW SECTION", INK_W | MID); dotted(66, INK_W | FAINT); text(1, 70, "HIGH: SONG", INK_W | MID); text(64, 70, "TRACK", INK_W | MID);
    for (int i = 0; i < 10; i++) { int x = i > 6 ? 65 : 2, y = i < 4 ? 25 + i * 10 : 81 + (i - (i > 6 ? 7 : 4)) * 10; char k[2] = {N[i][0], 0}; inv_(x, y, k, INK_W); text(x + 10, y, N[i] + 2, INK_W); }
    foot_("PRESS A WHITE KEY");
}
static float dt_;
static void dial_page(void)                                  /* EDIT, GLO, ANSWER: the four knobs, their picture, the tabs */
{
    static const char *const ED[ED_N] = {"MAP", "LAY1", "LAY2", "LAY3", "LAYS", "SND", "FILT", "ENV", "LFO1", "LFO2", "SEND", "ECHO", "VERB", "MIX"}, *const GL[5] = {"KEY", "TUNE", "MIDI", "FEEL", "LAND"}, *const AN[1] = {"ANSW"};
    const char *t[ED_N]; const int e = ed_at(), gl = glo_at(), all = (e >= ED_N - 3) || page_ == PG_KEY || page_ == PG_TUNE, c = all ? INK_W : g.part + 1; int n = 0, at = 0;
    if (e >= 0) for (int i = ed_step(-1, 1); i < ED_N; i = ed_step(i, 1)) { if (i == e) at = n; t[n++] = ED[i]; } else if (gl >= 0) for (; n < 5; n++) { t[n] = GL[n]; at = gl; } else t[n++] = AN[0];
    if (page_ == PG_LAND) { land_page(dt_); head_("LAND", -1, at, n); if (knob_t > 0.f) { knobs(); rect(0, 11, SW, 40, 0); dials(INK_W); } tabs_(t, at, n); return; }
    head_(TITLE_[page_], all ? -1 : g.part, at, n); knobs(); dials(c); picture(c); tabs_(t, at, n);
}
EXPORT(panel) const u8 *panel(float dt)                      /* the screen */
{
    draw(); { const char *w = host_news(usb_host); if (w) say(w); } { const int f = faders(dt); if (f) { if (f != FD_MOVED) { used_ = 1; dirty = 1; } if (menu_ != ME_FADERS || f != FD_MOVED) say(fd_say); } }
    if (run) sv_quiet = 0.f; else sv_quiet += dt; if (sv_ask > 0.f) sv_ask -= dt; if (say_t > 0.f) say_t -= dt; if (knob_t > 0.f) knob_t -= dt; if (octu_) octu_t += dt;
    if (home_ && (home_t += dt) >= .4f) { home_ = 0; menu_ = menu_ ? 0 : ME_LIST; say_t = 0.f; }
    if (sv_ask > 0.f) { card_page(H_ASK, "SAVE", "SAVE: REPLACE IT"); return fb; }
    if (boot_t * 100.f < BOOT_END) { boot_t += dt; if (boot_t * 100.f < BOOT_END && !run) { boot_page(); return fb; } boot_t = 9.f; }
    if (octu_ && octu_t >= .4f) { card_page(card(help_), "OCT+", help_ ? "LET GO TO GO BACK" : "TOUCH A CONTROL"); return fb; }
    if (menu_) { wiped(); menu_page(); return fb; }
    if (page_ != PG_SONG) { wiped(); if (page_ == PG_SONGS) songs_page(); else if (page_ == PG_NEW) new_page(); else { dt_ = dt; dial_page(); } return fb; }
    if (say_t > 0.f || knob_t > 0.f) rect(0, 101, SW, 19, 0);
    if (say_t > 0.f) mid_(107, say_, INK_W);
    else if (knob_t > 0.f) { knobs(); for (int i = 0; i < 4; i++) { const int cx = 15 + 30 * i, x = cx - wide(kv_[i]) / 2; text(cx - wide(kn_[i]) / 2, 102, kn_[i], i == knob_ ? INK_W : INK_W | MID); if (i == knob_) inv_(x, 112, kv_[i], INK_W); else text(x, 112, kv_[i], INK_W); } }
    return fb;
}
#ifndef STROFA_FM1
/* for the tests: what is wrong with the words on the screen (1 off it, 2 touching), and whether a card's words fit */
EXPORT(lint) int lint(void) { int bad = 0; for (int i = 0; i < txn; i++) { const int x = tx_[i].x, y = tx_[i].y, w = tx_[i].n * 6 - 1; if (x < 0 || y < 0 || x + w > SW || y + 7 > SW) bad |= 1; for (int j = 0; j < i; j++) if (x <= tx_[j].x + tx_[j].n * 6 - 1 && tx_[j].x <= x + w && y < tx_[j].y + 8 && tx_[j].y < y + 8) bad |= 2; } return bad; }
EXPORT(card_fits) int card_fits(int id) { return card_page(card(id), "OCT+", ""); }
EXPORT(page_now) int page_now(void) { return page_ + 100 * menu_; }
EXPORT(row_now) int row_now(void) { return row_; }
EXPORT(page_to) void page_to(int p) { page_ = lim(p, 0, PAGES - 1); }
EXPORT(ask_fits) int ask_fits(void) { return card_page(H_ASK, "SAVE", "SAVE: REPLACE IT"); }
#endif
EXPORT(boxes_bad) int boxes_bad(void) { const int b = box_bad; box_bad = 0; return b; }
