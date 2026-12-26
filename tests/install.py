"""python3 tests/install.py <folder>: the install page in a browser: no package beside it, a wrong file, and a whole install against a stand-in, with its picture"""
import functools, http.server, os, pathlib, sys, threading
from playwright.sync_api import sync_playwright
O = sys.argv[1]; os.makedirs(O, exist_ok=True); D = pathlib.Path(__file__).resolve().parents[1] / 'docs'; bad = 0
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
s = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(H, directory=str(D))); threading.Thread(target=s.serve_forever, daemon=True).start(); U = f'http://127.0.0.1:{s.server_port}/install/'
def ok(n, v):
    global bad; print('ok  ' if v else 'FAIL', n); bad |= not v
STUB = 'export class Package { constructor(r) {} }; export const productOf = () => "FM-1_224"; export const logicalImage = (r) => r;'
OTA = '''export const TESSERA_LOADER = "ota-FM-1_900", STOCK_LOADER = "x"; const w = (t) => new Promise((r) => setTimeout(r, t));
export class Updater { async find() {} async install(im, id, step) { step("start"); await w(200); step("write", 60); await w(700); if (window.cutOff) { const e = new Error(); e.code = "lost"; throw e; } step("reboot"); step("done"); } }'''
with sync_playwright() as p:
    b = p.chromium.launch()
    for w in (1100, 390):
        g = b.new_page(viewport={'width': w, 'height': 900}); er = []; g.on('pageerror', lambda e: er.append(str(e))); g.route('**/family.js', lambda r: r.abort()); g.goto(U); g.wait_for_selector('html[data-ready]'); g.wait_for_timeout(300)
        ok(f'{w}: no build beside it, and it says so', "didn't load" in g.inner_text('#rel-build') and g.is_disabled('#rel-go'))
        g.set_input_files('#local', {'name': 'x.fwsc', 'mimeType': 'application/octet-stream', 'buffer': b'nothing' * 99}); g.wait_for_timeout(200); ok('  a wrong file is refused', g.inner_text('#status').startswith('x.fwsc:') and g.is_disabled('#local-go'))
        ok('  it fits', g.evaluate('document.documentElement.scrollWidth') <= w); g.screenshot(path=f'{O}/install-{w}.png', full_page=True); ok('  no errors ' + ' '.join(er), not er)
    for cut in (0, 1):
        g = b.new_page(viewport={'width': 1100, 'height': 700}); g.on('dialog', lambda d: d.accept()); g.route('**/family.js', lambda r: r.abort())
        g.route('**/fm1pkg.js', lambda r: r.fulfill(content_type='text/javascript', body=STUB)); g.route('**/fm1ota.js', lambda r: r.fulfill(content_type='text/javascript', body=OTA))
        g.route('**/achuma.fwsc', lambda r: r.fulfill(body=b'FELUCCA-LOADER-1' + b'.' * 60000)); g.route('**/build.json', lambda r: r.fulfill(content_type='application/json', body='{"build":"9","commit":"abcdef0123","builtAt":"now"}'))
        g.add_init_script(f'navigator.requestMIDIAccess = async () => ({{}}); window.cutOff = {cut};'); g.goto(U); g.wait_for_selector('html[data-ready]'); g.wait_for_timeout(400)
        ok('its build is named', g.inner_text('#rel-build') == 'Build 9, now (abcdef0)'); g.click('#rel-go'); g.wait_for_timeout(600); g.screenshot(path=f'{O}/install-half.png'); g.wait_for_timeout(2600); g.screenshot(path=f'{O}/install-{"cut" if cut else "done"}.png')
        ok('  cut off: it says what to do' if cut else '  done', ('Reconnect' if cut else 'The FM-1 runs Achuma') in g.inner_text('#status'))
sys.exit(bad)
