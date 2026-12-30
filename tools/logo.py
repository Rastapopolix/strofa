#!/usr/bin/env python3
"""Strofa's logo, a verse of four lines: phrase, answer, phrase, ending (Theo's pick, 2026-12-30). Writes docs/img: python3 tools/logo.py (needs playwright; `make` first, for the screen in og.png)"""
import base64, pathlib
from playwright.sync_api import sync_playwright
D = pathlib.Path(__file__).resolve().parents[1] / 'docs'; I = D / 'img'
LINES = ((3, ((2, 11), (15.5, 7), (25, 5))), (10.3, ((2, 11), (15.5, 3), (21, 6))), (17.6, ((2, 11), (15.5, 7), (25, 5))), (24.9, ((2, 11), (15.5, 14.5))))
P = ''.join(f'M{x} {y}h{w}v4h-{w}z' for y, a in LINES for x, w in a)
def svg(ink, bg): return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 32 32"><path fill="{bg}" d="M0 0h32v32H0z"/><path fill="{ink}" d="{P}"/></svg>\n'
NIGHT, DAY = '#C096FF', '#642882'
for n, s in dict(logo=svg(NIGHT, '#000'), icon=svg(NIGHT, '#000'), brand=svg(NIGHT, '#111'), **{'brand-day': svg(DAY, '#ece4d0')}).items(): (I / f'{n}.svg').write_text(s)
# at 16 and 32 pixels: whole pixels, so the lines stay apart
def pix(px):
    from PIL import Image
    im = Image.new('RGB', (px, px)); k = px / 32
    for y, a in LINES:
        for x, w in a:
            x0, x1, y0 = round(x * k), round((x + w) * k), round((y - 3) * 7 / 7.3 * k) + round(3 * k)
            im.paste((192, 150, 255), (x0, y0, x1, y0 + round(4 * k)))
    return im
pix(32).save(I / 'icon.png')
with sync_playwright() as p:
    b = p.chromium.launch()
    def shot(html, w, h, out):
        g = b.new_page(viewport={'width': w, 'height': h}); g.set_content('<style>body{margin:0;background:#000}svg{display:block}</style>' + html); g.wait_for_timeout(200); g.screenshot(path=str(I / out)); g.close()
    big = lambda px: svg(NIGHT, '#000').replace('<svg ', f'<svg width="{px}" height="{px}" ')
    shot(big(512), 512, 512, 'logo.png'); shot(f'<div style="padding:18px">{big(144)}</div>', 180, 180, 'icon-180.png')
    g = b.new_page(); g.set_content('<canvas></canvas>')
    # the screen, a club track in its first build
    px = g.evaluate('''async (w) => { const e = (await WebAssembly.instantiate(Uint8Array.from(atob(w), (c) => c.charCodeAt(0)))).instance.exports; e.init(22050); e.fresh(); e.set(3, 0, 3);
      [[0,2,62],[2,2,65],[4,4,67],[8,2,65],[10,2,62],[12,4,60],[16,6,62],[22,2,69],[24,4,67],[28,4,65]].forEach((n, i) => e.sample(+!i, n[0], n[1], n[2])); e.add(); e.shape(4); e.set(4, 0, 124); e.go(1, 1, 3);
      for (let n = 27 * 22050; n > 0; n -= 1024) e.mix(1024); const C = [[0,0,0],[255,208,32],[136,192,255],[192,150,255],[96,255,128],[255,88,176],[240,240,240],[0,0,0]], c = document.querySelector("canvas"), x = c.getContext("2d"); c.width = c.height = 120;
      const im = x.createImageData(120, 120); new Uint8Array(e.memory.buffer, e.draw(), 14400).forEach((v, i) => { const f = v & 8 ? .42 : 1; im.data.set([...C[v & 7].map((q) => q * f), 255], 4 * i); }); x.putImageData(im, 0, 0); return c.toDataURL(); }''', base64.b64encode((D / 'strofa.wasm').read_bytes()).decode())
    shot(f'<div style="display:flex;align-items:center;justify-content:space-between;height:630px;padding:0 90px;box-sizing:border-box">{big(400)}<img src="{px}" style="width:480px;image-rendering:pixelated"></div>', 1200, 630, 'og.png'); b.close()
