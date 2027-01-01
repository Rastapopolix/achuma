// node tests/crow.mjs: crow, Just Friends and W/ (src/crow.c), on the engine as the browser has it: the lines it is sent, and what it says back.
import fs from 'fs';import assert from 'assert';
const R=44100,N=32,OUT=14;let e,now=0;const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));
const boot=async(here=1)=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(R,7);for(let k=0;k<80;k++)e.draw(.05);if(here)e.crow_is(1,1)};
const got=()=>{let s='';for(;;){const p=e.crow_buf(),m=new Uint8Array(e.memory.buffer);let t='';for(let i=p;m[i];i++)t+=String.fromCharCode(m[i]);if(!t)return s.split('\n').slice(0,-1);s+=t}};
const run=s=>{const l=[];for(let k=0;k<s*R/N;k++){e.mix(N);l.push(...got())}return l};
const say=s=>{const p=e.crow_say(),m=new Uint8Array(e.memory.buffer);for(let i=0;i<s.length;i++)m[p+i]=s.charCodeAt(i);e.crow_in_(p,s.length)};
const press=b=>{e.btn(b,1);e.btn(b,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},page=()=>{for(let n=0;e.page_now()!==OUT;n++){assert(n<5);press(5)}};
const words=()=>{e.draw(.01);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<500;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('||')[0]};
// a row of MIDI + CROW: 0 the host, 1 clock out, 2 sets key, 3 its channel, 4 crow's clock, 5 glide, 6 the note at 0 V, 7 and 8 its inputs
const set=(r,to)=>{e.btn(6,1);for(let k=0;k<10;k++)e.draw(.05);e.btn(6,0);turn(3,-20);turn(3,7);press(13);for(let k=0;k<40;k++)e.draw(.05);assert(words().startsWith('MIDI + CROW')||words().includes('MIDI + CROW'),words());turn(3,-20);turn(3,r);turn(4,to);assert.equal(e.lint(),0,words());press(12);press(12);assert.equal(e.menu_now(),0)};
await boot();press(10);assert.deepEqual(run(3),[],'nothing is sent until something uses it');press(10);
// CROW, 1+2: pitch then a pulse; its action sent once
page();turn(3,3);assert(words().includes('CROW'));press(10);let l=run(4);press(10);assert.equal(l[0],'crow.reset()');const n=l.filter(s=>s.includes('.volts='));assert(n.length>8);
assert(n[0].startsWith('output[1].volts=')&&n[0].includes('output[2].action=pulse(0.01,5) output[2]()'));for(const s of n.slice(1))assert.match(s,/^output\[1\]\.volts=-?\d+(\.\d+)? output\[2\]\(\)$/);
for(const s of n){const v=+s.match(/volts=(-?[\d.]+)/)[1]*12;assert(Math.abs(v-Math.round(v))<.02,'a semitone is a twelfth of a volt: '+s)}
// an envelope as long as the note; a trigger alone; glide; the note at 0 V
turn(4,2);press(10);l=run(2);press(10);assert(l.some(s=>/output\[2\]\.action=ar\(0\.002,[\d.]+,[\d.]+\) output\[2\]\(\)/.test(s)),l.join('\n'));turn(4,9);press(10);l=run(2);press(10);assert(l.length>3&&l.every(s=>/^(output\[4\]\.action=pulse\(0\.01,5\) )?output\[4\]\(\)$/.test(s)),l.join('\n'));
turn(4,-9);set(5,10);press(10);l=run(2);press(10);assert(l[0].startsWith('output[1].slew=0.25 output[1].volts='),l[0]);assert(!l.slice(1).some(s=>s.includes('slew')));const v0=+l[0].match(/volts=(-?[\d.]+)/)[1];set(6,12);press(10);l=run(2);press(10);assert(Math.abs(+l[0].match(/volts=(-?[\d.]+)/)[1]-v0+1)<.002,'an octave up at 0 V, a volt down');
// Just Friends: synth mode, every voice let go; W/: plucked; back to the FM-1: JF as it was
turn(3,1);press(10);l=run(.25);assert(l.some(s=>s.includes('ii.jf.mode(1)'))&&!l.some(s=>s.startsWith('ii.jf.play_voice(')),'nothing to it for the 0.3 s it wakes: '+l.join(' '));l=run(4);press(10);l.push(...run(.2));{const at={};for(const s of l){const m=s.match(/^ii\.jf\.play_voice\((\d),(-?[\d.]+),([\d.]+)\)$/);if(!m)continue;if(+m[3])at[m[1]]=m[2];else{assert.equal(m[2],at[m[1]],'let go at its own pitch, and only what it was told');delete at[m[1]]}}}{const on=new Set();let c=0;for(const s of l){const m=s.match(/^ii\.jf\.play_voice\((\d),(-?[\d.]+),([\d.]+)\)$/);if(!m)continue;c++;assert(+m[1]>=1&&+m[1]<=6);if(+m[3])on.add(m[1]);else on.delete(m[1])}assert(c>10);assert.equal(on.size,0,'none left held')}
turn(3,1);l=run(.1);assert(l.includes('ii.jf.play_voice(0,0,0) ii.jf.mode(0)')&&l.includes('ii.pullup(true) ii.wsyn.ar_mode(1)'),l.join('\n'));press(10);l=run(2);press(10);assert(l.length>3&&l.every(s=>/^ii\.wsyn\.play_voice\([1-4],-?[\d.]+,[\d.]+\)$/.test(s)),l.join('\n'));
turn(3,-9);run(.1);press(10);assert.deepEqual(run(2),[]);press(10);
// crow's clock: a pulse a sixteenth
set(4,3);press(10);l=run(5);press(10);assert(Math.abs(l.length-5*96*4/60)<=1.5&&l.every(s=>s.endsWith('output[3]()')),l.length+'');set(4,-9);
// IN 1 the clock: it waits for the pulses, and each is a step; RESET on IN 2 starts it over
set(7,1);l=run(.1);assert(l.includes("input[1].mode('change',1,0.1,'rising')"));press(10);const s0=e.now();run(2);assert.equal(e.now(),s0,'it waits');for(let k=0;k<20;k++){say('^^change(1,1)\n\r');run(.1)}assert.equal(e.now()-s0,20,'a pulse a step');say('^^change(1,0)\n\r');run(.1);assert.equal(e.now()-s0,20);
set(8,3);assert(run(.1).includes("input[2].mode('change',1,0.1,'rising')"));say('^^cha');say('nge(2,1)\n\r^^change(1,1)\n\r');run(.1);assert(e.now()<=1,'from the top '+e.now());
// IN 1 the key, by its volts, steady between two notes
set(7,1);assert(run(.1).includes("input[1].mode('stream',0.05)"));const key=()=>{e.btn(1,1);e.btn(1,0);const w=words().split('|'),k=w[w.indexOf('KEY')+1];page();return k};for(const[v,k]of[['0','C'],['0.0833','C#'],['1.0','C'],['0.5833','G'],['0.61','G'],['0.625','G'],['0.6667','G#'],['-0.0833','B'],['-1.25','A'],['4.99','C']]){say(`^^stream(1,${v})\r\n`);run(.05);assert.equal(key(),k,v)}
say('^^stream(1,)\n^^stream(9,1)\n^^change(\n^^stream(1,99999999999)\n'+'x'.repeat(64).slice(0,10)+'\n');run(.05);
set(7,-9);assert(run(.1).includes("input[1].mode('none')"));if(e.lights()&&0)press(10);
// the cable pulled while JF holds notes, and back: it is set up again
page();turn(3,4);run(.1);press(10);run(1);e.crow_is(0,1);assert.deepEqual(run(1).filter(s=>s.startsWith('ii.jf.play')),[]);e.crow_is(1,1);l=run(1);assert.equal(l[0],'crow.reset()');assert(l.some(s=>s.includes('ii.jf.mode(1)')));press(10);
// MONITOR: what is there, and the last each way
e.heard(0x92,60,100);e.btn(6,1);for(let k=0;k<10;k++)e.draw(.05);e.btn(6,0);turn(3,9);press(13);say('^^change(1,1)\n');run(.05);let w=words();assert.equal(e.lint(),0,w);assert(w.includes('C4 ON CH3')&&w.includes('CROW READY')&&w.includes('change(1,1)'),w);press(12);assert.equal(e.menu_now(),1);press(12);
// saved and back
set(4,2);set(5,4);set(7,2);e.save_open(1);press(7);for(let k=0;k<60;k++)e.draw(.05);const im=new Uint8Array(e.memory.buffer).slice(e.save_buf(),e.save_buf()+3840);await boot();new Uint8Array(e.memory.buffer).set(im,e.save_buf());assert.equal(e.save_open(1),1);page();assert(words().includes('JF'));l=run(.2);assert(l.some(s=>s.includes('jf.mode(1)'))&&l.some(s=>s.includes("input[1].mode('stream'")),l.join('\n'));
// two players on one output: it is marked
page();turn(3,-1);turn(4,-9);turn(1,1);turn(2,1);turn(3,3);turn(4,-9);e.btn(6,1);for(let k=0;k<10;k++)e.draw(.05);e.btn(6,0);turn(3,-20);turn(3,7);press(13);turn(3,4);w=words();assert.equal(e.lint(),0,w);assert(w.includes('1:!!')&&w.includes('4:-'),w);
// anything at all from crow, for a while
let h=5;for(let i=0;i<20000;i++){h=h*1103515245+12345>>>0;const c="^^change(1,1)^^stream(2,-0.5\n\r9.,"[(h>>>16)%33];say(c);if(i%9===0){e.mix(N);got()}}assert.equal(e.lint(),0);
console.log('crow: outputs, envelopes, triggers, glide, JF, W/, clock, inputs, monitor, saved: all passed');
