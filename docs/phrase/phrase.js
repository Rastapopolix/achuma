// SPDX-License-Identifier: GPL-3.0-only
// The travelling phrase's page: takes it from an FM-1, shows it, plays it, keeps it in this browser, and gives it to the next one. The messages are in travel.js. After a change: python3 tests/phrase_page.py
import { tpFind, tpTalk, tpParts, tpPart, tpJoin } from "./travel.js";
const $ = (i) => document.getElementById(i), KEY = "fm1-phrase", NOTE = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"], say = (t) => { $("say").textContent = t; };
/* what is kept: { now: { phrase, from }, was: the one before }. What a page finds there may be anything: it goes through the same checks as an FM-1's */
const sound = (q) => { try { const p = tpJoin(tpParts(q.phrase, 0x11).map((m) => tpPart([...m]))); return p && p.notes.length === q.phrase.notes.length ? { phrase: p, from: String(q.from || "an FM-1").slice(0, 20) } : null; } catch (_) { return null; } };
let kept = { now: null, was: null }; try { const k = JSON.parse(localStorage.getItem(KEY)); kept = { now: sound(k.now), was: sound(k.was) }; } catch (_) {}
const keep = () => { try { localStorage.setItem(KEY, JSON.stringify(kept)); return true; } catch (_) { return false; } };

const BPM = 96, step = 15 / BPM; let ac = null, on = null;      /* on: what is sounding, and when it began */
function draw() {
  const c = $("roll"), r = c.getBoundingClientRect(), z = devicePixelRatio || 1; c.width = Math.round(r.width * z); c.height = Math.round(r.height * z);
  const x = c.getContext("2d"), W = c.width, H = c.height, S = getComputedStyle(document.documentElement), ink = S.getPropertyValue("--ink"), text = S.getPropertyValue("--text"), q = kept.now?.phrase; x.clearRect(0, 0, W, H); if (!q) return;
  const lo = Math.min(...q.notes.map((n) => n.n)) - 2, hi = Math.max(...q.notes.map((n) => n.n)) + 2, h = H / (hi - lo + 1), at = on ? (ac.currentTime - on.t0) / step : -1;
  x.fillStyle = ink; for (let b = 0; b < q.len; b += 4) { x.globalAlpha = b % 16 ? .18 : .55; x.fillRect(Math.round(b * W / q.len), 0, z, H); }
  for (const n of q.notes) { const now = at >= n.at && at < n.at + n.len; x.globalAlpha = now ? 1 : .45 + .55 * n.vel / 127; x.fillStyle = now ? text : ink; x.fillRect(n.at * W / q.len + z, H - (n.n - lo + 1) * h, Math.max(3 * z, n.len * W / q.len - 2 * z), Math.max(4 * z, Math.min(h - z, 16 * z))); }
  x.globalAlpha = 1;
}
function show() {
  const q = kept.now?.phrase, bars = q && q.len / 16; $("give").disabled = $("play").disabled = !q; $("back").hidden = !kept.was; draw(); if (!q) return;
  const words = `${q.notes.length} note${q.notes.length > 1 ? "s" : ""} over ${q.len % 16 ? q.len % 4 ? `${q.len} sixteenths` : `${q.len / 4} beats` : `${bars} bar${bars > 1 ? "s" : ""}`}, from ${kept.now.from}${q.beat ? ". Only its rhythm counts: the next firmware finds the notes" : `, on ${NOTE[q.root]}`}.`;
  $("what").textContent = words; $("roll").setAttribute("aria-label", "The phrase: " + [...q.notes].sort((a, b) => a.at - b.at).map((n) => NOTE[n.n % 12] + (Math.floor(n.n / 12) - 1)).join(" "));
}
function stop() { if (!on) return; for (const o of on.voices) try { o.stop(); } catch (_) {} on = null; $("play").textContent = "Play it"; draw(); }
$("play").onclick = () => {
  if (on) return stop(); const q = kept.now?.phrase; if (!q) return; ac = ac || new (window.AudioContext || window.webkitAudioContext)(); ac.resume(); const t0 = ac.currentTime + .06, out = ac.createGain(); out.gain.value = .5; out.connect(ac.destination);
  on = { t0, voices: q.notes.map((n) => { const o = ac.createOscillator(), g = ac.createGain(), a = t0 + n.at * step, z = a + Math.max(.09, n.len * step * .95), v = .08 + .3 * (n.vel / 127) ** 1.5; o.type = "triangle"; o.frequency.value = 440 * 2 ** ((n.n - 69) / 12); g.gain.setValueAtTime(0, a); g.gain.linearRampToValueAtTime(v, a + .006); g.gain.setTargetAtTime(v * .35, a + .006, .18); g.gain.setTargetAtTime(0, z, .03); o.connect(g).connect(out); o.start(a); o.stop(z + .25); return o; }) };
  $("play").textContent = "Stop"; const mine = on, tick = () => { if (on !== mine) return; if ((ac.currentTime - t0) / step >= q.len) return stop(); draw(); requestAnimationFrame(tick); }; tick();
};
$("back").onclick = () => { stop(); [kept.now, kept.was] = [kept.was, kept.now]; keep(); show(); say("Changed places. Press it again for the other one."); };

