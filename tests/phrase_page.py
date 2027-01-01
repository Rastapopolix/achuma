#!/usr/bin/env python3
"""docs/phrase/ in a browser, with FM-1s that aren't there: Achuma's and Strofa's own engines behind a pretend Web MIDI. A phrase is taken from one, the page is closed and opened, and the other is given it.
python3 tests/phrase_page.py [../strofa/build/strofa.wasm] (needs Playwright; not part of make test)"""
import asyncio, base64, functools, http.server, pathlib, sys, threading
from playwright.async_api import async_playwright
R = pathlib.Path(__file__).resolve().parents[1]; ST = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else R.parent / 'strofa/build/strofa.wasm'
b = lambda f: base64.b64encode(f.read_bytes()).decode()
FAKE = """
(() => { const make = (s) => new WebAssembly.Instance(new WebAssembly.Module(Uint8Array.from(atob(s), (c) => c.charCodeAt()))).exports;
  const which = sessionStorage.getItem('fm1') || 'Achuma', e = make(which === 'Strofa' ? '%s' : '%s'), M = () => new Uint8Array(e.memory.buffer); window.fm1 = e; window.fm1name = which; window.sent = [];
  if (which === 'Achuma') { e.boot(44100, 7); for (let k = 0; k < 80; k++) e.draw(.05); } else { e.init(44100); e.fresh(); for (let i = 0; i < 4; i++) e.set(54, i, 0); }
  const input = new EventTarget(); Object.assign(input, { name: which + ' FM-1', open: async () => {} });
  const output = { name: which + ' FM-1', send: (m) => { m = [...m]; window.sent.push(m); if (window.dead) return; const at = e.travel_buf(); M().set(m.slice(4, -1), at); e.travel_in(at, m.length - 5); for (let n; (n = e.travel_next(at));) { const d = M().slice(at, at + n); setTimeout(() => { const v = new Event('midimessage'); v.data = d; input.dispatchEvent(v); }, 5); } } };
  navigator.requestMIDIAccess = async (o) => { if (!o || !o.sysex) throw 1; return window.gone ? { inputs: new Map(), outputs: new Map() } : { inputs: new Map([['a', input]]), outputs: new Map([['a', output]]) }; };
})();"""
class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a): pass
async def main():
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', 0), functools.partial(Quiet, directory=str(R / 'docs'))); threading.Thread(target=srv.serve_forever, daemon=True).start()
    url = f'http://127.0.0.1:{srv.server_port}/phrase/'
    async with async_playwright() as p:
        br = await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
        for name, w, h in (('wide', 1100, 1000), ('phone', 390, 844)):
            c = await br.new_context(viewport={'width': w, 'height': h}); await c.add_init_script(FAKE % (b(ST), b(R / 'build/achuma.wasm'))); g = await c.new_page(); errs = []
            g.on('pageerror', lambda e: errs.append(str(e))); say = lambda: g.inner_text('#say')
            async def until(t):
                await g.wait_for_function('t => document.getElementById("say").textContent.includes(t)', arg=t, timeout=5000)
            await g.goto(url); assert await g.is_disabled('#give'); await g.click('#take'); await until('Taken from Achuma'); label = await g.get_attribute('#roll', 'aria-label'); assert label.startswith('The phrase: '); await g.screenshot(path=f'/tmp/phrase-{name}.png', full_page=True)
            await g.click('#play'); assert await g.inner_text('#play') == 'STOP'; await g.wait_for_timeout(300); await g.click('#play'); taken = await g.inner_text('#what')
            await g.evaluate("sessionStorage.setItem('fm1', 'Strofa')"); await g.reload(); await until('is waiting'); assert await g.get_attribute('#roll', 'aria-label') == label, 'kept while another firmware is installed'
            await g.click('#give'); await until('Strofa has it'); got = await g.evaluate("(() => { const m = new Uint8Array(fm1.memory.buffer), a = fm1.notes(0, 3), N = ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'], l = []; for (let i = 0; i < fm1.count(0, 3); i++) { const n = m[a + 4 * i + 2] & 127; if (m[a + 4 * i + 3] >> 7) l.push(N[n % 12] + (Math.floor(n / 12) - 1)); } return l; })()")
            assert 'The phrase: ' + ' '.join(got) == label, (got, label)
            await g.evaluate("fm1.set(3, 0, 1)"); await g.click('#take'); await until('nothing of yours'); await g.evaluate("fm1.set(3, 0, 3)"); await g.click('#take'); await until('Taken from Strofa'); await g.click('#back'); assert 'Achuma' in await g.inner_text('#what'); await g.click('#back')
            await g.evaluate("sessionStorage.setItem('fm1', 'Achuma')"); await g.reload(); await g.click('#give'); await until('OWN page'); await g.evaluate("window.dead = 1"); await g.click('#take'); await until("didn't answer")
            await g.evaluate("localStorage.setItem('fm1-phrase', '{\"now\":{\"phrase\":{\"len\":999,\"notes\":[{\"at\":-1}]},\"from\":\"<b>x\"}}')"); await g.reload(); assert await g.is_disabled('#give'), 'what is not sound is not shown'
            assert await g.evaluate('document.documentElement.scrollWidth <= innerWidth'), 'too wide'; assert not errs, errs; print(name, '|', taken, '|', len(got), 'notes in Strofa: ok'); await c.close()
        await br.close()
asyncio.run(main())
