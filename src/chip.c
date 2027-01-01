/* Two sound chips of the eighties, by what they do and not cycle by cycle. Part of strofa.c's unit, inside sound.c.
 *   NES  (the 2A03): a pulse of 12.5, 25 or 50 percent, TONE picking the thinner or the fuller one; a triangle of thirty-two stairs; loudness in fifteen steps; noise from a 15-bit shift register, long or
 *        short (the metal one)
 *   SID  (the 6581): a pulse whose width wanders, a saw, a triangle, a triangle turned over by another (ring), a saw begun again by another (sync), through the part's resonant filter
 * Arpeggio: a chip had three voices, so a chord was one of them going round its notes, a note each picture, fifty or sixty a second. In SND, index says which: 1 the note and its octave, 2 the chord the scale has
 * on it, 3 (the pads) the chord's own notes, one sounding at a time. ratio: the NES's pulse, 0 its triangle; the SID's wave, a W_. idec: how far above the other oscillator of a ring or a sync is. */
enum { KIT_NES = 10, KIT_SID = 11, W_PULSE = 1, W_SAW, W_TRI, W_RING, W_SYNC, ARP_NO = 0, ARP_OCT, ARP_TRI, ARP_ALL };
static u32 chip_t;                                           /* samples, for the pads' rounds */
IN_LINE int chip_(int wave) { return wave == NES || wave == SID; }
static void chip_arp(voice_t *o, const snd_t *s, int n)      /* the other notes of its round, as their increments */
{
    if (s->index == (float)ARP_OCT) { o->ib = inc_of(pitch_(n + 12)); return; }
    if (s->index == (float)ARP_TRI) { int off; const int d = deg_of(n, &off), k = mod_(d); o->ib = inc_of(pitch_(note_of(d + sc.third[k]))); o->ic = inc_of(pitch_(note_of(d + sc.fifth[k]))); }
}
static ST_LOOP u32 chip_gate(int m)                                  /* whose turn it is among the pads' voices, a bit a voice */
{
    u32 on = ~0u; int l[VOICES], n = 0, held = 0; chip_t += (u32)m;
    for (int i = 0; i < VOICES; i++) if (v[i].on && v[i].part == PADS && chip_(v[i].s->wave) && v[i].s->index == (float)ARP_ALL) { on &= ~(1u << i); held += v[i].left != 0.f; l[n++] = i; }
    if (!n) return on;
    int k = 0; for (int i = 0; i < n; i++) if (!held || v[l[i]].left != 0.f) l[k++] = l[i];      /* (a chord let go is not heard among the next one's) */
    for (int i = 1; i < k; i++) { const int q = l[i]; int j = i; while (j && v[l[j - 1]].n > v[q].n) { l[j] = l[j - 1]; j--; } l[j] = q; }
    return on | 1u << l[(int)((float)chip_t * 60.f / rate) % k];
}
IN_LINE float stairs(u32 a, u32 ia)                          /* the triangle: 15 down to 0 and up again. Each stair a sample wide at the least, so that it doesn't whistle; too high for stairs, a plain one */
{
    const u32 i = a >> 27; const int y = i < 16u ? 15 - (int)i : (int)i - 16; if (ia >= 0x08000000u) { const float t = (float)(int)(a >> 1) * (1.f / 1073741824.f); return t < 1.f ? 1.f - 2.f * t : 2.f * t - 3.f; }
    const u32 t = a << 5, w = ia << 5; if (t >= w) return (float)y * (1.f / 7.5f) - 1.f;
    const u32 i0 = (i + 31u) & 31u; const int y0 = i0 < 16u ? 15 - (int)i0 : (int)i0 - 16; return ((float)y0 + (float)(y - y0) * ((float)(t >> 8) / (float)(w >> 8))) * (1.f / 7.5f) - 1.f;
}
IN_LINE float tri_(u32 a) { const float t = (float)(int)(a >> 1) * (1.f / 1073741824.f); return t < 1.f ? 1.f - 2.f * t : 2.f * t - 3.f; }
IN_LINE float pulse_w(u32 a, u32 ia, u32 d) { return (saw(a, ia) - saw(a + d, ia)) * .5f; }
static ST_LOOP void chip_run(voice_t *o, const snd_t *s, float *x, int m, u32 ia, u32 ib, u32 ic, float tone, int turn)      /* m samples of a voice, before the filter and the envelope. turn: 0, another of its chord sounds now */
{
    if (!turn) { for (int j = 0; j < m; j++) x[j] = 0.f; o->a += ia * (u32)m; return; }
    const int arp = (int)s->index, nes = s->wave == NES; u32 inc = ia; if (arp == ARP_OCT || arp == ARP_TRI) { const int k = (int)(o->vib * (nes ? 60.f : 50.f) / rate) % (arp + 1); inc = k == 1 ? ib : k == 2 ? ic : ia; }
    u32 a = o->a;
    if (nes) {
        float q = 1.f; if (o->att <= 0.f) q = o->env > .004f ? (float)(int)(o->env * 15.f + .999f) * (1.f / 15.f) / o->env : 0.f;      /* its loudness has fifteen steps (the envelope comes after this) */
        if (s->ratio == 0.f) for (int j = 0; j < m; j++) { x[j] = stairs(a, inc) * q; a += inc; }
        else { static const u32 D[3] = {0x20000000u, 0x40000000u, 0x80000000u}; int k = s->ratio < .2f ? 0 : s->ratio < .4f ? 1 : 2; k -= tone > 40.f ? 2 : tone > 15.f ? 1 : tone < -40.f ? -2 : tone < -15.f ? -1 : 0; const u32 d = D[k < 0 ? 0 : k > 2 ? 2 : k]; for (int j = 0; j < m; j++) { x[j] = pulse_w(a, inc, d) * q; a += inc; } }
        o->a = a; return;
    }
    const int w = (int)s->ratio; u32 b = o->b;
    if (w == W_PULSE) { const float t = (float)o->age * .37f + o->vib * .55f / rate, d = .5f + .36f * sn((u32)((t - (float)(int)t) * 4294967040.f)); const u32 k = (u32)(d * 4294967040.f); for (int j = 0; j < m; j++) { x[j] = pulse_w(a, inc, k); a += inc; } }
    else if (w == W_SAW) for (int j = 0; j < m; j++) { x[j] = saw(a, inc); a += inc; }
    else if (w == W_TRI) for (int j = 0; j < m; j++) { x[j] = tri_(a); a += inc; }
    else if (w == W_RING) { const u32 i2 = (u32)((float)inc * s->idec); for (int j = 0; j < m; j++) { x[j] = b >> 31 ? -tri_(a) : tri_(a); a += inc; b += i2; } }
    else {                                                   /* sync: the one heard is higher, and sweeps down to its place as the filter's envelope falls */
        float k = s->idec + o->open * 1.4f + tone * .012f; if (k < 1.f) k = 1.f; if (k * (float)inc > 1.5e9f) k = 1.5e9f / (float)inc; const u32 i2 = (u32)((float)inc * k);
        for (int j = 0; j < m; j++) { x[j] = saw(b, i2); a += inc; if (a < inc) b = (u32)((float)a * k); else b += i2; }
    }
    o->a = a; o->b = b;
}

