#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""src/mark.h, the maker's mark on ABOUT, from docs/img/mark.png and mark-day.png: two bits a dot, the left one highest. --check: is it current? Needs Pillow."""
import pathlib, sys
from PIL import Image
R = pathlib.Path(__file__).resolve().parents[1]
# 0 the ground, 1 the pads' ink, 2 the same faint, 3 white (by day, black)
INK = {"mark.png": ("000000", "C096FF", "51406B", "F0F0F0"), "mark-day.png": ("ECE8DC", "642882", "B9A2BC", "222222")}
o = ["/* SPDX-License-Identifier: GPL-3.0-only */", "/* Made by tools/mark.py: the maker's mark, 120 x 120, two bits a dot: 0 the ground, 1 an ink, 2 it faint, 3 white; by night, then by day */", "static const u8 MARK[2][3600] = {"]
for f, inks in INK.items():
    im = Image.open(R / "docs/img" / f).convert("RGB"); assert im.size == (120, 120)
    v = [inks.index("%02X%02X%02X" % p) for p in (im.getpixel((x, y)) for y in range(120) for x in range(120))]
    b = [v[i] << 6 | v[i + 1] << 4 | v[i + 2] << 2 | v[i + 3] for i in range(0, 14400, 4)]
    o += ["{"] + [",".join(map(str, b[i:i + 60])) + "," for i in range(0, 3600, 60)] + ["},"]
t = "\n".join(o + ["};", ""]); p = R / "src/mark.h"
if "--check" in sys.argv: sys.exit(0 if p.exists() and p.read_text() == t else "tools/mark.py: src/mark.h is out of date")
p.write_text(t)
