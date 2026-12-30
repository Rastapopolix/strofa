/* The colours: Tessera's four sets (a colour a part) and its nine mono inks, by night on black and by day on its paper (its tools/gen_ui_palettes.py and LIGHT_INKS).
 * Part of strofa.c's unit. The drawing knows none of them: it writes a part's ink (1 to 5) or white (6), bit 3 for faint, bit 4 for a label; colours() says what each is.
 * Colour says nothing alone: a part has its letter and its lane, so one ink will do. A set has four of Tessera's inks and one more of them for COUNTER.
 * FIXED: a look's number is saved (save.c, part 1): only add to the end. */
enum { K_WHITE, K_GREEN, K_YELLOW, K_BLUE, K_RED, K_ORANGE, K_PINK, K_HOT, K_LILAC, K_TURQ, K_CYAN, K_MAGENTA, K_LIME, K_AMBER, K_N };
static const u8 NIGHT_[K_N][3] = {{240,240,240}, {96,255,128}, {255,208,32}, {136,192,255}, {255,112,100}, {255,144,40}, {255,176,216}, {255,88,176}, {192,150,255}, {64,224,208}, {0,230,255}, {255,90,230}, {180,255,0}, {255,140,0}};
enum { Y_CHAR, Y_SEPIA, Y_FOREST, Y_NAVY, Y_CRIMSON, Y_PLUM, Y_TEAL, Y_BLACK, Y_N };
static const u8 PAPER_[Y_N][3] = {{34,34,34}, {100,60,8}, {16,84,34}, {30,50,140}, {140,16,46}, {100,40,130}, {0,80,84}, {0,0,0}}, GROUND_[2][3] = {{0,0,0}, {236,232,220}};
enum { LK_SETS = 4, LOOKS = 13 };
/* night, day, and by day the look that stands for it: some inks are the same on paper, and only one of each is shown, as Tessera does */
static const struct { const char *name; u8 n[PARTS], d[PARTS], as; } LOOK[LOOKS] = {
    {"MOSAIC", {K_YELLOW, K_BLUE, K_LILAC, K_GREEN, K_HOT}, {Y_SEPIA, Y_NAVY, Y_PLUM, Y_FOREST, Y_CRIMSON}, 0}, {"SUNSET", {K_ORANGE, K_LILAC, K_PINK, K_YELLOW, K_HOT}, {Y_SEPIA, Y_PLUM, Y_NAVY, Y_CHAR, Y_CRIMSON}, 1},
    {"OCEAN", {K_BLUE, K_TURQ, K_LILAC, K_GREEN, K_CYAN}, {Y_NAVY, Y_TEAL, Y_PLUM, Y_FOREST, Y_CHAR}, 2}, {"NEON", {K_AMBER, K_CYAN, K_LILAC, K_LIME, K_MAGENTA}, {Y_SEPIA, Y_TEAL, Y_NAVY, Y_FOREST, Y_PLUM}, 3},
    {"LILAC", {K_LILAC}, {Y_PLUM}, 4}, {"YELLOW", {K_YELLOW}, {Y_SEPIA}, 5}, {"WHITE", {K_WHITE}, {Y_BLACK}, 6}, {"GREEN", {K_GREEN}, {Y_FOREST}, 7}, {"BLUE", {K_BLUE}, {Y_NAVY}, 8},
    {"RED", {K_RED}, {Y_CRIMSON}, 11}, {"ORANGE", {K_ORANGE}, {Y_SEPIA}, 5}, {"PINK", {K_PINK}, {Y_CRIMSON}, 11}, {"HOT PINK", {K_HOT}, {Y_CRIMSON}, 11}};
static u8 look_, day_;
static const char *look_name(void) { const int l = day_ ? LOOK[look_].as : look_; return day_ && l == 6 ? "BLACK" : LOOK[l].name; }
static void look_step(int s) { if (day_) look_ = LOOK[look_].as; do look_ = (u8)((look_ + LOOKS + s) % LOOKS); while (day_ && LOOK[look_].as != look_); }
/* red, green and blue of each byte the screen may hold (0 to 31). In one ink the parts are a step down, so what sounds now still stands out */
EXPORT(colours) const u8 *colours(void)
{
    static u8 c_[32 * 3]; static const u8 MUCH[2][4] = {{100, 42, 78, 78}, {100, 50, 82, 82}}; const u8 *of = day_ ? LOOK[look_].d : LOOK[look_].n, *bg = GROUND_[day_]; const int one = look_ >= LK_SETS;
    for (int v = 0; v < 32; v++) {
        const int k = v & 7, i = k >= 1 && k <= PARTS ? one ? of[0] : of[k - 1] : one ? of[0] : day_ ? Y_CHAR : K_WHITE; const u8 *c = day_ ? PAPER_[i] : NIGHT_[i]; int m = !k ? 0 : MUCH[day_][v >> 3]; if (one && k && k < 6 && v < 8) m = MUCH[day_][2];
        for (int j = 0; j < 3; j++) c_[3 * v + j] = (u8)((c[j] * m + bg[j] * (100 - m) + 50) / 100);
    }
    return c_;
}
EXPORT(is_day) int is_day(void) { return day_; }
EXPORT(set_day) void set_day(int d) { day_ = d != 0; }
EXPORT(look_now) int look_now(void) { return look_; }
EXPORT(set_look) void set_look(int l) { look_ = (u8)lim(l, 0, LOOKS - 1); }
