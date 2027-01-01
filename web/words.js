/* SPDX-License-Identifier: GPL-3.0-only
 * RHYTHM FROM WORDS: a line of text as a phrase. Its syllables are the notes, its stresses the accents; a comma or a full stop is a rest. English spelling only hints at either, so what is guessed here
 * is shown and corrected by hand (page.html). Nothing here leaves the page. After a change: node tests/words.mjs.
 *   sayLine(text, fixed) -> [{ word, syl: ["lit", "tle"], stress: [1, 0], rest: 0 | 1 (a comma) | 2 (a full stop) }]     fixed: a Map of what was corrected, by the word in small letters
 *   setLine(words) -> { len, notes: [{ at, len, vel }], cut }     cut: how many syllables had no room */
const WEAK = new Set("a an the and but or nor of to in on at by for from with as is am are was were be been do does did has have had can could will would shall should may might must i me my we us our you your he him his she her it its they them their this that than then so if not no who what when where which there here into onto up".split(" "));
const STRONG = new Set("no not up here there this that who what when where".split(" "));      /* among the weak, but said strongly at the end of a phrase */
const LATE = /^(a(?!pple|fter|ny|ble|ction|nger|nimal|ngel|rt|nd|ir|ge|cid|lways|utumn|ncient|nswer|sk|pril|ugust)|de(?!ep|er|sk|ar|ad|vil|sert|w)|re(?!d|al|ad|st|ady|ason|cord|gular|ef|scue|bel)|for(?=g|b)|to(?=day|night|gether|ward|morrow)|un|in(?=side|to|deed|stead)|ex(?!it|tra|pert)|per(?=haps|form|mit)|sur(?=prise|round|vive)|with(?=in|out)|en(?=joy|ough|tire)|pre(?=fer|tend|pare)|com(?=pare|plete|pute)|con(?=trol|tain|nect)|pro(?=vide|tect|duce)|main(?=tain)|be(?=come|gin|gan|hind|fore|low|side|tween|yond|neath|cause|lieve|long))/;
const KNOWN = { every: "eve-ry", evening: "eve-ning", people: "peo-ple", little: "lit-tle", over: "o-ver", only: "on-ly", hour: "hour", fire: "fire", our: "our", quiet: "qui-et", poem: "po-em", being: "be-ing", lion: "li-on", create: "cre-ate", idea: "i-de-a", area: "ar-e-a", radio: "ra-di-o", piano: "pi-an-o", science: "sci-ence", something: "some-thing", sometimes: "some-times", someone: "some-one", somewhere: "some-where", everyone: "eve-ry-one", everything: "eve-ry-thing", everywhere: "eve-ry-where", forever: "for-ev-er", never: "nev-er", ever: "ev-er", river: "riv-er", theo: "The-o", beautiful: "beau-ti-ful", business: "busi-ness", different: "diffe-rent", ocean: "o-cean", heaven: "heav-en", away: "a-way", again: "a-gain", alone: "a-lone", along: "a-long", lonely: "lone-ly", homeward: "home-ward", moonlight: "moon-light", firefly: "fire-fly", cactus: "cac-tus", synthesizer: "syn-the-si-zer" };
const BEATS = { idea: 1, piano: 1, create: 1, tomorrow: 1, together: 1, remember: 1, december: 1, november: 1, september: 1, october: 1, banana: 1, guitar: 1, hotel: 1, machine: 1, july: 1, police: 1, hello: 1, understand: 2, afternoon: 2, goodbye: 1, forever: 1, upon: 1, about: 1, around: 1, myself: 1, yourself: 1, himself: 1, herself: 1, itself: 1, ourselves: 1, themselves: 1 };      /* which syllable is the strong one, where the rules below miss it */
const NUM = "zero one two three four five six seven eight nine ten eleven twelve".split(" ");
const VOW = "aeiouy", vowel = (w, i) => VOW.includes(w[i]) && !(w[i] === "y" && i === 0) && !(w[i] === "u" && w[i - 1] === "q");

