// node tests/own.mjs: OWN, a phrase of your own as a parent. Notes are read off the MIDI out; blocks of 32 samples, as the FM-1's.
import fs from 'fs';import assert from 'assert';
const R=44100,N=32,OWN=10,OUT=13,CROSS=7,SCALE=5,DRAFT=115,mod=await WebAssembly.compile(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));let e,at,seen;
const M=()=>new Uint8Array(e.memory.buffer),boot=async()=>{e=(await WebAssembly.instantiate(mod)).exports;e.boot(R,7);for(let k=0;k<80;k++)e.draw(.05);at=0;seen=e.wired()};
const news=()=>{const w=new Uint32Array(e.memory.buffer,e.wire(),256),l=[];for(;seen!==e.wired();seen++){const m=w[seen&255];l.push({t:at,st:m&255,a:m>>8&255,b:m>>16&255})}return l};
const blk=()=>{const f=new Float32Array(e.memory.buffer,e.mix(N),2*N);for(const v of f)assert(Math.abs(v)<1);const l=news();at+=N;return l},run=s=>{const l=[];for(let k=0;k<s*R/N;k++)l.push(...blk());return l};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},page=(p,b)=>{for(let n=0;e.page_now()!==p;n++){assert(n<5);press(b)}},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)};
const words=()=>{e.draw(.01);const p=e.lint_text(),m=M();let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c},ons=l=>l.filter(m=>m.st>>4===9);
const steps=s=>{const q=e.plant(s),m=M(),h=c=>[...m.slice(q+c*58+2+9,q+c*58+2+9+36)],n=m[q]*4;assert.equal(m[q],m[q+58]);return{n,a:h(0).slice(0,n),b:h(1).slice(0,n),raw:[...m.slice(q,q+116)].join()}};
const start=async(out=2)=>{await boot();page(OUT,5);turn(3,out);page(OWN,9);turn(0,9);assert.equal(e.page_now(),OWN)},type=(...l)=>l.forEach(k=>k===null?turn(3,1):e.key_(k,1)),S=R*15/96;

// stopped: a step a key, a click is a rest; both copies alike; LOUD, BEATS and BODY
await start();assert(words().includes('PLAY THE KEYS.'));press(13);assert(words().includes('NOTHING TO KEEP'));type(9,null,12,null,16);let q=steps(DRAFT);assert.equal(q.n,16);assert.deepEqual(q.a,q.b);assert.deepEqual(q.a.map(v=>v>>4),[2,0,2,0,2,...Array(11).fill(0)]);
assert.equal(ons(run(.1)).length,1,'a key is heard at once');press(12);turn(4,1);assert.equal(steps(DRAFT).a[4]>>4,3);turn(4,-3);assert.equal(steps(DRAFT).a[4]>>4,0,'OFF is a rest');turn(4,3);const five=steps(DRAFT).a[4];turn(5,2);assert.equal(steps(DRAFT).n,24);turn(5,-9);assert.equal(steps(DRAFT).n,16);assert.equal(steps(DRAFT).a[4],five);
const sounds=[0,1,2,3].map(b=>{turn(6,-9);turn(6,b);return[...M().slice(e.plant(DRAFT)+48,e.plant(DRAFT)+58)].join()});assert.equal(new Set(sounds).size,4);turn(6,-9);
// every key, in every key and scale: its own note where the scale has it, else the nearest scale note below
let tried=0;const was=e.now();for(let key=0;key<12;key++)for(let sc=0;sc<24;sc++){page(SCALE,1);turn(3,-12);turn(3,key);turn(5,-30);turn(5,sc);wait(2);const L=[...M().slice(e.lights()+14,e.lights()+41)];page(OWN,9);turn(0,9);wait(.1);const lit=[...M().slice(e.lights()+14,e.lights()+41)];
 for(let k=0;k<27;k++){news();run(.01);e.key_(k,1);const n=ons(run(.002));assert.equal(n.length,1);let w=k;const on=pc=>{for(let j=0;j<27;j++)if((j+5)%12===pc)return lit[j]>0};while(!on((w+5+120)%12))w--;assert.equal(n[0].a%12,(w+5+120)%12,`key ${key} scale ${sc}: key ${k} played ${n[0].a}`);tried++}}
