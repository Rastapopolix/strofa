/* A part's knobs, on the gear that plays it: turned here, twelve of them also send the gear's own CC, on the channel and to the device its notes go to. Part of strofa.c's unit, inside midi.c.
 * Which gear plays a part is the FM-1's, not a song's (tag 6 in the image); 0, none, sends the level alone, as MIDI's own volume, CC 7; so do the drums, on each channel they have (LANES; on a Rytm's tracks, its own CC). The sound's interrupt looks for what has changed, whatever changed it: a knob, a fader, undo.
 * A song opened, a new one, or another gear, channel or device is only taken note of: the patch on the gear is left alone until a knob is turned.
 * The CC numbers are midi.guide's (Pencil Research and contributors, https://midi.guide, CC BY-SA 4.0), as Tessera's web/midi_guide.json has them, picked for these twelve knobs.
 * FIXED: a gear's number is saved: only add to the end of the list */
enum { GC_N = 12, GC_NO = 255, GC_LEVEL = GC_N - 1, GC_VOL = 7, GC_HOLD = 1, GC_TAKE = 2 };
typedef struct { char box[6], name[12]; u8 cc[GC_N]; } gear_cc_t;      /* as the knob's box has it, and whole */
static const u8 GC_KNOB[GC_N] = {SY_CUT, SY_RES, SY_ENV, SY_ATK, SY_DEC, SY_SUS, SY_REL, SY_DRIVE, SY_ECHO, SY_VERB, SY_PAN, SYN};      /* SYN: the part's level */
static const gear_cc_t GEAR_CC[] = {
    {"NONE", "", {GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO, GC_NO}},
    /*                          CUT RES ENV  ATK  DEC    SUS    REL DRIVE ECHO RVRB PAN LEVEL */
    {"DN", "DIGITONE",         {23, 24, 25, 104, 105,   106,   107,    9,  13,    14, 10, 95}},
    {"DN 2", "DIGITONE II",    {16, 17, 24,  84,  86,    87,    88,   81,  30,    31, 89, 95}},
    {"MNM", "MONOMACHINE",     {73, 75, 79,  56,  58, GC_NO,    59,   60,  84, GC_NO, 62,  7}},      /* its filter has a base and a width: CUT is the width's, as a low pass's */
    {"DT", "DIGITAKT",         {74, 75, 77,  78,  80, GC_NO, GC_NO,   81,  82,    83, 10, 95}},
    {"RYTM", "RYTM MKII",      {74, 75, 77,  78,  80, GC_NO, GC_NO,   81,  82,    83, 10, 95}},
    {"SYNT", "SYNTAKT",        {74, 75, 77,  79,  81,    82,    83,   24,  84,    85, 10, 95}}};     /* its digital tracks. 24 is the overdrive of every machine but UT NOISE and UT IMPULSE, whose level it is */
enum { GEARS = (int)(sizeof GEAR_CC / sizeof *GEAR_CC) };
static u8 gc_gear[PARTS], as_gear[PARTS];                    /* the settings; and as the sound has them */
static i8 gc_was[PARTS][GC_N]; static int gc_at, gc_wait;    /* what each knob was when it was last sent, or taken note of; which comes next; samples until one may go */
static int gc_raw(int p, int i) { return GC_KNOB[i] == SYN ? g.level[p] : g.syn[p][GC_KNOB[i]]; }
static int gc_value(int p, int i)                            /* the knob's whole way, as 0 to 127: fd_set's sum the other way round */
{
    const int k = GC_KNOB[i], lo = k == SYN ? 0 : KNOB_[k].lo, n = k == SYN ? 100 : KNOB_[k].hi - lo; return ((gc_raw(p, i) - lo) * 127 + n / 2) / n;
}
static void gc_take(int p) { for (int i = 0; i < GC_N; i++) gc_was[p][i] = (i8)gc_raw(p, i); }      /* as it is now: nothing to send */
static u32 gc_drums;                                         /* the channels that are still to hear of the drums' level, a bit each */
/* each block: one CC at most, and none for 2 ms after one. The USB queue holds 64 messages and drops what doesn't fit, and a note's end must never be that. (move.c has its own pace, 300 a second at most) */
static void gc_block(int n)
{
    if (gc_quiet == GC_HOLD) return;
    if (gc_quiet) { for (int p = 0; p < PARTS; p++) gc_take(p); gc_quiet = 0; gc_drums = 0; }
    if (gc_wait > 0) { gc_wait -= n; return; }
    if (gc_drums) { if (as_out[DRUMS] != O_BOTH && as_out[DRUMS] != O_MIDI) { gc_drums = 0; return; } int ch = 0; while (!(gc_drums >> ch & 1u)) ch++; gc_drums &= ~(1u << ch); send_(as_dev[DRUMS], 0xB0 | ch, lane_set() == LS_RYTM ? GEAR_CC[5].cc[GC_LEVEL] : GC_VOL, gc_value(DRUMS, GC_LEVEL)); gc_wait = (int)(rate * .002f); return; }
    for (int k = 0; k < PARTS * GC_N; k++) {
        const int at = gc_at, p = at / GC_N, i = at % GC_N; gc_at = at + 1 < PARTS * GC_N ? at + 1 : 0;
        if ((!as_gear[p] && i != GC_LEVEL) || (as_out[p] != O_BOTH && as_out[p] != O_MIDI) || gc_was[p][i] == gc_raw(p, i)) continue;
        gc_was[p][i] = (i8)gc_raw(p, i); if (p == DRUMS) { for (int l = 0; l < LANES; l++) gc_drums |= 1u << (ln_.ch[l] ? ln_.ch[l] - 1 : as_ch[DRUMS] & 15); return; } const int cc = as_gear[p] ? GEAR_CC[as_gear[p]].cc[i] : GC_VOL; if (cc == GC_NO) continue;
        send_(as_dev[p], 0xB0 | as_ch[p], cc, gc_value(p, i)); gc_wait = (int)(rate * .002f); return;
    }
}
EXPORT(gear_cc) int gear_cc(int gear, int i) { return GEAR_CC[lim(gear, 0, GEARS - 1)].cc[lim(i, 0, GC_N - 1)]; }      /* for the tests */
