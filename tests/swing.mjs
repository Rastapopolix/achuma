// node tests/swing.mjs: SWING (SCALE's KNOB 4): the notes, the clock out and the steps, timed on the engine as the browser has it. Blocks of 32 samples, as the FM-1's.
import fs from 'fs';import assert from 'assert';
const R=44100,N=32,mod=await WebAssembly.compile(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));let e,at,seen;
const boot=async()=>{e=(await WebAssembly.instantiate(mod)).exports;e.boot(R,7);for(let k=0;k<80;k++)e.draw(.05);at=0;seen=e.wired()};
const news=()=>{const w=new Uint32Array(e.memory.buffer,e.wire(),256),l=[];for(;seen!==e.wired();seen++){const m=w[seen&255];l.push({t:at,st:m&255,a:m>>8&255,b:m>>16&255})}return l};
const blk=()=>{e.mix(N);const l=news();at+=N;return l},run=s=>{const l=[];for(let k=0;k<s*R/N;k++)l.push(...blk());return l};
const press=b=>{e.btn(b,1);e.btn(b,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},page=(p,b)=>{for(let n=0;e.page_now()!==p;n++){assert(n<4);press(b)}};
const clockOut=()=>{e.btn(6,1);for(let k=0;k<10;k++)e.draw(.05);e.btn(6,0);turn(3,-30);turn(3,7);press(13);turn(3,-30);turn(3,1);turn(4,1);press(12);press(12);assert.equal(e.menu_now(),0)};
const words=()=>{e.draw(.01);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c};
const onsets=l=>[...new Set(l.filter(m=>m.st>>4===9).map(m=>m.t))],S=R*15/96;
const set=async n=>{await boot();clockOut();page(12,5);turn(3,2);page(5,1);turn(6,n);assert(words().includes('SWNG')&&words().includes(String(50+Math.min(n,25))),'the page says it');page(12,5)};
// each note on its 16th, the odd ones late by twice the setting in a hundred; the clock out even whatever it is
const places=[];for(const n of[0,1,8,16,25,40]){await set(n);press(10);const l=run(20),h=Math.min(n,25)*.02,odd=[];
 for(const t of onsets(l)){const k=Math.floor(t/S+.01),q=k&1?h:0;let j=k,d=t-S*(k+q);if(k&1&&d<-40){j=k-1;d=t-S*j}assert(d>-40&&d<40,`${50+n}: a note ${d.toFixed(0)} samples off step ${j}`);odd.push(j)}
 const c=l.filter(m=>m.st===0xF8);assert(c.length>760);c.forEach((m,k)=>assert(Math.abs(m.t-k*S/6)<40,`${50+n}: pulse ${k}`));assert(odd.some(j=>j&1)&&odd.some(j=>!(j&1)),'both kinds of step');places.push(odd.join())}
assert(places.every(p=>p===places[0]),'the same notes on the same steps, however late');
// following a clock: the same steps, the odd ones late; Stop and Continue lose none
const follow=(p,stop)=>{const l=[];for(let k=0;k<p;k++){if(k===stop){e.stop_in();l.push(...run(.4));e.start_in(1)}e.clock_in(Math.round(at*1000)>>>0,R*1000);for(let i=0;i<29;i++)l.push(...blk())}return l};
const heard=async(n,stop)=>{await set(n);e.start_in(0);return follow(6*64,stop).filter(m=>m.st>>4===9).map(m=>m.a).join()};
const even=await heard(0),late=await heard(25);assert(even.length>60);assert.equal(late,even,'a clock in: the same notes');for(const s of[6*9+1,6*10+1,6*9])assert.equal(await heard(25,s),even,'Stop, Continue: none lost, none twice');
// undone, saved and read back; a garden from before it: 50
const image=()=>new Uint8Array(e.memory.buffer).slice(e.save_buf(),e.save_buf()+3840),load=b=>{new Uint8Array(e.memory.buffer).set(b,e.save_buf());return e.save_open(1)};
await set(8);page(5,1);e.btn(7,1);press(12);e.btn(7,0);for(let k=0;k<60;k++)e.draw(.05);assert(!words().includes('58'),'undone');turn(6,16);assert(words().includes('66'));e.save_open(1);press(7);const mine=image();
await boot();assert.equal(load(mine),1);page(5,1);assert(words().includes('66'),'kept');await boot();assert.equal(load(fs.readFileSync(new URL('garden-1.bin',import.meta.url))),1);page(5,1);assert(words().includes('50')&&!words().includes('66'),'an older garden: even');
console.log('swing: 50 to 75 on time, the clock out even, a clock in, Stop and Continue, undone, saved');
