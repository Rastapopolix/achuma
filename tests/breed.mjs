// node tests/breed.mjs [folder]: no twins in a tray, GROW, held beats and open pollination, by the panel and by the engine. With a folder, it saves pages for tests/png.py.
import fs from 'fs';import assert from 'assert';const O=process.argv[2];
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
const M=()=>new Uint8Array(e.memory.buffer);let shots=0;
const see=i=>{const p=e.see(i),m=M();return{ribs:m[p],from:[...m.slice(p+3,p+12)],step:[...m.slice(p+12,p+48)],snd:[...m.slice(p+48,p+58)],kind:m[p+59],pale:m[p+60]|m[p+61]<<8,alt:[...m.slice(p+62,p+72)]}};
const raw=i=>Buffer.from(M().slice(e.plant(i),e.plant(i)+116)).toString('hex'),rib=(l,r)=>l.step.slice(r*4,r*4+4).map(v=>v&48?v&63:0).join();
const draw=(dt=.03)=>{const p=e.draw(dt);assert.equal(e.lint(),0,'words on the screen');return M().slice(p,p+14400)},shot=n=>{const f=draw(0);if(O)fs.writeFileSync(`${O}/b${String(shots++).padStart(2,'0')}-${n}.raw`,f)};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},HOME=0,PLANT=1,OPEN=6,CROSS=7,TR=8,KEPT=9,LAND=13,G=[6,4,4,2,0,1,8,9,9,9,9,9,5,5],go=p=>{for(let n=0;e.page_now()!==p;n++){assert(n<5);press(G[p])}},wait=()=>{for(let i=0;i<80;i++)draw()};
const start=s=>{e.go(0);e.boot(44100,s);draw(3)},pair=(a,b)=>{go(CROSS);turn(2,-40);turn(4,-40);turn(2,a);turn(4,b)},W=[0,2,4,6,7,9,11,12,14],said=()=>{const p=e.lint_text(),m=M();let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c};
const MOM=108,GROWN=109,WILD=110,TRAY=100;
// 1. twins: 400 trays of each pair, by the panel
start(5);for(const mut of[20,0]){pair(0,0);turn(5,mut?0:-20);let t=0,n=0,by=[];for(let a=0;a<4;a++)for(let b=a;b<4;b++){pair(a,b);let c=0;for(let i=0;i<400;i++){go(CROSS);press(13);const l=[...Array(8).keys()].map(k=>{const q=see(TRAY+k);return q.kind+'/'+[...Array(q.ribs).keys()].map(r=>rib(q,r)).join('|')}),w=new Set(l).size<8;c+=w;n++}t+=c;by.push((c/4).toFixed(1))}
 console.log(`  mutation ${mut}: ${(100*t/n).toFixed(2)}% of trays with twins (${by.join(' ')})`);if(mut)assert.equal(t,0);else assert(100*t/n<4)}
// 2. GROW: from the mother to the seedling, one beat at a time, each with its own plant's sound
for(let s=0;s<600;s++){const a=s%4,b=(s*7+1)%4;e.founder(a,a);e.founder(b,b);e.cross(a,b,20,s*31+7,20);e.cross(b,a,21,s*17+3,20);const m=see(20),c=see(21),t=e.graft(20,21,0,GROWN);assert.equal(t,Math.max(m.ribs,c.ribs));assert.equal(raw(GROWN),raw(20));let was=m.ribs;
 for(let k=1;k<=t;k++){e.graft(20,21,k,GROWN);const g=see(GROWN);assert(Math.abs(g.ribs-was)<=1,'its length by one beat');was=g.ribs;if(k===t){assert.equal(raw(GROWN),raw(21));break}
  assert.equal(g.kind&3,0);const any=[...Array(g.ribs).keys()].some(r=>rib(r<k?c:m,r)!=='0,0,0,0');for(let r=0;r<g.ribs;r++){const q=r<Math.min(k,c.ribs)?c:m;if(any)assert.equal(rib(g,r),rib(q,r),`beat ${r} at ${k} of ${t}`);assert.deepEqual(g.pale>>r&1?g.alt:g.snd,q.snd,'its own sound')}}}
// 3. held beats: every seedling plays them, unmutated, on their own beat or the last
start(9);turn(5,0);let far=0;for(let q=0;q<300;q++){const a=q%4,b=(q>>2)%4;pair(a,b);const m=see(a),r1=q%m.ribs,r2=(q*5+2)%m.ribs;e.key_(W[r1],1);if(r2!==r1)e.key_(W[r2],1);if(q===9)shot('held');press(13);assert.equal(e.page_now(),TR);
 for(let k=0;k<8;k++){const c=see(TRAY+k),all=[...Array(c.ribs).keys()].map(r=>rib(c,r));for(const r of new Set([r1,r2])){if(r<c.ribs)assert.equal(all[r],rib(m,r),`beat ${r} of ${a} x ${b}, held ${r1} ${r2}, seedling ${k} has ${c.ribs}, kind ${c.kind}`);else{far++;assert(all.includes(rib(m,r)),`beat ${r} moved in`)}}}}