export function split(raw) {                                   /* a word's syllables, its own letters kept */
  const w = raw.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase(), bare = w.replace(/[^\p{L}\d]/gu, "");
  if (KNOWN[bare] && KNOWN[bare].replace(/-/g, "").length === raw.length) { let at = 0; return KNOWN[bare].split("-").map((s) => raw.slice(at, at += s.length)); }
  if (/^(did|could|would|should|was|is|has|had|does|must)n['’]t$/i.test(raw)) return [raw.slice(0, -3), raw.slice(-3)]; if (/[\u3040-\u30ff\u3400-\u9fff\uac00-\ud7af]/.test(raw)) return [...raw];
  if (w.length !== raw.length || !/^[a-z']+$/.test(w)) { const g = [...raw.matchAll(/[^aeiouyà-æè-ïò-öù-ýÿаеёиоуыэюяαεηιουω]*[aeiouyà-æè-ïò-öù-ýÿаеёиоуыэюяαεηιουω]+(?:[^aeiouyà-æè-ïò-öù-ýÿаеёиоуыэюяαεηιουω]+$)?/gi)].map((m) => m[0]); return g.join("") === raw && g.length ? g : [raw]; }
  const at = []; for (let i = 0; i < w.length; i++) if (vowel(w, i)) { const from = i; while (i + 1 < w.length && vowel(w, i + 1)) i++; at.push([from, i]); }
  /* two vowels that are two sounds: li-on, cre-ate, flu-id, play-ing */
  for (let k = 0; k < at.length; k++) { const [a, z] = at[k], g = w.slice(a, z + 1), next = w.slice(z + 1); let cut = 0; if (/^(ia|io|iu)$/.test(g) && !/[tcsgx]/.test(w[a - 1] || "") && !(g === "io" && /^n/.test(next) && /[ln]/.test(w[a - 1] || "") && a > 2)) cut = 1; else if (/^(eo|ua|uo|ui)$/.test(g) && /^(eo)$/.test(g) && k && w[a - 1] !== "g") cut = 1; else if (/^[aeou]?[yiu]i$/.test(g) && /^ng/.test(next)) cut = g.length - 1; else if (/^(ei|oi|ai|ui|ii)$/.test(g) && next === "ng") cut = 1; else if (/^[aeo][yw]?e$/.test(g) && g[1] === "y") cut = 2; if (cut) at.splice(k, 1, [a, a + cut - 1], [a + cut, z]), k++; }
  /* an e that is not said: at the end (but -le after a consonant), in -ed but after t and d, in -es but after s, z, ch, sh, x, g, c */
  if (at.length > 1) { const [a, z] = at[at.length - 1], tail = w.slice(a), before = w[a - 1] || "", b2 = w[a - 2] || ""; if (a === z && ((tail === "e" && !(before === "l" && b2 && !VOW.includes(b2) && b2 !== "l")) || (tail === "ed" && !/[td]/.test(before)) || (tail === "es" && !/[szxgc]/.test(before) && !/[cs]h$/.test(w.slice(0, a)) && !(before === "l" && !VOW.includes(b2))))) at.pop(); }
  if (at.length > 1 && /[^aeiouy]e(ly|ment|ful|less|ness)$/.test(w)) { const k = at.findIndex(([a, z]) => a === z && w[a] === "e" && /^e(ly|ment|ful|less|ness)$/.test(w.slice(a))); if (k > 0) at.splice(k, 1); }
  if (at.length < 2) return [raw];
  const PAIR = /^(ch|sh|th|ph|wh|gh|ck|qu|bl|br|cl|cr|dr|fl|fr|gl|gr|pl|pr|sc|sk|sl|sm|sn|sp|st|sw|tr|tw|str|spr|scr|thr)$/, out = []; let from = 0;
  for (let k = 0; k + 1 < at.length; k++) {                    /* one consonant goes on to the next; of two the first stays, unless they are said together */
    const a = at[k][1] + 1, z = at[k + 1][0], mid = w.slice(a, z).replace(/'/g, ""); let cut = a;
    if (/e/.test(mid)) { cut = a + mid.indexOf("e") + 1; } else if (mid.length === 2) cut = PAIR.test(mid) && mid !== "ck" && !(/^s[tkp]$/.test(mid)) ? a : a + 1; else if (mid.length > 2) cut = PAIR.test(mid) ? a : PAIR.test(mid.slice(1)) ? a + 1 : a + (PAIR.test(mid.slice(0, 2)) ? 2 : 1); if (mid === "ck") cut = a + 2; if (mid === "ng" && /^(ing|er)/.test(w.slice(z))) cut = a + 2;
    if (cut <= from) cut = a; out.push(raw.slice(from, cut)); from = cut;
  }
  out.push(raw.slice(from)); return out;
}
export function stresses(word, n) {
  const w = word.toLowerCase().replace(/[^a-z]/g, ""), s = Array(n).fill(0); if (n === 1) { s[0] = WEAK.has(w) ? 0 : 1; return s; }
  let k = 0; if (w in BEATS) k = BEATS[w]; else if (/(tion|sion|cian|ic|ical|ity|ial|ious|ian|graphy|logy|cious|tious)s?$/.test(w)) k = n - (/(ical|ity|graphy|logy)s?$/.test(w) ? 3 : 2); else if (/(ee|eer|ese|ette|oon|ique)$/.test(w) && n < 4) k = n - 1; else if (LATE.test(w)) k = 1; else if (n > 3) k = n - 3;
  k = Math.max(0, Math.min(n - 1, k)); s[k] = 1; if (n > 3 && k > 1) s[k - 2] = 1; return s;
}
export function sayLine(text, fixed = new Map()) {
  const out = []; for (const m of text.matchAll(/([\p{L}\p{M}\d]+(?:['’][\p{L}\p{M}]+)*)|([,;:]|[-–—]{1,3}(?=\s)|\n)|([.!?…]+)/gu)) {
    if (!m[1]) { if (out.length) out[out.length - 1].rest = Math.max(out[out.length - 1].rest, m[3] ? 2 : 1); continue; }
    const ws = /^\d+$/.test(m[1]) ? (+m[1] <= 12 ? [NUM[+m[1]]] : [...m[1]].map((d) => NUM[+d])) : [m[1]];
    for (const word of ws) { const f = fixed.get(word.toLowerCase()), syl = f?.syl && f.syl.join("").length === word.length ? f.syl.reduce((l, s) => [...l, word.slice(l.join("").length, l.join("").length + s.length)], []) : split(word), stress = f?.stress?.length === syl.length ? [...f.stress] : stresses(word, syl.length); out.push({ word, syl, stress, rest: 0, own: !!f }); }
  }
  /* a phrase has a strong syllable somewhere, and near its end if a word there can be one */
  let a = 0; out.forEach((w, i) => { if (w.rest || i === out.length - 1) { const l = out.slice(a, i + 1); a = i + 1; if (!w.own && w.syl.length === 1 && STRONG.has(w.word.toLowerCase())) w.stress[0] = 1; if (!l.some((q) => q.stress.includes(1)) && !l.some((q) => q.own)) w.stress[w.syl.length - 1] = 1; } });
  return out;
}
export function setLine(words) {                               /* strong ones on the beat, the others between them, in eighths; past four bars, in sixteenths */
  const l = words.flatMap((w) => w.syl.map((_, i) => ({ on: w.stress[i], rest: i === w.syl.length - 1 ? w.rest : 0 }))); if (!l.length) return { len: 0, notes: [], cut: 0 };
  const lay = (u) => {
    const at = []; let beat = 0, i = 0, first = true, gap = 0;
    while (i < l.length) {                                     /* a foot: what leads into a strong one, only at the start of a phrase; then the strong one and what follows it */
      let up = 0; if (first) while (i + up < l.length && !l[i + up].on && !(up && l[i + up - 1].rest)) up++; if (first && i + up < l.length && !(up && l[i + up - 1].rest)) { const need = gap + up * u; beat = Math.ceil((beat + need) / (gap > 4 ? 8 : 4)) * (gap > 4 ? 8 : 4); if (!at.length && !up) beat = 0; for (let k = 0; k < up; k++) at.push(beat - (up - k) * u); i += up; }
      else if (first) { beat = Math.ceil((beat + gap) / 4) * 4; for (let k = 0; k < up; k++) at.push(beat + k * u); i += up; beat += up * u; first = true; gap = l[i - 1].rest > 1 ? 8 : 4; continue; }
      let n = 1; while (i + n < l.length && !l[i + n].on && !l[i + n - 1].rest) n++; const ends = l[i + n - 1].rest, span = Math.max(4, Math.ceil(n * u / 4) * 4), late = span - (n - 1) * u;      /* the strong one has what is left over */
      for (let k = 0; k < n; k++) at.push(k ? beat + late + (k - 1) * u : beat); i += n; if (ends) { beat = at[at.length - 1] + u; gap = ends > 1 ? 8 : 4; first = true; } else { beat += span; first = false; gap = 0; }
    }
    return at;
  };
  let u = 2, at = lay(2); if (at[at.length - 1] >= 64) { u = 1; at = lay(1); }
  const end = Math.max(16, Math.ceil((at[at.length - 1] + 1) / 16) * 16), most = Math.min(124, end), notes = [];
  at.forEach((t, i) => { if (t >= most || notes.length === 32) return; const to = i + 1 < at.length ? at[i + 1] : end; notes.push({ at: t, len: Math.max(1, Math.min(to - t, l[i].rest || i + 1 === at.length ? 2 * u : 8, most - t)), vel: l[i].on ? 112 : 70 }); });
  return { len: most, notes, cut: l.length - notes.length };
}
