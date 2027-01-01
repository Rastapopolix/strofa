/* LAND: the song as a pine, after Tessera's landscape and Strofa's logo. Part of strofa.c's unit. It is to look at: it changes nothing. What moves says something:
 *   a branch   a part that is on and has something to play, in the part's ink: bright if it is yours, dimmer if it was made up. Its needles stir as it sounds
 *   how tall   how many bars the section has, 2, 4 or 8; how wide a branch is, how much its part plays. Nothing played yet: a seedling
 *   the moon   (by day the sun) crosses as the song does, or the section, and goes through its phases as Tessera's: a crescent rising, full half way, the other crescent setting;
 *              DRIFT leans the tree with the wind */
static float grown_[PARTS + 1], sway_t;                      /* how far each branch, and the trunk, has got: it grows there, it doesn't jump */
static void disc_(int cx, int cy, int r, int c, int bite) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + 1 && (!bite || (x - bite) * (x - bite) + (y + 2) * (y + 2) > r * r)) dot(cx + x, cy + y, c); }
static void needles(int x0, int x1, int y, int c, int stir)  /* a pad: three steps, each wider than the one above, and needles under it */
{
    const int w = x1 - x0; if (w < 3) return; const int a = w > 20 ? 5 : w / 4, b = w > 20 ? 2 : w / 8; rect(x0 + a, y, w - a - b - 1, 2, c); rect(x0 + b, y + 2, w - b * 2, 2, c); rect(x0, y + 4, w, 2, c);
    for (int x = x0 + 1; x < x1 - 1; x += 3) dot(x + (stir ? (x / 3 + stir) % 3 - 1 : 0), y + 6 + (stir && (x / 3 + stir) % 2), c);
}
static void land_page(float dt)
{
    static const u8 STAR[12][2] = {{9, 18}, {24, 33}, {39, 15}, {52, 26}, {70, 14}, {88, 31}, {103, 17}, {113, 40}, {5, 47}, {110, 60}, {97, 45}, {16, 62}}; static const i8 SIDE[PARTS] = {0, -1, 1, -1, 1};
    const int si = sec_now(), len = g.s[si].bars * 16, soil = 96, go_ = started(si) || g.s[si].p[DRUMS].ph.n; int all = 0, been = 0; sway_t += dt;
    for (int i = 0; i < g.nchain; i++) { if (song_ && i < item) been += item_len(i) * 16; all += item_len(i) * 16; } const float at = !run ? .72f : song_ ? (float)(been + at_ - (song_ ? item_at(item) : 0)) / (float)(all ? all : 1) : (float)at_ / (float)len;
    if (!day_) for (int i = 0; i < 12; i++) if (run || i & 1) dot(STAR[i][0], STAR[i][1], INK_W | (i % 3 ? FAINT : MID));
    { const int x = 8 + (int)(at * 104.f), y = 40 - (int)(22.f * turn1_(at * .5f)); const int full = (int)((at < .5f ? at : 1.f - at) * 26.f) + 3; disc_(x, y, day_ ? 6 : 7, INK_W, day_ || full > 14 ? 0 : at < .5f ? full : -full); for (int j = 0; j < 4; j++) for (int k = -3 + j / 2; k <= 3 - j / 2; k += 2) dot(x + k + (run ? (int)(sway_t * 2.f + (float)j) % 3 - 1 : 0), soil + 3 + j * 3, INK_W | FAINT); }
    const float want = go_ ? g.s[si].bars == 2 ? 38.f : g.s[si].bars == 4 ? 54.f : 72.f : 9.f; const float k_ = dt * 3.f > 1.f ? 1.f : dt * 3.f; grown_[PARTS] += (want - grown_[PARTS]) * k_; const int tall = (int)(grown_[PARTS] + .5f);
    const float wind = (float)g.live[L_DRIFT] * .035f * turn1_(sway_t * .07f); 
#define TRUNK(h) (60 + near0_(5.f * turn1_((float)(h) * .0125f) + wind * (float)(h) * (float)(h) * .0004f))
    for (int x = 0; x < SW; x++) { const int d = x > 60 ? x - 60 : 60 - x, up = d < 34 ? 3 - d / 12 : 0; for (int y = soil - up; y <= soil; y++) if (y == soil - up || !((x + y) & 1)) dot(x, y, INK_W | (y == soil - up ? MID : FAINT)); }
    for (int h = 0; h < tall; h++) { const int w = h < 3 ? 5 : h < 14 ? 4 : h < 40 ? 3 : 2; rect(TRUNK(h) - w / 2, soil - 3 - h, w, 1, INK_W | MID); if (!(h & 1) && h < 12) dot(TRUNK(h) + (h / 2 & 1), soil + 3 + h, INK_W | FAINT); }
    for (int q = 0; q < PARTS; q++) {                        /* the drums at the top, the bass lowest: C, L and P between */
        static const u8 PLACE[PARTS] = {100, 34, 82, 66, 50}; const int p = q, n = bn(si)[p], on = g.s[si].p[p].on && n; int many = 0; for (int i = 0; i < n; i++) many += !i || bk(si)[p][i].at != bk(si)[p][i - 1].at;
        const float wide_ = on && go_ ? 18.f + (float)lim(many * 22 / (len / 4), 0, 22) : 0.f; grown_[p] += (wide_ - grown_[p]) * k_; const int w = (int)(grown_[p] + .5f), h = tall * PLACE[p] / 100, y = soil - 3 - h; if (w < 3) continue;
        const int cx = TRUNK(h), own = g.s[si].p[p].mine && g.s[si].p[p].ph.n, c = (p + 1) | (own ? 0 : MID), stir = run && lit[p] ? 1 + (int)(sway_t * 12.f) % 3 : 0, wide1 = w * 2 / 3, x0 = SIDE[p] < 0 ? cx - w - 2 : SIDE[p] ? cx + 2 + (w - w) : cx - w / 2; (void)wide1;
        if (SIDE[p]) { const int e = SIDE[p] < 0 ? x0 + w * 2 / 3 : x0 + w / 3; seg_((float)cx, (float)(y + 8), (float)e, (float)(y + 5), INK_W | MID); }
        needles(x0, x0 + w, y - 1, c, stir);
    }
#undef TRUNK
}
