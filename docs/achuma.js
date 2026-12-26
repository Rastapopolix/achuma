// SPDX-License-Identifier: GPL-3.0-only
// The page's pictures: each canvas has an engine of its own (achuma.wasm, src/achuma.c), played in silence and only while it is in view
const NIGHT = [[0,0,0],[96,255,128],[255,208,32],[136,192,255],[255,88,176],[240,240,240]], DAY = [[236,232,220],[16,84,34],[100,60,8],[30,50,140],[140,16,46],[34,34,34]], SHADE = [[1, .75, .6, .45, .3], [1, .85, .65, .5, .35]];
const still = matchMedia("(prefers-reduced-motion: reduce)"), day = () => document.documentElement.classList.contains("day");
const WASM = new URL("achuma.wasm", import.meta.url), mod = await WebAssembly.compileStreaming(fetch(WASM)).catch(async () => WebAssembly.compile(await (await fetch(WASM)).arrayBuffer()));
async function view(c) {
  const x = (await WebAssembly.instantiate(mod)).exports, g = c.getContext("2d"), im = new ImageData(120, 120), what = c.dataset.do;
  c.width = c.height = 120;
  const paint = (p) => {
    const d = day() ? 1 : 0, I = d ? DAY : NIGHT, m = new Uint8Array(x.memory.buffer, p, 14400);
    for (let i = 0; i < 14400; i++) { const k = I[m[i] & 7], s = SHADE[d][m[i] >> 3 & 7]; for (let j = 0; j < 3; j++) im.data[i * 4 + j] = I[0][j] + (k[j] - I[0][j]) * s; im.data[i * 4 + 3] = 255; }
    g.putImageData(im, 0, 0);
  };
  const HOME = 0, PLANT = 1, CROSS = 7, LAND = 11, press = (b) => { x.btn(b, 1); x.btn(b, 0); }, go = (p) => { for (let n = 0; n < 4 && x.page_now() !== p; n++) press({ 0: 6, 1: 4, 7: 9, 11: 5 }[p]); };          // its group's button, till it is there
  const run = (s) => { for (let n = s * 44100; n > 0; n -= 512) x.mix(512); };
  const sow = (a, b) => { go(CROSS); for (let k = 0; k < 9; k++) { x.enc(2, -1); x.enc(4, -1); } for (let k = 0; k < a; k++) x.enc(2, 1); for (let k = 0; k < b; k++) x.enc(4, 1); };
  x.boot(44100, 5); x.draw(3); let t = 0, plays = false, bloom = 0;
  if (what === "plant") { go(PLANT); press(10); plays = true; }
  if (what === "species") { go(PLANT); for (let k = 0; k < +c.dataset.n; k++) x.enc(2, 1); x.draw(3); }
  if (what === "cross") sow(0, 3);
  if (what === "tray") { sow(0, 3); press(13); press(10); plays = true; }
  if (what === "land") {
    for (const [a, b] of [[0, 2], [3, 3], [1, 1], [0, 3]]) { sow(a, b); press(13); press(13); }
    go(HOME); for (let k = 0; k < 4; k++) x.enc(1, -1);
    for (let p = 0; p < 3; p++) { for (let k = 0; k < 4 + p + (p ? 1 : 0); k++) x.enc(2, 1); x.enc(1, 1); }
    press(10); go(LAND); plays = true;
  }
  if (plays) run(2); x.draw(3);
  const frame = (dt) => {
    x.set_day(day() ? 1 : 0); t += dt;
    if (what === "stand") { const q = still.matches ? 9 : t % 14; paint(x.install(Math.min(q / 5, 1), Math.max(0, Math.min((q - 5) / 1.5, 1)), 0, day() ? 1 : 0)); return; }
    if (what === "install") {                                           // the install page sets c.prog: how far, 0 to 1, and if it was cut off; done, they flower
      const q = c.prog, done = q && q.at >= 1; bloom = done ? Math.min(1, bloom + (still.matches ? 1 : dt / 1.5)) : 0; paint(x.install(q ? q.at : .15, bloom, q?.failed ? 1 : 0, day() ? 1 : 0)); return;
    }
    if (plays && dt) run(dt); paint(x.draw(dt || .02));
  };
  frame(0); c.redraw = () => frame(0);
  let seen = false, last = 0;
  const loop = (now) => { if (!seen || still.matches) return; const dt = Math.min((now - last) / 1000, .1); if (dt > .03) { last = now; frame(dt); } requestAnimationFrame(loop); };
  new IntersectionObserver((e) => { const was = seen; seen = e[e.length - 1].isIntersecting; if (seen && !was) { last = performance.now(); requestAnimationFrame(loop); } }).observe(c);
  addEventListener("themechange", () => frame(0));
}
for (const c of document.querySelectorAll("canvas[data-do]")) await view(c);
document.documentElement.dataset.ready = "1";
