/* ANSWER, after Tessera's (itself after Zen-1's call and response; the idea only): play a phrase, pause, and a part answers it. Here the answers are written as Strofa grows a
 * phrase: the head kept, the tail turned away, and the last one comes home. think() writes them, from the screen's loop; the sound's interrupt only plays them. Part of strofa.c's unit. */
static void later(int p, int n, int vel, float secs, float in);
static cap_t call_[NOTES]; static int calln, call_p, call_done, ans_k; static u32 calls;
static phrase_t cq, ao;                                      /* the call on the grid; the answer playing, or the last one */
static ev_t said[NOTES]; static float said_t0; static volatile int saidn, said_i;
static int count_;                                           /* the count-in: beats' steps still to go, and one; 0 none (play.c) */
static float step_len(void) { return ext_ || count_ ? spb : spb * (steps_ & 1 ? 1.f + (float)g.swing * .01f : 1.f - (float)g.swing * .01f); }      /* this sixteenth, as the swing has it */
static float now_(void) { return run ? (float)steps_ - (float)(count_ ? count_ - 1 : 0) - left_ / step_len() : free_; }      /* in a count-in, before nought */
static int answerer(int p) { return p == DRUMS || !g.an_by ? p : g.an_by; }      /* the part that was played, or a chosen one; the drums answer for themselves */
static void hush(void) { ST_LOCK(); saidn = said_i = 0; ST_FREE(); calln = call_done = ans_k = 0; }
static int resting(int p) { return g.an_on && calln && (p == call_p || p == answerer(call_p)); }      /* what the song has for these two waits while you talk */
static void call_down(int n, int vel, float t)
{
    if (!g.an_on) return;
    if (call_done && ans_k < 2 && !said_i) { ST_LOCK(); saidn = 0; ST_FREE(); call_done = ans_k = 0; }      /* you hadn't finished: it goes on */
    else if (call_done) hush();
    if (calln && call_p != g.part) hush(); if (!calln) { call_p = g.part; calls++; }
    if (calln < NOTES) call_[calln++] = (cap_t){t, 1.f, (u8)n, (u8)lim(vel, 1, 127), 1};
}
static void call_up(int n, float t) { for (int i = calln - 1; i >= 0; i--) if (call_[i].open && call_[i].n == n) { call_[i].len = t - call_[i].t; call_[i].open = 0; break; } }
static void beat_back(int amount)                            /* the drums' answer: the same places, some moved, swapped, doubled or left out */
{
    ao = cq; const int all = cq.bars * 16; int k = 0; static phrase_t o; o.bars = cq.bars;
    for (int i = 0; i < cq.n && k < NOTES - 1; i++) {
        ev_t e = cq.e[i]; if (chance(amount)) switch (pick(5)) { case 0: e.at = (u8)((e.at + 2) % all); break; case 1: e.at = (u8)((e.at + all - 1) % all); break; case 2: e.n = e.n == 36 ? 38 : e.n == 38 ? 45 : e.n == 42 ? 46 : 36; break; case 3: o.e[k++] = e; e.at = (u8)((e.at + 1) % all); e.vel = (u8)(e.vel * 2 / 3); break; default: if (i) continue; }
        o.e[k++] = e;
    }
    o.n = (u8)k; sort(o.e, k); ao = o;
}
static void reply(void)                                      /* the next answer, into ao and said */
{
    const int p = answerer(call_p), loops = g.an_times > 8, si = sec_now(), vary = g.an_vary, last = !loops && g.an_times > 1 && ans_k == g.an_times - 1;
    const int amount = lim(vary * (60 + 25 * (loops ? ans_k & 3 : ans_k)) / 100, 0, 100); const u32 sd = calls * 131u + (u32)ans_k * 17u + 3u;
    if (p == DRUMS) { seed(sd, 3, cq.n); beat_back(amount); }
    else {
        if (cq.n < 2) { ao = cq; if (amount) { seed(sd, 5, 1); ao.e[0].n = (u8)note_of(deg_of(cq.e[0].n, 0) + (last ? 0 : pick(5) - 2)); } }
        else grow_unit(&cq, &ao, last && !loop_() ? U_ENDING : U_ANSWER, amount, sd);
        if (p != PADS) tight(&ao);
        if (amount && run && started(si)) for (int i = 0; i < ao.n; i++) {                /* what it changed agrees with the chord it will fall on */
            int same = 0; for (int j = 0; j < cq.n; j++) if (cq.e[j].at == ao.e[i].at && cq.e[j].n == ao.e[i].n) same = 1;
            if (same || ao.e[i].at % 4) continue; int at = ((int)(said_t0 + .5f) + ao.e[i].at - (int)begun) % (g.s[si].bars * 16); if (at < 0) at += g.s[si].bars * 16; ao.e[i].n = (u8)note_of(to_chord(deg_of(ao.e[i].n, 0), chord_at(si, at), i & 1));
        }
        int mid = 0; for (int i = 0; i < ao.n; i++) mid += ao.e[i].n; if (ao.n) mid /= ao.n; int by = 0;
        if (p != call_p) { const int lo = p == BASS ? 32 : p == COUNTER ? (mid >= 67 ? 52 : 70) : p == PADS ? 53 : 62; while (mid + by < lo) by += 12; while (mid + by >= lo + 12) by -= 12; }
        for (int i = 0; i < ao.n; i++) ao.e[i].n = (u8)lim(ao.e[i].n + by, 24, 100);
    }
    const int soft = loops ? 90 : lim(96 - 9 * ans_k, 45, 100); ans_k++;
    ST_LOCK(); for (int i = 0; i < ao.n; i++) { said[i] = ao.e[i]; said[i].vel = (u8)lim(ao.e[i].vel * soft / 100, 1, 127); off_to(&said[i], off_(&ao.e[i])); } said_i = 0; saidn = ao.n; ST_FREE();
}
static void think(void)                                      /* some thirty times a second */
{
    midi_keep(); if (!g.an_on) { if (calln) hush(); return; } if (!calln) return; const float now = now_();
    if (!call_done) {
        float end = 0.f; for (int i = 0; i < calln; i++) { if (call_[i].open) return; const float t = call_[i].t + (call_[i].len < 1.f ? 1.f : call_[i].len); if (t > end) end = t; }
        if (now - end < (float)(g.an_wait * 4 + (run ? 0 : 2)) - 1.f) return;
        const int dr = call_p == DRUMS; float t0 = call_[0].t; if (run) t0 = (float)((int)(t0 + .5f) / 16 * 16); int far = 0; memset(&cq, 0, sizeof cq);
        for (int i = 0; i < calln; i++) {
            int at = (int)(call_[i].t - t0 + .5f), n = dr ? as_drum(call_[i].n) : call_[i].n, dup = 0; if (at < 0) at = 0; if (at > 63) break; if (at > far) far = at;
            for (int k = 0; k < cq.n; k++) if (cq.e[k].at == at && (cq.e[k].n == n || (call_p != PADS && !dr))) { dup = 1; if (!dr) cq.e[k].n = (u8)n; }
            if (!dup) { cq.e[cq.n] = (ev_t)EV_((u8)at, (u8)(dr ? 1 : lim((int)(call_[i].len + .5f), 1, 16)), (u8)n, call_[i].vel); off_to(&cq.e[cq.n++], run ? (int)((call_[i].t - t0 - (float)at) * 16.f) : 0); }
        }
        cq.bars = (u8)(far < 16 ? 1 : far < 32 ? 2 : 4); sort(cq.e, cq.n); if (!dr && call_p != PADS) tight(&cq);
        for (int i = 0; i < cq.n; i++) if (cq.e[i].at + cq.e[i].len > cq.bars * 16) cq.e[i].len = (u8)(cq.bars * 16 - cq.e[i].at);
        if (!dr && !g.own_key && !any_mine(&g.s[0])) find_key(&cq);
        said_t0 = run ? t0 + (float)(cq.bars * 16) : now + .5f; if (run) while (said_t0 + (float)cq.e[0].at < now + .6f) said_t0 += 16.f;      /* where it would come round, or at the next bar that can be caught */
        call_done = 1; ans_k = 0; reply(); return;
    }
    if (said_i < saidn) return;
    if (g.an_times <= 8 && ans_k >= g.an_times) { const float over = said_t0 + (float)(ao.bars * 16); if (now >= over - .5f) calln = call_done = 0; return; }
    said_t0 += (float)(cq.bars * 16); while (said_t0 + (float)cq.e[0].at < now + .2f) said_t0 += 16.f; reply();
}
static ST_HOT void answers_out(void)                         /* from the interrupt: what is due */
{
    while (said_i < saidn) { const ev_t *e = &said[said_i]; const float t = said_t0 + (float)e->at; if (run ? !(t < (float)steps_) : t > free_) break; { const int o = off_(e); const float in = run && o > 0 ? (float)o * (float)g.live[L_FEEL] * spb * 6.25e-4f : 0.f; later(answerer(call_p), e->n, e->vel, (float)e->len * spb / rate * .9f, in); } said_i++; }
}
/* The answer kept: beside the call in its own part, or in the part that gave it, the call then kept too, so that they take turns */
static int keep_answer(void)
{
    if (!g.an_on || !ao.n || !cq.n) return 0; const int half = cq.bars * 16, p = call_p, q = answerer(p); static phrase_t a, b; a = cq; b = ao; int two = half * 2 <= 128; if (p == q && cq.n + ao.n > NOTES) two = 0;
    mark(); sec_t *s = &g.s[sec_now()];
    if (two) { for (int i = 0; i < b.n; i++) b.e[i].at = (u8)(b.e[i].at + half); a.bars = b.bars = (u8)(cq.bars * 2); if (p == q) { for (int i = 0; i < b.n; i++) a.e[a.n++] = b.e[i]; b = a; } }
    if (p != q) { s->p[p].ph = a; s->p[p].mine = s->p[p].on = 1; s->p[p].grid = 0; } s->p[q].ph = b; s->p[q].mine = s->p[q].on = 1; s->p[q].grid = 0; if (s->bars < b.bars) s->bars = b.bars;
    caps = 0; hush(); bake(); return b.n;
}
EXPORT(think_) void think_(void) { think(); }
EXPORT(keep_answer_) int keep_answer_(void) { return keep_answer(); }
