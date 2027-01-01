// node tests/scene.mjs [FOLDER: raw pictures]: SCEN, the scenes. The notes are read off the MIDI out; blocks of 32 samples, as the FM-1's.
import fs from 'fs';import assert from 'assert';
const O=process.argv[2],R=44100,N=32,S=R*15/96,W=[0,2,4,6,7,9,11,12],[HOME,CROSS,TRAY,KEPT,MIDI,SCENE]=[0,7,8,9,14,15],G=[6,4,4,2,3,1,8,9,9,9,9,9,5,5,5,5,0,0],mod=await WebAssembly.compile(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));let e,at,seen;
const M=()=>new Uint8Array(e.memory.buffer),boot=async(im,seed=7)=>{e=(await WebAssembly.instantiate(mod)).exports;e.boot(R,seed);e.new_tunes(seed*99);if(im)M().set(im,e.save_buf());e.save_open(1);for(let k=0;k<80;k++)e.draw(.05);at=0;seen=e.wired()};
const news=()=>{const w=new Uint32Array(e.memory.buffer,e.wire(),256),l=[];for(;seen!==e.wired();seen++){const m=w[seen&255];l.push({t:at,st:m&255,a:m>>8&255,b:m>>16&255})}return l};
const blk=()=>{const f=new Float32Array(e.memory.buffer,e.mix(N),2*N);for(const v of f)assert(Math.abs(v)<1);const l=news();at+=N;return l},play=s=>{const l=[];while(at<s*S-1e-6)l.push(...blk());return l};      // to that sixteenth
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)},go=p=>{for(let n=0;e.page_now()!==p;n++){assert(n<5);press(G[p])}};
const words=()=>{e.draw(.001);const p=e.lint_text(),m=M();let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c},says=w=>assert(words().includes(w),`${w}: ${words()}`),shot=n=>{if(O){wait(3);for(const d of[0,1]){e.set_day(d);const p=e.draw(0);fs.writeFileSync(`${O}/${n}${d?'-day':''}.raw`,Buffer.concat([M().slice(p,p+14400),M().slice(e.colours(),e.colours()+384)]))}e.set_day(0)}};
const key=(k,save)=>{if(save)e.btn(7,1);e.key_(W[k],1);e.key_(W[k],0);if(save)e.btn(7,0);e.draw(.02)},player=p=>{turn(1,-9);turn(1,p)},ons=l=>l.filter(m=>m.st>>4===9),lights=()=>[...M().slice(e.lights()+14,e.lights()+41)];
/* what is set, as the image has it: the first two parts, the rests, sends and LFOs; without the tempo's own byte if asked */
const image=()=>{wait(3);if(e.now()>=0)e.go(0);wait(2);press(7);wait(2);assert(e.save_due());const im=M().slice(e.save_buf(),e.save_buf()+3840);e.save_done(1);return im},parts=im=>{const q={};for(let a=12;a+4<=3840&&im[a];){const n=im[a+2]|im[a+3]<<8;assert(a+4+n<=3840);q[im[a]]=im.slice(a+4,a+4+n).join();a+=4+n}return q},state=()=>{const q=parts(image()),two=q[2].split(',').slice(0,16).filter((v,i)=>i%4<2);return[q[1],two,q[8],q[9],q[11]].join('|')};
const outs=n=>{go(MIDI);for(let p=0;p<4;p++){player(p);turn(3,n)}player(0)};

