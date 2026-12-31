/* QNT: how the keys, and MIDI's notes, meet the scale. Tessera's, note for note (its seq.c: kb_map, scale_map; tessera.c: chord_snap, harm_tone). Part of strofa.c's unit, inside play.c.
 *   OFF    a key plays its own note, in the scale or not                       SNAP   one outside the scale plays the scale's next note below
 *   WHITE  the scale on the white keys, up from C4, the keynote; no black ones  ALL    every key is the scale's next note, up from C4
 *   CHRD   the nearest note of the chord the song is on                        HARM   the white keys count up that chord's notes: its root at C4, its third, its fifth...
 * No chord yet: CHRD is SNAP, HARM is WHITE. The drums keep their own keys. What is heard is what is kept.
 * It is kept in the song's own_key, above its first bit: with any but OFF the key stays put, so FIND is NO (an older build reads just that). */
static int qnt(void) { const int q = g.own_key >> 1; return q < QNTS ? q : 0; }
static int step_down(int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
static int step_note(int d) { const int o = step_down(d, sc.n); return 60 + g.key + 12 * o + sc.key[d - o * sc.n]; }      /* the scale, d steps up from the keynote at or above C4 */
static int snapped(int n) { for (int i = 0; i < 12; i++, n--) for (int k = 0; k < sc.n; k++) if ((n - g.key + 240) % 12 == sc.key[k]) return n; return n; }
static int song_chord(void)                                    /* the step the song's chord stands on now; stopped, the section's first; -1: none yet */
{
    const int si = run ? sec_now() : g.cur; if (!started(si)) return -1; const int b = run ? at_ >> 4 : 0; return b < 0 || b >= g.s[si].bars ? -1 : br->c[si][b] % sc.n;
}
static int tone_at(int c, int i) { return (i ? gap_(c, i == 1 ? sc.third[c] : sc.fifth[c]) : 0); }      /* its root, third and fifth, in keys above the root */
static int key_plays(int n, int up)                          /* the key at n (60 is C4), and what the octave adds: the note, -1 silent */
{
    static const i8 W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}; const int q = qnt(), w = W[(n + 120) % 12], d = w + (step_down(n, 12) - 5) * 7, c = q >= Q_CHRD ? song_chord() : -1; int x = n + up;
    if (q == Q_SNAP || (q == Q_CHRD && c < 0)) x = snapped(x);
    else if (q == Q_ALL) { x = step_note(n - 60) + up; if (x < 0 || x > 127) return -1; }
    else if (q == Q_WHITE || q == Q_HARM) {
        if (w < 0) return -1; if (c < 0) x = step_note(d) + up;
        else { const int home = 60 + g.key, root = (g.key + sc.key[c]) % 12, o = step_down(d, 3); x = home + (root - home % 12 + 18) % 12 - 6 + tone_at(c, d - o * 3) + 12 * o; while (x < home - 24) x += 12; while (x > home + 23) x -= 12; x += up; }
    } else if (q == Q_CHRD) {
        x = lim(snapped(x), 0, 127); for (int i = 0; i < 12; i++) { int hit = 0; for (int s = 1; s >= -1 && !hit; s -= 2) for (int k = 0; k < 3; k++) if ((x - s * i - g.key - sc.key[c] - tone_at(c, k) + 240) % 12 == 0) hit = s; if (hit) { x -= hit * i; break; } }
    }
    return lim(x, 0, 127);
}
static u8 in_as[PARTS][128] ST_POOL;                         /* what each of MIDI's held notes became, and one more: it is let go as that, whatever has changed since */
static int midi_plays(int p, int n, int on)                  /* -1: nothing to do */
{
    if (p == DRUMS) return n; if (on) { const int q = qnt(); int x = q == Q_HARM && song_chord() >= 0 ? -2 : key_plays(n, 0);
        if (x == -2) { int off; const int d = deg_of(snapped(n), &off) - deg_of(60 + g.key, &off); static const i8 K[7] = {0, 2, 4, 5, 7, 9, 11}; const int o = step_down(d, 7); x = key_plays(60 + 12 * o + K[d - o * 7], 0); }      /* HARM counts a note by its place in the scale, black or white */
        in_as[p][n] = (u8)(x + 1); return x; }
    const int x = in_as[p][n] - 1; in_as[p][n] = 0; if (x < 0) return -1; for (int i = 0; i < 128; i++) if (in_as[p][i] == x + 1) return -1; return x;      /* (another key holds the same note) */
}
