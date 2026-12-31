// node tests/manual.mjs: the manual says what the firmware has: every page, scale, colour, setting and refusal; its pictures and links are there; the QR code opens it
import fs from 'fs';import assert from 'assert';
const at=p=>new URL('../'+p,import.meta.url),read=p=>fs.readFileSync(at(p),'utf8'),h=read('docs/manual/index.html'),ui=read('src/ui.c'),low=h.replace(/<[^>]*>/g,' ').replace(/\s+/g,' ').toLowerCase();
const has=(w,k)=>assert(low.includes(w.toLowerCase()),`${k} isn't in the manual: ${w}`);
for(const[,tab]of ui.slice(ui.indexOf('PAGE[PAGES] = {')).split('};')[0].matchAll(/\{"[A-Z]+", "([A-Z]+)", B_/g))if(tab!=='HOME')assert(new RegExp(`: ${tab}</b>|: ${tab.toLowerCase()}`,'i').test(h),'page '+tab);
const sc=[...read('src/achuma.c').matchAll(/\{0x[0-9A-F]+, F_\w+, "[^"]+", "([^"]+)"\}/g)].map(m=>m[1].replace(' DIM.',' diminished'));assert.equal(sc.length,23);for(const n of sc)has(n,'scale');
for(const[,n]of read('src/look.c').matchAll(/\{"([A-Z ]+)", \{K_/g))has(n,'colour');
for(const[,n]of read('src/help.c').split('ROW[ROWS] = {')[1].split('};')[0].matchAll(/\{"([^"]+)", "/g))has(n,'setting');
for(const n of['NEEDS 2 PLAYING','NEEDS ANOTHER','TWO AT MOST','SOW FIRST','FULL: 24 KEPT','FOLLOWS A CLOCK','SAVES ON STOP','NOT SAVED','SAVE DAMAGED','REPLACE?','NO ROOM LEFT','FULL OF SCENES']){assert(ui.includes(n)||read('src/save.c').includes(n)||read('src/scene.c').includes(n)||read('src/help.c').includes(n),'the firmware no longer says '+n);has(n,'message')}
for(const[,f]of h.matchAll(/(?:src|href)="\.\.\/([^"#]+)/g)){assert(fs.existsSync(at('docs/'+f)),f);if(/\/m-/.test(f))assert(fs.existsSync(at('docs/'+f.replace('.png','-day.png'))),f+' by day')}
for(const[,i]of h.matchAll(/href="#([^"]+)"/g))assert(h.includes(`id="${i}"`),'#'+i);
assert(read('src/about.h').startsWith('/* made by tools/about.py: a QR code of https://rastapopolix.github.io/achuma/manual/ '));assert(!/http-equiv="refresh"/.test(h));
console.log('manual: its pages, scales, colours, settings, messages, pictures and links');
