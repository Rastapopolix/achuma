// node tests/tunes.mjs: the four species' tunes. New each time new_tunes is asked, in the species' character; a garden brings back those it was playing.
import fs from 'fs';import assert from 'assert';
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e;const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(44100,7);for(let k=0;k<80;k++)e.draw(.05)};
const M=()=>new Uint8Array(e.memory.buffer),raw=i=>[...M().slice(e.plant(i),e.plant(i)+116)],press=b=>{e.btn(b,1);e.btn(b,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))};
// what a species plays by itself, as MIDI: [step, note] over its ribs
const NAME=['pachanoi','scopulicola','bridgesii','peruvianus'],heard=(i)=>{e.go(0);e.play(0,i,1);let seen=e.wired(),l=[];e.go(1);const T=[24,20,20,32][i];while(e.now()<T-1){e.mix(256);const w=new Uint32Array(e.memory.buffer,e.wire(),256);for(;seen!==e.wired();seen++){const m=w[seen&255];if((m&0xF0)===0x90)l.push([e.now(),m>>8&255])}}e.go(0);e.mix(256);return l};
await boot();const old=[0,1,2,3].map(raw);for(let n=0;e.page_now()!==14&&n<5;n++)press(5);turn(3,2);const base=[0,1,2,3].map(heard),span=l=>Math.max(...l.map(x=>x[1]))-Math.min(...l.map(x=>x[1]));
const out=[];for(let i=0;i<4;i++){const tunes=new Set(),N=[],P=[],W=[];for(let s=1;s<=250;s++){e.new_tunes(s*7919);const l=heard(i);tunes.add(l.join());N.push(l.length);P.push(new Set(l.map(x=>x[1])).size);W.push(span(l));assert.equal(l[0]?.[0],0,NAME[i]+' starts on the beat');}
 const mean=a=>a.reduce((x,y)=>x+y)/a.length;assert(tunes.size>=240,`${NAME[i]}: ${tunes.size} tunes of 250`);assert(Math.min(...P)>=3,NAME[i]+': three notes at least');assert(Math.abs(mean(N)/base[i].length-1)<.35,`${NAME[i]}: ${mean(N)} notes, ${base[i].length} of old`);
 out.push(`${NAME[i]}: ${tunes.size} tunes, ${Math.min(...N)}-${Math.max(...N)} notes (old ${base[i].length}), ${Math.min(...P)}-${Math.max(...P)} pitches, span ${mean(W).toFixed(0)} (old ${span(base[i])})`)}
// a species' looks and sound are its own: only the notes are new
await boot();e.new_tunes(5);const now=[0,1,2,3].map(raw);now.forEach((p,i)=>{assert.notDeepEqual(p,old[i]);assert.equal(p[0],old[i][0],'its ribs')});e.new_tunes(5);assert.deepEqual([0,1,2,3].map(raw),now,'the same seed, the same tunes');
// kept: what plays comes back as it was; the others are new
const image=()=>M().slice(e.save_buf(),e.save_buf()+3840),load=im=>{M().set(im,e.save_buf());return e.save_open(1)};
e.save_open(0);turn(1,1);turn(2,2);e.draw(.05);const first=image();e.save_open(1);press(7);e.draw(.05);const im=image();assert.notDeepEqual(im,first);const plays=new Set([0]);{const d=im;for(let a=12;d[a];){const n=d[a+2]|d[a+3]<<8;if(d[a]===10){for(let k=0;k<n;k+=5)plays.add(d[a+4+k])}a+=4+n}}assert(plays.size===2,'two species play');
await boot();e.new_tunes(99);const fresh=[0,1,2,3].map(raw);assert.equal(load(im),1);for(let i=0;i<4;i++)assert.deepEqual(raw(i),plays.has(i)?now[i]:fresh[i],NAME[i]+(plays.has(i)?' comes back':' is new'));
// an older garden, from before: the tunes it had
await boot();e.new_tunes(99);const g1=fs.readFileSync(new URL('garden-1.bin',import.meta.url));assert.equal(load(g1),1);{const back=[0,1,2,3].filter(i=>String(raw(i))===String(old[i]));assert(back.length>=1,'an older garden sounds as it did');for(let a=12;g1[a];a+=4+(g1[a+2]|g1[a+3]<<8))if(g1[a]===2)for(let p=0;p<4;p++){const d=a+4+4*p;if(g1[d+1]&&g1[d]<4)assert(back.includes(g1[d]),NAME[g1[d]]+' was playing')}}
console.log('tunes: '+out.join('\n       '));
