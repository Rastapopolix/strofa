// SPDX-License-Identifier: GPL-3.0-only
// The site's pictures: the firmware's own C (strofa.wasm, made by `make`), playing with the sound off. A press stops and starts one; still under reduced motion.
/* red, green and blue of each byte of a screen, as the firmware's own colours() (src/look.c) gives them, by night or as the page is, by day. The pine, drawn here, has the
 * lilac and the white of the same two; by day it stands on the page itself */
const day = () => document.documentElement.classList.contains("day"), PINES = [[[0,0,0],[192,150,255],[240,240,240],.42], [[236,228,208],[100,40,130],[34,34,34],.5]];
const pines = () => { const [bg, ink, top, dim] = PINES[+day()], c = new Uint8Array(96); for (let v = 0; v < 32; v++) { const k = v & 7 ? (v & 7) === 6 ? top : ink : bg, f = v & 8 ? dim : 1; for (let j = 0; j < 3; j++) c[3 * v + j] = k[j] * f + bg[j] * (1 - f); } return c; };
const TUNE = [[0,2,62],[2,2,65],[4,4,67],[8,2,65],[10,2,62],[12,4,60],[16,6,62],[22,2,69],[24,4,67],[28,4,65]];
const V = { CUR: 2, PART: 3, BPM: 4, AT: 26, HEAR: 64 }, still = matchMedia("(prefers-reduced-motion: reduce)"), base = new URL(".", import.meta.url);
const paint = (c, px, C) => { c.width = c.height = 120; const x = c.getContext("2d"), im = x.createImageData(120, 120); px.forEach((v, i) => { const k = 3 * (v & 31); im.data.set([C[k], C[k + 1], C[k + 2], 255], 4 * i); }); x.putImageData(im, 0, 0); };
/* the install: the logo's pine, on its 14 x 14 cells. It grows from its foot, up the trunk and out along the branches, as the power-on's does: once when the page opens, and
 * then as far as the install has got, the rest an outline. Cut off, it stops there, faint. Whole, it stands in a light wind. */