/* ---- their drums: a wave that falls, and the shift register's noise, loudness in steps ---- */
typedef struct { u8 on, n, wave, metal; u32 a, c, ic, reg; float amp, da, base, bend, db, noise, dn; } cdrum_t;      /* wave: 0 the stairs, 1 a pulse; c, ic: the noise's clock */
static cdrum_t cd_[8]; static int cd_at;
typedef struct { u8 n, wave, metal; float amp, da, base, bend, db, noise, dn, clk; } chit_t;
static const chit_t CHIT[2][15] = {      /* a level, how long, where it ends, how far above that it begins, how fast it falls; the noise's level, how long, how many steps a second */
 {{36, 0, 0, .95f, .09f, 46.f, 190.f, .022f, .22f, .010f, 9000.f}, {38, 0, 0, .40f, .030f, 170.f, 120.f, .012f, .52f, .060f, 14000.f}, {42, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .24f, .016f, 56000.f}, {46, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .24f, .085f, 56000.f}, {39, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .48f, .055f, 7000.f},
  {37, 0, 1, 0.f, .01f, 0.f, 0.f, .01f, .40f, .018f, 28000.f}, {45, 0, 0, .75f, .10f, 92.f, 130.f, .050f, .05f, .010f, 9000.f}, {49, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .34f, .42f, 28000.f}, {76, 0, 1, 0.f, .01f, 0.f, 0.f, .01f, .34f, .022f, 56000.f}, {75, 0, 1, 0.f, .01f, 0.f, 0.f, .01f, .30f, .014f, 112000.f},
  {70, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .22f, .026f, 28000.f}, {54, 0, 1, 0.f, .01f, 0.f, 0.f, .01f, .20f, .060f, 224000.f}, {56, 0, 1, 0.f, .01f, 0.f, 0.f, .01f, .26f, .070f, 74000.f}, {63, 0, 0, .55f, .070f, 170.f, 110.f, .02f, 0.f, .01f, 9000.f}, {60, 0, 0, .50f, .050f, 300.f, 160.f, .02f, 0.f, .01f, 9000.f}},
 {{36, 1, 0, .62f, .12f, 48.f, 330.f, .016f, .30f, .005f, 20000.f}, {38, 1, 0, .36f, .050f, 150.f, 260.f, .020f, .46f, .110f, 30000.f}, {42, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .26f, .024f, 110000.f}, {46, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .24f, .140f, 110000.f}, {39, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .46f, .085f, 16000.f},
  {37, 1, 0, .34f, .016f, 720.f, 500.f, .006f, .14f, .006f, 30000.f}, {45, 1, 0, .46f, .14f, 88.f, 210.f, .060f, .08f, .012f, 20000.f}, {49, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .32f, .50f, 60000.f}, {76, 0, 0, .40f, .030f, 620.f, 200.f, .01f, 0.f, .01f, 20000.f}, {75, 1, 0, .20f, .020f, 1900.f, 0.f, .01f, 0.f, .01f, 20000.f},
  {70, 0, 0, 0.f, .01f, 0.f, 0.f, .01f, .24f, .036f, 90000.f}, {54, 1, 0, .05f, .050f, 5200.f, 0.f, .01f, .20f, .070f, 110000.f}, {56, 1, 0, .20f, .080f, 810.f, 0.f, .01f, 0.f, .01f, 20000.f}, {63, 0, 0, .50f, .090f, 180.f, 140.f, .03f, .04f, .006f, 20000.f}, {60, 0, 0, .46f, .060f, 320.f, 180.f, .03f, .04f, .006f, 20000.f}}};
