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
    # the garden: backed up from a stand-in for the FM-1 that answers as app/app.c does, then put back, onto a place another firmware has too
    FM1 = """import { parts } from "/parts.js"; export const TESSERA_LOADER = "a", STOCK_LOADER = "x"; const H = [0xF0, 0x7D, 0x41, 0x43];
      class Link { q = []; got = []; send(m) { const c = m[4], a = (...x) => this.q.push([...H, ...x, 0xF7]); if (c === 1) { a(0x10, 0, window.empty ? 0 : 69); if (!window.empty) for (const p of parts) this.q.push([...H, 0x11, ...p.slice(5)]); }
        if (c === 2) { this.got.push(m.join()); a(0x12, m[5], m[6]); } if (c === 3) { const r = window.theirs && m[5] !== 1 ? 4 : 0; if (!r) window.restored = this.got.join() === parts.map((p) => p.join()).join(); a(0x13, r); } } drain() { this.q = []; } async read() { return this.q.shift() || null; } close() {} }
      export class Updater { async find(f) { return f({ text: "FM-1_224" }) ? { link: new Link(), id: { text: "FM-1_224" } } : null; } }"""
    import random; random.seed(3); PARTS = [[0xF0, 0x7D, 0x41, 0x43, 2, 0, i] + [random.randrange(128) for _ in range(64)] + [0xF7] for i in range(69)]
    for theirs, yes in ((0, 1), (1, 1), (1, 0)):
        g = b.new_context(accept_downloads=True, viewport={'width': 1100, 'height': 900}).new_page(); asked = []
        g.on('dialog', lambda d: (asked.append(d.message), d.accept() if yes or len(asked) < 2 else d.dismiss())); g.route('**/family.js', lambda r: r.abort())
        g.route('**/parts.js', lambda r: r.fulfill(content_type='text/javascript', body='export const parts = ' + repr(PARTS))); g.route('**/fm1ota.js', lambda r: r.fulfill(content_type='text/javascript', body=FM1))
        g.add_init_script(f'navigator.requestMIDIAccess = async () => ({{}}); window.theirs = {theirs};'); g.goto(U); g.wait_for_selector('html[data-ready]')
        with g.expect_download() as d: g.click('#bk-go')
        f = O + '/garden.syx'; d.value.save_as(f); raw = open(f, 'rb').read(); ok('backup: a whole .syx', raw == bytes(sum(PARTS, [])) + bytes([0xF0, 0x7D, 0x41, 0x43, 3, 0xF7])); g.wait_for_timeout(300)
        g.set_input_files('#bk-file', f); g.wait_for_timeout(200); g.click('#rs-go'); g.wait_for_timeout(700); t = g.inner_text('#pr-status')
        ok('  restored: ' + t if yes else '  not over another firmware without a yes', (g.evaluate('window.restored') is True and t.startswith('Restored')) if yes else (t == 'Nothing was changed.' and not g.evaluate('window.restored'))); ok('  asked as often as it should', len(asked) == 1 + theirs)
        g.set_input_files('#bk-file', {'name': 'x.syx', 'mimeType': 'application/octet-stream', 'buffer': raw[:900]}); g.wait_for_timeout(200); ok('  half a file is refused', 'not an Achuma garden' in g.inner_text('#pr-status') and g.is_disabled('#rs-go'))
    g.screenshot(path=f'{O}/install-garden.png', full_page=True)
    for cut in (0, 1):
        g = b.new_page(viewport={'width': 1100, 'height': 700}); g.on('dialog', lambda d: d.accept()); g.route('**/family.js', lambda r: r.abort())
        g.route('**/fm1pkg.js', lambda r: r.fulfill(content_type='text/javascript', body=STUB)); g.route('**/fm1ota.js', lambda r: r.fulfill(content_type='text/javascript', body=OTA))
        g.route('**/achuma.fwsc', lambda r: r.fulfill(body=b'FELUCCA-LOADER-1' + b'.' * 60000)); g.route('**/build.json', lambda r: r.fulfill(content_type='application/json', body='{"build":"9","commit":"abcdef0123","builtAt":"now"}'))
        g.add_init_script(f'navigator.requestMIDIAccess = async () => ({{}}); window.cutOff = {cut};'); g.goto(U); g.wait_for_selector('html[data-ready]'); g.wait_for_timeout(400)
        ok('its build is named', g.inner_text('#rel-build') == 'Build 9, now (abcdef0)'); g.click('#rel-go'); g.wait_for_timeout(600); g.screenshot(path=f'{O}/install-half.png'); g.wait_for_timeout(2600); g.screenshot(path=f'{O}/install-{"cut" if cut else "done"}.png')
        ok('  cut off: it says what to do' if cut else '  done', ('Reconnect' if cut else 'The FM-1 runs Achuma') in g.inner_text('#status'))
with sync_playwright() as p:      # the browser's Achuma keeps its garden over a reload
    b = p.chromium.launch(); g = b.new_context(viewport={'width': 1000, 'height': 1300}).new_page(); g.route('**/family.js', lambda r: r.abort()); T = U.replace('/install/', '/try/')
    def go(js): g.evaluate('(B) => { const x = window._x; const t = (b) => { x.btn(b, 1); x.btn(b, 0); }; ' + js + ' }', 0)
    g.goto(T); g.wait_for_timeout(900); g.click('text=SWITCH ON'); g.wait_for_timeout(3200); go('t(9); t(13); t(13); t(9); t(9); t(13); t(6); x.enc(3, 20);'); g.wait_for_timeout(200); go('t(7);'); g.wait_for_timeout(500)
    a = g.evaluate('localStorage.getItem("achuma-garden")'); ok('the browser: SAVE keeps a garden', bool(a) and len(a) == 5120); g.reload(); g.wait_for_timeout(900); g.click('text=SWITCH ON'); g.wait_for_timeout(3200); go('t(7);'); g.wait_for_timeout(500)
    import base64; c = g.evaluate('localStorage.getItem("achuma-garden")'); u, v = base64.b64decode(a), base64.b64decode(c); ok('  and it is there after a reload', u[12:] == v[12:] and v[8] == u[8] + 1 and u[12:].count(0) < 3800); g.screenshot(path=f'{O}/try-saved.png')
sys.exit(bad)
