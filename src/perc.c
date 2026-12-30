/* Three layers of percussion over the drums, each some hits spread as evenly as its steps allow (Euclid), after Soft Wax's. Part of strofa.c's unit. They are not written into the
 * section: each step asks here, counting from PLAY, so a layer of 5 or 7 steps goes on across the bars and the sections and meets the beat somewhere new each time.
 * They are drums: they are heard when the drums are, through the drums' sound, sends, MIDI and crow. Kept in a song as tag 3 (save.c). FIXED: the sounds' order; only add at the end */
enum { PC_SND, PC_HITS, PC_STEPS, PC_TURN, PC_LEVEL, PC_SET, PC_ALL = LAYERS * PC_SET + 1, PERCS = 10 };
static const char *const PERC_N[PERCS] = {"WOOD", "CLAVE", "STICK", "TICK", "SHAKE", "TAMB", "BELL", "CONGA", "BONGO", "TING"};
static const u8 PERC_K[PERCS] = {76, 75, 31, 33, 70, 54, 56, 63, 60, 81};      /* the note each is, on the drums and by MIDI: General MIDI's */
static const u8 PERC_0[LAYERS][PC_SET] = {{0, 0, 16, 0, 60}, {4, 0, 16, 0, 45}, {7, 0, 16, 0, 60}};      /* a new song's: no hits, so off */
static void perc_new(song_t *q) { memcpy(q->perc, PERC_0, sizeof PERC_0); q->perc_miss = 0; }
static int perc_is0(const song_t *q) { int d = q->perc_miss; for (int i = 0; i < LAYERS * PC_SET; i++) d |= q->perc[i / PC_SET][i % PC_SET] ^ PERC_0[i / PC_SET][i % PC_SET]; return !d; }
static int perc_ok(const song_t *q) { int ok = q->perc_miss <= 100; for (int l = 0; l < LAYERS; l++) { const u8 *y = q->perc[l]; ok &= y[PC_SND] < PERCS && y[PC_STEPS] >= 2 && y[PC_STEPS] <= 16 && y[PC_HITS] <= y[PC_STEPS] && y[PC_TURN] < 16 && y[PC_LEVEL] <= 100; } return ok; }
static int perc_hit(const u8 *y, int step)                   /* 0 nothing, 1 a hit, 2 the one the round begins with */
{
    const int s = y[PC_STEPS], h = y[PC_HITS], k = (step % s + s - y[PC_TURN] % s) % s; return !h || k * h % s >= h ? 0 : k ? 1 : 2;
}
static int perc_get(int a) { return a < 0 || a >= PC_ALL ? 0 : a == PC_ALL - 1 ? 100 - g.perc_miss : g.perc[a / PC_SET][a % PC_SET]; }      /* the settings in a row, the last ODDS: how many of the hits are played, in a hundred */
static void perc_set(int a, int x)
{
    if (a < 0 || a >= PC_ALL) return; if (a == PC_ALL - 1) { g.perc_miss = (u8)(100 - lim(x, 0, 100)); return; } u8 *y = g.perc[a / PC_SET];
    switch (a % PC_SET) { case PC_SND: y[0] = (u8)lim(x, 0, PERCS - 1); break; case PC_HITS: y[1] = (u8)lim(x, 0, y[PC_STEPS]); break; case PC_STEPS: x = lim(x, 2, 16); if (y[PC_HITS] > x) y[PC_HITS] = (u8)x; y[2] = (u8)x; break; case PC_TURN: y[3] = (u8)lim(x, 0, 15); break; default: y[4] = (u8)lim(x, 0, 100); break; }
}
static int perc_top(int a) { return a == PC_ALL - 1 ? 100 : a % PC_SET == PC_SND ? PERCS - 1 : a % PC_SET == PC_HITS ? g.perc[a / PC_SET][PC_STEPS] : a % PC_SET == PC_STEPS ? 16 : a % PC_SET == PC_TURN ? 15 : 100; }
