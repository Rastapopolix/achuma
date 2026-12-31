"""web/index.html: the page with its font and the engine inside (run by make)."""
import base64, pathlib
W = pathlib.Path(__file__).parent
b = lambda f: base64.b64encode(f.read_bytes()).decode()
s = (W / 'page.html').read_text().replace('@@FONT@@', b(W / 'tm.woff')).replace('@@WASM@@', b(W.parent / 'build/achuma.wasm'))
(W / 'index.html').write_text(s)
sh = (W / 'shell.js').read_text().replace('export const ', 'const ').replace('export function ', 'function ')   # one file, so it opens from a folder too
t = (W / 'try.src.html').read_text().replace('@@FONT@@', b(W / 'tm.woff')).replace('@@WASM@@', b(W.parent / 'build/achuma.wasm')).replace('@@SHELL@@', sh).replace('@@RECORD@@', (W / 'record.js').read_text().replace('export function ', 'function '))
(W / 'try.html').write_text(t)

D = W.parent / 'docs'                                        # the site: its simulator, with the way back, and the engine for the front page's pictures
head = '<div class="top"><h1>Achuma</h1><button type="button" id="theme">Day</button></div>'
assert t.count(head) == 1
u = t.replace(head, '<div class="top"><a class="brand" href="../"><img src="../img/icon.svg" width="32" height="32" alt="">Achuma</a><button type="button" id="theme">Day</button></div>')
u = u.replace('<meta name="claude:search"', '<link rel="icon" href="../img/icon.svg" type="image/svg+xml"><meta name="description"').replace('</style>', '.brand { display: flex; align-items: center; gap: 10px; min-height: 44px; font: 24px/1 var(--px); text-transform: uppercase; color: var(--ink); text-decoration: none; } .brand:hover { text-decoration: underline; }\n</style>', 1)
(D / 'try').mkdir(exist_ok=True); (D / 'try/index.html').write_text(u)
(D / 'achuma.wasm').write_bytes((W.parent / 'build/achuma.wasm').read_bytes())
