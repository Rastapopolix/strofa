/* TIED: a pad chord that follows straight on from another keeps the notes they share, and only the others change. Part of strofa.c's unit, inside sound.c, before note().
 *   Here     a shared note is held, as long as it still sounds (a plucked one that has died away is struck); the rest come in as the last ones go
 *   MIDI     a shared note is held; a new one is sent before an old one is let go, so that gear which plays legato does
 *   JF, W/   a shared note is held; the others' voices go to their new pitches with pitch(), and are not struck. Held voices only (HOLD), on any free voice
 * Each of the pads' notes is a third of a step and a little longer, so that it is still there when the next chord's come. A chord after a rest is struck as ever.
 * What is moved has a number, tie_gen: a voice with another chord's number is an old one. 0: not tied. All of it is in the sound's time. */
enum { TIES = 8 };
static u8 tying, tie_gen, tie_n, tie_set[TIES];              /* tying: the note on its way is the pads', tied; the chord it is of: its number, its notes as they are heard */
static int tie_id; static u32 tie_step, tie_sig;
static int tie_old(u8 gen) { return gen && gen != tie_gen; }
static int tie_has(int n) { for (int i = 0; i < tie_n; i++) if (tie_set[i] == n) return 1; return 0; }
static int tie_here(int n, float secs)      /* 1: this voice of ours goes on as it. The ones that are not wanted go */
{
    int held = 0; for (int i = 0; i < VOICES; i++) {
        voice_t *o = &v[i]; if (!o->on || o->part != PADS || o->live || o->left <= 0.f || !tie_old(o->gen)) continue;
        if (!held && o->hn == n && (o->env > .3f || o->att > 0.f)) { o->left = secs * rate; o->gen = tie_gen; held = 1; } else if (!tie_has(o->hn)) o->left = 1.f;
    }
    return held;
}
