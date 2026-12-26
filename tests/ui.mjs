// node tests/ui.mjs [folder]: the panel. Every value of every knob on every page passes lint() (text off the screen, touching, drawn over), the
// buttons do what they say, and undo brings back what was there. With a folder, it saves the pages for tests/png.py.
import fs from 'fs';import assert from 'assert';const O=process.argv[2];
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
const M=()=>new Uint8Array(e.memory.buffer);e.boot(44100,7);let shots=0,seen=0;const bad=new Map();
const draw=(dt=0)=>{const p=e.draw(dt);return M().slice(p,p+14400)};
const check=(w)=>{seen++;const f=draw(0);if(f.some(v=>(v&7)>5||v>>3>4))throw Error('ink '+w);const b=e.lint();if(b){let p=e.lint_text(),s=[],m=M();for(let i=0,c='';i<250;i++){const ch=m[p+i];if(ch)c+=String.fromCharCode(ch);else if(c){s.push(c);c=''}}const k=w.replace(/\d+/g,'n')+' '+b;if(!bad.has(k))bad.set(k,w+' | '+s.join(' / '))}return f};
const shot=n=>{const f=check('shot '+n);if(O)fs.writeFileSync(`${O}/${String(shots++).padStart(2,'0')}-${n}.raw`,f)};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0)},wait=t=>{for(let k=0;k<t*20;k++)draw(.05)},go=p=>{while(e.page_now()!==p)e.enc(0,p>e.page_now()?1:-1)},beats=n=>{for(let k=0;k<n*14;k++)e.mix(2048)};
for(const t of[.5,1,.5,.19]){draw(t);if(O){const f=draw(0);fs.writeFileSync(`${O}/${String(shots++).padStart(2,'0')}-boot.raw`,f)}}assert.equal(e.lint(),0);wait(.2);
const crosses=()=>{go(1);press(1);assert.equal(e.page_now(),2)};
// PLNT: each species, each player, each knob over its whole range, playing and not
shot('plant');for(const playing of[0,1]){if(playing){press(10);beats(3)}for(let s=0;s<4;s++){for(let k=0;k<4;k++){for(let v=0;v<110;v+=playing?9:1){e.enc(3+k,-(playing?9:1));check(`PLNT ${s} knob ${k}`)}for(let v=0;v<105;v+=5){e.enc(3+k,5);check(`PLNT ${s} knob ${k}`)}for(let v=0;v<50;v+=5)e.enc(3+k,-5)}wait(2);check('PLNT '+s);if(playing)beats(1);if(playing)shot('plant'+s);e.enc(2,1)}for(let i=0;i<4;i++)e.enc(2,-1)}
// CROS: every pair, every amount of mutation
go(1);shot('cross');for(let a=0;a<5;a++){for(let b=0;b<5;b++){check('CROS pair');e.enc(1,1)}for(let b=0;b<5;b++)e.enc(1,-1);e.enc(2,1)}for(let v=0;v<=100;v++){e.enc(5,-1);check('CROS mut')}for(let v=0;v<=100;v++){e.enc(5,1);check('CROS mut')}for(let v=0;v<80;v++)e.enc(5,-1);wait(2);for(let i=0;i<4;i++)e.enc(2,-1);e.enc(2,1);e.enc(2,1);for(let i=0;i<4;i++)e.enc(1,-1);e.enc(1,1);
// TRAY: forty sowings, each seedling chosen; keep, compost, undo
for(let r=0;r<40;r++){go(1);e.enc(2,r%2?1:-1);press(1);if(e.page_now()!==2)continue;for(let k=0;k<8;k++){check('TRAY');e.enc(2,1)}}
go(1);for(let i=0;i<5;i++){e.enc(2,-1);e.enc(1,-1)}e.enc(2,1);e.enc(2,1);e.enc(1,1);press(1);beats(4);e.enc(2,1);e.enc(2,1);wait(2);const before=check('TRAY');press(1);wait(2);shot('tray-kept');press(12,1);wait(2);{const a=check('TRAY'),d=[...a.keys()].filter(i=>a[i]!==before[i]).map(i=>[i%120,i/120|0,before[i],a[i]].join(','));assert.equal(d.length,0,'undo a keep: '+d.slice(0,12).join(' | '))};press(11);wait(2);press(1);wait(.1);shot('tray');wait(2);
for(let i=0;i<30;i++){go(1);press(1);press(1);check('TRAY keep');wait(.1)}wait(2);shot('tray-full');
// a tray of each pair, to look at
for(const[a,b]of[[0,0],[1,1],[2,2],[3,3],[0,1],[0,3],[2,3],[1,3],[2,0]]){go(1);for(let i=0;i<30;i++){e.enc(2,-1);e.enc(1,-1)}for(let i=0;i<a;i++)e.enc(2,1);for(let i=0;i<b;i++)e.enc(1,1);press(1);wait(2);shot('pair')}
// the three rare kinds and all their mixtures, in the tray, large and in the landscape
go(1);for(let i=0;i<30;i++){e.enc(2,-1);e.enc(1,-1)}e.enc(2,1);e.enc(2,1);press(1);
const set=(q,k)=>{const m=M();m[q+1]=k;m[q+59]=k&3};for(let k=0;k<8;k++)set(e.plant(100+k),k);wait(2);shot('kinds');for(let k=0;k<8;k++){check('TRAY kinds');e.enc(2,1)}
go(0);press(12);press(13);wait(2);const kept=[...Array(24).keys()].map(i=>e.plant(4+i)),old=kept.map(q=>[M()[q+1],M()[q+59]]);for(const k of[1,2,4,5,6,7]){for(const q of kept)set(q,k);e.play(0,6+k,1);for(let v=0;v<8;v++){beats(1);check('PLNT kind')}shot('kind'+k)}
kept.forEach((q,i)=>set(q,[1,2,4,1,2,4][i%6]));go(3);wait(2);shot('land-kinds');kept.forEach((q,i)=>{M()[q+1]=old[i][0];M()[q+59]=old[i][1]});go(0);
// the kept plants on PLNT, long numbers and all
go(0);for(let i=0;i<30;i++){check('PLNT kept');e.enc(2,1);beats(1)}shot('kept');for(let p=0;p<4;p++){e.enc(1,1);check('PLNT player');shot('player');e.enc(2,1);check('PLNT player');beats(1)}
// LAND: all four knobs, day and night
go(3);wait(2);shot('land');press(5,1);shot('land-day');press(5,1);for(let k=0;k<4;k++){for(let v=0;v<170;v++){e.enc(3+k,-1);check(`LAND ${k}`)}for(let v=0;v<170;v++){e.enc(3+k,1);check(`LAND ${k}`)}}for(let v=0;v<104;v++)e.enc(3,-1);shot('land-knobs');
for(let k=0;k<27;k++){for(const p of[0,1,3]){go(p);e.key_(k,1);check('key')}}for(const b of[0,1,2,3,4,5,6,8,9,10,11,12,13])for(let p=0;p<4;p++){go(p);press(b);check(`button ${b} on ${p}`);press(b,1);check(`SAVE + button ${b} on ${p}`)}
// the install page's picture never fails to draw
if(O)for(const[n,...a]of[['install-half',.5,0,0,0],['install-done',1,1,0,0],['install-failed',.6,0,1,0]]){const p=e.install(...a);fs.writeFileSync(`${O}/${shots++}-${n}.raw`,M().slice(p,p+14400))}
// the sound stays inside its limits with the echo on and four players
e.boot(44100,3);draw(3);press(10);for(let p=0;p<4;p++){e.enc(2,1);e.enc(2,1);e.enc(1,1)}let pk=0;for(let k=0;k<600;k++){const p=e.mix(2048),f=new Float32Array(e.memory.buffer,p,4096);for(const v of f){assert(Number.isFinite(v));pk=Math.max(pk,Math.abs(v))}}assert(pk<1,'peak '+pk);
console.log(`${seen} screens looked at, ${bad.size} kinds with a fault, peak with four players ${pk.toFixed(2)}`);for(const[k,v]of bad)console.log('  ',k,'|',v);if(bad.size)process.exitCode=1;
