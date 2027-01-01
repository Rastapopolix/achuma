// node tests/look.mjs [folder]: the colours. One ink is one ink on every page; in GARDEN every plant is green; in a set each player has a colour, and peruvianus the blue;
// nothing is said by colour alone: in one ink the beat, the player and the choice still show. Pictures of the main pages with a folder.
import fs from 'fs';import assert from 'assert';const O=process.argv[2];
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)};
const G=[6,4,4,2,3,1,8,9,9,9,9,9,5,5,5,5,0,0],HOME=0,TRAY=8,LAND=13,go=p=>{for(let n=0;e.page_now()!==p;n++){assert(n<5);press(G[p])}};
const scr=()=>{const p=e.draw(0),f=new Uint8Array(e.memory.buffer).slice(p,p+14400),c=new Uint8Array(e.memory.buffer).slice(e.colours(),e.colours()+384);return{f,at:i=>[...c.subarray(f[i]*3,f[i]*3+3)],c}};
const words=()=>{e.draw(0);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<60;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('|')[0]};
const NAMES=['GARDEN','GREEN','YELLOW','WHITE','BLUE','RED','ORANGE','PINK','HOT PINK','LILAC','MOSAIC','SUNSET','OCEAN','NEON'],DAY=['GARDEN','GREEN','YELLOW','BLACK','BLUE','PINK','LILAC','MOSAIC','SUNSET','OCEAN','NEON'];
e.boot(44100,7);wait(4);assert.equal(e.look_now(),0);
// SAVE + OCT+ goes round them, and says which; by day, only those that differ on paper
for(const l of[...NAMES.slice(1),'GARDEN']){press(13,1);assert.equal(words(),l)}press(5,1);{const seen=new Set();for(const l of[...DAY.slice(1),'GARDEN']){press(13,1);assert.equal(words(),l);seen.add([...scr().c].join())}assert.equal(seen.size,DAY.length,'each looks different')}press(5,1);assert.equal(e.look_now(),0);
e.set_look(5);press(5,1);press(13,1);assert.equal(words(),'LILAC','RED is PINK on paper');press(5,1);
// four players, each switched on with a species of its own
for(let p=1;p<4;p++){turn(1,1);turn(2,1)}wait(2);{const w=(()=>{e.draw(0);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<200;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('|')})();assert(['PACH','SCOP','BRDG','PERU'].every(n=>w.includes(n)),w.join())}
go(7);turn(3,-9);turn(3,1);turn(4,-9);turn(4,2);press(13);press(13);press(10);for(let k=0;k<60;k++)e.mix(2048);wait(2);
let n=0;const shot=w=>{if(!O)return;const s=scr();fs.writeFileSync(`${O}/${String(n++).padStart(3,'0')}-${w}.raw`,Buffer.concat([s.f,s.c]))};
// one ink: every colour on the screen lies between the ground and it
for(const day of[0,1]){e.set_day(day);const bg=day?[236,232,220]:[0,0,0];
 for(let l=0;l<14;l++){e.set_look(l);for(let p=0;p<18;p++){if(p<15)go(p);else{go(p-15?LAND:HOME);e.btn(6,1);wait(.5);e.btn(6,0);if(p===17){turn(3,9);press(13);wait(4)}}
  const s=scr();assert.deepEqual(s.at([...s.f].indexOf(0)),bg);if(l>0&&l<10){const ink=[...s.c.subarray(3,6)],d=ink.map((v,i)=>v-bg[i]),q=d.indexOf(d.reduce((a,b)=>Math.abs(b)>Math.abs(a)?b:a));for(const v of new Set(s.f)){const c=[...s.c.subarray(v*3,v*3+3)],t=(c[q]-bg[q])/d[q];assert(t>=0&&t<=1.001);c.forEach((x,i)=>assert(Math.abs(x-bg[i]-t*d[i])<=1.01,`${NAMES[l]} page ${p}: byte ${v} is ${c}`))}}
  if([HOME,TRAY,LAND,16].includes(p))shot(`${NAMES[l]}-${day}-${p}`);if(p>14){press(12);press(12);assert.equal(e.menu_now(),0)}}}}
e.set_day(0);
// GARDEN: plants green, words white. A set: the dots are the players' four, and P4's peruvianus is blue
const plants=s=>new Set([...s.f.keys()].filter(i=>s.f[i]&64&&!(s.f[i]>>3&7)).map(i=>s.at(i).join()));e.set_look(0);for(const p of[HOME,7,TRAY,LAND]){go(p);assert.deepEqual([...plants(scr())],['96,255,128'],'page '+p)}assert.deepEqual(scr().at(9*120),[240,240,240]);
e.set_look(10);go(HOME);{const s=scr();assert.deepEqual([99,105,111,117].map(x=>s.at(2*120+x).join()),['96,255,128','255,208,32','255,88,176','136,192,255']);assert.deepEqual(new Set([...s.f.keys()].filter(i=>i%120>89&&i/120>22&&i/120<59&&s.f[i]&64&&!(s.f[i]>>3&7)).map(i=>s.at(i).join())),new Set(['136,192,255']))}
go(5);assert.deepEqual(scr().at(9*120),[240,240,240],'SCALE is for all four: white');go(HOME);
// in one ink: a playing plant is dimmer than its lit beat; the chosen player's dot is filled, the others hollow
e.set_look(1);{let lit=0;for(let k=0;k<40&&!lit;k++){e.mix(2048);const s=scr(),beat=[...s.f.keys()].filter(i=>s.f[i]===5&&i/120>22&&i/120<59);if(beat.length)lit=s.at(beat[0])[1]-Math.max(...[...s.f.keys()].filter(i=>s.f[i]===69).map(i=>s.at(i)[1]))}assert(lit>60,'the beat stands out by '+lit);const s=scr();assert.equal([99,105,111,117].filter(x=>s.f[4*120+x]).length,1)}
console.log('colours: 14 looks, 11 by day, on 16 screens');
