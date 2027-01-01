/* SPDX-License-Identifier: GPL-3.0-only
 * The travelling phrase, a web page's side: the messages of src/travel.c, and the talk with an FM-1 over Web MIDI. The same file in Strofa (web/) and Achuma (docs/phrase/): change it in both.
 * A phrase: { beat, len, root, scale (12 bits, a semitone each from the root), notes: [{ at, n, len, vel }] }. */
export const TP = [0xF0, 0x7D, 0x54, 0x50], TP_SAYS = { 0: "taken", 1: "not sound", 5: "busy", 6: "no room" };
export function tpParts(p, cmd = 2) {                          /* the messages for it, one or two */
  const l = [...p.notes].sort((a, b) => a.at - b.at || a.n - b.n).slice(0, 32), total = l.length > 16 ? 2 : 1, out = [];
  for (let i = 0; i < total; i++) { const q = l.slice(16 * i, 16 * i + 16); out.push(new Uint8Array([...TP, cmd, i, total, 1, p.beat ? 1 : 0, p.len, p.root, p.scale & 127, p.scale >> 7 & 31, q.length, ...q.flatMap((e) => [e.at, e.n, e.len, e.vel]), 0xF7])); }
  return out;
}
export function tpPart(m) {                                    /* one part from an FM-1 (11), or null if any of it isn't sound */
  const d = m.slice(5, -1), n = d[8]; if (!TP.every((x, i) => m[i] === x) || m[4] !== 0x11 || m[m.length - 1] !== 0xF7 || d.some((x) => x > 127)) return null;
  if (d.length < 9 || n > 16 || d.length !== 9 + 4 * n || d[1] < 1 || d[1] > 2 || d[0] >= d[1] || d[2] !== 1 || !d[4] || d[4] > 124 || d[5] > 11 || d[7] > 31) return null;
  const notes = []; for (let i = 0; i < n; i++) { const [at, k, len, vel] = d.slice(9 + 4 * i, 13 + 4 * i); if (at >= d[4] || !len || !vel) return null; notes.push({ at, n: k, len: Math.min(len, d[4] - at), vel }); }
  return { i: d[0], total: d[1], same: d.slice(2, 8).join(), beat: d[3] & 1, len: d[4], root: d[5], scale: d[6] | d[7] << 7, notes };
}
export function tpJoin(parts) {                                /* its parts, in order, as a phrase; null if they aren't of one */
  if (!parts.length || parts.some((q, i) => !q || q.i !== i || q.total !== parts.length || q.same !== parts[0].same)) return null;
  const { beat, len, root, scale } = parts[0], notes = parts.flatMap((q) => q.notes); return notes.length ? { beat, len, root, scale, notes } : null;
}
/* an FM-1 with one of these firmwares: its MIDI ports, by the name its USB gives */
export const tpFind = (access) => { for (const o of access.outputs.values()) { const f = /(achuma|strofa|reel)/i.exec(o.name || ""); if (!f) continue; for (const i of access.inputs.values()) if (new RegExp(f[1], "i").test(i.name || "")) return { out: o, in: i, name: f[1][0].toUpperCase() + f[1].slice(1).toLowerCase() }; } return null; };
export function tpTalk(link, wait = 1500) {                    /* get() the phrase, give(phrase) it. Each answers { ok, phrase } or { why } */
  const until = (send, ok) => new Promise((done) => {
    const on = (e) => { const m = [...e.data]; if (m.length < 6 || !TP.every((x, i) => m[i] === x) || !ok(m, end)) return; }, t = setTimeout(() => end({ why: "silent" }), wait);
    const end = (r) => { clearTimeout(t); link.in.removeEventListener("midimessage", on); done(r); };
    link.in.addEventListener("midimessage", on); if (link.in.open) link.in.open(); try { for (const s of send) link.out.send(s); } catch (_) { end({ why: "silent" }); }
  });
  return {
    get: () => { const parts = []; return until([[...TP, 1, 0xF7]], (m, end) => { if (m[4] === 0x10) return end({ why: "none" }); if (m[4] !== 0x11) return; const q = tpPart(m); if (!q) return end({ why: "not sound" }); parts.push(q); if (parts.length === q.total) { const phrase = tpJoin(parts); end(phrase ? { ok: 1, phrase } : { why: "not sound" }); } }); },
    /* a part at a time: the FM-1 holds one message, so the next waits for its answer */
    give: async (p) => { const l = tpParts(p); for (let i = 0; i < l.length; i++) { const r = await until([l[i]], (m, end) => { if (m[4] === 0x13) end(m[5] ? { why: TP_SAYS[m[5]] || "not sound" } : { ok: 1 }); else if (m[4] === 0x12 && m[5] === i && i + 1 < l.length) end({ next: 1 }); }); if (!r.next) return r; } return { why: "silent" }; },
  };
}
