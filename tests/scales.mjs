// node tests/scales.mjs: the scales, as they are heard (MIDI out), browsed, set on the keys, undone and saved
import fs from 'fs';import assert from 'assert';
const R=44100,wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e,seen;
const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(R,7);for(let k=0;k<80;k++)e.draw(.05);seen=e.wired()};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)};
const words=()=>{e.draw(0);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('||')[0].split('|')};
const goto=(b,p)=>{for(let n=0;e.page_now()!==p;n++){assert(n<4);press(b)}},SEL=()=>{goto(1,5);wait(2)},KEYN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
const shown=()=>{const w=words();return{key:w[w.indexOf('KEY')+1],fam:w[w.indexOf('FAM')+1],scale:w[w.indexOf('SCALE',w.indexOf('FAM'))+1],w}};
const heard=s=>{const l=[];for(let k=0;k<s*R/2048;k++){e.mix(2048);const w=new Uint32Array(e.memory.buffer,e.wire(),256);for(;seen!==e.wired();seen++){const m=w[seen&255];if((m&0xF0)===0x90)l.push(m>>8&255)}}return l};
const midi=()=>{goto(5,12);for(let p=0;p<4;p++){turn(1,-9);turn(1,p);turn(3,2)}},four=()=>{press(6);for(let p=0;p<4;p++){turn(1,-9);turn(1,p);turn(2,-40);turn(2,p+1)}};
const keys=(...l)=>{for(const pc of l){e.key_((pc-5+24)%12,1);wait(.1)}};
// Tessera's, a bit a semitone: what each scale may sound, in the order the knob goes
const T={CHR:0xfff,MAJ:0xab5,MIN:0x5ad,DOR:0x6ad,MIX:0x6b5,MAJ5:0x295,MIN5:0x4a9,HARM:0x9ad,PHRY:0x5ab,LYD:0xad5,LOC:0x56b,MEL:0xaad,'BLUE':0x4e9,'WHOL':0x555,'H-W':0x6db,'W-H':0xb6d,IN:0x1a3,YO:0x2a5,HIRA:0x18d,'IWAT':0x463,'KUMO':0x28d,'RYUK':0x8b1,'MINY':0x4a9,USER:0xab5},N=Object.keys(T);
await boot();four();midi();SEL();assert.equal(shown().scale,'MIN5','as it starts');assert.equal(shown().key,'D');turn(5,-40);press(10);
for(const[i,n]of N.entries()){if(i)turn(5,1);assert.equal(shown().scale,n);heard(.3);const s=new Set(heard(6).map(x=>(x-2+120)%12));for(const x of s)assert(T[n]>>x&1,`${n} played ${x}`);assert(s.size>=Math.min(5,[...Array(12).keys()].filter(b=>T[n]>>b&1).length-2),`${n}: only ${s.size} notes`)}
turn(5,9);assert.equal(shown().scale,'USER','it stops at the end');press(10);
// a family: its first scale if this one isn't in it, and the knob stays inside; ALGORITHM still picks the player, and says so
await boot();SEL();turn(4,1);assert.deepEqual([shown().fam,shown().scale],['WEST','MIN5'],'a scale of the family stays');turn(5,-40);assert.equal(shown().scale,'CHR');turn(5,40);assert.equal(shown().scale,'W-H');
turn(4,1);assert.deepEqual([shown().fam,shown().scale],['JPN','IN']);turn(5,-3);assert.equal(shown().scale,'IN');turn(5,40);assert.equal(shown().scale,'MINY');turn(4,1);assert.deepEqual([shown().fam,shown().scale],['USER','USER']);turn(5,-3);assert.equal(shown().scale,'USER');
turn(4,-9);assert.deepEqual([shown().fam,shown().scale],['ALL','CHR'],'back through the families, the first of each');turn(5,40);assert.equal(shown().scale,'USER');turn(1,1);assert.equal(words()[0],'PLAYER 2');
goto(5,11);turn(4,0);turn(5,-1);SEL();assert.deepEqual([shown().fam,shown().scale],['ALL','MINY'],"LAND's knob goes through them all");
// USER: the keys put notes in and take them out, the key's own stays, each is a step of undo; anywhere else the keys set the key
await boot();four();midi();SEL();turn(4,3);keys(4);assert.equal(words()[0],'E OUT');keys(3);assert.equal(words()[0],'D# IN');keys(2);assert.equal(words()[0],'THE KEY STAYS');assert.equal(shown().key,'D');
let L=()=>[...new Uint8Array(e.memory.buffer).slice(e.lights()+14,e.lights()+41)],on=()=>[...Array(12).keys()].filter(pc=>L()[(pc-5+24)%12]);
assert.deepEqual(on(),[1,2,3,6,7,9,11],'the lights are its notes');press(12,1);assert.deepEqual(on(),[1,2,6,7,9,11],'undo: one key');press(12,1);assert.deepEqual(on(),[1,2,4,6,7,9,11]);
turn(3,2);assert.equal(shown().key,'E');assert.deepEqual(on(),[1,3,4,6,8,9,11],'it moves with the key');wait(2);press(12,1);
press(6);keys(7);SEL();assert.equal(shown().key,'G','HOME: the keys set the key');turn(3,-5);assert.equal(shown().key,'D');
// down to its key alone: still no wider than five notes would be
turn(4,-9);turn(5,-40);turn(5,6);assert.equal(shown().scale,'MIN5');press(10);const five=heard(24);press(10);turn(4,3);
for(const pc of[4,6,7,9,11,1]){keys(pc);press(10);const h=heard(24);assert(h.length>8);const w=on();for(const x of h)assert(w.includes(x%12),`${x} is not in it`);assert(Math.max(...h)<Math.max(...five)+12&&Math.min(...h)>Math.min(...five)-12,`${Math.min(...h)} to ${Math.max(...h)}, five notes: ${Math.min(...five)} to ${Math.max(...five)}`);press(10)}assert.deepEqual(on(),[2]);
// saved and read back; a garden from before there was a USER scale, unchanged; one from after, as an older build finds it: its part 1 only grew
const image=()=>new Uint8Array(e.memory.buffer).slice(e.save_buf(),e.save_buf()+3840),load=b=>{new Uint8Array(e.memory.buffer).set(b,e.save_buf());return e.save_open(1)};
keys(9,4);e.save_open(1);press(7);const mine=image();await boot();assert.equal(load(mine),1);SEL();assert.deepEqual([shown().key,shown().scale,shown().fam],['D','USER','ALL']);assert.deepEqual(on(),[2,4,9]);
const old=fs.readFileSync(new URL('garden-1.bin',import.meta.url));await boot();assert.equal(load(old),1);SEL();assert.deepEqual([shown().key,shown().scale],['G','DOR']);turn(4,3);assert.deepEqual(on(),[0,2,4,6,7,9,11],'USER as it starts');
assert.equal(mine[12],1);assert.equal(mine[14]|mine[15]<<8,(old[14]|old[15]<<8)+3);
console.log(`scales: ${N.length} heard and browsed, USER on the keys, undone, saved; an older garden unchanged`);
