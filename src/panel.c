/* The FM-1's panel: 14 buttons, 7 knobs, 27 keys, and what the screen shows of them. A first one, to try the idea with. Part of strofa.c's unit.
 * SELECT section, ALGORITHM part, PRESETS its sound; the four knobs by page: HOME (stray, level, keep, tempo), EDIT (the part's sound; the drums: their map, then their sound), GLO (key), SAVE + ARP (ANSWER).
 * REC adds, SEQ grows, ARP another way, LFO other chords, ENV the part on or off, SEL mine or a suggestion, FX a new section, PLAY the section;
 * SAVE held: PLAY the song, OCT- undo, SEQ shorter, LFO how the chords go, ARP answers, REC keeps the answer. HOME held: the buttons, and how hard the FM-1 works. */
enum { B_FX, B_SEL, B_ENV, B_LFO, B_EDIT, B_GLO, B_HOME, B_SAVE, B_ARP, B_SEQ, B_PLAY, B_REC, B_OCTD, B_OCTU, BUTTONS };
enum { PG_SONG, PG_DRUM, PG_KEY, PG_NEW, PG_SOUND, PG_ANS, PAGES };
enum { LOW_KEY = 53 };                                       /* the lowest key, an F */
static int page_, save_, home_, help_, oct_, load_, load_top, used_; static float say_t, knob_t, home_t; static char say_[24], kn_[4][6], kv_[4][8]; static u8 led_[14 + 27], down_[27], knob_;
static void copy(char *d, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) d[i] = s[i]; d[i] = 0; }
static void say(const char *s) { copy(say_, s, 21); say_t = 1.6f; knob_t = 0.f; }
static void num(char *d, int n) { char t[8]; int k = 0, m = n < 0 ? -n : n; do t[k++] = (char)('0' + m % 10); while ((m /= 10)); if (n < 0) t[k++] = '-'; while (k) *d++ = t[--k]; *d = 0; }
static const char *const PART_N[PARTS] = {"DRUMS", "BASS", "PADS", "LEAD", "COUNTER"};
static const char *const BANK_N[GEN_AB_N] = {"ALL", "DUB", "REGGA", "TECHN", "HIPHP", "DNB", "HOUSE", "AMBNT", "BREAK", "ELCTR", "GARAG", "HALF", "DOWNT", "AFRO"};
static const char *const SCALE_N[SCALES] = {"MAJOR", "MINOR", "DORIA", "MIXO", "PHRYG", "LYDIA"};
static void knobs(void)                                      /* their names and values, on this page */
{
    const sec_t *s = &g.s[g.cur]; const part_t *p = &s->p[g.part]; for (int i = 0; i < 4; i++) kn_[i][0] = kv_[i][0] = 0;
    if (page_ == PG_DRUM) { copy(kn_[0], "BANK", 6); copy(kn_[1], "X", 6); copy(kn_[2], "Y", 6); copy(kn_[3], "DENS", 6); copy(kv_[0], BANK_N[s->bank], 8); num(kv_[1], s->x); num(kv_[2], s->y); num(kv_[3], s->dens); }
    else if (page_ == PG_KEY) { copy(kn_[0], "KEY", 6); copy(kn_[1], "SCALE", 6); copy(kn_[2], "FIND", 6); copy(kn_[3], "SWING", 6); copy(kv_[0], pc_name(g.key), 8); copy(kv_[1], SCALE_N[g.scale], 8); copy(kv_[2], g.own_key ? "NO" : "YES", 8); num(kv_[3], g.swing); }
    else if (page_ == PG_SOUND) { copy(kn_[0], "SOUND", 6); copy(kn_[1], "TONE", 6); copy(kn_[2], "SHAPE", 6); copy(kn_[3], "ROOM", 6); copy(kv_[0], SND[g.part][g.sound[g.part]].name, 6); num(kv_[1], g.tone[g.part]); num(kv_[2], g.shape[g.part]); num(kv_[3], g.room[g.part]); }
    else if (page_ == PG_ANS) { copy(kn_[0], "BY", 6); copy(kn_[1], "VARY", 6); copy(kn_[2], "TIMES", 6); copy(kn_[3], "WAIT", 6); copy(kv_[0], g.an_by ? PART_N[g.an_by] : "SAME", 6); num(kv_[1], g.an_vary); if (g.an_times > 8) copy(kv_[2], "LOOP", 8); else num(kv_[2], g.an_times); num(kv_[3], g.an_wait); }
    else { copy(kn_[0], "STRAY", 6); copy(kn_[1], "LEVEL", 6); copy(kn_[2], "KEEP", 6); copy(kn_[3], "TEMPO", 6); num(kv_[0], p->stray); num(kv_[1], g.level[g.part]); num(kv_[2], keep_); num(kv_[3], g.bpm); }
}
static void turned(int k) { static int was = -1; int id = page_ * 8 + k + g.part * 64; if (knob_t <= 0.f || id != was) mark(); was = id; knob_ = (u8)k; knob_t = 1.6f; say_t = 0.f; }      /* a knob's turn is one step of UNDO */
static void sound_said(void) { say(SND[g.part][g.sound[g.part]].name); int k = 0; while (say_[k]) k++; copy(say_ + k, ", ", 3); copy(say_ + k + 2, engine_name(g.part, g.sound[g.part]), 9); }
EXPORT(enc) void enc(int i, int d)                           /* 0 SELECT, 1 ALGORITHM, 2 PRESETS, 3 to 6 the knobs */
{
    sec_t *s = &g.s[g.cur]; const int o = d > 0 ? 1 : -1; if (help_) return;
    if (i == 0) { int c = g.cur; for (int k = 0; k < SECS; k++) { c = (c + o + SECS) % SECS; if (g.s[c].used) break; } if (run && song_) say("STOP THE SONG FIRST"); else set(V_CUR, 0, c); return; }
    if (i == 1) { set(V_PART, 0, (g.part + o + PARTS) % PARTS); if (page_ == PG_DRUM && g.part != DRUMS) page_ = PG_SOUND; say(PART_N[g.part]); return; }
    if (i == 2) { mark(); g.sound[g.part] = (u8)((g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); sound_said(); return; }
    i -= 3; if (page_ == PG_NEW) return; turned(i);
    if (page_ == PG_DRUM) set(i == 0 ? V_BANK : i == 1 ? V_X : i == 2 ? V_Y : V_DENS, 0, (i == 0 ? s->bank + o : i == 1 ? s->x + 3 * d : i == 2 ? s->y + 3 * d : s->dens + d));
    else if (page_ == PG_KEY) { if (i == 0) set(V_KEY, 0, (g.key + o + 12) % 12); else if (i == 1) set(V_SCALE, 0, (g.scale + o + SCALES) % SCALES); else if (i == 2) set(V_OWNKEY, 0, o < 0); else set(V_SWING, 0, g.swing + d); }
    else if (page_ == PG_SOUND) { if (i == 0) set(V_SOUND, 0, (g.sound[g.part] + o + sounds(g.part)) % sounds(g.part)); else set(i == 1 ? V_TONE : i == 2 ? V_SHAPE : V_ROOM, 0, (i == 1 ? g.tone : i == 2 ? g.shape : g.room)[g.part] + d); }
    else if (page_ == PG_ANS) { if (i == 0) set(V_ABY, 0, g.an_by + o); else if (i == 1) set(V_AVARY, 0, g.an_vary + d); else if (i == 2) set(V_ATIMES, 0, g.an_times + o); else set(V_AWAIT, 0, g.an_wait + o); }
    else if (i == 0) set(V_STRAY, 0, s->p[g.part].stray + d); else if (i == 1) set(V_LEVEL, 0, g.level[g.part] + d); else if (i == 2) keep_ = o > 0 ? lim(keep_ * 2, 1, 8) : lim(keep_ / 2, 1, 8); else set(V_BPM, 0, g.bpm + d);
}
EXPORT(btn) void btn(int b, int on)
{
    if (b == B_SAVE) { save_ = on; if (on) used_ = 0; else if (!used_) say("NO SAVING YET"); return; }
    if (b == B_HOME) { home_ = on; if (on) { home_t = 0.f; page_ = PG_SONG; } help_ = 0; return; }
    if (!on || help_) return;
    part_t *p = &g.s[g.cur].p[g.part]; if (save_) used_ = 1;
    switch (b) {
    case B_PLAY: if (save_) go(!(run && song_), 1, 0); else go(!run, 0, 0); break;
    case B_REC: if (save_) { say(keep_answer() ? "THE ANSWER IS KEPT" : "NO ANSWER TO KEEP"); if (!run && any_mine(&g.s[g.cur])) go(1, 0, 0); break; } { int n = add(); if (n) { say("KEPT AS THE "); copy(say_ + 12, PART_N[g.part], 9); if (!run) go(1, 0, 0); } else say("PLAY SOMETHING FIRST"); } break;
    case B_SEQ: if (save_) say(shrink() ? "SHORTER" : "AS SHORT AS IT GOES"); else say(grow() ? "GROWN" : "8 BARS IS THE MOST"); break;
    case B_ARP: if (save_) { if (g.an_on && page_ == PG_ANS) { set(V_ANS, 0, 0); page_ = PG_SONG; say("ANSWER OFF"); } else { set(V_ANS, 0, 1); page_ = PG_ANS; say("PLAY, THEN PAUSE"); } break; } other(); say("ANOTHER WAY"); break;
    case B_LFO: if (save_) { mark(); set(V_LOOP, 0, g.loop == 4 ? 0 : g.loop ? g.loop * 2 : 1); say(!g.loop ? "CHORDS COME HOME" : g.loop == 1 ? "ONE CHORD, HELD" : g.loop == 2 ? "CHORDS LOOP: 2 BARS" : "CHORDS LOOP: 4 BARS"); } else { rechord(); say("OTHER CHORDS"); } break;
    case B_ENV: mark(); p->on = !p->on; say(PART_N[g.part]); { int k = 0; while (say_[k]) k++; copy(say_ + k, p->on ? " ON" : " OFF", 5); } break;
    case B_SEL: if (!p->ph.n) say("NOTHING OF YOURS YET"); else { mark(); set(V_MINE, g.part, !p->mine); say(p->mine ? "YOURS" : "A SUGGESTION"); } break;
    case B_FX: page_ = page_ == PG_NEW ? PG_SONG : PG_NEW; break;
    case B_EDIT: page_ = page_ == PG_SOUND ? PG_SONG : g.part == DRUMS && page_ != PG_DRUM ? PG_DRUM : PG_SOUND; break;
    case B_GLO: page_ = page_ == PG_KEY ? PG_SONG : PG_KEY; break;
    case B_OCTD: if (save_) say(undo() ? "UNDONE" : "NOTHING TO UNDO"); else { oct_ = lim(oct_ - 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); } break;
    case B_OCTU: oct_ = lim(oct_ + 1, -3, 3); say("OCTAVE "); num(say_ + 7, oct_); break;
    default: break;
    }
}
static int white(int k) { static const i8 W[12] = {-1, -1, -1, -1, -1, 0, -1, 1, -1, 2, -1, 3}; int n = LOW_KEY + k, o = n / 12 - 4; static const i8 C[12] = {4, -1, 5, -1, 6, 7, -1, 8, -1, 9, -1, 10}; return o ? (o - 1) * 7 + C[n % 12] : W[n % 12]; }      /* its number among the white keys, from 0; -1: a black one */
EXPORT(key_) void key_(int k, int on)
{
    static const u8 KIND[4] = {K_CONTRAST, K_LIFT, K_BREAK, K_OWN}; if (k < 0 || k > 26) return;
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
    led_[B_FX] = page_ == PG_NEW ? 2 : 1; led_[B_EDIT] = page_ == PG_DRUM || page_ == PG_SOUND ? 2 : 1; led_[B_ARP] = g.an_on ? 2 : 1; led_[B_GLO] = page_ == PG_KEY ? 2 : 1; led_[B_SAVE] = save_ ? 2 : 1; led_[B_HOME] = page_ == PG_SONG ? 2 : 1;
    for (int k = 0; k < 27; k++) { int w = white(k); led_[14 + k] = page_ == PG_NEW ? w >= 0 && w < 10 ? 1 : 0 : down_[k] ? 2 : g.part != DRUMS && started(g.cur) && (LOW_KEY + k - g.key + 120) % 12 == 0 ? 1 : g.part == DRUMS && w >= 0 ? 1 : 0; }
    return led_;
}
EXPORT(panel) const u8 *panel(float dt)                      /* the screen, with the panel's words over the song's foot */
{
    draw(); if (say_t > 0.f) say_t -= dt; if (knob_t > 0.f) knob_t -= dt; if (home_) { home_t += dt; if (home_t > .5f) help_ = 1; }
    if (help_) {
        static const char *const H[15][2] = {{"REC", "KEEP MY PLAYING"}, {"PLAY", "THIS SECTION"}, {"SEQ", "GROW IT"}, {"ARP", "ANOTHER WAY"}, {"LFO", "OTHER CHORDS"}, {"ENV", "PART ON OR OFF"}, {"SEL", "MINE OR NOT"}, {"FX", "SECTION OR SONG"}, {"EDIT", "ITS SOUND"}, {"GLO", "KEY, SWING"}, {"SAVE", "HELD: PLAY SONG"}, {"", "OCT- UNDO, SEQ LESS"}, {"", "LFO CHORDS LOOP"}, {"", "ARP ANSWER, REC IT"}, {0, 0}};
        memset(fb, 0, sizeof fb); for (int i = 0; H[i][0]; i++) { text(0, i * 8, H[i][0], 4); text(H[i][0][0] ? 30 : 6, i * 8, H[i][1], INK_W); }
        char b[8]; int x = text(0, 112, "LOAD ", INK_W | FAINT); num(b, load_); x = text(x, 112, b, INK_W); x = text(x, 112, "%", INK_W); x = text(x + 6, 112, "TOP ", INK_W | FAINT); num(b, load_top); x = text(x, 112, b, INK_W); text(x, 112, "%", INK_W); return fb;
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
