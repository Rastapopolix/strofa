/* The song as a standard MIDI file: a second Strofa, unheard, plays it through from the top with every part sent by MIDI, and what it sends is written down. So the file has what PLAY
 * plays, its feel and its arranging too, and nothing here has to know how a song is worked out. songFile(module, song): the engine's WebAssembly.Module and a song's bytes (E.song(), E.song_size() of them).
 * Answers { bytes, seconds, notes }, or 0 if there is nothing to write. After a change here: node tests/midifile.mjs. */
export const PPQ = 480;
export function songFile(module, song) {
  const V = { BPM: 4, CHAIN: 19, HOW: 20, ITEM: 25, RUN: 27, PLAYS: 40, CHAN: 41 }, CH = [9, 0, 1, 2, 3], NAME = ["Drums", "Bass", "Pads", "Lead", "Counter"], HOW = ["", " intro", " outro", " beats", " groove", " ride", " break", " build", " drop", " out", " performed"];
  const e = new WebAssembly.Instance(module).exports, mem = () => new Uint8Array(e.memory.buffer), N = 32;
  e.init(44100); mem().set(song, e.song()); if (!e.loaded()) return 0;
  const bpm = e.get(V.BPM, 0), step = Math.round(44100 * 15 / bpm / N) * N; e.init(step * bpm / 15);      /* a sixteenth is a whole number of blocks, so each step falls where a block begins */
  for (let p = 0; p < 5; p++) { e.set(V.PLAYS, p, 2); e.set(V.CHAN, p, CH[p]); }
  e.mix(N); while (e.midi_take());
  const tracks = NAME.map(() => []), marks = [], put = (l, at, ...b) => l.push([at, b]), held = new Map(), text = (s) => [...s].map((c) => c.charCodeAt(0));
  let now = 0, item = -1, notes = 0, last = 0; e.go(1, 1, 0);
  for (let after = 0; after < 12 * step * bpm / 15; now += N) {      /* till it has ended and let go of everything (twelve seconds at most) */
    const it = e.get(V.ITEM, 0); e.mix(N); if (now % (64 * N) === 0) e.rounds(); const run = e.get(V.RUN, 0), at = Math.round(now / step * PPQ / 4);
    if (run && (item < 0 || e.get(V.ITEM, 0) !== it)) { item = e.get(V.ITEM, 0); const s = text("ABCD"[e.get(V.CHAIN, item)] + (HOW[e.get(V.HOW, item)] || "")); put(marks, at, 0xFF, 6, s.length, ...s); }
    for (let q; (q = e.midi_take() >>> 0);) {
      const st = q & 255, a = q >> 8 & 127, b = q >> 16 & 127, t = tracks[CH.indexOf(st & 15)], on = (st & 0xF0) === 0x90 && b; if (!t || (!on && (st & 0xF0) !== 0x80)) continue;
      const key = st & 15 | a << 4, from = held.get(key); last = at;
      if (on) { notes++; const m = [at, [st, a, b]]; t.push(m); held.set(key, m); }
      else { held.delete(key); if (from && from[0] === at) { t.splice(t.lastIndexOf(from), 1); notes--; } else put(t, at, st, a, b); }      /* (let go the moment it began, for another: never heard, so not written) */
    }
    if (!run) { if (!held.size) break; after += N; }
    if (now > 3600 * step * bpm / 15) break;
  }
  if (!notes) return 0;
  for (const h of held.keys()) put(tracks[CH.indexOf(h & 15)], last + 1, 0x80 | h & 15, h >> 4, 0);
  const vlq = (n) => { const r = [n & 127]; while (n >>= 7) r.unshift(n & 127 | 128); return r; }, u32 = (n) => [n >>> 24, n >> 16 & 255, n >> 8 & 255, n & 255];
  const chunk = (l) => { let was = 0; const o = []; for (const [at, b] of l) { for (const x of vlq(at - was)) o.push(x); for (const x of b) o.push(x); was = at; } o.push(0, 0xFF, 0x2F, 0); return [...text("MTrk"), ...u32(o.length), ...o]; };
  const us = Math.round(6e7 / bpm), full = tracks.map((t, p) => [t, p]).filter(([t]) => t.length);
  const out = [...text("MThd"), 0, 0, 0, 6, 0, 1, 0, 1 + full.length, PPQ >> 8, PPQ & 255], add = (l) => { for (const x of chunk(l)) out.push(x); };
  add([[0, [0xFF, 0x51, 3, us >> 16, us >> 8 & 255, us & 255]], [0, [0xFF, 0x58, 4, 4, 2, 24, 8]], ...marks]);
  for (const [t, p] of full) add([[0, [0xFF, 3, NAME[p].length, ...text(NAME[p])]], ...t]);
  return { bytes: new Uint8Array(out), seconds: last / PPQ * 60 / bpm, notes };
}