let access = null, busy = false;
async function link() {
  if (!navigator.requestMIDIAccess) { say("This browser can't reach an FM-1. Use Chrome or Edge on a computer."); return null; }
  try { access = access || await navigator.requestMIDIAccess({ sysex: true }); } catch (_) { say("The browser refused MIDI. Allow it for this page, then try again."); return null; }
  const l = tpFind(access); if (!l) say("No FM-1 with Achuma, Reel or Strofa on it was found. Is it plugged in and switched on?"); return l;
}
const WHY = { silent: (n) => `${n} didn't answer. It may be too old to know about phrases: install the newest one, then try again.`, busy: (n) => `${n} is busy. Finish what it is recording, or answer the question on its screen, then try again.`, "no room": (n) => `${n} has no room for it.`, "not sound": (n) => `Something went wrong on the way to or from ${n}. Try again.` };
const once = (f) => async () => { if (busy) return; busy = true; try { await f(); } finally { busy = false; } };
$("take").onclick = once(async () => {
  const l = await link(); if (!l) return; say(`Asking ${l.name}...`); const r = await tpTalk(l).get();
  if (r.why === "none") return say(l.name === "Strofa" ? "There is nothing of yours in the part Strofa is on. Pick another with ALGORITHM, or play something and press REC." : l.name === "Achuma" ? "The player Achuma is on is off. Pick another with ALGORITHM." : `${l.name} has no phrase to give.`);
  if (!r.ok) return say(WHY[r.why](l.name)); stop(); if (kept.now) kept.was = kept.now; kept.now = { phrase: r.phrase, from: l.name }; const ok = keep(); show();
  say(ok ? `Taken from ${l.name}. You can install another firmware now: the phrase waits here.` : `Taken from ${l.name}, but this browser won't keep it. Leave this page open.`);
});
$("give").onclick = once(async () => {
  if (!kept.now) return; const l = await link(); if (!l) return; say(`Giving it to ${l.name}...`); const r = await tpTalk(l).give(kept.now.phrase);
  if (!r.ok) return say((WHY[r.why] || WHY["not sound"])(l.name)); const long = l.name === "Achuma" && kept.now.phrase.len > 36;
  say(l.name === "Achuma" ? `Achuma has it, on the OWN page${long ? ": the first nine beats, as many as a plant holds" : ""}. OCT+ keeps it as a plant.` : l.name === "Strofa" ? "Strofa has it, in the part you are on. Press PLAY to hear what the others make of it." : `${l.name} has it.`);
});
addEventListener("resize", draw); addEventListener("themechange", draw); show(); if (kept.now) say(`A phrase from ${kept.now.from} is waiting. Give it to the FM-1, or take another.`);