// two scenes: apart in their plants, players, knobs, octave, key and scale
const two=async()=>{await boot();outs(2);go(HOME);turn(4,20);go(SCENE);says('A WHITE KEY.');shot('scene-none');key(0,1);says('SCENE 1 KEPT');player(1);turn(2,1);go(HOME);player(0);turn(2,3);turn(4,-30);press(13);go(5);turn(3,4);turn(4,9);go(5);turn(4,-9);turn(5,3);go(3);turn(6,2);go(4);turn(4,30);go(17);turn(3,40);go(SCENE);key(1,1);says('SCENE 2 KEPT');assert.deepEqual(lights().filter((v,i)=>W.includes(i)),[1,2,0,0,0,0,0,0])};
await two();const b=state();key(0);says('SCENE 1');const a=state();assert.notEqual(a,b);key(1);assert.equal(state(),b,'stopped: at once, and whole');key(0);assert.equal(state(),a);shot('scene');
key(5);says('NOTHING IN IT');turn(0,-9);go(HOME);turn(0,14);go(SCENE);key(1);says('SCENE 2');go(HOME);says('110');turn(0,-14);
// on the bar: up to it the old one's notes, from it the new one's, whatever the block
const alone=async k=>{await two();key(k);press(10);at=0;return ons(play(64)).map(m=>[Math.round(m.t/S),m.st&15,m.a,m.b].join())};const A=await alone(0),B=await alone(1);assert(A.length>9&&B.length>9);assert.notDeepEqual(A,B);
const from=(l,x,y)=>l.filter(q=>+q.split(',')[0]>=x&&+q.split(',')[0]<y);
for(const[when,ask,to]of[[0,3,16],[0,15.9,16],[1,3,32],[2,20,64]]){await two();key(0);turn(3,when);press(10);at=0;let l=play(ask);key(1);l=ons([...l,...play(96)]).map(m=>[Math.round(m.t/S),m.st&15,m.a,m.b].join());assert.deepEqual(from(l,0,Math.min(to,64)),from(A,0,Math.min(to,64)),'the old one up to its bar');if(to<64)assert.deepEqual(from(l,to,64),from(B,to,64),`WHEN ${when}: the new one from ${to}`)}
// WHEN counts from the last one: 1 bar in, then two bars on
await two();key(0);press(10);at=0;play(3);key(1);play(20);e.draw(.02);turn(3,1);key(0);let l=ons(play(80)).map(m=>[Math.round(m.t/S),m.st&15,m.a,m.b].join());assert.deepEqual(from(l,22,48),from(B,22,48));assert.deepEqual(from(l,48,64),from(A,48,64),'32 sixteenths after 16');
// undo: one step however many came in; a keep and a clear too
await two();go(HOME);turn(3,-20);const mine=state();go(SCENE);key(0);key(1);key(0);key(1);assert.equal(state(),b);press(12,1);assert.equal(state(),mine,'back to what was there');press(0,1);assert.equal(state(),b,'and forward');
turn(6,1);says('CLEAR 2? AGAIN');wait(.5);turn(6,1);says('SCENE 2 CLEARED');key(1);says('NOTHING IN IT');press(12,1);key(1);says('SCENE 2');turn(6,2);wait(5);key(1);says('SCENE 2');turn(6,1);wait(.5);turn(6,-1);turn(6,1);says('AGAIN');wait(5);
key(0);turn(3,1);key(2,1);press(12,1);key(2);says('NOTHING IN IT');
// a plant that is composted: its player has pachanoi; undone, the plant again
const breed=(x,y,n)=>{go(CROSS);turn(3,-40);turn(3,x);turn(4,-40);turn(4,y);press(13);assert.equal(e.page_now(),TRAY);turn(2,n);press(13)};
await boot();outs(2);breed(0,2,3);go(HOME);const slot=()=>state().split('|')[1].split(',').map(Number);assert.equal(slot()[0],4);go(SCENE);key(0,1);go(HOME);turn(2,-9);turn(2,1);assert.equal(slot()[0],1);go(KEPT);press(11);says('COMPOSTED');go(SCENE);key(0);wait(.1);assert.equal(slot()[0],0);press(12,1);wait(.1);press(12,1);wait(2);go(SCENE);key(0);assert.equal(slot()[0],4,'undone, it is there');
go(KEPT);press(11);breed(1,3,1);go(HOME);turn(2,-9);go(SCENE);key(0);assert.equal(slot()[0],0,'another plant in its place is not it');
// a seedling of open pollination has to be kept first
await boot();player(1);turn(2,1);go(6);turn(3,1);press(10);at=0;for(let k=1;k<=80;k++){play(k);e.draw(.02)}go(SCENE);key(0,1);wait(.01);says('KEEP P');press(10);
// saved: the scenes, WHEN and the tunes of the species in them, whatever tunes the power-on made
await two();turn(3,2);key(0);const im=image();assert(parts(im)[14]);await boot(im,8);go(SCENE);says('4 BARS');key(1);assert.equal(state(),b);press(10);at=0;assert.deepEqual(ons(play(64)).map(m=>[Math.round(m.t/S),m.st&15,m.a,m.b].join()),B,'its species play the tunes they had');
// no scenes: the garden is as it always was
await boot();turn(4,9);assert(!parts(image())[14]);
// room: 24 plants and eight scenes of a few knobs; then scenes of every knob, until there is none left. The image always fits, and comes back whole
await boot();for(let k=0;k<24;k++)breed(k%4,(k*3+1)%4,k%8);go(HOME);for(let p=1;p<4;p++){player(p);turn(2,1+5*p)}go(SCENE);for(let k=0;k<8;k++){go(HOME);player(k&3);turn(4,3*k-9);turn(3,k-9);go(SCENE);key(k,1);says(`SCENE ${k+1} KEPT`)}shot('scene-full');console.log('24 plants and eight scenes: the scenes are',parts(image())[14].split(',').length-9,'bytes');
for(const p of[HOME,2,3,4,16]){go(p);for(let q=0;q<4;q++){player(q);turn(3,7+q);turn(4,7+q);turn(5,1);if(p!==HOME)turn(6,3)}}go(SCENE);let no=0;for(let k=0;k<8;k++){key(k,1);wait(.01);no+=words().includes('NO ROOM LEFT')}assert(no>0&&no<8);{const im2=image(),q=parts(im2);await boot(im2,3);assert.deepEqual(parts(image()),q)}
// and the other way: the scenes leave no room for a plant
await boot();player(1);turn(2,1);player(2);turn(2,1);player(3);turn(2,1);for(const p of[HOME,2,3,4,16]){go(p);for(let q=0;q<4;q++){player(q);turn(3,7+q);turn(4,7+q);turn(5,1);turn(6,3)}}go(SCENE);for(let k=0;k<8;k++)key(k,1);let kept=0;for(;kept<24;kept++){breed(kept%4,(kept*3+1)%4,kept%8);if(words().includes('FULL OF SCENES'))break}assert(kept>19&&kept<24,`${kept} plants beside eight of the longest scenes`);image();
// touched at random, with the sound running between: never two scenes at once, and always kept whole
let q=5;const rnd=n=>{q^=q<<13;q^=q>>>17;q^=q<<5;return(q>>>0)%n};await two();key(0);press(10);for(let k=0;k<4000;k++){const r=rnd(12);go(rnd(9)?SCENE:rnd(17));if(r<3)key(rnd(8));else if(r===3)key(rnd(8),1);else if(r<6)e.enc(rnd(7),rnd(9)-4);else if(r===6)press([12,0][rnd(2)],1);else if(r===7)press([10,11,13][rnd(3)]);else for(let j=rnd(200);j--;)blk();e.draw(.05);assert.equal(e.lint(),0,words())}
if(e.now()>=0)e.go(0);{const i1=image();await boot(i1,2);assert.deepEqual(parts(image()),parts(i1))}
console.log('scenes: kept, in on the bar, undone, saved, a composted plant and no room left');
