/* MOVE: the made-up beat isn't the same from section to section, nor from block to block. Part of strofa.c's unit, inside compose.c, after the map.
 *   a section  that is where A is on the map goes to a spot near by: a lift to a busier one, a breakdown to other hats, always with A's kicks on the beats as far as there is such a spot.
 *              One that was put somewhere else, by you or as it was made, stays there
 *   a block    of a song is as busy as it is for (energy_, ways.c): its hats and snares go towards those of a calmer spot near by, or of a busier one
 * (DENSITY can't do it: on the genres' maps the hits are all in by about 35.) The patterns are a bar's sixteen steps, a bit each */
typedef struct { u32 key; u8 x, y; u16 calm[2], busy[2]; } spot_t; static spot_t sp_[SECS];      /* the snares' and the hats' */
static int ones_(u32 m) { int n = 0; for (; m; m &= m - 1) n++; return n; }
static u32 pat_(const sec_t *s, int x, int y, int part, int over)       /* over: how hard at least, beside the density */
{
    const int d = thin(s, part); u32 m = 0; if (d) for (int k = 0; k < 16; k++) { const int l = map_level(s, x, y, k, part); if (l > 255 - d * 255 / 100 && l > over) m |= 1u << k; } return m;
}
static const i8 ROSE[8][2] = {{8, 0}, {6, 6}, {0, 8}, {-6, 6}, {-8, 0}, {-6, -6}, {0, -8}, {6, -6}};
static const spot_t *spot_(int si)
{
    const sec_t *s = &g.s[si], *a = &g.s[0]; spot_t *o = &sp_[si]; const int mv = g.dr_move; const u32 key = stir_((u32)(s->x | s->y << 8 | a->x << 16) | (u32)a->y << 24, (u32)(s->bank | s->dens << 8 | a->bank << 16), (u32)(mv | s->kind << 8 | si << 12 | s->p[DRUMS].seed << 16)) | 1u; if (o->key == key) return o;
    o->key = 0; o->x = s->x; o->y = s->y; if (!mv) { o->key = key; return o; }
    if (si && s->bank == a->bank && s->x == a->x && s->y == a->y) {
        sec_t t = *a; t.kind = K_OWN; const u32 k0 = pat_(&t, s->x, s->y, 0, 0), h0 = pat_(&t, s->x, s->y, 2, 0), s0 = pat_(&t, s->x, s->y, 1, 0); int best = -999;
        for (int r = 1; r < 4; r++) for (int q = 0; q < 8; q++) {
            const int R = 2 + r * mv / 25, x = lim(s->x + ROSE[q][0] * R, 0, 255), y = lim(s->y + ROSE[q][1] * R, 0, 255); const u32 k = pat_(&t, x, y, 0, 0), h = pat_(&t, x, y, 2, 0), n = pat_(&t, x, y, 1, 0);
            if (ones_((k ^ k0) & 0x1111u) > 1) continue; int w = -12 * ones_((k ^ k0) & 0x1111u) - ones_((k ^ k0) & 0xEEEEu) / 2 - 5 * ones_((n ^ s0) & 0x1111u) + lim(ones_(h ^ h0), 0, 6) + 2 * lim(ones_(n ^ s0), 0, 2); const int more = ones_(h) - ones_(h0);      /* other hats and ghosts, on the same kicks and backbeat */
            if (s->kind == K_LIFT) w += more < 0 ? 4 * more : 2 * lim(more, 0, 4) + ones_(k & ~k0); else if (s->kind == K_BREAK) w -= lim(more, 0, 6) + (ones_(pat_(s, x, y, 2, 0)) < 2 ? 50 : 0);      /* (a breakdown's hats are all it has) */ w = w * 16 - r + (int)(stir_((u32)(q * 8 + r), s->p[DRUMS].seed, (u32)si) & 7u);
            if (w > best) { best = w; o->x = (u8)x; o->y = (u8)y; }
        }
    }
    const u32 k0 = pat_(s, o->x, o->y, 0, 0);                /* the calmer and the busier */
    for (int p = 0; p < 2; p++) {
        const u32 m0 = pat_(s, o->x, o->y, p + 1, 0); u32 lo = m0, hi = m0; const int n0 = ones_(m0);
        for (int r = 1; r < 5; r++) for (int q = 0; q < 8; q++) {
            const int x = lim(o->x + ROSE[q][0] * r * 2, 0, 255), y = lim(o->y + ROSE[q][1] * r * 2, 0, 255); const u32 m = pat_(s, x, y, p + 1, 0); if (ones_((pat_(s, x, y, 0, 0) ^ k0) & 0x1111u) > 1) continue;
            const u32 l = m & m0, h = m | m0; if (ones_(l) < ones_(lo) && ones_(l) >= (p ? 2 : 1) && (p || (l & 0x1111u) == (m0 & 0x1111u))) lo = l; if (ones_(h) > ones_(hi) && ones_(h) <= (p ? 16 : n0 + 3)) hi = h;
        }
        if (p && lo == m0 && n0 > 2) { const u32 l = n0 > 8 ? m0 & 0x5555u : m0 & 0x4444u ? m0 & 0x4444u : m0 & 0x1111u; if (ones_(l) > 1) lo = l; }      /* none near by: the sixteenths go, or the beats between */
        if (p && n0) { static const u16 MORE[3] = {0x4444, 0x5555, 0xDDDD}; for (int i = 0; i < 3 && hi == m0; i++) hi = m0 | MORE[i]; }
        o->calm[p] = (u16)lo; o->busy[p] = (u16)hi;
    }
    o->key = key; return o;
}
