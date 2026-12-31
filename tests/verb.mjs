// node tests/verb.mjs: the reverb. None at SEND 0; it dies away, longer with SIZE, duller with TONE down; a player's own send; never out of its limits; kept, undone
import fs from 'fs';import assert from 'assert';
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e;
const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(44100,7);for(let k=0;k<80;k++)e.draw(.05);press(0);turn(4,-100);press(0)};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)};
const words=()=>{e.draw(0);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<300;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('||')[0].split('|')};
const SEND=3,SIZE=4,TONE=5,LEVEL=6,set=(k,v)=>{turn(k,-100);turn(k,v)},N=512,sec=s=>Math.round(s*44100/N);
const blk=()=>{const f=new Float32Array(e.memory.buffer,e.mix(N),N*2);return[f.slice(0,N),f.slice(N)]};
const some=s=>{const l=[],r=[];for(let k=0;k<sec(s);k++){const[a,b]=blk();l.push(...a);r.push(...b)}return{l,r}},rms=a=>Math.sqrt(a.reduce((q,v)=>q+v*v,0)/a.length),bright=a=>rms(a.map((v,i)=>i?v-a[i-1]:0))/rms(a);
// played three seconds and stopped; what is left, less what the notes alone leave (the echo is off)
const tail=(size,tone,level,send=100)=>{set(SEND,send);set(SIZE,size);set(TONE,tone);set(LEVEL,level);for(let k=0;k<sec(6);k++)blk();e.go(1);const wet=some(3);e.go(0);some(.5);const a=some(.4),b=(some(1.6),some(.4));if(send){for(const[x,y]of[[a,dry.a],[b,dry.b]])for(const c of'lr')x[c]=x[c].map((v,i)=>v-y[c][i])}for(let k=0;k<sec(14);k++)blk();return{wet,a,b}};
await boot();assert.equal(e.page_now(),16);assert(words().includes('SEND IS 0: OFF'));
assert.equal(rms(some(1).l),0);const dry=tail(50,60,100,0),mid=tail(50,60,60),none=tail(50,60,0),big=tail(100,60,60),small=tail(0,60,60),dark=tail(50,15,60),open=tail(50,100,60);
assert(rms(none.a.l)<2e-4,'none at LEVEL 0');assert(rms(mid.a.l)>1e-3&&rms(mid.a.l)<.3,'a tail: '+rms(mid.a.l));
const T=t=>rms(t.b.l)/rms(t.a.l);assert(T(mid)<.4&&T(big)>T(mid),`SIZE: ${T(big)} ${T(mid)}`);
assert(bright(dark.a.l)<bright(mid.a.l)&&bright(mid.a.l)<bright(open.a.l),'TONE');
assert(rms(mid.a.l.map((v,i)=>v-mid.a.r[i]))>rms(mid.a.l)*.3,'wide');assert(rms(mid.a.l.map((v,i)=>v+mid.a.r[i]))>rms(mid.a.l),'and whole in mono');
const add=rms(mid.wet.l)/rms(dry.wet.l);console.log('  tails',[small,mid,big,dark,open].map(t=>rms(t.a.l).toFixed(4)).join(' '),'dry',rms(dry.wet.l).toFixed(3));assert(add>1.02&&add<1.6,'how much it adds: '+add);
for(let k=0;k<sec(20);k++)blk();assert.equal(rms(some(.2).l),0,'silence in the end');
// a player's own; undo; kept with the garden
turn(1,1);assert(words().includes('SEND IS 0: OFF'),'P2 has its own');turn(1,-1);wait(2);set(SEND,40);wait(2);turn(SIZE,20);wait(2);assert(words().includes('70'),words().join());press(12,1);assert(words().includes('50'));wait(2);turn(SIZE,20);turn(1,2);turn(SEND,33);
e.save_open(1);press(7);const im=new Uint8Array(e.memory.buffer).slice(e.save_buf(),e.save_buf()+3840);await boot();new Uint8Array(e.memory.buffer).set(im,e.save_buf());assert.equal(e.save_open(1),1);if(e.page_now()!==16)press(0);const w=words();assert(w.includes('70')&&w.includes('33'),w.join());turn(1,-2);assert(words().includes('40'));
console.log(`reverb: size, tone, level, a send each, undone and kept; adds ${(20*Math.log10(add)).toFixed(1)} dB, two seconds on ${[mid,big].map(t=>(20*Math.log10(rms(t.b.l)/rms(t.a.l))).toFixed(0)).join(', ')} dB`);
