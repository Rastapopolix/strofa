/* The songs, kept: eight of them, packed into one image of SAVE_N bytes. Part of strofa.c's unit. Only what was played and what was set is in it: the rest is worked out
 * again (bake). The host (app/app.c: a flash sector; the browser: its own storage) reads the image in before save_open(), and writes it out when save_due() says so.
 *   0 "STR1"   4 the CRC-32 of all of it, this field as 0   8 a count of saves   12 parts: a tag, 0, a length (u16), then that many bytes; tag 0 ends it
 *   1 DEVICE  the song that was open (1 to 8, 0 none), KEEP, the colours, day, the knobs' acceleration, the lights, the screen off, CLICK, COUNT-IN      2 MIDI  midi_set() has the order      3 CROW  its clock's output, IN 1, IN 2, glide, the note at 0 V, SWEEP CC (0 off) and CROW SWEEP's output (older builds stop before these), then, if any part has one, JF's and W/'s octave for each, and 4      4 FADERS  fd_out()      7 BUILD, if they are not as new: the long build's four      8 NOTE, if they are not as new: a part each, ii_how (crow.c)      5 LANES, if they are not as new: a channel and a note for each drum      6 GEAR, if any part has one: a gear for each part, 0 none (gear_cc.c)
 *   16 + i  song i:
 *     how many settings, the settings (song_set), the chain's length, the chain (section | how << 2), then a section: its number, kind, bars, cseed, bank, x, y, dens, and for each
 *     part mine | on << 1 (then two bits: 1 only its rhythm, 2 only its notes; older builds play all of it), stray, seed, the phrase's bars, its notes, and each note in 28 bits (at, len - 1, n, vel); 255 ends it.
 *     After it, only if there is any: 1, two bytes of length, FEEL TOUCH LIFE DRIFT; 2, a length, then every note's timing in the order they came, four bits each, the first lowest. 3, a length, then the layers of percussion, their settings in a row and how many hits are left out, if they are not as a new song's. 4, a length, then the bars one by one (bars.c): how many blocks; each its count | 128 if any note is off the grid, its notes in 24 bits (at, len - 1, n, vel's six, played), then the timings, four bits each; then a cell with something of its own: its number, 1 way | 2 bend | 4 block and flag, and those; 255; the chords that stay: where, which; 255. 5, a length, then who is heard and which bars, two bytes for each of the chain's blocks kept from a performance (perform.c). 6, a length, LISTEN's four, if they are not as a new song's. 7, a length, the four sections' RHYMEs, if any has one. 9, a length, 1 if the pads are TIED. 11, a length, the progression: on, how many, then each one's place and type | bars - 1 << 3. Older builds stop at the 255
 * FIXED: settings only grow at their end and an unknown tag is skipped, so an older build reads what it knows. */
