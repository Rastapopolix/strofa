"""web/index.html: the page with its font and the engine inside; the site's docs/try/ and docs/strofa.wasm (run by make)."""
import base64, pathlib
W = pathlib.Path(__file__).parent; b = lambda f: base64.b64encode(f.read_bytes()).decode()
page = ((W / 'page.html').read_text().replace('@@FONT@@', b(W / 'tm.woff')).replace('@@WASM@@', b(W.parent / 'build/strofa.wasm')))
(W / 'index.html').write_text(page)
D = W.parent / 'docs'; (D / 'try').mkdir(exist_ok=True)
head = '<header><h1>Strofa</h1>'; assert page.count(head) == 1
(D / 'try/index.html').write_text(page.replace(head, '<header><h1><a href="../" style="color:inherit;text-decoration:none">Strofa</a></h1>'))
(D / 'strofa.wasm').write_bytes((W.parent / 'build/strofa.wasm').read_bytes())