static void chip_hit(int kit, int n, int vel)                /* TONE: how high; SHAPE: how long */
{
    const chit_t *h = &CHIT[kit == KIT_SID][2]; for (int i = 0; i < 15; i++) if (CHIT[kit == KIT_SID][i].n == n) h = &CHIT[kit == KIT_SID][i];
    const float a = (float)vel * (1.f / 127.f), up = two_to((float)g.tone[DRUMS] * .24f), l = two_to((float)g.shape[DRUMS] * .4f), t = (float)g.live[L_TOUCH] * .01f; static u32 hits; hits += 3u;
    if (n == 42) for (int i = 0; i < 8; i++) if (cd_[i].n == 46) cd_[i].dn = fall(.004f);      /* (the closed hat shuts the open one) */
    cdrum_t *o = &cd_[cd_at]; cd_at = (cd_at + 1) & 7; memset(o, 0, sizeof *o); o->on = 1; o->n = (u8)n; o->wave = h->wave; o->metal = h->metal; o->reg = 1u + (hits & 0x3FFFu);
    o->amp = h->amp * a; o->da = fall(h->da * l); o->base = h->base * up; o->bend = h->bend * up; o->db = fall(h->db); o->noise = h->noise * a * (1.f + dice_(hits) * t * .16f); o->dn = fall(h->dn * l);
    const float k = h->clk * up / rate; o->ic = k >= 7.9f ? 0x7E000000u : (u32)(k * 268435456.f);      /* (steps a sample, in sixteenths of the phase: eight at most) */
}
static ST_LOOP void chips_out(float *l, float *r, float *c, int m, float lev, float wet, float pit)
{
    for (int k = 0; k < 8; k++) if (cd_[k].on) {
        cdrum_t *o = &cd_[k]; const u32 ia = inc_of((o->base + o->bend) * pit); const float top = o->amp > .001f ? (float)(int)(o->amp * 15.f + .999f) * (1.f / 15.f) : 0.f, nz = o->noise > .002f ? (float)(int)(o->noise * 30.f + .999f) * (1.f / 30.f) : 0.f, w = o->n == 36 ? .01f : wet;
        float d = o->bend, was = o->amp, n = o->noise; const int tap = o->metal ? 6 : 1;
        for (int j = 0; j < m; j++) {
            float s = top > 0.f ? (o->wave ? pulse_w(o->a, ia, 0x80000000u) : stairs(o->a, ia)) * top : 0.f; o->a += ia;
            if (nz > 0.f) { o->c += o->ic; int q = (int)(o->c >> 28); o->c &= 0x0FFFFFFFu; float y = 0.f; const int all = q; while (q--) { o->reg = o->reg >> 1 | ((o->reg ^ o->reg >> tap) & 1u) << 14; y += o->reg & 1u ? 1.f : -1.f; } s += (all ? y / (float)all : o->reg & 1u ? 1.f : -1.f) * nz; }      /* (quicker than the samples: what lies between two of them is averaged) */
            s *= lev; l[j] += s; if (r) r[j] += s; c[j] += s * w; was *= o->da; n *= o->dn; d *= o->db;
        }
        o->amp = was; o->noise = n; o->bend = d; if (was < .001f && n < .002f) o->on = 0;
    }
}
