"""python3 tests/site.py <folder>: the site in docs/, wide and narrow, night and day: errors, width, links, and that every picture is drawn"""
import sys, os, threading, functools, http.server, pathlib
from playwright.sync_api import sync_playwright
O = sys.argv[1]; os.makedirs(O, exist_ok=True); D = pathlib.Path(__file__).resolve().parents[1] / 'docs'
class H(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
s = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(H, directory=str(D))); threading.Thread(target=s.serve_forever, daemon=True).start(); U = f'http://127.0.0.1:{s.server_port}/'
FAM = os.environ.get('FAMILY')                                  # a tessera checkout's web/family, to show the row
def route(r):
    u = r.request.url
    if u.startswith(U): return r.continue_()
    if FAM and '/tessera/family/' in u: return r.fulfill(path=FAM + '/' + u.split('/family/')[1])
    r.abort()
bad = 0
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
    for w in (1280, 390):
        for day in (0, 1):
            g = b.new_page(viewport={'width': w, 'height': 900}); er = []; g.route('**/*', route); g.on('pageerror', lambda e: er.append(str(e)))
            g.goto(U); g.wait_for_selector('html[data-ready]', timeout=30000)
            if day: g.click('#theme')
            g.wait_for_timeout(2500)
            empty = g.evaluate("[...document.querySelectorAll('canvas')].filter(c=>new Set(new Uint32Array(c.getContext('2d').getImageData(0,0,120,120).data.buffer)).size<3).length")
            over = g.evaluate('document.documentElement.scrollWidth') > w; bad |= bool(er or empty or over); print(w, 'day' if day else 'night', 'errors', er, 'empty', empty, 'too wide', over)
            g.screenshot(path=f'{O}/site-{w}-{"day" if day else "night"}.png', full_page=True)
            for a in g.eval_on_selector_all('a[href]', "e=>e.map(a=>a.href)"):
                if a.startswith(U): bad |= g.request.get(a).status != 200
            g.close()
    g = b.new_page(viewport={'width': 1100, 'height': 1000}); er = []; g.route('**/*', route); g.on('pageerror', lambda e: er.append(str(e))); g.goto(U + 'try/'); g.click('.start button'); g.wait_for_timeout(1500); g.screenshot(path=f'{O}/site-try.png'); bad |= bool(er); print('try', er)
sys.exit(bad)
