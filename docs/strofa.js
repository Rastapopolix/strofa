// SPDX-License-Identifier: GPL-3.0-only
// The site's pictures: the firmware's own C (strofa.wasm, made by `make`), playing with the sound off. A press stops and starts one; still under reduced motion.
const COL = [[0,0,0],[255,208,32],[136,192,255],[192,150,255],[96,255,128],[255,88,176],[240,240,240],[0,0,0]];
const TUNE = [[0,2,62],[2,2,65],[4,4,67],[8,2,65],[10,2,62],[12,4,60],[16,6,62],[22,2,69],[24,4,67],[28,4,65]];
const V = { CUR: 2, PART: 3, BPM: 4 }, still = matchMedia("(prefers-reduced-motion: reduce)"), base = new URL(".", import.meta.url);
const paint = (c, px) => { c.width = c.height = 120; const x = c.getContext("2d"), im = x.createImageData(120, 120); px.forEach((v, i) => { const k = COL[v & 7], f = v & 8 ? .42 : v & 16 ? .78 : 1; im.data.set([k[0] * f, k[1] * f, k[2] * f, 255], 4 * i); }); x.putImageData(im, 0, 0); };
/* the install: beats, groove, ride, break, build, drop, drop, out, as the firmware's foot draws them */
function way(c) {
  const H = (x) => { const b = Math.floor(x / 14), a = x % 14; return [22, 38, 50, 20, 12 + a * 4, 74, 74, 30 - a][b] ?? 0; };
  c.redraw = () => { const p = c.prog, px = new Uint8Array(14400), at = p ? p.at * 112 : 0; for (let x = 0; x < 112; x++) { const h = H(x), on = x < at, k = Math.floor(x / 14); if (x % 14 === 13) continue; for (let y = 0; y < h; y++) px[(96 - y) * 120 + x + 4] = on ? (k === 5 || k === 6 ? 1 : 3) | (p.failed ? 8 : 0) : y === h - 1 || y === 0 || x % 14 === 0 || x % 14 === 12 ? 14 : 0; } paint(c, px); };
  c.redraw();
}
function live(c, mod) {
  const e = new WebAssembly.Instance(mod).exports, kind = c.dataset.do; e.init(22050); e.fresh(); e.set(V.PART, 0, 3); TUNE.forEach((n, i) => e.sample(+!i, n[0], n[1], n[2])); e.add();
  const draw = () => paint(c, new Uint8Array(e.memory.buffer, e.draw(), 14400)), run = (s) => { for (let n = s * 22050; n > 0; n -= 1024) e.mix(1024); };
  if (kind === "grown") { e.grow(); e.grow(); } if (kind === "song") e.shape(1); if (kind === "club") { e.shape(4); e.set(V.BPM, 0, 124); }
  const start = () => kind === "club" ? e.go(1, 1, 3) : kind === "song" ? e.go(1, 1, 2) : e.go(1, 0, 0);
  start(); run(kind === "club" ? 19 : 1.2); draw();
  let on = !still.matches, seen = false, was = 0;
  new IntersectionObserver((r) => { seen = r[0].isIntersecting; }).observe(c); c.addEventListener("click", () => { on = !on; });
  const tick = (t) => { requestAnimationFrame(tick); const dt = Math.min((t - was) / 1000, .1); if (!on || !seen || dt < .045) { if (!on || !seen) was = t; return; } was = t; run(dt); if (e.ended_()) start(); draw(); }; requestAnimationFrame(tick);
}
for (const c of document.querySelectorAll('canvas[data-do="install"]')) way(c);
const live_ = document.querySelectorAll('canvas[data-do]:not([data-do="install"])');
if (live_.length) { const r = await fetch(new URL("strofa.wasm", base)), mod = await WebAssembly.compile(await r.arrayBuffer()); live_.forEach((c) => live(c, mod)); }
