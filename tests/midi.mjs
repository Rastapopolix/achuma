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
// one device on the hub: OUT goes through them by name, and FM-1 with each; a 16n's faders, and learning (src/faders.c)
{const wasm2=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let {instance:{exports:x}}=await WebAssembly.instantiate(wasm2);x.boot(44100,7);for(let k=0;k<80;k++)x.draw(.05);
const words=()=>{x.draw(.01);const p=x.lint_text(),m=new Uint8Array(x.memory.buffer);let c='';for(let i=0;i<500;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';assert.equal(x.lint(),0,c);return c.split('||')[0].split('|')},press=b=>{x.btn(b,1);x.btn(b,0);x.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)x.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)x.draw(.05)};
const pic=n=>{if(process.argv[2]){const p=x.draw(0),c=x.colours();fs.writeFileSync(`${process.argv[2]}/${n}.raw`,Buffer.concat([Buffer.from(x.memory.buffer,p,14400),Buffer.from(x.memory.buffer,c,384)]))}};
x.crow_is(1,1);x.usb_try(3,1,0);wait(2);for(let n=0;x.page_now()!==12;n++){assert(n<4);press(5)}
turn(3,20);const said=()=>{wait(2);return words()};
{const w=said();assert(w.includes('W/'))}turn(3,-20);const boxes=[];for(let k=0;k<11;k++){const w=said();{const i=w.indexOf('CHAN')<0?w.findIndex(q=>q==='OUTS'||q==='VOICE'):w.indexOf('CHAN');boxes.push((w[i-2]==='+FM1'?'+':'')+w[i-1])};turn(3,1)}
assert.deepEqual(boxes,['FM-1','BOTH','+EP-4','+DIGI','+OXI','MIDI','EP-4','DIGI','OXI','CROW','JF'],boxes.join());turn(3,-4);assert.equal(words()[0],'TO DIGITONE');pic('dev-out');
// the faders: LEVEL of the four, TONE, DECAY, ECHO SEND
const val=()=>{const w=said();return w};for(let n=0;x.page_now()!==11&&n<4;n++)press(5);const cc=(c,v,from=0)=>{x.cc_in(from,c,v);x.draw(.05)};
cc(32,127);assert.equal(words()[0],'P1 LEVEL 127');cc(33,0);assert.equal(words()[0],'P2 LEVEL 0');cc(38,99,3);x.cc_in(3,99,1);cc(38,20,3);assert.equal(words()[0],'P3 TONE 99','after an NRPN, CC 38 is its value');cc(38,20,1);assert.equal(words()[0],'P3 TONE 20');
press(0);wait(2);turn(4,2);x.btn(7,1);cc(70,5);assert.equal(words()[0],'LEARNT CC70');x.btn(7,0);x.draw(.05);assert.notEqual(words()[0],'SAVING');wait(2);cc(70,127);assert.match(words()[0],/ 127$/);
x.btn(6,1);wait(.5);x.btn(6,0);turn(3,8);press(13);assert.equal(x.menu_now(),9);cc(41,64);assert.equal(words()[0],'P2 DECAY 64');wait(2);assert.equal(words()[0],'FADERS');pic('faders');turn(5,1);assert(words().includes('P3 DECAY'));press(12);assert.equal(x.menu_now(),1);pic('list');
// kept
turn(3,-20);wait(2);x.save_open(1);press(7);wait(3);const im=new Uint8Array(x.memory.buffer).slice(x.save_buf(),x.save_buf()+3840);({instance:{exports:x}}=await WebAssembly.instantiate(wasm2));x.boot(44100,7);new Uint8Array(x.memory.buffer).set(im,x.save_buf());assert.equal(x.save_open(1),1);x.crow_is(1,1);x.usb_try(3,1,0);wait(5);cc(41,1);assert.match(words()[0],/^P3 DECAY/,'the link is back');for(let n=0;x.page_now()!==12;n++){assert(n<4);press(5)}wait(2);assert(words().includes('DIGI'),'and the device');console.log('devices by name, faders and learning')}
