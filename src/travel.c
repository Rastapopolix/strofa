/* The travelling phrase: a phrase that goes from one firmware to another, carried by a web page (achuma/docs/phrase/), as SysEx. The same file in Achuma and Strofa: change it in both,
 * and Reel's side is built to the same words. The host collects F0 7D 'T' 'P' .. F7 and gives what is between; what is to be answered it takes with tp_next(). All bytes are 7-bit.
 *   To the FM-1:   01  send your phrase          02 <part>  take this part
 *   From it:       10 00  there is none          11 <part>  a part of the phrase         12 i  part i arrived
 *                  13 r  after the last part: 0 taken, 1 not sound, 5 busy, 6 no room
 *   <part>: i (from 0), total (1 or 2), version (1), flags (bit 0: only the rhythm matters), length in 16ths (1 to 124), root (0 to 11, C is 0), scale low (0 to 6 semitones above the root,
 *           a bit each), scale high (7 to 11), n (0 to 16), then n notes of 4: step (from 0), pitch, held (at least 1), velocity (1 to 127)
 * So a phrase has at most 32 notes, and the longest message is 77 bytes between F0 and F7: it fits the 80 they are collected in. Every value is checked before anything is taken.
 * The unit has, after this: tp_give() fills a phrase in, 0 if there is none; tp_have() takes one that is sound, as one step of undo, and answers with an r. */
enum { TP_NOTES = 32, TP_PART = 16, TP_LONG = 124, TP_BYTES = 9 + 4 * TP_PART, TP_OK = 0, TP_BAD, TP_BUSY = 5, TP_FULL };
typedef struct { u8 at, n, len, vel; } tnote_t;
typedef struct { u8 beat, len, root, lo, hi, n; tnote_t e[TP_NOTES]; } trip_t;      /* beat: only the rhythm matters */
static int tp_give(trip_t *t); static int tp_have(const trip_t *t);
static trip_t tp_in, tp_out; static u8 tp_h[6]; static int tp_got, tp_bad, tp_left, tp_ack = -1, tp_said = -1, tp_none;      /* tp_got: the parts there so far; what is still to be said */
static void tp_sorted(trip_t *t) { for (int i = 1; i < t->n; i++) { const tnote_t q = t->e[i]; int j = i; while (j && (t->e[j - 1].at > q.at || (t->e[j - 1].at == q.at && t->e[j - 1].n > q.n))) { t->e[j] = t->e[j - 1]; j--; } t->e[j] = q; } }
static int tp_part(const u8 *d, int n)                       /* one part, into tp_in. 0: it isn't sound */
{
    if (n < 9 || d[8] > TP_PART || n != 9 + 4 * d[8] || d[2] != 1 || !d[4] || d[4] > TP_LONG || d[5] > 11 || d[6] > 127 || d[7] > 31) return 0;
    if (!d[0]) { tp_in = (trip_t){.beat = d[3] & 1, .len = d[4], .root = d[5], .lo = d[6], .hi = d[7]}; for (int i = 0; i < 6; i++) tp_h[i] = d[2 + i]; } else for (int i = 0; i < 6; i++) if (tp_h[i] != d[2 + i]) return 0;      /* (two parts of one phrase) */
    for (int i = 0; i < d[8]; i++) { const u8 *q = d + 9 + 4 * i; if (q[0] >= d[4] || q[1] > 127 || !q[2] || q[2] > 127 || !q[3] || q[3] > 127) return 0; tp_in.e[tp_in.n++] = (tnote_t){q[0], q[1], q[2] > d[4] - q[0] ? (u8)(d[4] - q[0]) : q[2], q[3]}; }
    return 1;
}
EXPORT(travel_in) void travel_in(const u8 *m, int n)         /* what comes after F0 7D 'T' 'P', without the F7. From the main loop */
{
    if (n == 1 && m[0] == 1) { tp_out = (trip_t){0}; tp_left = tp_none = 0; if (tp_give(&tp_out) && tp_out.n) { tp_sorted(&tp_out); tp_left = tp_out.n > TP_PART ? 2 : 1; } else tp_none = 1; return; }
    if (n < 1 || m[0] != 2) return;
    const u8 *d = m + 1; if (n < 3 || d[1] < 1 || d[1] > 2 || d[0] >= d[1]) { tp_got = 0; tp_said = TP_BAD; return; }      /* (not even which part it is) */
    if (!d[0]) tp_got = tp_bad = 0;
    if (tp_got != d[0]) tp_bad = 1; if (!tp_bad && !tp_part(d, n - 1)) tp_bad = 1;
    tp_got = d[0] + 1; tp_ack = d[0]; if (tp_got < d[1]) return;
    tp_got = 0; if (!tp_in.n) tp_bad = 1; if (!tp_bad) tp_sorted(&tp_in); tp_said = tp_bad ? TP_BAD : tp_have(&tp_in);
}
EXPORT(travel_next) int travel_next(u8 *b)                   /* the next message to send, F0 to F7, into 80 bytes: how long, 0 none. One at a time, as there is room on the wire */
{
    int k = 0; b[k++] = 0xF0; b[k++] = 0x7D; b[k++] = 'T'; b[k++] = 'P';
    if (tp_ack >= 0) { b[k++] = 0x12; b[k++] = (u8)tp_ack; tp_ack = -1; }
    else if (tp_said >= 0) { b[k++] = 0x13; b[k++] = (u8)tp_said; tp_said = -1; }
    else if (tp_none) { b[k++] = 0x10; b[k++] = 0; tp_none = 0; }
    else if (tp_left) {
        const trip_t *t = &tp_out; const int two = t->n > TP_PART, i = two && tp_left == 1, from = i * TP_PART, n = t->n - from > TP_PART ? TP_PART : t->n - from; tp_left--;
        const u8 h[10] = {0x11, (u8)i, (u8)(two + 1), 1, t->beat, t->len, t->root, t->lo, t->hi, (u8)n}; for (int j = 0; j < 10; j++) b[k++] = h[j];
        for (int j = from; j < from + n; j++) { b[k++] = t->e[j].at; b[k++] = t->e[j].n & 127; b[k++] = t->e[j].len; b[k++] = t->e[j].vel; }
    } else return 0;
    b[k++] = 0xF7; return k;
}
#if !defined STROFA_FM1 && !defined ACHUMA_FM1
static u8 tp_b[80]; EXPORT(travel_buf) u8 *travel_buf(void) { return tp_b; }      /* the browser's: where it puts a message, and finds one */
#endif