enum { SAVE_N = 3840, SLOTS = 8, SETS = 40 };                /* (a sector but its last 256 bytes: the update loader reads those) */
enum { SV_NONE, SV_OURS, SV_OTHER, SV_TORN };                /* the host's place: none, empty or ours, another firmware's, ours but damaged */
static u8 sv_im[SAVE_N], sv_sc[SAVE_N] ST_POOL; static int sv_host, sv_due, sv_n, dirty, sv_to, sv_full; static float sv_ask, sv_quiet = 9.f;
static char line_[SLOTS][20];
static const u32 STR1 = 0x31525453u;
static u32 crc_(const u8 *p, int n) { u32 c = 0xFFFFFFFFu; for (int i = 0; i < n; i++) { c ^= i >= 4 && i < 8 ? 0u : p[i]; for (int k = 0; k < 8; k++) c = c >> 1 ^ (c & 1u ? 0xEDB88320u : 0u); } return ~c; }
static u32 r32_(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
static void w32_(u8 *p, u32 x) { for (int i = 0; i < 4; i++) p[i] = (u8)(x >> 8 * i); }
static u8 *w_to = sv_sc; static int w_max = SAVE_N;
static void w_(int x) { if (sv_n < w_max) w_to[sv_n] = (u8)x; sv_n++; }      /* (past the end it only counts) */
static int part_(int tag) { w_(tag); w_(0); w_(0); w_(0); return sv_n; }
static void end_(int at) { if (at <= w_max) { w_to[at - 2] = (u8)(sv_n - at); w_to[at - 1] = (u8)((sv_n - at) >> 8); } }
static u8 *song_set(song_t *q, int i)                        /* the settings, one by one, in the order they are kept */
{
    u8 *const A[9] = {&q->ver, &q->key, &q->scale, &q->own_key, &q->cur, &q->part, &q->bpm, &q->swing, &q->loop}, *const B[5] = {q->sound, q->level, (u8 *)q->tone, (u8 *)q->shape, (u8 *)q->room}, *const C[5] = {&q->an_on, &q->an_by, &q->an_vary, &q->an_times, &q->an_wait};
    return i == 39 ? &q->tune : i < 9 ? A[i] : i < 34 ? B[(i - 9) / 5] + (i - 9) % 5 : C[i - 34];
}
enum { SY_ALL = PARTS * SYN + FXS };                          /* synth.c's knobs: after the settings, two bytes for each that is turned (its number, the mix's twelve first, then part by part; its value), which older builds step over. 107 at most: they fit the count */
static i8 *sy_at(song_t *q, int i) { return i < FXS ? &q->fx[i] : &q->syn[(i - FXS) / SYN][(i - FXS) % SYN]; }
static void bars_out(const song_t *q)
{
    const bars_t *x = &q->b; int some = x->used; for (int i = 0; i < CELLS; i++) some |= x->way[i] | x->bend[i]; for (int i = 0; i < SECS * BARS; i++) some |= x->ch[i]; if (!some) return;
    w_(4); w_(0); w_(0); const int from = sv_n; int n = 0; for (int at = 0; at < x->used; at += 1 + x->pool[at].vel) n++; w_(n);
    for (int at = 0; at < x->used; at += 1 + x->pool[at].vel) {
        const ev_t *e = &x->pool[at + 1]; const int m = x->pool[at].vel; int off = 0; for (int i = 0; i < m; i++) off |= off_(&e[i]); w_(m | (off ? 128 : 0));
        for (int i = 0; i < m; i++) { const u32 v_ = (u32)e[i].at | (u32)lim(e[i].len - 1, 0, 63) << 4 | (u32)e[i].n << 10 | (u32)((e[i].vel & 127) >> 1) << 17 | (u32)(e[i].vel >> 7) << 23; w_((int)(v_ & 255u)); w_((int)(v_ >> 8 & 255u)); w_((int)(v_ >> 16 & 255u)); }
        if (off) for (int i = 0; i < m; i += 2) w_((off_(&e[i]) & 15) | (i + 1 < m ? (off_(&e[i + 1]) & 15) << 4 : 0));
    }
    for (int i = 0; i < CELLS; i++) { const int k = (x->way[i] ? 1 : 0) | (x->bend[i] ? 2 : 0) | (x->id[i] ? 4 : 0); if (!k) continue; w_(i); w_(k); if (k & 1) w_(x->way[i]); if (k & 2) w_(x->bend[i]); if (k & 4) { w_(x->id[i]); w_(x->flag[i]); } }
    w_(255); for (int i = 0; i < SECS * BARS; i++) if (x->ch[i]) { w_(i); w_(x->ch[i]); } w_(255); end_(from);
}
static void bars_in(const u8 *d, int n, bars_t *x)           /* bars_ok() has the last word on it */
{
    int at = 0; memset(x, 0, sizeof *x);
#define B_ (at < n ? d[at++] : (at = n + 1, 255))
    const int blocks = B_; for (int k = 0; k < blocks && at <= n; k++) {
        const int h = B_, m = h & 127; if (m > BAR_N || x->used + m + 1 > HELD || at > n) { x->used = HELD + 1; return; } ev_t *e = &x->pool[x->used]; e[0].vel = (u8)m; x->used = (u16)(x->used + m + 1);
        for (int i = 1; i <= m; i++) { u32 v_ = (u32)B_; v_ |= (u32)B_ << 8; v_ |= (u32)B_ << 16; e[i] = (ev_t)EV_((u8)(v_ & 15u), (u8)((v_ >> 4 & 63u) + 1u), (u8)(v_ >> 10 & 127u), (u8)((v_ >> 17 & 63u) << 1 | v_ >> 23 << 7)); off_to(&e[i], 0); }
        if (h & 128) for (int i = 1; i <= m; i += 2) { const int o = B_, a = o & 15, b = o >> 4; off_to(&e[i], a > 7 ? a - 16 : a); if (i < m) off_to(&e[i + 1], b > 7 ? b - 16 : b); }
    }
    for (int i; at <= n && (i = B_) != 255;) { const int k = B_; if (i >= CELLS) { x->used = HELD + 1; return; } if (k & 1) x->way[i] = (u8)B_; if (k & 2) x->bend[i] = (u8)B_; if (k & 4) { x->id[i] = (u8)B_; x->flag[i] = (u8)B_; } }
    for (int i; at <= n && (i = B_) != 255;) { const int c = B_; if (i < SECS * BARS) x->ch[i] = (u8)c; } if (at > n) x->used = HELD + 1;
#undef B_
}
static void song_out(song_t *q)
{
    int k_ = 0; for (int i = 0; i < SY_ALL; i++) k_ += *sy_at(q, i) != 0;
    w_(SETS + 2 * k_); for (int i = 0; i < SETS; i++) w_(*song_set(q, i)); for (int i = 0; i < SY_ALL; i++) if (*sy_at(q, i)) { w_(i); w_((u8)*sy_at(q, i)); } w_(q->nchain); for (int i = 0; i < q->nchain; i++) w_(q->chain[i] | q->how[i] << 2);
    for (int i = 0; i < SECS; i++) if (q->s[i].used) {
        const sec_t *s = &q->s[i]; w_(i); w_(s->kind); w_(s->bars); w_(s->cseed); w_(s->bank); w_(s->x); w_(s->y); w_(s->dens);
        for (int p = 0; p < PARTS; p++) {
            const part_t *a = &s->p[p]; w_((a->mine != 0) | a->on << 1 | (a->mine > M_ALL ? a->mine - 1 : 0) << 2 | a->grid << 4); w_(a->stray); w_(a->seed); w_(a->ph.bars); w_(a->ph.n); u32 acc = 0; int nb = 0;
            for (int k = 0; k < a->ph.n; k++) { const ev_t e = a->ph.e[k]; const u8 b[4] = {e.at, (u8)(e.len - 1), e.n, e.vel}; for (int j = 0; j < 4; j++) { acc |= (u32)(b[j] & 127) << nb; nb += 7; while (nb >= 8) { w_((int)(acc & 255u)); acc >>= 8; nb -= 8; } } }
            if (nb) w_((int)acc);
        }
    }
    w_(255); if (q->live[0] | q->live[1] | q->live[2] | q->live[3]) { w_(1); w_(4); w_(0); for (int i = 0; i < 4; i++) w_(q->live[i]); }
    if (!perc_is0(q)) { w_(3); w_(PC_ALL); w_(0); for (int i = 0; i < PC_ALL - 1; i++) w_(q->perc[i / PC_SET][i % PC_SET]); w_(q->perc_miss); }
    if (q->rhyme[0] | q->rhyme[1] | q->rhyme[2] | q->rhyme[3]) { w_(7); w_(SECS); w_(0); for (int i = 0; i < SECS; i++) w_(q->rhyme[i]); }
    if (q->pr_n) { w_(11); w_(2 + 2 * q->pr_n); w_(0); w_(q->pr_on); w_(q->pr_n); for (int i = 0; i < q->pr_n; i++) { w_(q->pr_c[i]); w_(q->pr_t[i]); } }
    { int own = 0, lev = 0; for (int i = 0; i < q->nchain; i++) own += q->dr_own[i] != 0; for (int i = 0; i < DGS; i++) lev |= q->dr_lev[i];
        if (q->dr_way | q->dr_fill | q->dr_turn | lev | own) { const int l = 3 + DGS + 3 * own; w_(13); w_(l); w_(0); w_(q->dr_way); w_(q->dr_fill); w_(q->dr_turn); for (int i = 0; i < DGS; i++) w_(q->dr_lev[i] + 100); for (int i = 0; i < q->nchain; i++) if (q->dr_own[i]) { w_(i); w_(q->dr_own[i]); w_(q->dr_own[i] >> 8); } } }
    if (q->dr_move) { w_(14); w_(1); w_(0); w_(q->dr_move); }
    if (q->key_by) { w_(12); w_(1); w_(0); w_(q->key_by + 6); }
    if (q->tied) { w_(9); w_(1); w_(0); w_(1); }
    { int any_ = 0; for (int p = 0; p < PARTS; p++) any_ |= q->oct[p]; if (any_) { w_(8); w_(PARTS); w_(0); for (int p = 0; p < PARTS; p++) w_(q->oct[p] + OCTS); } }
    { int any_ = 0; for (int i = 0; i < PARTS * RFS; i++) any_ |= q->riff[i / RFS][i % RFS]; if (any_) { w_(10); w_(PARTS * RFS); w_(0); for (int i = 0; i < PARTS * RFS; i++) w_(q->riff[i / RFS][i % RFS]); } }
    bars_out(q); if (!(q->hear[0] == 0 && q->hear[1] == 60 && q->hear[2] == COUNTER && q->hear[3] == 1)) { w_(6); w_(4); w_(0); for (int i = 0; i < 4; i++) w_(q->hear[i]); }
    { int k = 0; for (int i = 0; i < q->nchain; i++) k += q->how[i] == I_LIVE; if (k) { w_(5); w_(2 * k); w_(0); for (int i = 0; i < q->nchain; i++) if (q->how[i] == I_LIVE) { w_(q->play[i]); w_(q->span[i]); } } }
    int any = 0, all = 0, acc = 0, k_2 = 0; for (int i = 0; i < SECS; i++) if (q->s[i].used) for (int p = 0; p < PARTS; p++) for (int k = 0; k < q->s[i].p[p].ph.n; k++) { any |= off_(&q->s[i].p[p].ph.e[k]); all++; }
    if (!any) return; const int by = (all + 1) / 2; w_(2); w_(by); w_(by >> 8);
    for (int i = 0; i < SECS; i++) if (q->s[i].used) for (int p = 0; p < PARTS; p++) for (int k = 0; k < q->s[i].p[p].ph.n; k++) { const int x = off_(&q->s[i].p[p].ph.e[k]) & 15; if (k_2++ & 1) { w_(acc | x << 4); acc = 0; } else acc = x; }
    if (k_2 & 1) w_(acc);
}
static int packed_into(u8 *to, int room)                     /* the song, for a step of undo: how long, 0 if it doesn't fit */
{
    w_to = to; w_max = room; sv_n = 0; song_out(&g); const int n = sv_n <= room ? sv_n : 0; w_to = sv_sc; w_max = SAVE_N; return n;
}
static int song_in(const u8 *d, int n, song_t *q)            /* 1: a song that is whole, every number of it in range */
{
    int at = 0; memset(q, 0, sizeof *q); perc_new(q); q->hear[1] = 60; q->hear[2] = COUNTER; q->hear[3] = 1;
#define R_ (at < n ? d[at++] : (at = n + 1, 0))
    const int sets = R_; for (int i = 0; i < sets; i++) { int x = R_; if (i < SETS) *song_set(q, i) = (u8)x; else if (i + 1 < sets) { i++; const int y = R_; if (x < SY_ALL) *sy_at(q, x) = (i8)(u8)y; } }
    q->nchain = (u8)R_; if (q->nchain > CHAIN) return 0; for (int i = 0; i < q->nchain; i++) { int x = R_; q->chain[i] = (u8)(x & 3); q->how[i] = (u8)(x >> 2); }
    while (at < n && d[at] != 255) {
        int i = R_; if (i >= SECS) return 0; sec_t *s = &q->s[i]; s->used = 1; s->kind = (u8)R_; s->bars = (u8)R_; s->cseed = (u8)R_; s->bank = (u8)R_; s->x = (u8)R_; s->y = (u8)R_; s->dens = (u8)R_;
        for (int p = 0; p < PARTS; p++) {
            part_t *a = &s->p[p]; int f = R_; a->mine = (u8)(f & 1 ? 1 + (f >> 2 & 3) : 0); a->on = f >> 1 & 1; a->grid = (u8)(f >> 4 & 3); a->stray = (u8)R_; a->seed = (u8)R_; a->ph.bars = (u8)R_; a->ph.n = (u8)R_; if (a->ph.n > NOTES) return 0; u32 acc = 0; int nb = 0;
            for (int k = 0; k < a->ph.n; k++) { u8 b[4]; for (int j = 0; j < 4; j++) { while (nb < 7) { acc |= (u32)R_ << nb; nb += 8; } b[j] = (u8)(acc & 127u); acc >>= 7; nb -= 7; } a->ph.e[k] = (ev_t)EV_(b[0], lim(b[1] + 1, 1, 127), b[2], b[3]); }
        }
    }
    const int whole = at < n; if (whole) at++;
    for (int i = 0; i < SECS; i++) if (q->s[i].used) for (int p = 0; p < PARTS; p++) for (int k = 0; k < q->s[i].p[p].ph.n; k++) off_to(&q->s[i].p[p].ph.e[k], 0);
    while (whole && at + 3 <= n) {
        const int tag = R_; int l = R_; l |= R_ << 8; const int to = at + l; if (to > n) break;
        if (tag == 1 && l >= 4) for (int i = 0; i < 4; i++) q->live[i] = d[at + i];
        if (tag == 5) { int j = 0; for (int i = 0; i < q->nchain; i++) if (q->how[i] == I_LIVE && j + 1 < l) { q->play[i] = d[at + j++]; q->span[i] = d[at + j++]; } }
        if (tag == 6 && l >= 4) for (int i = 0; i < 4; i++) q->hear[i] = d[at + i];
        if (tag == 7 && l >= SECS) for (int i = 0; i < SECS; i++) q->rhyme[i] = d[at + i];
        if (tag == 11 && l >= 2) { q->pr_on = d[at] == 1; q->pr_n = (u8)lim(d[at + 1], 0, 8); for (int i = 0; i < q->pr_n && 3 + 2 * i < l; i++) { q->pr_c[i] = d[at + 2 + 2 * i]; q->pr_t[i] = d[at + 3 + 2 * i]; } }
        if (tag == 13 && l >= 3 + DGS) { q->dr_way = d[at]; q->dr_fill = d[at + 1]; q->dr_turn = d[at + 2]; for (int i = 0; i < DGS; i++) q->dr_lev[i] = (i8)(lim(d[at + 3 + i], 0, DR_MOST) - 100); for (int i = 3 + DGS; i + 2 < l; i += 3) if (d[at + i] < CHAIN) q->dr_own[d[at + i]] = (u16)(d[at + i + 1] | d[at + i + 2] << 8); }
        if (tag == 14 && l >= 1) q->dr_move = d[at];
        if (tag == 12 && l >= 1) q->key_by = (i8)(lim(d[at], 0, 12) - 6);
        if (tag == 9 && l >= 1) q->tied = d[at] == 1;
        if (tag == 8 && l >= PARTS) for (int p = 0; p < PARTS; p++) q->oct[p] = (i8)lim(d[at + p] - OCTS, -9, 9);
        if (tag == 10 && l >= PARTS * RFS) for (int i = 0; i < PARTS * RFS; i++) q->riff[i / RFS][i % RFS] = d[at + i];
        if (tag == 4) { bars_in(d + at, l, &q->b); int ids = 0; for (int i = 0; i < q->b.used && q->b.used <= HELD; i += 1 + q->b.pool[i].vel) ids++; for (int i = 0; i < CELLS; i++) if (q->b.id[i] > ids) q->b.id[i] = q->b.flag[i] = 0; }      /* (until January 2027 a bar played over twice could point past the last: that bar is made up again, and the song opens) */
        if (tag == 3 && l >= PC_ALL) { for (int i = 0; i < PC_ALL - 1; i++) q->perc[i / PC_SET][i % PC_SET] = d[at + i]; q->perc_miss = d[at + PC_ALL - 1]; }
        if (tag == 2) { int j = 0; for (int i = 0; i < SECS; i++) if (q->s[i].used) for (int p = 0; p < PARTS; p++) for (int k = 0; k < q->s[i].p[p].ph.n; k++, j++) if (j / 2 < l) { const int x = d[at + j / 2] >> (j & 1) * 4 & 15; off_to(&q->s[i].p[p].ph.e[k], x > 7 ? x - 16 : x); } }
        at = to;
    }
#undef R_
    return whole && song_ok(q);
}
static const u8 *kept_(int tag, int *n)                      /* a part of the image */
{
    if (r32_(sv_im) == STR1) for (int at = 12; at + 4 <= SAVE_N && sv_im[at];) { int l = sv_im[at + 2] | sv_im[at + 3] << 8; if (at + 4 + l > SAVE_N) break; if (sv_im[at] == tag) { *n = l; return sv_im + at + 4; } at += 4 + l; }
    *n = 0; return 0;
}
static int filled(int i) { int n; return i >= 0 && i < SLOTS && kept_(16 + i, &n) != 0; }
static void lines(void)                                      /* what the list says of each song: its key, tempo and length */
{
    int end = 12; for (int at = 12; r32_(sv_im) == STR1 && at + 4 <= SAVE_N && sv_im[at];) { at += 4 + (sv_im[at + 2] | sv_im[at + 3] << 8); if (at <= SAVE_N) end = at; }
    sv_full = r32_(sv_im) == STR1 ? (end * 100 + SAVE_N / 2) / SAVE_N : 0;
    for (int i = 0; i < SLOTS; i++) {
        int n, k = 0, secs = 0; const u8 *d = kept_(16 + i, &n); char *o = line_[i]; o[0] = 0; if (!d) continue; if (!song_in(d, n, &sv_t)) { copy(o, "DAMAGED", 20); continue; }
        for (int c = 0; c < sv_t.nchain; c++) secs += sv_t.how[c] == I_LIVE ? (sv_t.span[c] >> 3 & 7) + 1 : sv_t.s[sv_t.chain[c]].bars; secs = secs * 240 / sv_t.bpm; static const char *const K[12] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
        copy(o, K[sv_t.key], 4); while (o[k]) k++; if (sv_t.scale < SCALES && minor_(&SCALE_[sv_t.scale])) o[k++] = 'm'; while (k < 4) o[k++] = ' '; num(o + k, sv_t.bpm); while (o[k]) k++; while (k < 9) o[k++] = ' '; num(o + k, secs / 60); while (o[k]) k++; o[k++] = ':'; o[k++] = (char)('0' + secs % 60 / 10); o[k++] = (char)('0' + secs % 10); o[k] = 0;
    }
}
static int image(int slot, song_t *q)                        /* the image again, with q in this place (0: empty). 0: it doesn't fit, and nothing has changed */
{
    const u32 count = r32_(sv_im) == STR1 ? r32_(sv_im + 8) : 0u; int a; memset(sv_sc, 0, SAVE_N); w32_(sv_sc, STR1); w32_(sv_sc + 8, count + 1u); sv_n = 12;
    a = part_(1); w_(q ? slot + 1 : g.slot); w_(keep_); w_(look_); w_(day_); w_(own_accel); w_(own_lights); w_(own_dark); w_(own_click); w_(own_count); end_(a); if (lane_set() != LS_GM) { a = part_(5); for (int i = 0; i < LANES; i++) { w_(ln_.ch[i]); w_(ln_.note[i]); } end_(a); } { int any = 0; for (int p = 0; p < PARTS; p++) any |= gc_gear[p]; if (any) { a = part_(6); for (int p = 0; p < PARTS; p++) w_(gc_gear[p]); end_(a); } } a = part_(2); for (int i = 0; i < MIDI_KEPT; i++) w_(*midi_set(i)); end_(a);
    a = part_(3); w_(cw_clk); w_(cw_in[0]); w_(cw_in[1]); w_(cw_glide); w_(cw_zero); w_(mv_cc); w_(cw_mv); { int any = 0; for (int p = 0; p < PARTS; p++) any |= ii_oct[p]; if (any) for (int p = 0; p < PARTS; p++) w_(ii_oct[p] + 4); } end_(a); a = part_(4); { u8 f[FD_KEPT]; fd_out(f); for (int i = 0; i < FD_KEPT; i++) w_(f[i]); } end_(a);
    { int any = 0; for (int p = 0; p < PARTS; p++) any |= ii_how[p]; if (any) { a = part_(8); for (int p = 0; p < PARTS; p++) w_(ii_how[p]); end_(a); } }
    if (lb_set[0] != 2 || lb_set[1] != 60 || lb_set[2] != 60 || lb_set[3] != 100) { a = part_(7); for (int i = 0; i < 4; i++) w_(lb_set[i]); end_(a); }
    for (int i = 0; i < SLOTS; i++) { int n; const u8 *d = kept_(16 + i, &n); if (i == slot) { if (q) { a = part_(16 + i); song_out(q); end_(a); } } else if (d) { a = part_(16 + i); for (int k = 0; k < n; k++) w_(d[k]); end_(a); } }
    if (sv_n > SAVE_N) return 0;
    w32_(sv_sc + 4, crc_(sv_sc, SAVE_N)); memcpy(sv_im, sv_sc, SAVE_N); lines(); return 1;
}
static int image_is(void)                                    /* what the image is: an SV_ */
{
    int blank_ = 1; for (int i = 1; i < SAVE_N; i++) if (sv_im[i] != sv_im[0]) { blank_ = 0; break; }
    if (blank_ && (sv_im[0] == 0xFF || !sv_im[0])) return SV_OURS;
    if (r32_(sv_im) != STR1) return SV_OTHER;
    return r32_(sv_im + 4) == crc_(sv_im, SAVE_N) ? SV_OURS : SV_TORN;
}
static int song_open(int i)                                  /* what was there before is a step of undo. An empty place: a new song */
{
    int n; const u8 *d = kept_(16 + i, &n); if (run) go(0, 0, 0); pf_reset(); pf_rec = 0; hk_clear(); if (!d) { fresh(); g.slot = (u8)(i + 1); return 0; }
    if (!song_in(d, n, &sv_t)) return -1;
    mark(); ST_LOCK(); song_no = (song_no + 1) & 15; gc_quiet = 2; g = sv_t; g.slot = (u8)(i + 1); item = 0; ST_FREE(); caps = 0; hush(); tempo_(); bake(); dirty = 0; return 1;
}
EXPORT(save_buf) u8 *save_buf(void) { return sv_im; }
/* the host has read its place into save_buf (has 0: it has none), after init. Returns 1: a song was open there, and is again */
EXPORT(save_open) int save_open(int has)
{
    sv_due = 0; sv_ask = 0.f; sv_host = has ? image_is() : SV_NONE; if (sv_host == SV_TORN) say("SAVED SONGS DAMAGED");
    if (sv_host != SV_OURS || r32_(sv_im) != STR1) { if (sv_host != SV_OTHER) memset(sv_im, 0, SAVE_N); lines(); return 0; }
    lines(); int n; const u8 *d = kept_(2, &n); if (d) midi_get(d, n);
    lanes_as(LS_GM); d = kept_(5, &n); if (d) for (int i = 0; i < LANES && 2 * i + 1 < n; i++) { ln_.ch[i] = (u8)lim(d[2 * i], 0, 16); ln_.note[i] = (u8)lim(d[2 * i + 1], 0, 128); }
    d = kept_(6, &n); for (int p = 0; p < PARTS; p++) gc_gear[p] = (u8)(d && p > DRUMS && p < n && d[p] < GEARS ? d[p] : 0);
    d = kept_(3, &n); if (d && n >= 5) { cw_clk = (u8)lim(d[0], 0, 4); cw_in[0] = (u8)lim(d[1], 0, INS - 1); cw_in[1] = (u8)lim(d[2], 0, INS - 1); cw_glide = (u8)lim(d[3], 0, 100); cw_zero = (u8)lim(d[4], 24, 84); if (n >= 7 && n != 10) { mv_cc = (u8)lim(d[5], 0, 119); cw_mv = (u8)lim(d[6], 0, 4); } } { const int at = n == 10 ? 5 : 7; for (int p = 0; p < PARTS; p++) ii_oct[p] = (i8)(d && n >= at + PARTS ? lim(d[at + p], 0, 8) - 4 : 0); }      /* (10: a test build, 1 January 2027, had the octaves first) */
    d = kept_(4, &n); if (d) fd_in(d, n);
    d = kept_(8, &n); for (int p = 0; p < PARTS; p++) ii_how[p] = (u8)(d && p < n ? d[p] & 3 : 0);
    d = kept_(7, &n); for (int i = 0; d && i < 4 && i < n; i++) set(V_LB, i, d[i]);
    d = kept_(1, &n); if (!d || n < 2) return 0; keep_ = d[1] == 1 || d[1] == 4 || d[1] == 8 ? d[1] : 2; if (n >= 4) { set_look(d[2]); day_ = d[3] == 1; } if (n >= 7) { own_accel = d[4] != 0; own_lights = (u8)(d[5] % 7); own_dark = (u8)(d[6] % 5); } if (n >= 9) { own_click = (u8)(d[7] % CKS); own_count = d[8] != 0; }
    if (!d[0] || !filled(d[0] - 1) || song_open(d[0] - 1) < 1) return 0; undos = redos = 0; redo_at = UNDO_N; return 1;
}
EXPORT(save_due) int save_due(void) { return sv_due && !run && sv_quiet >= 1.5f; }      /* the image is to be written now: the FM-1's sound stops for it */
EXPORT(save_wants) int save_wants(void) { return sv_due; }                              /* (the browser's doesn't) */
EXPORT(save_done) void save_done(int ok) { sv_due = 0; if (ok) sv_host = SV_OURS; say(ok ? "SAVED" : "NOT SAVED"); if (ok && sv_to >= 0) { copy(say_, "SAVED AS SONG ", 24); say_[14] = (char)('1' + sv_to); say_[15] = 0; } if (!ok) dirty = 1; }
/* Kept as song i (-1: its own place, or the first empty one); clear: the place emptied. 2: it needs a yes first, 1: done or waiting for a stop, 0: not, and it has said why */
static int save_as(int i, int clear)
{
    if (sv_host == SV_NONE) { say("CAN'T SAVE HERE"); return 0; }
    int bare = i < 0 && !g.slot && !clear; for (int q = 0; q < SECS && bare; q++) for (int p = 0; p < PARTS; p++) if (g.s[q].used && g.s[q].p[p].ph.n) bare = 0;      /* nothing played: only the FM-1's settings */
    if (i < 0 && !bare) { if (g.slot) i = g.slot - 1; else { for (i = 0; i < SLOTS && filled(i); i++) {} if (i == SLOTS) { say("ALL 8 ARE USED"); return 0; } } }
    if (sv_host == SV_OTHER) { if (sv_ask <= 0.f) { sv_ask = 15.f; sv_to = i; return 2; } i = sv_to; bare = i < 0; memset(sv_im, 0, SAVE_N); }
    sv_ask = 0.f; if (!image(i, clear || bare ? 0 : &g)) { say("NO ROOM: CLEAR ONE"); return 0; }
    sv_host = SV_OURS; sv_to = clear || bare ? -1 : i; if (bare) dirty = 0; else if (!clear) { g.slot = (u8)(i + 1); dirty = 0; } sv_due = 1; if (run) sv_quiet = 0.f; say(run ? "SAVES ON STOP" : clear ? "CLEARED" : "SAVING"); return 1;
}
EXPORT(song_save) int song_save(int i) { return save_as(i, 0); }
EXPORT(song_clear) int song_clear(int i) { if (!filled(i)) return 0; if (g.slot == i + 1) { g.slot = 0; dirty = 1; } return save_as(i, 1); }
EXPORT(song_load) int song_load(int i) { return i < 0 || i >= SLOTS ? -1 : song_open(i); }
EXPORT(song_line) const char *song_line(int i) { return line_[i & 7]; }
EXPORT(songs_full) int songs_full(void) { return sv_full; }