const PINE = [".....#####....", "...#########..", "......##......", ".#####.##.....", "#########.....", "....#######.##", ".....##.######", ".....###......", "......##......", ".......##.....", ".......##.....", "......##......", "......##......", "....######...."];
function way(c) {
  const N = 112, on = new Uint8Array(N * N), far = new Float32Array(N * N).fill(-1); for (let i = 0; i < N * N; i++) on[i] = PINE[i / N >> 3][i % N >> 3] === "#" ? 1 : 0;
  let q = [], top = 1; for (let x = 32; x < 80; x++) { const i = (N - 1) * N + x; if (on[i]) { far[i] = Math.abs(x - 55.5) * .3; q.push(i); } }
  /* how far each dot is from the foot, going only through the tree: across and up count 1, aslant 1.41 */
  while (q.length) { const w = []; for (const i of q) for (let dy = -1; dy < 2; dy++) for (let dx = -1; dx < 2; dx++) { const x = i % N + dx, y = (i / N | 0) + dy, k = y * N + x; if (x < 0 || y < 0 || x >= N || y >= N || !on[k]) continue; const d = far[i] + Math.hypot(dx, dy); if (far[k] < 0 || d < far[k] - 1e-3) { far[k] = d; w.push(k); } } q = w; }
  for (const d of far) top = Math.max(top, d);
  const edge = (i) => { const x = i % N, y = i / N | 0; return !x || !y || x === N - 1 || y === N - 1 || !on[i - 1] || !on[i + 1] || !on[i - N] || !on[i + N]; };
  const draw = (at, failed, wind) => {
    const px = new Uint8Array(14400), to = at * (top + 1);
    for (let i = 0; i < N * N; i++) if (on[i]) { const y = i / N | 0, x = i % N + 4 + Math.round(wind * ((13 - (y >> 3)) / 13) ** 2), lit = far[i] < to; if (x < 0 || x > 119) continue; if (lit) px[(y + 4) * 120 + x] = failed ? 11 : at < 1 && far[i] > to - 3 ? 6 : 3; else if (edge(i)) px[(y + 4) * 120 + x] = 11; }
    paint(c, px, pines());
  };
  let t0 = -1, seen = -1, shown = 0, was = 0;                /* seen: how far the install had got; shown: how far the tree has */
  const step = (t) => {
    if (t0 < 0) t0 = t; const p = c.prog, dt = Math.min((t - was) / 1000, .1); was = t; if (p && seen < 0 && p.at < 1) shown = 0; seen = p ? p.at : -1;
    const s = (t - t0) / 1000, want = p ? p.at : still.matches ? 1 : Math.min(1, s / 1.8); shown = still.matches || p?.failed ? want : p ? shown + Math.max(0, want - shown) * Math.min(1, dt * 8) : Math.max(shown, want); if (want - shown < .002) shown = want;
    draw(shown, !!p?.failed, shown < 1 || still.matches ? 0 : 1.6 * Math.sin(s * .9) + Math.sin(s * 2.3) * .7);
  };
  const tick = (t) => { if (!document.hidden && t - was > 40) step(t); requestAnimationFrame(tick); }; c.redraw = () => { if (still.matches) step(performance.now()); }; addEventListener("themechange", () => step(performance.now()));
  step(performance.now()); requestAnimationFrame(tick);
}
/* the manual's: a page of the FM-1's, by the buttons that open it (data-press; SETUP: into MIDI SETUP from the settings, NEXT: SELECT, one on), on a part (data-part). Drawn once, and again by day or night */
const BUTTON = { FX: 0, SEL: 1, ENV: 2, LFO: 3, EDIT: 4, GLO: 5, HOME: 6, SAVE: 7, ARP: 8, SEQ: 9 };
function shown(c, mod) {
  const e = new WebAssembly.Instance(mod).exports, tap = (b) => { e.btn(b, 1); e.btn(b, 0); e.panel(.05); };
  e.init(22050); e.fresh(); e.set(V.PART, 0, 3); TUNE.forEach((n, i) => e.sample(+!i, n[0], n[1], n[2])); e.add(); e.boot_at(9999); e.grow(); e.grow(); e.shape(1); e.set(V.CUR, 0, 0); e.panel(3);
  for (let p = 3, to = +c.dataset.part; p !== to; p += Math.sign(to - p)) e.enc(1, Math.sign(to - p));
  for (const b of c.dataset.press.split(" ").filter(Boolean)) { if (b === "HOLD") { e.btn(BUTTON.HOME, 1); for (let i = 0; i < 30; i++) e.panel(.05); e.btn(BUTTON.HOME, 0); } else if (b === "SETUP") { for (let i = 0; i < 12; i++) e.enc(3, -1); e.enc(4, 1); e.panel(.05); } else if (b === "NEXT") { e.enc(0, 1); e.panel(.05); } else if (b.startsWith("SAVE+")) { e.btn(BUTTON.SAVE, 1); tap(BUTTON[b.slice(5)]); e.btn(BUTTON.SAVE, 0); } else tap(BUTTON[b]); }
  e.panel(3);
  const draw = () => { e.set_day(+day()); const p = e.panel(.05); paint(c, new Uint8Array(e.memory.buffer, p, 14400), new Uint8Array(e.memory.buffer, e.colours(), 96)); };
  draw(); addEventListener("themechange", draw);
}
function live(c, mod) {
  const e = new WebAssembly.Instance(mod).exports, kind = c.dataset.do; e.init(22050); e.fresh(); e.set(V.PART, 0, 3); TUNE.forEach((n, i) => e.sample(+!i, n[0], n[1], n[2])); e.add();
  /* the pages on the FM-1's own buttons and knobs: a bar's versions; two parts locked, and all five going through theirs; a chord chosen by hand */
  const BTN = { SEL: 1, GLO: 5, SAVE: 7, ARP: 8 }, page = kind === "listen" || kind === "perform" || kind === "bar" || kind === "lock" || kind === "chord", press = (b) => { e.btn(b, 1); e.btn(b, 0); }, part = (n) => { for (; n; n -= Math.sign(n)) e.enc(1, Math.sign(n)); };
  let turns = 0, turn = () => { turns++; if (kind === "bar") e.enc(3, turns % 6 < 3 ? 1 : -1); if (kind === "lock") e.enc(3, turns % 8 < 4 ? 1 : -1); if (kind === "chord") e.enc(6, turns % 6 < 3 ? 1 : -1); };
  /* PERFORM: a build and its drop, a part out and back, one alone, a loop. Each is a key, and how long it is down */
  const KEYS = [[26, 3], [0, 0], [0, 0], [3, 2], [21, 1], [4, 0], [4, 0]]; let down = -1; if (kind === "perform") turn = () => { if (down >= 0) { e.key_(down, 0); down = -1; } const [k, held] = KEYS[turns++ % KEYS.length]; e.key_(k, 1); if (held) down = k; else e.key_(k, 0); };
  /* LISTEN: a phrase played over it, one bar in three, and the song goes with it at the next bar */
  const OVER = [[62, 65, 69], [60, 64, 67], [65, 69, 72], [64, 67, 71]]; let nth = 0, held = 0; const listen = () => { const a = e.get(V.AT, 0), b = a >> 4, i = (a & 15) >> 2; const n = b % 3 === 1 && i < 3 ? OVER[(b + nth) % 4][i] : 0; if (n !== held) { if (held) e.up(held); if (n) e.down(n, 70); held = n; if (a < 4) nth++; } };
  if (kind === "listen") turn = () => {};
  if (page) {
    e.boot_at(9999); e.grow(); e.grow(); e.panel(3); if (kind === "perform") press(BTN.GLO); else if (kind === "listen") { for (let i = 0; i < 5; i++) press(BTN.ARP); e.set(V.HEAR, 0, 2); } else if (kind === "chord") { for (let i = 0; i < 3; i++) press(BTN.SEL); e.enc(5, 1); e.enc(6, 2); }
    else { press(BTN.ARP); e.btn(BTN.SAVE, 1); for (let i = 0; i < 3; i++) e.enc(0, 1); e.btn(BTN.SAVE, 0); part(-2); if (kind === "lock") { e.enc(6, 1); part(1); e.enc(6, 1); part(3); } } e.panel(3);
  }
  const draw = () => { e.set_day(+day()); const p = page ? e.panel(.05) : e.draw(); paint(c, new Uint8Array(e.memory.buffer, p, 14400), new Uint8Array(e.memory.buffer, e.colours(), 96)); }, run = (s) => { for (let n = s * 22050; n > 0; n -= 1024) e.mix(1024); };
  if (kind === "grown") { e.grow(); e.grow(); } if (kind === "song") e.shape(1); if (kind === "club") { e.shape(4); e.set(V.BPM, 0, 124); }
  const start = () => kind === "club" ? e.go(1, 1, 3) : kind === "song" ? e.go(1, 1, 2) : e.go(1, 0, 0);
  start(); run(kind === "club" ? 19 : 1.2); draw(); addEventListener("themechange", draw);
  let on = !still.matches, seen = false, was = 0, next = 0;
  new IntersectionObserver((r) => { seen = r[0].isIntersecting; }).observe(c); c.addEventListener("click", () => { on = !on; });
  const tick = (t) => { requestAnimationFrame(tick); const dt = Math.min((t - was) / 1000, .1); if (!on || !seen || dt < .045) { if (!on || !seen) was = t; return; } was = t; if (kind === "listen") listen(); run(dt); if (page && t > next) { if (next) turn(); next = t + 2600; } if (e.ended_()) start(); draw(); }; requestAnimationFrame(tick);
}
for (const c of document.querySelectorAll('canvas[data-do="install"]')) way(c);
const live_ = document.querySelectorAll('canvas[data-do]:not([data-do="install"])');
if (live_.length) { const r = await fetch(new URL("strofa.wasm", base)), mod = await WebAssembly.compile(await r.arrayBuffer()); live_.forEach((c) => (c.dataset.do === "page" ? shown : live)(c, mod)); }