pair(2,1);e.key_(W[0],1);e.key_(W[1],1);e.key_(W[2],1);assert(said()!==null);draw();assert(said().includes('TWO AT MOST'));let L=e.lights();assert.deepEqual([0,1,2,5].map(r=>M()[L+14+W[r]]),[2,2,1,0]);turn(2,1);L=e.lights();assert.equal(M()[L+14],1,'another mother lets go');
// the knob on TRAY, by the panel: words, picture, and that keeping keeps the whole seedling
start(4);pair(2,3);press(13);press(10);const whole=raw(TRAY);wait();shot('grown-all');turn(4,-1);draw();assert(/\|\d\/\d\|OCT/.test(said()),said());turn(4,-2);wait();shot('grown-part');assert.notEqual(raw(GROWN),whole);turn(4,-20);draw();assert(said().includes('|NONE|'));assert.equal(raw(GROWN),raw(2));wait();shot('grown-none');turn(4,3);press(13);assert.equal(raw(4),whole,'kept whole');draw();assert(said().includes('|ALL|'),said());
for(const go_ of[()=>turn(3,1),()=>e.enc(2,1),()=>e.key_(9,1)]){turn(4,-2);draw();assert(!said().includes('|ALL|'));go_();draw();assert(said().includes('|ALL|'),'another seedling is whole: '+said())}

// 4. open pollination
const run=(bars,f)=>{const end=e.now()+bars*16;let c=0;while(e.now()<end){assert(c<1e5,'it plays');e.mix(1024);if(!(c++&1))draw(.046);f&&f()}},wild=()=>[0,1,2,3].map(p=>raw(WILD+p)).join();
start(6);go(OPEN);turn(3,1);draw();assert(said().includes('NEEDS 2 PLAYING'));press(10);let w=wild();run(9);assert.equal(wild(),w,'one plant alone changes nothing');press(10);
for(let p=1;p<4;p++){turn(1,1);turn(2,1+p)}wait();turn(3,-3);press(10);w=wild();run(20);assert.equal(wild(),w,'off: nothing');press(10);turn(3,1);wait();shot('open');press(10);
let at=[],prev=wild();run(33,()=>{const x=wild();if(x!==prev){at.push(e.now());prev=x}});assert.equal(at.length,8);for(const s of at)assert(s%64>=60,`it comes in on the bar: step ${s}`);
for(let p=0;p<4;p++){const l=see(WILD+p);assert(l.ribs>=4&&l.ribs<=9)}turn(1,-4);wait();shot('open-seed');go(LAND);wait();shot('open-land');go(HOME);wait();shot('open-home');assert(said().includes('SEEDLING'));
// it is kept only when asked, and undo has the last two, then what the hand did
const one=raw(WILD);go(OPEN);press(13);draw();assert(said().includes('KEPT, NO. 1'),said());assert.equal(raw(4),one);press(10);
go(LAND);press(10);run(24);press(10);prev=wild();press(12,1);const u1=wild();press(12,1);const u2=wild();assert(u1!==prev&&u2!==u1);press(12,1);go(HOME);wait();assert(!said().includes('NO. 1'),'the third undoes the keep: '+said());
go(OPEN);press(11);wait();go(HOME);draw();assert(!said().includes('SEEDLING'),'composted: back to what it had');
// PRESETS leaves a seedling for the bench, and four players for a long time stay in range
start(8);press(10);for(let p=0;p<4;p++){turn(2,1+p);turn(1,1)}go(OPEN);turn(3,1);let pk=0;for(let k=0;k<9000;k++){const p=e.mix(1024);if(k%2)draw(.046);if(k%7===0){const f=new Float32Array(e.memory.buffer,p,2048);for(const v of f){assert(Number.isFinite(v));pk=Math.max(pk,Math.abs(v))}}}assert(pk<1,'peak '+pk);go(PLANT);turn(1,-4);turn(2,1);turn(2,-9);wait();assert(said().includes('PACHANOI'),said());
console.log(`ok: grown a beat at a time, held beats heard (${far} moved in to a shorter plant), pollinated on the bar at ${at.join(' ')}, peak ${pk.toFixed(2)}`);
