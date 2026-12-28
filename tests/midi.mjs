// node tests/midi.mjs: MIDI in and out, on the engine as the browser has it. Blocks of 32 samples, as the FM-1's.
import fs from 'fs';import assert from 'assert';
const R=44100,N=32,MIDI=12;let e,at,seen;
const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url))));e.boot(R,7);for(let k=0;k<80;k++)e.draw(.05);at=0;seen=e.wired()};
const news=()=>{const w=new Uint32Array(e.memory.buffer,e.wire(),256),l=[];for(;seen!==e.wired();seen++){const m=w[seen&255];l.push({t:at,st:m&255,a:m>>8&255,b:m>>16&255})}return l};
const blk=()=>{e.mix(N);const l=news();at+=N;return l},run=s=>{const l=[];for(let k=0;k<s*R/N;k++)l.push(...blk());return l};
const press=b=>{e.btn(b,1);e.btn(b,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},page=()=>{for(let n=0;e.page_now()!==MIDI;n++){assert(n<4);press(5)}};
// a row of the settings (HOME held) turned on: 2 the clock out, 3 a note in sets the key
const setting=(r,to=1)=>{e.btn(6,1);for(let k=0;k<10;k++)e.draw(.05);e.btn(6,0);assert.equal(e.menu_now(),1);turn(3,-30);turn(3,7);press(13);turn(3,-30);turn(3,r-1);turn(4,to);press(12);press(12);assert.equal(e.menu_now(),0)};
const words=()=>{e.draw(.01);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c};
const pairs=(l,w)=>{const on=new Map();for(const m of l){const k=(m.st&15)*128+m.a;if(m.st>>4===9){assert(!on.has(k),w+': on twice');assert(m.b>0&&m.b<128);on.set(k,m.t)}if(m.st>>4===8){assert(on.has(k),w+': off without on');on.delete(k)}}return on.size};
const ons=l=>l.filter(m=>m.st>>4===9),clocks=l=>l.filter(m=>m.st===0xF8);
// a clock at a tempo, for so many pulses, with some jitter (ms); returns what came out
const follow=(bpm,pulses,jit=0,from=at)=>{const l=[],T=[];let h=1;for(let k=0;k<pulses;k++){h=h*1103515245+12345>>>0;T.push(from+k*R*2.5/bpm+(h%1000/1000-.5)*jit*R/1000)}let k=0;while(k<T.length){while(k<T.length&&T[k]<=at){e.clock_in(Math.round(T[k]*1000)>>>0,R*1000);k++}l.push(...blk())}return l};

await boot();press(10);assert.equal(run(4).length,0,'nothing goes out unless asked');press(10);
// out: BOTH, on a channel of its own; every note let go, velocities from the spines
page();turn(3,1);turn(4,6);press(10);let l=run(12);assert(ons(l).length>20,'notes');assert(l.every(m=>(m.st&15)===6),'on channel 7');assert(new Set(ons(l).map(m=>m.b)).size>1,'accents');press(10);l.push(...run(.1));assert.equal(pairs(l,'both'),0,'none left hanging at the stop');
// MIDI alone is silent; BOTH is not
const peak=s=>{let p=0;for(let k=0;k<s*R/2048;k++){const f=new Float32Array(e.memory.buffer,e.mix(2048),4096);for(const v of f)p=Math.max(p,Math.abs(v))}news();return p};
press(10);assert(peak(3)>.05);await boot();page();turn(3,2);press(10);assert.equal(peak(3),0,'MIDI: the FM-1 is silent');
// the channel turned while a note sounds: let go on the old one
l=[];press(10);run(.1);news();press(10);for(let c=0;c<60;c++){turn(4,c%2?-3:3);l.push(...run(.07))}press(10);l.push(...run(.1));assert.equal(pairs(l,'channel turned'),0);
// the clock out: Start, 24 a beat, evenly, Stop; the first with the first step
await boot();setting(2);page();press(10);l=run(10);press(10);l.push(...run(.1));assert.equal(l[0].st,0xFA);assert.equal(l.at(-1).st,0xFC);{const c=clocks(l),w=10*96*24/60;assert(Math.abs(c.length-w)<=1,`${c.length} pulses for ${w}`);for(let k=1;k<c.length;k++)assert(Math.abs(c[k].t-c[k-1].t-R*2.5/96)<=N,'even')}
// a clock in: Start, the steps on its pulses, whatever its tempo; the measured tempo shown; no clock of ours beside it
for(const bpm of[45,60,96,120,133.3,174,240])for(const jit of[0,2]){
 await boot();setting(2);page();turn(3,2);e.start_in(0);const t0=at,l=follow(bpm,24*16,jit);assert.equal(clocks(l).length,0,'no clock out while following');assert(!l.some(m=>m.st===0xFA));
 const s=R*15/bpm,o=ons(l);assert(o.length>15);for(const m of o){const k=(m.t-t0)/s,d=Math.abs(k-Math.round(k))*s/R*1000;assert(d<1.6+jit,`${bpm}: ${d.toFixed(2)} ms off its pulse`)}
 press(6);if(bpm>=40&&bpm<=200){const w=words().split('|')[0];assert(Math.abs(w-bpm)<=1.6,`says ${w} for ${bpm}`)}
 const n=e.now();assert(Math.abs(n-95-160)<=0||n===24*16/6-1,`${bpm}: at step ${n}`);
 e.stop_in();assert.equal(ons(run(1)).length,0,'Stop stops');assert.equal(pairs(l,'x')>=0,true)}
// Continue goes on where it was; Start from the top
await boot();e.start_in(0);follow(120,48);e.stop_in();const was=e.now();run(.2);e.start_in(1);follow(120,6);assert.equal(e.now(),was+1,'Continue');e.start_in(0);follow(120,1);assert.equal(e.now(),0,'Start again');
// the cable pulled: it goes on by itself, at that tempo; the tempo knob is let be while it follows
e.start_in(0);follow(140,96);press(6);turn(0,5);assert(words().includes('FOLLOWS A CLOCK'));const n1=e.now();run(4.5);const more=e.now()-n1;assert(more>=34&&more<=43,`${more} steps after the clock went`);
// notes in set the key only when asked
await boot();const key=()=>{for(let n=0;e.page_now()!==11;n++){assert(n<4);press(5)}turn(3,1);turn(3,-1);const w=words();return w.slice(w.indexOf('KEY')+4).split('|')[0]};const k0=key();e.note_in(66);assert.equal(key(),k0);setting(3);e.note_in(66);assert.notEqual(key(),k0);
// a day of clock: nothing wraps badly (the time goes round, the count is brought back)
e.start_in(0);let t=0xFFFFF000;for(let k=0;k<1.3e6;k++){e.clock_in(t>>>0,1e6);t+=20833;if(k%6===5)e.mix(N)}assert(Number.isFinite(peak(.5)));
console.log('MIDI: notes, channels, clock in and out, key in: all passed');
