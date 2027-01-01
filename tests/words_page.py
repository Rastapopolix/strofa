#!/usr/bin/env python3
"""The page's words (web/index.html, after make), in a browser: typed, corrected by clicks, added, and sent to an FM-1 that isn't there: a second engine behind a pretend Web MIDI. Nothing goes out to the web.
python3 tests/words_page.py (needs Playwright; not part of make test)"""
import asyncio, base64, pathlib
from playwright.async_api import async_playwright
R = pathlib.Path(__file__).resolve().parents[1]; W = base64.b64encode((R / 'build/strofa.wasm').read_bytes()).decode()
FAKE = """(() => { const e = new WebAssembly.Instance(new WebAssembly.Module(Uint8Array.from(atob('%s'), (c) => c.charCodeAt()))).exports, M = () => new Uint8Array(e.memory.buffer); window.fm1 = e; e.init(44100); e.fresh();
  const input = new EventTarget(); input.name = 'Strofa In'; const output = { name: 'Strofa Out', send: (m) => { m = [...m]; if (m[0] !== 0xF0) return; const at = e.travel_buf(); M().set(m.slice(4, -1), at); e.travel_in(at, m.length - 5); for (let n; (n = e.travel_next(at));) { const d = M().slice(at, at + n); setTimeout(() => { const v = new Event('midimessage'); v.data = d; input.dispatchEvent(v); }, 5); } } };
  navigator.requestMIDIAccess = async () => ({ inputs: new Map([['a', input]]), outputs: new Map([['a', output]]) }); })();""" % W
async def main():
    async with async_playwright() as p:
        b = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
        for name, w, h in (('wide', 1180, 900), ('phone', 390, 844)):
            c = await b.new_context(viewport={'width': w, 'height': h}); await c.add_init_script(FAKE); g = await c.new_page(); errs, out = [], []
            g.on('pageerror', lambda e: errs.append(str(e))); g.on('request', lambda r: out.append(r.url) if not r.url.startswith(('file:', 'data:', 'blob:')) else None)
            await g.goto((R / 'web/index.html').as_uri()); await g.wait_for_timeout(300); syl = lambda: g.evaluate("[...document.querySelectorAll('#wsyl .w')].map(w => [...w.querySelectorAll('button')].map(b => b.className === 's' ? b.textContent.toUpperCase() : b.textContent).join('-')).join(' ')")
            await g.fill('#wline', 'The river runs down to the sea, and never comes back.'); assert await syl() == 'The RIV-er RUNS DOWN to the SEA and NEV-er COMES BACK', await syl()
            await g.click('#wsyl .w:nth-child(4) button'); assert ' down ' in await syl(), 'a click: weak'; await g.click('#wsyl .w:nth-child(4) button')
            await g.click('#wm1'); await g.click('#wsyl .w:nth-child(2) button:nth-child(3)'); await g.click('#wsyl .w:nth-child(2) button:nth-child(4)'); await g.click('#wm0'); assert 'RI-ver' in await syl(), await syl(); await g.locator('#words').screenshot(path=f'/tmp/words-{name}.png')
            await g.click('#parts button:nth-child(1)'); await g.click('#wadd'); assert 'pick bass' in await g.inner_text('#say'); await g.click('#parts button:nth-child(4)'); await g.click('#wadd'); await g.wait_for_timeout(200); assert 'rhythm' in await g.inner_text('#say'), await g.inner_text('#say'); assert await g.input_value('#mine') == '2'
            await g.click('#wfm1'); await g.wait_for_function("document.getElementById('say').textContent.startsWith('Sent')", timeout=4000); assert await g.evaluate('fm1.get(9, 3)') == 2 and await g.evaluate('fm1.get(23, 3)') == 13, await g.evaluate('fm1.get(23, 3)')
            for _ in range(4): await g.evaluate("document.getElementById('grow').click()")
            await g.select_option('#rhyme', '1'); note = await g.inner_text('#rhw'); await g.click('#undo'); assert await g.input_value('#rhyme') == '0'; await g.fill('#wline', 'keys awsed must not play'); assert not await g.evaluate('0')
            assert await g.evaluate('document.documentElement.scrollWidth <= innerWidth'), 'too wide'; assert not errs, errs; assert not out, out; print(name, '|', note, '| ok'); await c.close()
        await b.close()
asyncio.run(main())
