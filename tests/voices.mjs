// node tests/voices.mjs: the engines. A seedling's comes whole from a parent; each is in tune, dies away, and stays finite with every knob at its ends.
import fs from 'fs';import assert from 'assert';
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e;const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(44100,7);for(let k=0;k<80;k++)e.draw(.05)};
const M=()=>new Uint8Array(e.memory.buffer),press=b=>{e.btn(b,1);e.btn(b,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)};
const words=()=>{e.draw(.01);const p=e.lint_text(),m=M();let c='';for(let i=0;i<500;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';assert.equal(e.lint(),0);return c.split('|')},O=process.argv[2];let n=0;
const ratio=i=>[M()[e.plant(i)+48],M()[e.plant(i)+58+48]],go=p=>{const G=[6,4,4,2,3,1,8,9,9,9,9,9,5,5,5,5,0,0];for(let k=0;e.page_now()!==p;k++){assert(k<5);press(G[p])}};
await boot();assert(ratio(0)[0]<7&&ratio(3)[0]<7);assert.deepEqual(ratio(1),[7,7],'scopulicola: the flute, in both copies');assert.deepEqual(ratio(2),[8,8],'bridgesii: the string');
const got={};for(let s=1;s<=600;s++){for(const[a,b]of[[1,2],[2,1],[0,1],[1,1],[2,2]]){e.cross(a,b,100,s*31,20);const r=ratio(100),k=a+'x'+b;assert([ratio(a),ratio(b)].every((p,i)=>p.includes(r[i])),'a copy from each parent, whole');(got[k]??={})[r]=1}}assert.deepEqual(Object.keys(got['1x1']),['7,7']);
// what PLANT says of each species, and with OCT
const name=['FM','FLUTE','STRING','FM'],range=['MID','MID','HIGH','LOW'];for(let s=0;s<4;s++){press(6);turn(2,-9);turn(2,s);go(1);wait(2);const w=words();assert(w.includes(name[s])&&w.includes(range[s]),s+': '+w.join());if(O)fs.writeFileSync(`${O}/v${s}.raw`,Buffer.concat([M().slice(e.draw(0),e.draw(0)+14400),M().slice(e.colours(),e.colours()+384)]));go(2);wait(2);words();if(O)fs.writeFileSync(`${O}/w${s}.raw`,Buffer.concat([M().slice(e.draw(0),e.draw(0)+14400),M().slice(e.colours(),e.colours()+384)]))}
press(6);turn(2,-9);press(13);go(1);wait(2);assert(words().includes('HIGH'),'OCT+ takes it up');press(6);press(12);
// every knob at both ends, every octave, each LFO destination: finite, inside the limits; and after STOP it goes quiet
let pk=0;for(const s of[1,2])for(const oct of[-2,0,2])for(let z=0;z<16;z++){await boot();turn(2,s);for(let k=0;k<Math.abs(oct);k++)press(oct<0?12:13);go(2);for(let k=0;k<4;k++)turn(3+k,z>>k&1?170:-170);go(3);for(let k=0;k<3;k++)turn(3+k,z>>(3-k)&1?170:-170);press(3);turn(3,z%9);turn(4,170);turn(5,z%5);turn(6,z%7);e.go(1);
 for(let b=0;b<300;b++){const f=new Float32Array(e.memory.buffer,e.mix(256),512);for(const v of f){assert(Number.isFinite(v),`${name[s]} ${oct} ${z}`);pk=Math.max(pk,Math.abs(v))}}
 press(0);turn(4,-170);press(0);turn(5,-170);e.go(0);let end=0;for(let b=0;b<2600;b++){const f=new Float32Array(e.memory.buffer,e.mix(256),512);if(b>2500)for(const v of f)end=Math.max(end,Math.abs(v))}assert(end<.01,`${name[s]} ${oct} ${z}: still ${end}`)}
assert(pk<1);console.log('voices: the flute and the string, whole from a parent, finite and quiet at the end, peak '+pk.toFixed(2));
// LEVEL to 0 while it plays, and back: nothing that isn't a number, and it is heard again (Theo 2026-12-31: a string at 0 made a NaN, and the FM-1 went
// silent for good). Each species, on HOME's LEVEL and on MIX's
for(const page of[0,11])for(let s=0;s<4;s++){await boot();press(6);turn(2,-9);turn(2,s);press(10);go(page);const hear=b=>{let m=0;for(let k=0;k<b*14;k++){const f=new Float32Array(e.memory.buffer,e.mix(2048),4096);for(const v of f){assert(Number.isFinite(v),`${name[s]} at LEVEL 0 (${page?'MIX':'HOME'})`);m=Math.max(m,Math.abs(v))}}return m};
 hear(2);turn(3,-170);hear(6);turn(3,50);assert(hear(8)>.05,`${name[s]}: heard again after LEVEL 0 (${page?'MIX':'HOME'})`)}
console.log('voices: LEVEL to 0 and back, each species: finite, and heard again');