// played: what was typed, on its steps, round and round; another player's page has its own plant back
await start();type(9,null,12,null,16,null,null,14);run(.01);at=0;press(10);let l=ons(run(8*S/R*4-.01)),grid=l.map(m=>Math.round(m.t/S));assert.deepEqual(grid.slice(0,8),[0,2,4,7,16,18,20,23]);assert.equal(l[4].a,l[0].a);
press(6);run(2);const own=ons(run(4)).map(m=>m.a);page(OWN,9);turn(0,9);run(2);const again=new Set(ons(run(4)).map(m=>m.a));assert.equal(again.size,4,'the phrase, on OWN');assert(own.length>8&&own.some(n=>!again.has(n)),'its own plant on HOME');
// playing: a key goes on the nearest sixteenth, is heard once then, and comes round
for(const[off,step]of[[.1,20],[.4,20],[.6,21],[.95,21]]){await start();type(9);run(.01);at=0;press(10);const l0=[];while(at<(20+off)*S)l0.push(...ons(blk()));e.key_(12,1);const live=ons(run(1.5*S/R)).filter(m=>m.a!==l0[0].a);assert.equal(live.length,1,`${off}: once, now: ${live.length}`);assert(live[0].t-(20+off)*S<2*N+1);assert.equal(steps(DRAFT).a[step%16]>>4,2,`${off}: on ${step}`);
 const nx=ons(run(24*S/R)).filter(m=>m.a!==l0[0].a);assert(nx.length&&nx.length<3);assert.equal(Math.round(nx[0].t/S),step+16)}
// composted, undone: a run of keys is one step
wait(2);const full=steps(DRAFT).raw;press(11);assert(words().includes('PLAY THE KEYS.'));press(12,1);assert.equal(steps(DRAFT).raw,full);await start();type(9,12,14);wait(2);press(12,1);assert(words().includes('PLAY THE KEYS.'),'undone in one');press(0,1);assert.equal(steps(DRAFT).a.filter(v=>v).length,3,'redone');
// kept: a plant like any other, saved with the garden, and a parent
turn(5,2);const made=steps(DRAFT).raw;press(13);assert(words().includes('KEPT, NO. 1'));assert.equal(steps(4).raw,made);page(9,9);wait(2);assert(words().includes('YOUR OWN'));
e.save_open(1);press(7);wait(3);const im=M().slice(e.save_buf(),e.save_buf()+3840);await boot();M().set(im,e.save_buf());assert.equal(e.save_open(1),1);assert.equal(steps(4).raw,made);page(9,9);wait(2);assert(words().includes('YOUR OWN'));
let mine=0,all=0;for(let s=1;s<=4000;s++){const f=s%4,a=s&4?[4,f]:[f,4],w=s&4?0:1;e.cross(a[0],a[1],20,s*7919,0);const k=e.see(20),m=M().slice(k,k+12);for(let r=0;r<Math.min(m[0],6);r++){all++;mine+=m[3+r]===w}}const pc=100*mine/all;assert(pc>40&&pc<62,'a child of a species plays '+pc.toFixed(0)+'% of your beats');
e.cross(4,4,20,99,0);assert.deepEqual(steps(20).a.map(v=>v&63),steps(4).a,'with itself it breeds true');
// a player that has never had a plant, on an empty OWN while the others play
await boot();press(10);turn(1,1);page(OWN,9);turn(0,9);for(let k=0;k<40;k++){run(.02);e.draw(.02)}assert(words().includes('PLAY THE KEYS.'));e.key_(9,1);run(1);e.draw(.02);assert(!words().includes('PLAY THE KEYS.'));press(6);run(1);e.draw(.02);
console.log(`own: ${tried} keys on the note they show, typed and played in time, kept, saved; a child of a species plays ${pc.toFixed(0)}% of your beats`);
