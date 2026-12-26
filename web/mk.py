"""web/index.html: the page with its font and the engine inside (run by make)."""
import base64, pathlib
W = pathlib.Path(__file__).parent
b = lambda f: base64.b64encode(f.read_bytes()).decode()
s = (W / 'page.html').read_text().replace('@@FONT@@', b(W / 'tm.woff')).replace('@@WASM@@', b(W.parent / 'build/achuma.wasm'))
(W / 'index.html').write_text(s)
