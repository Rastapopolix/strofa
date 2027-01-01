/* The movement, out to the gear: what SWEEP, a build, a RIDE and a BREAK do to the filters here, as a control change on each MIDI part's channel and as a voltage from one
 * of crow's outputs. Part of strofa.c's unit, after midi.c; all of it in the sound's own time. Off until a number, or an output, is chosen in the settings (HOME held).
 *   In the middle (64, 0 V) nothing moves. A build climbs further than it does here: from 24 to 127, -3.1 V to 5 V (gear_, play.c).
 *   The bass and the drums have SWEEP only; the rest have all of it, and so has crow. Two parts on one channel are one stream: the later part's.
 *   Sent when it changes, each part 60 times a second at most, one after another. What is turned is let be for half a second first, so that numbers passed on the way get nothing. */
enum { MV_MID = 64, MV_HZ = 60 };
static u8 mv_cc, as_cc, seen_cc, seen_mv, mv_was[PARTS] = {MV_MID, MV_MID, MV_MID, MV_MID, MV_MID}, mv_own[PARTS];      /* the setting, and as the sound has it; what each part's gear was told last, and whether that was a build's */
static int mv_t, mv_at, mv_hold, mv_ct;
static float mv_x(int whole) { const float x = hand_ * (1.f / 44.f) + (whole ? gear_ : 0.f); return x > 1.f ? 1.f : x < -1.f ? -1.f : x; }      /* -1 to 1. whole: with the build */
static int mv_val(int p) { const float x = mv_x(p != DRUMS && p != BASS); return x < 0.f ? MV_MID - (int)(-x * 64.f + .5f) : MV_MID + (int)(x * 63.f + .5f); }
static int mv_midi(int p) { return as_out[p] == O_BOTH || as_out[p] == O_MIDI; }
static int mv_sends(int p) { if (!mv_midi(p)) return 0; for (int q = p + 1; q < PARTS; q++) if (mv_midi(q) && as_ch[q] == as_ch[p] && as_dev[q] == as_dev[p]) return 0; return 1; }
static void mv_send(int p, int x, int back)                  /* back: SWEEP is this very CC from a device of yours (mv_src): it is not told what it has just said */
{
    int to = as_dev[p] ? 1 << (as_dev[p] - 1) : 0; if (back && !usb_host && mv_src == 1) return;
    if (back && usb_host && mv_src > 1) { to = (to ? to : (1 << HOST_PORTS) - 1) & ~(1 << (mv_src - 2)); if (!to) return; }
    mon_midi(&mon_mout, (u32)(0xB0 | as_ch[p]), as_cc, (u32)x); to_ = (u8)to; ST_SEND(0xB0 | as_ch[p], as_cc, x); to_ = 0;
}
static void mv_home(void) { for (int p = 0; p < PARTS; p++) { if (as_cc && mv_was[p] != MV_MID && mv_sends(p)) mv_send(p, MV_MID, 0); mv_was[p] = MV_MID; mv_own[p] = 0; } }
static void mv_heard(int cc, int src)                        /* a CC came in: is it SWEEP's, and the one that goes out? */
{
    for (int i = 0; i < FD_N; i++) if (fd_cc[i] == cc && fd_to[i] == FT_SWEEP && (!fd_from || fd_from == src_fd(src))) mv_src = (u8)(cc == mv_cc && src != SRC_TRS ? src + 1 : 0);      /* (nothing goes out by TRS) */
}
static void mv_turned(int n)                                 /* before the parts' new places are taken up: the gear at the old ones goes back to the middle */
{
    int ch = mv_cc != seen_cc || cw_mv != seen_mv; for (int p = 0; p < PARTS; p++) ch |= as_out[p] != mi_.out[p] || as_ch[p] != mi_.chan[p] || as_dev[p] != mi_.dev[p];
    if (ch) { mv_home(); seen_cc = mv_cc; seen_mv = cw_mv; as_cc = 0; mv_hold = (int)(rate * .5f); } else if (mv_hold > 0 && (mv_hold -= n) <= 0) as_cc = mv_cc;
}
static int cw_busy(int o)                                    /* crow's output o has the clock, or a part's notes */
{
    if (cw_clk == o + 1) return 1;
    for (int p = 0; p < PARTS; p++) if (mi_.out[p] == O_CROW) { const int c = mi_.chan[p]; if (p == DRUMS ? !c || c - 1 == o : c >= CR_TRIG ? c - CR_TRIG == o : (c & 1) == o >> 1) return 1; }
    return 0;
}
static void mv_crow(int n)
{
    char b[64], *d; if (!crow_here || !was_crow) { mv_out = 0; return; } const int want = cw_mv && !cw_busy(cw_mv - 1) && (mv_hold <= 0 || mv_out == cw_mv) ? cw_mv : 0;
    if (want != mv_out) {                                    /* given back at 0 V, with no slew; taken with a little, which makes a line of its steps */
        if (CQ - (cqw_ - cqr_) < 128u) return; const int o = mv_out ? mv_out : want; d = cs_(b, "output["); *d++ = (char)('0' + o); d = cs_(d, mv_out ? "].slew=0 output[" : "].slew=0.02 output["); *d++ = (char)('0' + o); line_out(b, cs_(d, "].volts=0"));
        act_[o - 1] = 0; if (o & 1) glide_at[o >> 1] = 0; mv_out = (u8)(mv_out ? 0 : want); mv_mv = 0; return;
    }
    if (!mv_out || (mv_ct -= n) > 0) return; mv_ct = (int)(rate / (float)MV_HZ); const float x = mv_x(1) * 500.f; const int mv = (int)(x < 0.f ? x - .5f : x + .5f) * 10;
    if (mv == mv_mv || CQ - (cqw_ - cqr_) < CQ / 2) return; d = cs_(b, "output["); *d++ = (char)('0' + mv_out); if (line_out(b, cv_(cs_(d, "].volts="), mv))) mv_mv = mv;      /* (the notes come first) */
}
static void mv_block(int n)                                  /* after the parts' places, and crow's setting up */
{
    mv_crow(n); mv_t -= n; if (!as_cc) { if (mv_t < 0) mv_t = 0; return; }
    for (int k = 0; mv_t <= 0; k++) {
        mv_t += (int)(rate / (float)(MV_HZ * PARTS)); const int p = mv_at; mv_at = (mv_at + 1) % PARTS; if (k >= PARTS || !mv_sends(p)) continue;
        const int x = mv_val(p), built = gear_ != 0.f && p != DRUMS && p != BASS; if (x != mv_was[p]) { mv_send(p, x, mv_src && !built && !mv_own[p]); mv_was[p] = (u8)x; mv_own[p] = (u8)built; }
    }
}
