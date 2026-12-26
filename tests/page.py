"""python3 tests/page.py <folder>: try.html played by a browser, wide and narrow, with any error and its unlabelled controls"""
import sys, os
from playwright.sync_api import sync_playwright
O = sys.argv[1]; os.makedirs(O, exist_ok=True)
with sync_playwright() as p:
    b = p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required'])
    for w, h in ((1100, 1000), (390, 844)):
        g = b.new_page(viewport={'width': w, 'height': h}); er = []; g.on('pageerror', lambda e: er.append(str(e))); g.on('console', lambda m: er.append(m.text) if m.type == 'error' else None)
        g.goto('file://' + os.path.abspath('web/try.html')); g.click('.start button'); g.wait_for_timeout(1500); g.screenshot(path=f'{O}/{w}-boot.png')
        g.wait_for_timeout(1300); g.keyboard.press(' '); g.keyboard.press(']'); g.keyboard.press('Enter'); g.wait_for_timeout(900); g.keyboard.press('3'); g.wait_for_timeout(1500)
        assert g.evaluate('_x.page_now()') == 2; g.keyboard.press('Enter'); g.wait_for_timeout(300); g.screenshot(path=f'{O}/{w}-tray.png', full_page=True)
        small = g.evaluate("[...document.querySelectorAll('.hit')].filter(e=>!e.getAttribute('aria-label')&&!e.title).length"); print(w, 'wide:', g.evaluate('document.documentElement.scrollWidth'), 'errors:', er, 'unlabelled:', small, 'lint:', g.evaluate('_x.lint()'))
        g.close()
