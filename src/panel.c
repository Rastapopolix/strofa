/* The FM-1's panel: 14 buttons, 7 knobs, 27 keys, and what the screen shows of them. A first one, to try the idea with. Part of strofa.c's unit.
 * SELECT section, ALGORITHM part, PRESETS its sound; the four knobs by page: HOME (stray, level, keep, tempo), EDIT (the part's sound; the drums: their map first; then synth.c's pages. SELECT turns these), GLO (key; again: the tuning; the part's MIDI; again: clock and USB; crow; the faders. SELECT turns these too), SAVE + ARP (ANSWER), SAVE + SEL (the songs).
 * REC adds, SEQ grows, ARP another way, LFO other chords, ENV the part on or off, SEL all mine, only its rhythm, only its notes, or a suggestion, FX a new section, PLAY the section;
 * SAVE held: PLAY the song, OCT- undo, SEQ shorter, LFO how the chords go, ARP answers, REC keeps the answer. HOME held: the buttons, and how hard the FM-1 works. */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, BUTTONS };
enum { PG_SONG, PG_DRUM, PG_KEY, PG_NEW, PG_SOUND, PG_ANS, PG_SONGS, PG_MIDI, PG_SYNC, PG_CROW, PG_FADE, PG_TUNE, PG_FILT, PG_AMP, PG_LFO1, PG_LFO2, PG_SEND, PG_ECHO, PG_VERB, PG_MIX, PAGES };      /* from PG_FILT, synth.c's knobs, four a page */
enum { LOW_KEY = 53 };                                       /* the lowest key, an F */
static int page_, save_, home_, help_, oct_, load_, load_top, used_; static float say_t, knob_t, home_t; static char say_[24], kn_[4][6], kv_[4][8]; static u8 led_[14 + 27], down_[27], knob_;
static void copy(char *d, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static void say(const char *s) { copy(say_, s, 21); say_t = 1.6f; knob_t = 0.f; }
static void num(char *d, int n) { char t[8]; int k = 0, m = n < 0 ? -n : n; do t[k++] = (char)('0' + m % 10); while ((m /= 10)); if (n < 0) t[k++] = '-'; while (k) *d++ = t[--k]; *d = 0; }
#include "save.c"
static const char *const PART_N[PARTS] = {"DRUMS", "BASS", "PADS", "LEAD", "COUNTER"};
static const char *const BANK_N[GEN_AB_N] = {"ALL", "DUB", "REGGA", "TECHN", "HIPHP", "DNB", "HOUSE", "AMBNT", "BREAK", "ELCTR", "GARAG", "HALF", "DOWNT", "AFRO"};
static void valued(char *d, int k) { const dial_t *q = &KNOB_[k]; const int x = *knob_at(&g, g.part, k); if (q->w) copy(d, q->w[x - q->lo], 6); else num(d, x + q->base); }      /* a synth.c knob, as it is shown */
static void knobs(void)                                      /* their names and values, on this page */
{
    const sec_t *s = &g.s[g.cur]; const part_t *p = &s->p[g.part]; for (int i = 0; i < 4; i++) kn_[i][0] = kv_[i][0] = 0;
    if (page_ == PG_DRUM) { copy(kn_[0], "BANK", 6); copy(kn_[1], "X", 6); copy(kn_[2], "Y", 6); copy(kn_[3], "DENS", 6); copy(kv_[0], BANK_N[s->bank], 8); num(kv_[1], s->x); num(kv_[2], s->y); num(kv_[3], s->dens); }
    else if (page_ == PG_KEY) { copy(kn_[0], "KEY", 6); copy(kn_[1], "SCALE", 6); copy(kn_[2], "FIND", 6); copy(kn_[3], "SWING", 6); copy(kv_[0], pc_name(g.key), 8); copy(kv_[1], SCALE_[g.scale].name, 8); copy(kv_[2], g.own_key ? "NO" : "YES", 8); num(kv_[3], g.swing); }
    else if (page_ >= PG_FILT) for (int i = 0; i < 4; i++) { const int k = (page_ - PG_FILT) * 4 + i; if (!none_(g.part, k)) { copy(kn_[i], KNOB_[k].name, 6); valued(kv_[i], k); } }
    else if (page_ == PG_TUNE) { copy(kn_[0], "TUNE", 6); copy(kv_[0], TUNE_[g.tune].name, 8); }
    else if (page_ == PG_SOUND) { copy(kn_[0], "SOUND", 6); copy(kn_[1], "TONE", 6); copy(kn_[2], "SHAPE", 6); copy(kn_[3], "ROOM", 6); copy(kv_[0], SND[g.part][g.sound[g.part]].name, 6); num(kv_[1], g.tone[g.part]); num(kv_[2], g.shape[g.part]); num(kv_[3], g.room[g.part]); }
    else if (page_ == PG_ANS) { copy(kn_[0], "BY", 6); copy(kn_[1], "VARY", 6); copy(kn_[2], "TIMES", 6); copy(kn_[3], "WAIT", 6); copy(kv_[0], g.an_by ? PART_N[g.an_by] : "SAME", 6); num(kv_[1], g.an_vary); if (g.an_times > 8) copy(kv_[2], "LOOP", 8); else num(kv_[2], g.an_times); num(kv_[3], g.an_wait); }
    else if (page_ == PG_MIDI) { copy(kn_[0], "PLAYS", 6); copy(kn_[1], "CHAN", 6); copy(kn_[2], "TO", 6); copy(kn_[3], "KEYS", 6); static const char *const O[OUTS] = {"FM-1", "BOTH", "MIDI", "CROW", "JF", "W/"}, *const K[KINS] = {"OFF", "HERE", "CHANS"}; const int q = mi_.out[g.part]; copy(kv_[0], O[q], 8); copy(kv_[1], chan_name(g.part), 8); if (q == O_CROW) { copy(kn_[1], "OUTS", 6); copy(kn_[2], "GLIDE", 6); num(kv_[2], cw_glide); } else copy(kv_[2], q == O_BOTH || q == O_MIDI ? host_to4(mi_.dev[g.part]) : "-", 6); if (q > O_CROW) copy(kn_[1], "VOICE", 6); copy(kv_[3], K[mi_.kin], 8); }
    else if (page_ == PG_CROW) { static const char *const I[INS] = {"OFF", "CLOCK", "KEY", "RESET"}; copy(kn_[0], "CLOCK", 6); copy(kn_[1], "IN 1", 6); copy(kn_[2], "IN 2", 6); copy(kn_[3], "0V", 6); if (cw_clk) { copy(kv_[0], "OUT", 8); num(kv_[0] + 3, cw_clk); } else copy(kv_[0], "OFF", 8); copy(kv_[1], I[cw_in[0] % INS], 8); copy(kv_[2], I[cw_in[1] % INS], 8); copy(kv_[3], pc_name(cw_zero % 12), 8); { int k = 0; while (kv_[3][k]) k++; num(kv_[3] + k, cw_zero / 12 - 1); } }
    else if (page_ == PG_SYNC) { copy(kn_[0], "CLOCK", 6); copy(kn_[1], "HEAR", 6); copy(kn_[2], "USB", 6); copy(kn_[3], "SYNC", 6); copy(kv_[0], mi_.clk ? "SEND" : "OFF", 8); if (mi_.kch) num(kv_[1], mi_.kch); else copy(kv_[1], "ALL", 8); copy(kv_[2], usb_host ? "HOST" : "PC", 8); copy(kv_[3], ext_ ? "THEIR" : "OURS", 8); }
    else { copy(kn_[0], "STRAY", 6); copy(kn_[1], "LEVEL", 6); copy(kn_[2], "KEEP", 6); copy(kn_[3], "TEMPO", 6); num(kv_[0], p->stray); num(kv_[1], g.level[g.part]); num(kv_[2], keep_); if (ext_) copy(kv_[3], "SYNC", 8); else num(kv_[3], g.bpm); }
}
static void turned(int k) { static int was = -1; int id = page_ * 8 + k + g.part * 64; if (knob_t <= 0.f || id != was) mark(); was = id; knob_ = (u8)k; knob_t = 1.6f; say_t = 0.f; }      /* a knob's turn is one step of UNDO */
static void titled(const char *s) { say(s); for (int i = 0; say_[i]; i++) if (say_[i] >= 'a' && say_[i] <= 'z') say_[i] = (char)(say_[i] - 32); }
static void sound_said(void) { say(SND[g.part][g.sound[g.part]].name); int k = 0; while (say_[k]) k++; copy(say_ + k, ", ", 3); copy(say_ + k + 2, engine_name(g.part, g.sound[g.part]), 9); }
static const char *syn_name(int p, int k);
static const char *fd_name(int to)
{
    static const char *const N[5] = {" LEVEL", " TONE", " SHAPE", " ROOM", " STRAY"}, *const Q[PARTS] = {"DRUM", "BASS", "PADS", "LEAD", "CNTR"}, *const O[FT_SYN - FT_DENS] = {"DENSITY", "MAP X", "MAP Y", "TEMPO", "SWING", "SWEEP", "VARY"}; static char b[12];
    if (!to || to >= FD_TOP) return "OFF"; if (to >= FT_FX) return syn_name(0, SYN + to - FT_FX); if (to >= FT_SYN) return syn_name((to - FT_SYN) / SYN, (to - FT_SYN) % SYN); if (to >= FT_DENS) return O[to - FT_DENS]; copy(b, Q[(to - 1) % 5], 12); copy(b + 4, N[(to - 1) / 5], 8); return b;
}
static const char *syn_name(int p, int k)                    /* "BASS CUTOFF" */
{
    static const char *const Q[PARTS] = {"DRUM ", "BASS ", "PADS ", "LEAD ", "CNTR "}, *const F[3] = {"ECHO ", "VERB ", ""}; static char b[14]; copy(b, k < SYN ? Q[p] : F[(k - SYN) / 4], 7); int n = 0; while (b[n]) n++; copy(b + n, KNOB_[k].full, 8); b[11] = 0; return b;
}
static u8 fd_knob; static int bake_due; static float fd_t;
static void fd_set(int to, int x)                            /* a fader at x, 0-127, over the setting's range. A run of moves is one step of undo */
{
    sec_t *s = &g.s[sec_now()]; const int p = (to - 1) % 5, pc = (x * 100 + 63) / 127, two = lim(pc - 50, -50, 50); if (fd_t <= 0.f && to != FT_SWEEP) mark(); fd_t = 1.6f;
    if (to >= FT_SYN) { const int k = to >= FT_FX ? SYN + to - FT_FX : (to - FT_SYN) % SYN, q = to >= FT_FX ? 0 : (to - FT_SYN) / SYN, lo = KNOB_[k].lo, n = KNOB_[k].hi - lo; if (!none_(q, k)) *knob_at(&g, q, k) = (i8)(lo + (x * n + 63) / 127); return; }
    if (to < FT_TONE) g.level[p] = (u8)pc; else if (to < FT_SHAPE) g.tone[p] = (i8)two; else if (to < FT_ROOM) g.shape[p] = (i8)two; else if (to < FT_STRAY) g.room[p] = (i8)two; else if (to < FT_DENS) { s->p[p].stray = (u8)pc; bake_due = 1; }
    else switch (to) { case FT_DENS: s->dens = (u8)pc; bake_due = 1; break; case FT_X: s->x = (u8)(x * 2); bake_due = 1; break; case FT_Y: s->y = (u8)(x * 2); bake_due = 1; break; case FT_TEMPO: set(V_BPM, 0, 60 + x); break; case FT_SWING: g.swing = (u8)(x * 40 / 127); break; case FT_SWEEP: hand_to = (float)(x > 60 && x < 68 ? 0 : x - 64) * .7f; break; default: g.an_vary = (u8)pc; break; }
}
static int fader_of(int i)                                   /* this page's knob, as something a fader can set; 0 none */
{
    const int p = g.part; if (page_ >= PG_FILT) { const int k = (page_ - PG_FILT) * 4 + i; return k >= SYN ? FT_FX + k - SYN : none_(p, k) ? 0 : FT_SYN + p * SYN + k; }
    switch (page_) { case PG_SONG: return i == 0 ? FT_STRAY + p : i == 1 ? FT_LEVEL + p : i == 3 ? FT_TEMPO : 0; case PG_SOUND: return i == 1 ? FT_TONE + p : i == 2 ? FT_SHAPE + p : i == 3 ? FT_ROOM + p : 0; case PG_DRUM: return i ? FT_X + (i == 3 ? -1 : i - 1) : 0; case PG_KEY: return i == 3 ? FT_SWING : 0; case PG_ANS: return i == 1 ? FT_VARY : 0; default: return 0; }
}
EXPORT(faders) int faders(float dt)                          /* each picture: what the faders did. Answers an FD_ */
{
    if (fd_t > 0.f) fd_t -= dt; const int f = fd_frame(save_, page_ == PG_FADE, fd_knob); if (bake_due) { bake_due = 0; bake(); } return f;
}
static void settle(int to)                                   /* one of GLO's pages, and its name */
{
    page_ = to; knob_t = 0.f; if (to == PG_MIDI) { say("MIDI: "); copy(say_ + 6, PART_N[g.part], 9); } else if (to == PG_KEY) say("KEY AND SWING"); else if (to == PG_TUNE) say("HOW KEYS ARE TUNED"); else if (to == PG_SYNC) say(usb_host ? host_words() : "CLOCK AND USB"); else if (to == PG_CROW) say(!usb_host ? "CROW NEEDS USB HOST" : crow_here ? "CROW READY" : "NO CROW FOUND"); else say_t = 0.f;
}
/* EDIT's pages: this part's sound, then the echo, the reverb and the mix, which all the parts share */
static const u8 ED_P[10] = {PG_DRUM, PG_SOUND, PG_FILT, PG_AMP, PG_LFO1, PG_LFO2, PG_SEND, PG_ECHO, PG_VERB, PG_MIX};
static int ed_at(void) { for (int i = 0; i < 10; i++) if (page_ == ED_P[i]) return i; return -1; }
static int ed_step(int at, int o) { do at += o; while (at >= 0 && at < 10 && ED_P[at] == (g.part == DRUMS ? PG_AMP : PG_DRUM)); return at; }      /* the next there is for this part */
static void ed_go(int at)
{
    static const char *const N[10] = {"MAP: ", "SOUND: ", "FILTER: ", "ENVELOPE: ", "LFO 1: ", "LFO 2: ", "SENDS: ", "ECHO, FOR ALL", "REVERB, FOR ALL", "THE WHOLE MIX"};
    page_ = ED_P[at]; knob_t = 0.f; say(N[at]); if (at < 7) { int k = 0; while (say_[k]) k++; copy(say_ + k, PART_N[g.part], 9); }
}
static const u8 GLO_P[6] = {PG_KEY, PG_TUNE, PG_MIDI, PG_SYNC, PG_CROW, PG_FADE};
static int glo_at(void) { for (int i = 0; i < 6; i++) if (page_ == GLO_P[i]) return i; return -1; }
EXPORT(enc) void enc(int i, int d)                           /* 0 SELECT, 1 ALGORITHM, 2 PRESETS, 3 to 6 the knobs */
{
    sec_t *s = &g.s[g.cur]; const int o = d > 0 ? 1 : -1; if (help_) return;
    if (i == 0 && glo_at() >= 0) { settle(GLO_P[lim(glo_at() + o, 0, 5)]); return; }
    if (i == 0 && ed_at() >= 0) { const int at = ed_step(ed_at(), o); if (at >= 0 && at < 10) ed_go(at); return; }
    if (i == 0) { int c = g.cur; for (int k = 0; k < SECS; k++) { c = (c + o + SECS) % SECS; if (g.s[c].used) break; } if (run && song_) say("STOP THE SONG FIRST"); else set(V_CUR, 0, c); return; }
    if (i == 1) { set(V_PART, 0, (g.part + o + PARTS) % PARTS); if (page_ == PG_DRUM && g.part != DRUMS) page_ = PG_SOUND; if (page_ == PG_AMP && g.part == DRUMS) page_ = PG_FILT; say(PART_N[g.part]); return; }
    if (i == 2) { mark(); g.sound[g.part] = (u8)((g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); sound_said(); return; }
    i -= 3; if (page_ == PG_NEW || page_ == PG_SONGS) return;
    if (page_ == PG_FADE) { fd_turn(i, o); dirty = 1; return; }
    if (page_ == PG_MIDI || page_ == PG_SYNC || page_ == PG_CROW) {               /* the FM-1's settings: no step of undo */
        const int p = g.part; knob_ = (u8)i; knob_t = 1.6f; say_t = 0.f; dirty = 1;
        if (page_ == PG_MIDI) { if (i == 0) set(V_PLAYS, p, mi_.out[p] + o); else if (i == 1) set(V_CHAN, p, mi_.chan[p] + o); else if (i == 2 && mi_.out[p] == O_CROW) set(V_GLIDE, 0, cw_glide + d); else if (i == 2 && (mi_.out[p] == O_BOTH || mi_.out[p] == O_MIDI)) { const int to = host_step(mi_.dev[p], o); if (to >= 0) set(V_TO, p, to); } else if (i == 3) set(V_KEYS, 0, mi_.kin + o); }
        else if (page_ == PG_CROW) { if (i == 0) set(V_CWCLK, 0, cw_clk + o); else if (i == 3) set(V_ZERO, 0, cw_zero + d); else set(V_CWIN, i - 1, cw_in[i - 1] + o); }
        else if (i == 0) set(V_CLOCK, 0, o > 0); else if (i == 1) set(V_KCH, 0, mi_.kch + o); else if (i == 2 && usb_host != (o > 0)) { set(V_USB, 0, o > 0); say(usb_host ? "USB: FOR YOUR GEAR" : "USB: FOR A COMPUTER"); }
        return;
    }
    turned(i); fd_knob = (u8)fader_of(i);
    if (page_ == PG_DRUM) set(i == 0 ? V_BANK : i == 1 ? V_X : i == 2 ? V_Y : V_DENS, 0, (i == 0 ? s->bank + o : i == 1 ? s->x + 3 * d : i == 2 ? s->y + 3 * d : s->dens + d));
    else if (page_ == PG_KEY) { if (i == 0) set(V_KEY, 0, (g.key + o + 12) % 12); else if (i == 1) { set(V_SCALE, 0, (g.scale + o + SCALES) % SCALES); titled(SCALE_[g.scale].title); } else if (i == 2) set(V_OWNKEY, 0, o < 0); else set(V_SWING, 0, g.swing + d); }
    else if (page_ >= PG_FILT) { const int k = (page_ - PG_FILT) * 4 + i; set(V_KNOB, k, *knob_at(&g, g.part, k) + (KNOB_[k].w ? o : d)); }
    else if (page_ == PG_TUNE) { if (i == 0) { set(V_TUNE, 0, (g.tune + o + TUNES) % TUNES); titled(TUNE_[g.tune].title); } }
    else if (page_ == PG_SOUND) { if (i == 0) set(V_SOUND, 0, (g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); else set(i == 1 ? V_TONE : i == 2 ? V_SHAPE : V_ROOM, 0, (i == 1 ? g.tone : i == 2 ? g.shape : g.room)[g.part] + d); }
    else if (page_ == PG_ANS) { if (i == 0) set(V_ABY, 0, g.an_by + o); else if (i == 1) set(V_AVARY, 0, g.an_vary + d); else if (i == 2) set(V_ATIMES, 0, g.an_times + o); else set(V_AWAIT, 0, g.an_wait + o); }
    else if (i == 0) set(V_STRAY, 0, s->p[g.part].stray + d); else if (i == 1) set(V_LEVEL, 0, g.level[g.part] + d); else if (i == 2) keep_ = o > 0 ? lim(keep_ * 2, 1, 8) : lim(keep_ / 2, 1, 8); else set(V_BPM, 0, g.bpm + d);
}
EXPORT(btn) void btn(int b, int on)
{
    static int clr;
    if (b == B_SAVE) { save_ = on; if (on) used_ = 0; else if (!used_ && !help_ && !save_as(-1, 0) && !g.slot && sv_host) page_ = PG_SONGS; return; }      /* (all eight used: choose) */
    if (on && sv_ask > 0.f) { sv_ask = 0.f; used_ = 1; say("LEFT AS IT WAS"); return; }
    if (b == B_HOME) { home_ = on; if (on) { home_t = 0.f; page_ = PG_SONG; } help_ = 0; return; }
    if (!on || help_) return;
    part_t *p = &g.s[g.cur].p[g.part]; if (save_) used_ = 1; if (b != B_REC || say_t <= 0.f) clr = 0;
    switch (b) {
    case B_PLAY: if (save_) go(!(run && song_), 1, 0); else go(!run, 0, 0); break;
    case B_REC: if (page_ == PG_SONGS && !save_) { if (!g.slot || !filled(g.slot - 1)) say("NOTHING KEPT HERE"); else if (!clr) { clr = 1; say("REC AGAIN: CLEAR IT"); } else { clr = 0; song_clear(g.slot - 1); } break; }
        if (save_) { say(keep_answer() ? "THE ANSWER IS KEPT" : "NO ANSWER TO KEEP"); if (!run && any_mine(&g.s[g.cur])) go(1, 0, 0); break; } { int n = add(); if (n) { if (g.s[sec_now()].p[g.part].mine > M_ALL) say(g.s[sec_now()].p[g.part].mine == M_BEAT ? "KEPT: YOUR RHYTHM" : "KEPT: YOUR NOTES"); else { say("KEPT AS THE "); copy(say_ + 12, PART_N[g.part], 9); } if (!run) go(1, 0, 0); } else say("PLAY SOMETHING FIRST"); } break;
    case B_SEQ: if (save_) say(shrink() ? "SHORTER" : "AS SHORT AS IT GOES"); else say(grow() ? "GROWN" : "8 BARS IS THE MOST"); break;
    case B_ARP: if (save_) { if (g.an_on && page_ == PG_ANS) { set(V_ANS, 0, 0); page_ = PG_SONG; say("ANSWER OFF"); } else { set(V_ANS, 0, 1); page_ = PG_ANS; say("PLAY, THEN PAUSE"); } break; } other(); say("ANOTHER WAY"); break;
    case B_LFO: if (save_) { mark(); set(V_LOOP, 0, g.loop == 4 ? 0 : g.loop ? g.loop * 2 : 1); say(!g.loop ? "CHORDS COME HOME" : g.loop == 1 ? "ONE CHORD, HELD" : g.loop == 2 ? "CHORDS LOOP: 2 BARS" : "CHORDS LOOP: 4 BARS"); } else { rechord(); say("OTHER CHORDS"); } break;
    case B_ENV: mark(); p->on = !p->on; say(PART_N[g.part]); { int k = 0; while (say_[k]) k++; copy(say_ + k, p->on ? " ON" : " OFF", 5); } break;
    case B_SEL: if (save_ || page_ == PG_SONGS) { page_ = page_ == PG_SONGS ? PG_SONG : PG_SONGS; break; } if (!p->ph.n) say("NOTHING OF YOURS YET"); else { static const char *const W[4] = {"A SUGGESTION", "ALL YOURS", "YOUR RHYTHM", "YOUR NOTES"}; mark(); set(V_MINE, g.part, g.part == DRUMS ? !p->mine : (p->mine + 1) & 3); say(W[p->mine]); } break;
    case B_FX: page_ = page_ == PG_NEW ? PG_SONG : PG_NEW; break;
    case B_EDIT: { const int at = ed_step(ed_at(), 1); if (at > 9) page_ = PG_SONG; else ed_go(at); } break;
    case B_GLO: { const int at = glo_at(); if (at == 5) page_ = PG_SONG; else settle(GLO_P[at + 1]); } break;
    case B_OCTD: if (save_) say(undo() ? "UNDONE" : "NOTHING TO UNDO"); else { oct_ = lim(oct_ - 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); } break;
    case B_OCTU: oct_ = lim(oct_ + 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); break;
    default: break;
    }
}
static int white(int k) { static const i8 W[12] = {-1, -1, -1, -1, -1, 0, -1, 1, -1, 2, -1, 3}; int n = LOW_KEY + k, o = n / 12 - 4; static const i8 C[12] = {4, -1, 5, -1, 6, 7, -1, 8, -1, 9, -1, 10}; return o ? (o - 1) * 7 + C[n % 12] : W[n % 12]; }      /* its number among the white keys, from 0; -1: a black one */
EXPORT(key_) void key_(int k, int on)
{
    static const u8 KIND[4] = {K_CONTRAST, K_LIFT, K_BREAK, K_OWN}; if (k < 0 || k > 26) return;
    if (on && sv_ask > 0.f) { sv_ask = 0.f; used_ = 1; say("LEFT AS IT WAS"); return; }
    if (page_ == PG_SONGS && on) {                           /* a white key is a song: opened, or with SAVE held kept there */
        int w = white(k); if (w < 0 || w >= SLOTS) return; if (save_) { used_ = 1; save_as(w, 0); return; }
        int r = song_open(w); page_ = PG_SONG; say(r > 0 ? "SONG " : r ? "DAMAGED" : "NEW SONG "); if (r >= 0) { int n = 0; while (say_[n]) n++; say_[n] = (char)('1' + w); say_[n + 1] = 0; } return;
    }
    if (page_ == PG_NEW && on) {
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
    led_[B_FX] = page_ == PG_NEW ? 2 : 1; led_[B_EDIT] = ed_at() >= 0 ? 2 : 1; led_[B_ARP] = g.an_on ? 2 : 1; led_[B_GLO] = glo_at() >= 0 ? 2 : 1; led_[B_SAVE] = save_ || (dirty && any_mine(&g.s[0])) ? 2 : 1; led_[B_HOME] = page_ == PG_SONG ? 2 : 1;
    for (int k = 0; k < 27; k++) { int w = white(k); led_[14 + k] = page_ == PG_SONGS ? w < 0 || w >= SLOTS ? 0 : w + 1 == g.slot ? 2 : filled(w) : page_ == PG_NEW ? w >= 0 && w < 10 ? 1 : 0 : down_[k] ? 2 : g.part != DRUMS && started(g.cur) && (LOW_KEY + k - g.key + 120) % 12 == 0 ? 1 : g.part == DRUMS && w >= 0 ? 1 : 0; }
    return led_;
}
EXPORT(panel) const u8 *panel(float dt)                      /* the screen, with the panel's words over the song's foot */
{
    draw(); { const char *w = host_news(usb_host); if (w) say(w); } { const int f = faders(dt); if (f) { if (f != FD_MOVED) { used_ = 1; dirty = 1; } if (page_ != PG_FADE || f != FD_MOVED) say(fd_say); } } if (run) sv_quiet = 0.f; else sv_quiet += dt; if (sv_ask > 0.f) sv_ask -= dt; if (say_t > 0.f) say_t -= dt; if (knob_t > 0.f) knob_t -= dt; if (home_) { home_t += dt; if (home_t > .5f) help_ = 1; }
    if (help_) {
        static const char *const H[15][2] = {{"REC", "KEEP MY PLAYING"}, {"PLAY", "THIS SECTION"}, {"SEQ", "GROW IT"}, {"ARP", "ANOTHER WAY"}, {"LFO", "OTHER CHORDS"}, {"ENV", "PART ON OR OFF"}, {"SEL", "MINE, HOW MUCH"}, {"FX", "SECTION OR SONG"}, {"EDIT", "ITS SOUND"}, {"GLO", "KEY, MIDI, GEAR"}, {"SAVE", "KEEPS THE SONG"}, {"", "PLAY ALL, SEL SONGS"}, {"", "OCT- UNDO, SEQ LESS"}, {"", "ARP ANSWER, LFO LOOP"}, {0, 0}};
        memset(fb, 0, sizeof fb); for (int i = 0; H[i][0]; i++) { text(0, i * 8, H[i][0], 4); text(H[i][0][0] ? 30 : 0, i * 8, H[i][1], INK_W); }
        char b[8]; int x = text(0, 112, "LOAD ", INK_W | FAINT); num(b, load_); x = text(x, 112, b, INK_W); x = text(x, 112, "%", INK_W); x = text(x + 6, 112, "TOP ", INK_W | FAINT); num(b, load_top); x = text(x, 112, b, INK_W); text(x, 112, "%", INK_W); return fb;
    }
    if (sv_ask > 0.f) {
        static const char *const Q[7] = {"ANOTHER FIRMWARE HAS", "ITS OWN DATA THERE.", "SAVE AGAIN: REPLACE", "IT WITH YOUR SONGS.", "ANYTHING ELSE LEAVES", "IT ALONE.", ""}; static const u8 Y[6] = {18, 28, 46, 56, 74, 84};
        rect(0, 11, SW, 109, 0); for (int i = 0; i < 6; i++) text(0, Y[i], Q[i], i == 2 || i == 3 ? 1 : INK_W); return fb;
    }
    if (page_ == PG_SONGS) {
        char b[8]; memset(fb, 0, sizeof fb); text(0, 1, "SONGS", INK_W); num(b, sv_full); int x = text(SW - wide(b) - 36, 1, b, INK_W | FAINT); text(x, 1, "% FULL", INK_W | FAINT); rect(0, 10, SW, 1, INK_W | FAINT);
        for (int i = 0; i < SLOTS; i++) { const int y = 14 + i * 11, me = g.slot == i + 1; if (me) rect(0, y - 1, 9, 9, INK_W); for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT['1' + i - 32][r] >> (4 - k) & 1) dot(2 + k, y + r, me ? 0 : INK_W); if (line_[i][0]) { text(18, y, line_[i], me ? 4 : INK_W); if (me && dirty) text(108, y, "*", INK_W); } else rect(18, y + 3, 5, 1, INK_W | FAINT); }
        if (say_t > 0.f) text((SW - wide(say_)) / 2, 107, say_, INK_W); else { text(0, 104, "WHITE KEY: OPEN IT", INK_W | FAINT); text(0, 113, "SAVE + KEY: KEEP IT", INK_W | FAINT); }
        return fb;
    }
    if (page_ == PG_FADE) {
        const int top = lim(fd_at - 4, 0, FD_N - 8); char b[12]; memset(fb, 0, sizeof fb); text(0, 1, "FADERS", INK_W); text(SW - wide(fd_whose()), 1, fd_whose(), INK_W | FAINT); rect(0, 10, SW, 1, INK_W | FAINT);
        for (int i = 0; i < 8; i++) {                        /* its CC, what it sets, and where it is */
            const int k = top + i, y = 14 + i * 11, me = k == fd_at, c = !fd_to[k] ? INK_W | FAINT : fd_to[k] < FT_DENS ? (fd_to[k] - 1) % 5 + 1 : INK_W; if (me) rect(0, y - 2, 1, 11, INK_W);
            if (fd_cc[k] == FD_NONE) copy(b, "-", 4); else num(b, fd_cc[k]); text(4, y, b, me ? INK_W : INK_W | FAINT); text(26, y, fd_name(fd_to[k]), c); if (fd_v[k]) { rect(94, y + 3, 26, 1, INK_W | FAINT); rect(94 + (fd_v[k] - 1) * 24 / 127, y, 2, 7, INK_W); }
        }
        if (say_t > 0.f) text((SW - wide(say_)) / 2, 107, say_, INK_W); else { static const char *const K[4] = {"LINK", "CC", "SETS", "FROM"}; for (int i = 0; i < 4; i++) text(i * 30 + (29 - wide(K[i])) / 2, 104, K[i], INK_W | FAINT); text(0, 113, "SAVE+FADER: LEARN IT", INK_W | FAINT); }
        return fb;
    }
    if (page_ == PG_NEW) {
        static const char *const N[10] = {"F CONTRAST", "G LIFT", "A BREAKDOWN", "B EMPTY", "C SHORT", "D FULL", "E SLOW", "F LAYERS", "G CLUB", "A DROPS"};      /* the white keys, from the left */
        rect(0, 11, SW, 109, 0); text(4, 14, "LOW: A NEW SECTION", INK_W | FAINT); text(4, 74, "HIGH: SONG", INK_W | FAINT); text(77, 74, "TRACK", INK_W | FAINT);
        for (int i = 0; i < 10; i++) { int x = i > 6 ? 64 : 4, y = i < 4 ? 25 + i * 11 : 85 + (i - (i > 6 ? 7 : 4)) * 11; rect(x, y - 1, 9, 9, INK_W); for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[N[i][0] - 32][r] >> (4 - k) & 1) dot(x + 2 + k, y + r, 0); text(x + 13, y, N[i] + 2, INK_W); }
        return fb;
    }
    if (say_t > 0.f) { rect(0, 101, SW, 19, 0); text((SW - wide(say_)) / 2, 107, say_, INK_W); }
    else if (page_ != PG_SONG || knob_t > 0.f) { knobs(); rect(0, 101, SW, 19, 0); for (int i = 0; i < 4; i++) { int x = i * 30; if (knob_t > 0.f && i == knob_) { rect(x, 111, 29, 9, INK_W); for (int c = 0, w = wide(kv_[i]); kv_[i][c]; c++) for (int r = 0; r < 7; r++) for (int k = 0; k < 5; k++) if (FONT[kv_[i][c] - 32][r] >> (4 - k) & 1) dot(x + (29 - w) / 2 + c * 6 + k, 112 + r, 0); } else text(x + (29 - wide(kv_[i])) / 2, 112, kv_[i], INK_W); text(x + (29 - wide(kn_[i])) / 2, 102, kn_[i], INK_W | FAINT); } }
    return fb;
}
