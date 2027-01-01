/* MIDI SETUP: the settings' pages for what is plugged in, after Tessera MIDI's. Part of strofa.c's unit, inside panel.c, after pages.c. The first row of the settings opens it, at the page
 * used last; SELECT turns its pages, HOME leaves. They are the FM-1's, not a song's: nothing here is a step of undo, and SAVE keeps it.
 *   DEVICES   ports 1 to 4, and who is on each: a knob changes places with the next one. A part sent to a port stays with its number
 *   MIDI OUT  where the part you are on plays      GEAR  what it is there, for its knobs to move too (gear_cc.c)
 *   LANES   the drums, a channel and a note each (the picture has the channels)      MIDI IN   what a keyboard plays      CROW   its clock and inputs      MONITOR   mon.c */
static int setup_ = PG_DEV, ln_i; static volatile u8 port_ask;      /* the page used last; which drum; ports to change places, for the host: one, and the other << 2, and 16 */
static int on_setup(int pg) { return pg == PG_MIDI || (pg >= PG_DEV && pg <= PG_MON) || pg == PG_GEAR; }
static void setup_dirty(int i) { knob_ = (u8)i; knob_t = 1.6f; say_t = 0.f; dirty = 1; }
static void port_swap(int a, int o)
{
    const int b = (a + o + HOST_PORTS) % HOST_PORTS; if (!usb_host) { say("TURN ON USB HOST"); return; } if (port_ask) return;
    const u8 id = pt_.id[a]; char n[9]; for (int i = 0; i < 9; i++) { n[i] = pt_.name[a][i]; pt_.name[a][i] = pt_.name[b][i]; pt_.name[b][i] = n[i]; } pt_.id[a] = pt_.id[b]; pt_.id[b] = id; port_ask = (u8)(16 | a | b << 2);
}
EXPORT(ports_ask) int ports_ask(void) { const int x = port_ask; port_ask = 0; return x; }      /* the host changes them too, once */
static void setup_turn(int i, int d, int o)
{
    const int p = g.part; if (page_ == PG_MON) return; if (page_ == PG_MIN && i > 1) return; const int ii = mi_.out[p] > O_CROW; if (page_ == PG_GEAR && (i || (p == DRUMS && !ii))) return; setup_dirty(i);
    if (page_ == PG_DEV) port_swap(i, o);
    else if (page_ == PG_MIDI) { if (i == 0) set(V_PLAYS, p, mi_.out[p] + o); else if (i == 1) set(V_CHAN, p, mi_.chan[p] + o); else if (i == 2 && mi_.out[p] == O_CROW) set(V_GLIDE, 0, cw_glide + d); else if (i == 2 && (mi_.out[p] == O_BOTH || mi_.out[p] == O_MIDI)) { const int to = host_step(mi_.dev[p], o); if (to >= 0) set(V_TO, p, to); } else if (i == 2 && mi_.out[p] > O_CROW) ii_oct[p] = (i8)lim(ii_oct[p] + o, -4, 4); else if (i == 3) set(V_CLOCK, 0, o > 0); }
    else if (page_ == PG_GEAR && ii) { const int bit = mi_.out[p] == O_JF ? 1 : 2, on = (o > 0) == (bit == 1); set(V_NOTE, p, on ? ii_how[p] | bit : ii_how[p] & ~bit); }      /* left HOLD, right PLUCK */
    else if (page_ == PG_GEAR) set(V_GEAR, p, gc_gear[p] + o);
    else if (page_ == PG_LANE) { if (i == 0) ln_i = lim(ln_i + o, 0, LANES - 1); else if (i == 1) ln_.ch[ln_i] = (u8)lim(ln_.ch[ln_i] + o, 0, 16); else if (i == 2) ln_.note[ln_i] = (u8)lim(ln_.note[ln_i] + d, 0, 128); else { const int k = lane_set(); lanes_as(k == LS_OWN ? o > 0 ? 0 : LS_OWN - 1 : lim(k + o, 0, LS_OWN - 1)); } }
    else if (page_ == PG_MIN) set(i ? V_KCH : V_KEYS, 0, i ? mi_.kch + o : mi_.kin + o);
    else if (page_ == PG_CROW) { if (i == 0) set(V_CWCLK, 0, cw_clk + o); else if (i < 3) set(V_CWIN, i - 1, cw_in[i - 1] + o); else set(V_ZERO, 0, cw_zero + d); }
}
static void setup_knobs(void)
{
    const int q = mi_.out[g.part]; if (page_ == PG_MON) return;
    if (page_ == PG_DEV) { for (int i = 0; i < 4; i++) { kn_[i][0] = (char)('1' + i); kn_[i][1] = 0; copy(kv_[i], pt_.name[i][0] ? host_to4(i + 1) : "-", 6); } return; }
    if (page_ == PG_MIDI) {
        static const char *const O[OUTS] = {"FM-1", "BOTH", "MIDI", "CROW", "JF", "W/"}; copy(kn_[0], "PLAYS", 6); copy(kn_[1], "CHAN", 6); copy(kn_[2], "TO", 6); copy(kn_[3], "CLOCK", 6); copy(kv_[0], O[q], 8); copy(kv_[1], g.part == DRUMS && (q == O_BOTH || q == O_MIDI) && lane_set() != LS_GM ? "LANES" : chan_name(g.part), 8);
        if (q == O_CROW) { copy(kn_[1], "OUTS", 6); copy(kn_[2], "GLIDE", 6); num(kv_[2], cw_glide); kf_[2] = cw_glide; } else copy(kv_[2], q == O_BOTH || q == O_MIDI ? host_to4(mi_.dev[g.part]) : "-", 6); if (q > O_CROW) { copy(kn_[1], "VOICE", 6); copy(kn_[2], "OCT", 6); num(kv_[2], ii_oct[g.part]); } copy(kv_[3], mi_.clk ? "ON" : "OFF", 6); return;
    }
    if (page_ == PG_GEAR && q > O_CROW) { copy(kn_[0], "NOTE", 6); copy(kv_[0], plucked_(g.part, q, ii_how) ? "PLCK" : "HOLD", 6); return; }
    if (page_ == PG_GEAR) { copy(kn_[0], "GEAR", 6); copy(kv_[0], g.part == DRUMS ? "-" : GEAR_CC[gc_gear[g.part]].box, 6); return; }
    if (page_ == PG_LANE) { copy(kn_[0], "DRUM", 6); copy(kv_[0], LANE_S[ln_i], 6); copy(kn_[1], "CHAN", 6); if (ln_.ch[ln_i]) num(kv_[1], ln_.ch[ln_i]); else copy(kv_[1], "SAME", 6); copy(kn_[2], "NOTE", 6); if (ln_.note[ln_i] < 128) num(kv_[2], ln_.note[ln_i]); else copy(kv_[2], "GM", 6); copy(kn_[3], "SET", 6); copy(kv_[3], LSET_N[lane_set()], 6); return; }
    if (page_ == PG_MIN) { static const char *const K[KINS] = {"OFF", "HERE", "CHANS"}; copy(kn_[0], "KEYS", 6); copy(kv_[0], K[mi_.kin], 6); copy(kn_[1], "CHAN", 6); if (mi_.kin != KIN_HERE) copy(kv_[1], "-", 6); else if (mi_.kch) num(kv_[1], mi_.kch); else copy(kv_[1], "ALL", 6); return; }
    static const char *const I[INS] = {"OFF", "CLOCK", "KEY", "RESET"}; copy(kn_[0], "CLOCK", 6); if (cw_clk) { copy(kv_[0], "OUT", 4); num(kv_[0] + 3, cw_clk); } else copy(kv_[0], "OFF", 6); for (int i = 0; i < 2; i++) { copy(kn_[1 + i], i ? "IN 2" : "IN 1", 6); copy(kv_[1 + i], I[cw_in[i] % INS], 6); }
    copy(kn_[3], "0 V", 6); { copy(kv_[3], pc_name(cw_zero % 12), 4); int k = 0; while (kv_[3][k]) k++; num(kv_[3] + k, cw_zero / 12 - 1); }
}
static void mon_view(void)
{
    char b[24]; const char *u = usb_host ? host_words() : "HOST IS OFF";
    text(2, 14, "MIDI IN", INK_W | MID); text(2, 24, mon_says(b, mon_min), INK_W); text(2, 37, "MIDI OUT", INK_W | MID); text(2, 47, mon_says(b, mon_mout), INK_W); dotted(58, INK_W | FAINT);
    if (wide(u) < 96) text(2, 63, "USB", INK_W | MID); text(118 - wide(u), 63, u, INK_W);
    text(2, 74, "TO CROW", INK_W | MID); text(2, 83, *mon_out ? mon_out : "-", INK_W); text(2, 92, "FROM CROW", INK_W | MID); text(2, 101, *mon_in ? mon_in : "-", INK_W);
}
static void setup_picture(void)
{
    if (page_ == PG_DEV) {
        if (!usb_host) { mid_(60, "USB HOST IS OFF", INK_W); mid_(76, "TURN IT ON IN THE", INK_W | MID); mid_(86, "SETTINGS: HOLD HOME", INK_W | MID); return; }
        for (int i = 0; i < HOST_PORTS; i++) { const int y = 55 + i * 13, me = pt_.name[i][0] != 0; const char s[2] = {(char)('1' + i), 0}; int x = 76; if (me) inv_(2, y, s, INK_W); else text(2, y, s, INK_W | MID); if (me) text(14, y, pt_.name[i], INK_W); else rect(14, y + 3, 5, 1, INK_W | FAINT); for (int p = 0; p < PARTS; p++) if ((mi_.out[p] == O_BOTH || mi_.out[p] == O_MIDI) && mi_.dev[p] == i + 1) { text(x, y, P1_[p], p + 1); x += 8; } }
    }
    if (page_ == PG_GEAR) {
        const int p = g.part, k = gc_gear[p], by = mi_.out[p] == O_BOTH || mi_.out[p] == O_MIDI; const gear_cc_t *const q = &GEAR_CC[k];
        if (mi_.out[p] > O_CROW) {
            const int jf = mi_.out[p] == O_JF, pl = plucked_(p, mi_.out[p], ii_how); int other = 0; for (int i = 0; i < PARTS; i++) other |= mi_.out[i] == O_WS && ii_how[i] & 2; text(36, 25, jf ? "JUST FRIENDS" : "W/SYN", INK_W);
            mid_(56, !pl ? "AS LONG AS THE NOTE" : !jf && other ? "STRUCK, AND SHORT" : "STRUCK, LEFT TO RING", INK_W); dotted(70, INK_W | FAINT);
            if (jf) { mid_(77, "SET JF'S SWITCH TO", INK_W | MID); mid_(88, pl ? "TRANSIENT" : "SUSTAIN", INK_W); }
            else if (pl && other) { mid_(77, "ANOTHER PART HOLDS", INK_W | MID); mid_(88, "W/, SO IT CAN'T RING", INK_W | MID); }
            else { mid_(77, pl ? "W/ LETS GO BY ITSELF" : "STROFA LETS GO", INK_W | MID); }
        }
        else if (p == DRUMS) { mid_(60, "THE DRUMS' KNOBS", INK_W | MID); mid_(71, "SEND THE LEVEL, CC 7", INK_W); }
        else if (!by) { mid_(56, "THIS PART DOESN'T", INK_W | MID); mid_(66, "PLAY BY MIDI", INK_W); dotted(79, INK_W | FAINT); mid_(85, "MIDI OUT: SET PLAYS", INK_W | MID); mid_(95, "TO MIDI OR BOTH", INK_W | MID); }
        else if (!k) { mid_(60, "PICK WHAT PLAYS IT:", INK_W | MID); mid_(71, "ITS KNOBS MOVE TOO", INK_W); mid_(88, "NOW: LEVEL, CC 7", INK_W | MID); }
        else { text(36, 25, q->name, INK_W); for (int i = 0; i < GC_N; i++) { const int y = 53 + i % 6 * 9, x = i / 6 * 62; char b[8]; text(x + 1, y, i < GC_N - 1 ? KNOB_[GC_KNOB[i]].name : "LEVEL", INK_W); if (q->cc[i] == GC_NO) copy(b, "-", 2); else num(b, q->cc[i]); text(x + 56 - wide(b), y, b, INK_W | MID); } }
    }
    if (page_ == PG_LANE) for (int i = 0; i < LANES; i++) {
        const int y = 53 + i % 5 * 11, x = i / 5 * 62, me = i == ln_i; char b[8]; if (me) rect(x, y - 1, 58, 9, INK_W); text(x + 1, y, LANE_S[i], me ? 0 : INK_W); num(b, ln_.ch[i] ? ln_.ch[i] : mi_.chan[DRUMS] > 15 ? 1 : mi_.chan[DRUMS] + 1); text(x + 57 - wide(b), y, b, me ? 0 : INK_W | MID);
    }
    if (page_ == PG_MIN) {
        mid_(56, "A KEYBOARD PLAYS", INK_W | MID); if (mi_.kin == KIN_HERE) { const char *const n = PART_N[g.part]; int k = 4; char b[20] = "THE "; copy(b + k, n, 9); mid_(67, b, INK_W); } else mid_(67, mi_.kin ? "THE CHANNEL'S PART" : "NOTHING", INK_W);
        dotted(81, INK_W | FAINT); mid_(86, "CLOCK IN", INK_W | MID); mid_(97, ext_ ? "FOLLOWED" : "NONE", INK_W);
    }
    if (page_ == PG_CROW) { mid_(56, !usb_host ? "CROW NEEDS USB HOST" : crow_here ? "CROW READY" : "NO CROW FOUND", INK_W); dotted(70, INK_W | FAINT); mid_(77, "TO PLAY A PART THERE", INK_W | MID); mid_(88, "MIDI OUT: PLAYS", INK_W | MID); }
}
