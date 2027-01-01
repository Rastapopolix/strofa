"""web/index.html: the page with its font and the engine inside; the site's docs/try/ and docs/strofa.wasm (run by make)."""
import base64, pathlib
W = pathlib.Path(__file__).parent; b = lambda f: base64.b64encode(f.read_bytes()).decode()
page = ((W / 'page.html').read_text().replace('@@MIDIFILE@@', (W / 'midifile.js').read_text().replace('export const ', 'const ').replace('export function ', 'function ')).replace('@@WORDS@@', ''.join((W / f).read_text().replace('export const ', 'const ').replace('export function ', 'function ') for f in ('words.js', 'travel.js'))).replace('@@FONT@@', b(W / 'tm.woff')).replace('@@WASM@@', b(W.parent / 'build/strofa.wasm')).replace('@@MARK@@', b(W.parent / 'docs/img/mark.png')).replace('@@MARKDAY@@', b(W.parent / 'docs/img/mark-day.png')))
(W / 'index.html').write_text(page)
D = W.parent / 'docs'; (D / 'try').mkdir(exist_ok=True)
head = '<span>Strofa</span></h1>'; assert page.count(head) == 1
(D / 'try/index.html').write_text(page.replace(head, '<a href="../" style="color:inherit;text-decoration:none">Strofa</a></h1>'))
(D / 'strofa.wasm').write_bytes((W.parent / 'build/strofa.wasm').read_bytes())
# the whole FM-1, drawn (the family's shared shell.js): web/fm1.html, one file, and the site's docs/fm1/
sh = (W / 'shell.js').read_text().replace('export const ', 'const ').replace('export function ', 'function ')
fm = (W / 'fm1.src.html').read_text().replace('@@FONT@@', b(W / 'tm.woff')).replace('@@WASM@@', b(W.parent / 'build/strofa.wasm')).replace('@@SHELL@@', sh).replace('@@RECORD@@', (W / 'record.js').read_text().replace('export function ', 'function '))
(W / 'fm1.html').write_text(fm.replace('@@HEAD@@', 'Strofa')); (D / 'fm1').mkdir(exist_ok=True); (D / 'fm1/index.html').write_text(fm.replace('@@HEAD@@', '<a href="../">Strofa</a>'))
