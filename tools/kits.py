#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""src/kit808.h and src/kit909.h: the circuits of Tessera's 808 and 909 kits (firmware/src/drum_808.c, x0x/), made ready for Strofa's one unit: its types, only what the kits use,
the tables they need. Give it a checkout of Tessera; the two files are kept here, so it is only needed to bring over a change there."""
import math, pathlib, re, subprocess, sys
R = pathlib.Path(__file__).resolve().parents[1]; T = pathlib.Path(sys.argv[1]); S = T / "firmware/src"
at = subprocess.run(["git", "-C", str(T), "log", "-1", "--format=%h"], capture_output=True, text=True).stdout.strip()
def types(s):
    for a, b in (("uint32_t", "u32"), ("uint16_t", "u16"), ("uint8_t", "u8"), ("int8_t", "i8"), ("uint64_t", "unsigned long long"), ("int64_t", "long long"), ("int32_t", "int"), ("int16_t", "short")): s = re.sub(rf"\b{a}\b", b, s)
    return s
def cut(s, a, b):                                            # from a up to b, both given as they begin; b stays
    i = s.index(a); return s[:i] + s[s.index(b, i):]
def sub(s, a, b, n=1): assert s.count(a) == n, (s.count(a), a); return s.replace(a, b)
def table(kind, name, v, per=16): return f"static const {kind} {name}[{len(v)}] ST_TABLE = {{\n" + "\n".join("    " + ", ".join(v[i:i + per]) + "," for i in range(0, len(v), per)) + "\n};\n"

# ---- the 808
s = (S / "drum_808.c").read_text(); gen = (T / "tools/gen_tables.py").read_text(); ns = {"math": math}
exec("import math\nFS = 44100\n" + gen[gen.index("DRF = ["):gen.index("]", gen.index("DRF = [")) + 1], ns)
def svf(fc, k):
    g = math.tan(math.pi * fc / 44100); q = k / 8192; a1 = 1 / (1 + g * (g + q)); return [round(a1 * 8192), round(g * a1 * 8192), round(g * g * a1 * 8192), k]
for name, fc, k, what in ns["DRF"]: s = sub(s, f"{{DRF_{name}_C}}", "{" + ", ".join(map(str, svf(fc, k))) + "}")
i = s.index("static const uint8_t DR_GM[47]"); s = s[:i] + s[s.index("#define DR8_OUT 6800"):]
s = sub(s, " __attribute__((section(\".pool\"),aligned(32)))", "")
s = re.sub(r"#if FS == 44100.*?\n(.*?)#else\n.*?#endif\n", r"\1", s, count=1, flags=re.S)
s = cut(s, "/* the 808's instrument for a note", "/* lane d struck"); s = cut(s, "/* the level of a hit at velocity vel", "static inline __attribute__((always_inline)) int32_t dr_tuned")
s = s[:s.index("static void dr8_run(dr8_t *d,const")]
s = s.replace('__attribute__((noinline, section(".dsp_text")))', "ST_LOOP").replace("__attribute__((always_inline))", "").replace("static inline  ", "IN_LINE ").replace("static inline ", "IN_LINE ")
s = types(s)
s = sub(s, "typedef struct { short a1, a2, a3, k; } drf_t;", "typedef struct { short a1, a2, a3, k; } drf_t;")
s = s.replace("(int)(ins * 0x9E3779B9u)", "(int)((ins * 0x9E3779B9u) & 0x0FFFFFFFu)")
top = f"""/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/kits.py from Tessera's firmware/src/drum_808.c (at {at}): change it there. */
enum {{ CTL = 32, CTL_LOG2 = 5, FS = 44100, P_E1 = 0, P_E2, P_E3, P_E4, P_E5, P_E6, P_N }};      /* the kit's knobs: TUNE, TONE, DECAY, SNAP, ACCENT, ROUND */
IN_LINE int clamp(int v, int a, int b) {{ return v < a ? a : v > b ? b : v; }}
IN_LINE u32 noise32(int *st) {{ u32 s = (u32)*st; s ^= s << 13; s ^= s >> 17; s ^= s << 5; *st = (int)s; return s; }}
static u32 pow2_q16(int d) {{ return (u32)(fm_exp2f((float)d * (1.0f / 192.0f)) * 65536.0f + 0.5f); }}
""" + table("short", "TANH_Q15", [str(int(32767 * math.tanh(i / 128))) for i in range(257)])
fm = (S / "x0x/fastmath.h").read_text()
def fn(name): i = fm.index(f"static inline float {name}("); return fm[i:fm.index("\n}", i) + 3] if "{\n" in fm[i:i + 120] or fm[i:fm.index("\n", i)].count("}") == 0 else fm[i:fm.index("\n", i) + 1]
math_ = "#define FM_PI 3.14159265358979f\n#define FM_TWO_PI 6.28318530717959f\n#define FM_LN2 0.693147180559945f\n#define FM_LOG2E 1.44269504088896f\ntypedef union { float f; uint32_t u; int32_t i; } fm_bits_t;\n" + "".join(fn(n) for n in ("fm_fabsf", "fm_clampf", "fm_floorf", "fm_exp2_nf", "fm_exp2f", "fm_expf", "fm_log2f", "fm_sin_pi", "fm_wrap_pi", "fm_sinf"))
s = top.replace("static u32 pow2_q16", types(math_).replace("static inline ", "IN_LINE ") + "static u32 pow2_q16") + s
(R / "src/kit808.h").write_text(s)

# ---- the 909
h, d, c = ((S / f"x0x/{n}").read_text() for n in ("drum909.h", "drum909_dsp.h", "drum909.c"))
d = d[d.index("#if defined(__GNUC__)"):]; d = cut(d, "#ifndef FS", "#define D9_SR"); d = sub(d, "X0X_TANH_SCALE", "64.0f"); d = sub(d, "(float)X0X_TANH_N", "512.0f"); d = d.replace("x0x_tanh_tab", "D9_TANH")
d = cut(d, "/* types 1..6, out of line", "D9_INLINE float d9_shape("); d = sub(d, "    if (s->type == 0)                       /* Diode: every voice's default */\n        return d9_tanh(s->k * x) * s->g;\n    return d9_shape_other(s, x, st);", "    (void)st; return d9_tanh(s->k * x) * s->g;      /* (Diode, every voice's own) */")
i = d.index("    switch (type) {"); d = d[:i] + "    s->g = 1.0f / d9_tanh(k);\n}\n\n" + d[d.index("D9_INLINE float d9_shape(", i):]
h = h[h.index("enum { D9_BD"):h.index("void drum909_init(")]; h = cut(h, "#define D9_MAX_PARAMS", "/* BD and SD: 9W9's")
h = sub(h, "    float pan_l[D9_NUM]", "@@    float pan_l[D9_NUM]"); h = h[:h.index("@@")] + h[h.index("    float accent, vel_depth;"):]
h = sub(h, "    float nz_buf[D9_NZ_BUF];      /* noise, linear; the block plus >= D9_NZ_HIST before it */\n    int32_t nz_pos;               /* where the next block's noise starts */\n    uint8_t pots[D9_NUM + 1][D9_MAX_PARAMS];\n", "")
c = c[c.index("#define D9_VCA_VT"):]; c = cut(c, "/* ===================================================================== */\n/* Parameters", "/* ===================================================================== */\n/* Rim and clap filter setup")
c = cut(c, "/* ===================================================================== */\n/* Apply one parameter", "/* ===================================================================== */\n/* Init")
c = sub(c, "    for (int v = 0; v < D9_NUM; ++v)\n        d->pan_l[v] = d->pan_r[v] = d->pan_lc[v] = d->pan_rc[v] = 1.0f;   /* centre */\n", ""); c = c.replace("    d->nz_pos = D9_NZ_HIST;\n", "", 1)
c = cut(c, "\n    for (int v = 0; v <= D9_KIT; ++v)\n        for (int i = 0; i < d9_nspec[v]", "}\n\n/* =====") if False else re.sub(r"\n    for \(int v = 0; v <= D9_KIT; \+\+v\)\n        for .*?\n.*?\n", "\n", c, count=1)
i = c.index("typedef struct {\n    float *dry;"); c = c[:i] + "typedef struct { float *dry; } d9_bus_t;\nstatic inline void d9_emit(const d9_bus_t *b, int i, float y) { b->dry[i] += y; }\n\n" + c[c.index("/* Kick (er99_bt_render"):]
# (a filter that rested while its voice was quiet starts from nothing: Tessera runs it over the noise it missed)
c = re.sub(r"d9_warm\(&(v->click_lp|t->noise_bp), nz(?: \+ m)?\)", r"d9_biquad_reset(&\1)", c)
c = c[:c.index("static float *d9_dry_r;")] + c[c.index("static void drum909_render_voice("):c.index("static void d9_render(drum909_t")]
c = c.replace("static void d9_render_", "static ST_LOOP void d9_render_")
# (the loops are in another memory than the rest: a call from one to the other goes by its whole address)
i = c.index("/* Kick (er99_bt_render"); j = c.index("static void drum909_render_voice("); c = c[:i] + c[i:j].replace("d9_env_exp(", "FAR_(d9_env_exp)(") + re.sub(r"(d9_render_\w+)\(", r"FAR_(\1)(", c[j:])
o = types(h.join([d, ""]) + c)
o = re.sub(r"static inline (?:__attribute__\(\(always_inline\)\) )?", "IN_LINE ", o).replace("D9_INLINE ", "IN_LINE ").replace("D9_NOINLINE ", "static __attribute__((noinline)) "); o = re.sub(r"#if defined\(__GNUC__\).*?#endif\n", "", o, count=1, flags=re.S)
o = re.sub(r"^void drum909_", "static void drum909_", o, flags=re.M)
o = f"""/* SPDX-License-Identifier: GPL-3.0-only
 * Made by tools/kits.py from Tessera's firmware/src/x0x/ (at {at}): change it there. Tessera has it from Charles Vestal's 9W9 (fm1-x0x), which grew out of ER-99 by Matthew
 * Cieplak; all GPL-3.0. The hats and the cymbal are Tessera's own (Melodee's): made here, not the recordings of the real one. */
""" + "static void *volatile far_at;\n#define FAR_(f) (far_at = (void *)(f), (__typeof__(&(f)))far_at)\n" + table("float", "D9_TANH", [f"{math.tanh(i / 64):.8f}f" for i in range(514)], 12) + o
(R / "src/kit909.h").write_text(o)
