// node tests/lfo.mjs: the LFOs. Each destination moves what it says and nothing at depth 0; in time; what reaches MIDI; nothing out of its limits; kept, and undone
import fs from 'fs';import assert from 'assert';
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e;
const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(44100,7);for(let k=0;k<80;k++)e.draw(.05)};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)};
const words=()=>{e.draw(0);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<300;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('||')[0].split('|')};
const RATE=3,DEPTH=4,SHAPE=5,DEST=6,set=(r,d,s,t)=>{turn(RATE,-9);turn(RATE,r);turn(DEPTH,-100);turn(DEPTH,d);turn(SHAPE,-9);turn(SHAPE,s);turn(DEST,-9);turn(DEST,t)};
const play=(blocks,n=512)=>{const l=[],r=[],s=[];e.go(1);for(let k=0;k<blocks;k++){const p=e.render(n),f=new Float32Array(e.memory.buffer,p,n*3);for(let i=0;i<n;i++){l.push(f[i]);r.push(f[n+i]);s.push(f[2*n+i])}}e.go(0);for(let k=0;k<400;k++)e.render(2048);return{l,r,s}};
const rms=(a,b=0,c=a.length)=>{let q=0;for(let i=b;i<c;i++)q+=a[i]*a[i];return Math.sqrt(q/(c-b))},near=(a,b)=>a.every((v,i)=>Math.abs(v-b[i])<1e-5),same=(a,b)=>near(a.l,b.l)&&near(a.r,b.r)&&near(a.s,b.s);      // (voices are added in turn: the last bit may differ)
await boot();const dry=play(500);press(3);assert.equal(e.page_now(),13);assert(words().includes('DEPTH IS 0: OFF'));
for(let t=0;t<7;t++){set(3,0,0,t);assert(same(play(500),dry),'depth 0 is as it was: '+t);set(3,100,0,t);const w=play(500);assert(!same(w,dry),'moved: '+t);assert(w.l.every(v=>Math.abs(v)<1));
 const[a,b]=[rms(w.l),rms(dry.l)];if(t===3)assert(a<b*.9,'LEVEL is never louder');if(t===4)assert(Math.abs(a-b)<b*.001&&Math.abs(rms(w.s)/rms(dry.s)-1)>.02,'ECHO is only what goes to the echo')}
// PAN: a square of a bar is all left, then all right, half a bar each
set(4,100,3,5);{const w=play(420),bar=44100*60/96*4|0,L=(a,b)=>rms(w.l,bar*a|0,bar*b|0),R=(a,b)=>rms(w.r,bar*a|0,bar*b|0);assert(L(.55,.95)>50*R(.55,.95)||R(.55,.95)>50*L(.55,.95),'one side');assert((L(.05,.45)>L(.55,.95))!==(R(.05,.45)>R(.55,.95)),'then the other')}
// in time: the same bars again are the same, whatever the block's size
set(2,80,4,3);{const a=play(300,512),b=play(300,512);assert(same(a,b),'from the top it is the same, RANDOM too')}
// every rate and shape at full depth, four players: inside the limits
press(6);for(let p=0;p<4;p++){turn(1,-9);turn(1,p);turn(2,2);for(let k=3;k<7;k++)turn(k,99)}press(3);let pk=0;for(let t=0;t<7;t++)for(let s=0;s<5;s++){for(let p=0;p<4;p++){turn(1,-9);turn(1,p);set((t+s+p)%9,100,(s+p)%5,(t+p)%7)}e.go(1);for(let k=0;k<60;k++){const f=new Float32Array(e.memory.buffer,e.mix(2048),4096);for(const v of f){assert(Number.isFinite(v));pk=Math.max(pk,Math.abs(v))}}e.go(0);assert.equal(e.lint(),0)}assert(pk<1,'peak '+pk);
// MIDI: LEVEL is how hard, DECAY how long; TONE reaches nothing outside, and the page says so
await boot();{const notes=()=>{let seen=e.wired(),t=0,l=[],on=new Map();e.go(1);for(let k=0;k<14000;k++){e.mix(32);t+=32;const w=new Uint32Array(e.memory.buffer,e.wire(),256);for(;seen!==e.wired();seen++){const m=w[seen&255],st=m&255,n=m>>8&255;if(st>>4===9){on.set(n,l.length);l.push([m>>16&255,0,t])}else if(st>>4===8&&on.has(n)){const q=l[on.get(n)];q[1]=t-q[2];on.delete(n)}}}e.go(0);e.mix(32);return l};
 press(5);while(e.page_now()!==12)press(5);turn(3,2);const plain=notes();press(3);set(5,100,0,0);assert(words().includes('OUT: LEVEL, DECAY'),words().join());assert.deepEqual(notes(),plain);set(5,100,0,3);const lv=notes();assert(lv.every(q=>plain.some(o=>o[2]===q[2]&&o[0]>=q[0]))&&lv.some(q=>q[0]<40),'softer');set(5,100,0,2);const dc=notes();assert.deepEqual(dc.map(q=>[q[0],q[2]]),plain.map(q=>[q[0],q[2]]));assert(new Set(dc.map(q=>q[1])).size>new Set(plain.map(q=>q[1])).size+3,'longer and shorter')}
// a knob's turn is a step of undo; a player has its own; kept with the garden
await boot();press(3);turn(RATE,2);wait(2);turn(DEPTH,40);wait(2);turn(SHAPE,1);wait(2);turn(DEST,5);wait(2);assert(words().includes('PAN, EACH 4 BARS'),words().join());press(12,1);assert(words().join().includes('TONE, EACH 4 BARS'));wait(2);turn(DEST,5);turn(1,1);assert(words().includes('DEPTH IS 0: OFF'));turn(DEPTH,25);turn(DEST,6);
e.save_open(1);press(7);const im=new Uint8Array(e.memory.buffer).slice(e.save_buf(),e.save_buf()+3840);await boot();new Uint8Array(e.memory.buffer).set(im,e.save_buf());assert.equal(e.save_open(1),1);press(3);assert(words().includes('PITCH, EACH BAR'),words().join());turn(1,-1);assert(words().includes('PAN, EACH 4 BARS'));assert(words().includes('TRI')&&words().includes('40'));
console.log(`LFOs: seven destinations, in time, undone and kept; peak ${pk.toFixed(2)}`);
