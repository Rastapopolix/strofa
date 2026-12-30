/* What the family's faders.c wants of Strofa: what a fader can set. FIXED: the numbers are saved, so only add to the end */
enum { FT_OFF, FT_LEVEL, FT_TONE = 6, FT_SHAPE = 11, FT_ROOM = 16, FT_STRAY = 21, FT_DENS = 26, FT_X, FT_Y, FT_TEMPO, FT_SWING, FT_SWEEP, FT_VARY, FT_SYN, FT_FX = FT_SYN + PARTS * SYN, FD_TOP = FT_FX + FXS };      /* FT_SYN: synth.c's knobs, part by part; FT_FX: the mix's */
static const unsigned char FD_0[16] = {FT_LEVEL, FT_LEVEL + 1, FT_LEVEL + 2, FT_LEVEL + 3, FT_LEVEL + 4, FT_TONE, FT_TONE + 1, FT_TONE + 2, FT_TONE + 3, FT_TONE + 4, FT_ROOM, FT_ROOM + 1, FT_ROOM + 2, FT_ROOM + 3, FT_ROOM + 4, FT_SWEEP};      /* a 16n as it comes: each part's level, its tone, its room, and the sweep */
static const char *fd_name(int to); static void fd_set(int to, int v);
