// node tests/ui.mjs [folder]: the panel. Every value of every knob on every page passes lint() (text off the screen, touching, drawn over), the
// buttons follow Tessera's grammar, and undo brings back what was there. With a folder, it saves the pages for tests/png.py.
import fs from 'fs';import assert from 'assert';const O=process.argv[2];
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
const M=()=>new Uint8Array(e.memory.buffer);e.boot(44100,7);let shots=0,seen=0;const bad=new Map();
const cols=()=>new Uint8Array(e.memory.buffer,e.colours(),384);const draw=(dt=0)=>{const p=e.draw(dt);return M().slice(p,p+14400)};
const check=(w)=>{seen++;const f=draw(0);if(f.some(v=>v>127||(v>>3&7)>4||v===(v&56)+3))throw Error('ink '+w);const b=e.lint();if(b){let p=e.lint_text(),s=[],m=M();for(let i=0,c='';i<250;i++){const ch=m[p+i];if(ch)c+=String.fromCharCode(ch);else if(c){s.push(c);c=''}}const k=w.replace(/\d+/g,'n')+' '+b;if(!bad.has(k))bad.set(k,w+' | '+s.join(' / '))}return f};
const shot=n=>{const f=check('shot '+n);if(O)fs.writeFileSync(`${O}/${String(shots++).padStart(2,'0')}-${n}.raw`,Buffer.concat([f,cols()]))};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0)},wait=t=>{for(let k=0;k<t*20;k++)draw(.05)},beats=n=>{for(let k=0;k<n*14;k++)e.mix(2048)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))};
const [HOME,PLANT,TONE,ENV,LFO,SCALE,OPEN,CROSS,TRAY,KEPT,OWN,GRAFT,MIX,LAND,MIDI,SCENE,ECHO,VERB]=Array(18).keys(),G=[6,4,4,2,3,1,8,9,9,9,9,9,5,5,5,5,0,0],NAME=['HOME','PLNT','TONE','ENV','LFO','SCALE','OPEN','CROS','TRAY','KEPT','OWN','GRFT','MIX','LAND','OUT','SCEN','ECHO','RVRB'],go=p=>{for(let n=0;e.page_now()!==p;n++){assert(n<5,'reached '+NAME[p]);press(G[p])}};
const words=()=>{const p=e.lint_text(),m=M();let c='';for(let i=0;i<380;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.replace(/\|\|+.*/,'|').split('|')},pair=(a,b)=>{go(CROSS);turn(2,-40);turn(4,-40);turn(2,a);turn(4,b)},sow=()=>{press(13);assert.equal(e.page_now(),TRAY)};
for(const t of[.5,1,.5,.19]){draw(t);if(O){const f=draw(0);fs.writeFileSync(`${O}/${String(shots++).padStart(2,'0')}-boot.raw`,Buffer.concat([f,cols()]))}}assert.equal(e.lint(),0);wait(.2);
// the grammar. A button opens its group on the page last used there; again, the next, and round. SELECT stops at the ends. The place and the tabs say where you are
assert.equal(e.page_now(),HOME);for(const b of new Set(G)){const l=G.flatMap((g,p)=>g===b?[p]:[]);press(6);press(b);assert.equal(e.page_now(),l[0],'its first page first');
 for(let k=0;k<l.length;k++){assert.equal(e.page_now(),l[k]);wait(2);const w=words();const all=l.reduce((n,p)=>n+NAME[p].length*6+4,-4)<=119;if(b!==6)for(const p of l)if(all||p===l[k])assert(w.includes(NAME[p]),`tab ${NAME[p]} on ${NAME[l[k]]}: ${w}`);assert.equal(w.includes(`${k+1}/${l.length}`),l.length>1,`place on ${NAME[l[k]]}: ${w}`);assert.equal(M()[e.lights()+b],2,'its button is lit');press(b)}
 assert.equal(e.page_now(),l[0],'the button goes round');if(b===6)continue;turn(0,20);assert.equal(e.page_now(),l.at(-1),'SELECT stops at the last');press(6);press(b);assert.equal(e.page_now(),l.at(-1),'the page last used');turn(0,-20);assert.equal(e.page_now(),l[0],'and at the first')}
press(6);
for(const p of[HOME,PLANT,CROSS,LAND]){go(p);turn(1,-9);turn(1,1);go(MIX);check('MIX player');go(p);turn(1,-9)}
press(6);turn(0,4);assert(draw()&&words().includes('100'),'SELECT on HOME is the tempo');turn(0,-4);
// every knob of every page over its whole range, playing and not, for each species
shot('home');for(const playing of[0,1]){if(playing){press(10);beats(3)}for(const p of[HOME,PLANT,TONE,ENV,ECHO,SCALE,OPEN,MIX,LAND,MIDI,LFO,VERB])for(let s=0;s<(p<4?4:1);s++){go(HOME);turn(2,-9);turn(2,s);go(p);for(let k=0;k<4;k++){const d=playing?9:1;for(let v=0;v<170;v+=d){e.enc(3+k,-d);check(`${NAME[p]} knob ${k}`)}for(let v=0;v<170;v+=5){e.enc(3+k,5);check(`${NAME[p]} knob ${k}`)}for(let v=0;v<50;v+=5)e.enc(3+k,-5)}go(OPEN);turn(3,-9);go(p);wait(2);check(NAME[p]);if(playing){beats(1);if(!s||p<TONE)shot(NAME[p]+s)}}}
go(LAND);turn(3,-170);turn(3,56);turn(4,-20);turn(4,2);turn(5,-9);turn(6,-170);turn(6,80);go(ECHO);turn(5,-170);turn(5,55);
// CROS: every pair, every amount of mutation
for(let a=0;a<4;a++)for(let b=0;b<4;b++){pair(a,b);check('CROS pair')}for(let v=0;v<=100;v++){e.enc(5,-1);check('CROS mut')}for(let v=0;v<=100;v++){e.enc(5,1);check('CROS mut')}turn(5,-80);wait(2);shot('cross');
// TRAY: forty sowings, each seedling chosen; keep, compost, undo, and back
for(let r=0;r<40;r++){pair(r%4,(r>>2)%4);sow();for(let k=0;k<8;k++){check('TRAY');e.enc(2,1)}}
pair(2,1);sow();beats(4);turn(2,2);wait(2);const before=check('TRAY');press(13);wait(2);shot('tray-kept');press(12,1);wait(2);{const a=check('TRAY'),d=[...a.keys()].filter(i=>a[i]!==before[i]).map(i=>[i%120,i/120|0,before[i],a[i]].join(','));assert.equal(d.length,0,'undo a keep: '+d.slice(0,12).join(' | '))}press(11);wait(2);press(13);wait(.1);shot('tray');wait(2);press(12);assert.equal(e.page_now(),CROSS,'OCT- goes back');
for(let i=0;i<30;i++){go(CROSS);sow();press(13);check('TRAY keep');const w=words();if(i<22)assert(w.some(t=>/^KEPT, NO\. \d+$/.test(t)),'said when kept: '+w);wait(.1)}wait(2);shot('tray-full');
// KEPT: each of them, heard, played by a player, composted and brought back
go(KEPT);turn(2,-30);for(let i=0;i<24;i++){check('KEPT');e.enc(2,1);e.key_(i%27,1);wait(2);check('KEPT key')}shot('kept');turn(2,-30);turn(2,9);press(13);draw();assert(words().includes('P1 PLAYS IT'));wait(2);const n0=words();press(11);wait(2);assert.notDeepEqual(words(),n0);press(12,1);wait(2);assert.deepEqual(words(),n0,'undo a compost');shot('kept-page2');
// a tray of each pair, to look at
for(const[a,b]of[[0,0],[1,1],[2,2],[3,3],[0,1],[0,3],[2,3],[1,3],[2,0]]){pair(a,b);sow();wait(2);shot('pair')}
// the three rare kinds and all their mixtures, in the tray, large and in the landscape
pair(2,0);sow();const set=(q,k)=>{const m=M();m[q+1]=k;m[q+59]=k&3};for(let k=0;k<8;k++)set(e.plant(100+k),k);wait(2);shot('kinds');for(let k=0;k<8;k++){check('TRAY kinds');wait(2);check('TRAY kinds');e.enc(2,1)}
go(HOME);press(12);check('octave');press(13);wait(2);const kept=[...Array(24).keys()].map(i=>e.plant(4+i)),old=kept.map(q=>[M()[q+1],M()[q+59]]);for(const k of[1,2,4,5,6,7]){for(const q of kept)set(q,k);e.play(0,6+k,1);for(const p of[HOME,PLANT]){go(p);for(let v=0;v<8;v++){beats(1);check(NAME[p]+' kind')}}shot('kind'+k)}
kept.forEach((q,i)=>set(q,[1,2,4,1,2,4][i%6]));go(LAND);wait(2);shot('land-kinds');kept.forEach((q,i)=>{M()[q+1]=old[i][0];M()[q+59]=old[i][1]});
// the moon: a phase further each sixteen bars: it fills over four crossings, empties over the next four, and the ninth is as the first
{go(LAND);const moon=()=>{const a=draw(3),r=[];for(let y=14;y<31;y++)r.push([...a.slice(y*120+49,y*120+64)].map(v=>(v&7)===1&&v!==(1|(3<<3))?1:v?2:0));return r.map(q=>q.join('')).join('/')},n=[],at=k=>{while(e.now()<k*256+118)e.mix(256);return moon()};
e.go(1);for(let k=0;k<9;k++)n.push((at(k).match(/1/g)||[]).length);assert(n[0]<n[1]&&n[1]<n[2]&&n[2]<n[3],'it fills: '+n);assert(n[3]>n[4]&&n[4]>n[5]&&n[5]>n[6]&&n[6]>n[7],'and empties: '+n);assert(Math.abs(n[8]-n[0])<4,'and again: '+n);console.log('moon:',n.join(' '));e.go(0)}
// the kept plants by PRESETS, long numbers and all, on every player
for(const p of[HOME,PLANT]){go(p);turn(1,-9);turn(2,-40);for(let i=0;i<30;i++){check(NAME[p]+' kept');e.enc(2,1);beats(1)}for(let q=0;q<4;q++){e.enc(1,1);check('player');turn(2,20+q);check('player');beats(1)}wait(2);shot(NAME[p]+'-four')}go(MIX);shot('mix-four');go(OPEN);shot('open-four');
// LAND by night and day; every key and button on every page
go(LAND);wait(2);shot('land');press(5,1);shot('land-day');press(5,1);turn(3,-1);shot('land-knobs');
for(let p=0;p<17;p++){for(let k=0;k<27;k++){go(p);e.key_(k,1);check('key on '+NAME[p])}for(let b=0;b<14;b++){if(b===7)continue;go(p);press(b);check(`button ${b} on ${NAME[p]}`);go(p);press(b,1);check(`SAVE + ${b} on ${NAME[p]}`)}go(p);e.btn(7,1);check('SAVE held');e.btn(7,0);check('SAVE let go')}
// OCT+ held: a card for the page and for every knob, button and key on it, each whole and changing nothing; tapped, it still goes in
e.go(0);const cards=new Set(),same=(a,b,w)=>assert([...a.keys()].filter(i=>a[i]!==b[i]).length<=(e.page_now()===LAND?14:0),w);      // (LAND: its stars twinkle)
for(let p=0;p<17;p++){go(p);wait(2);const was=check('before help');const card=n=>{const w=words();assert(w.includes('OCT+'),n);assert(!w.includes('...'),`too long: ${n}: ${w}`);assert(w[0].length&&w[2].length,n);cards.add(w[0]+w.slice(2).join(' '));check('help '+n)};
 e.btn(13,1);draw(.1);wait(.5);card('page '+NAME[p]);if(p===TRAY)shot('help-page');for(let k=0;k<7;k++){e.enc(k,1);card(`${NAME[p]} knob ${k}`);if(p===TRAY&&k===4)shot('help-knob');e.enc(k,-1)}for(let b=0;b<13;b++){e.btn(b,1);card(`${NAME[p]} button ${b}`);e.btn(b,0)}e.key_(0,1);card(NAME[p]+' keys');e.btn(13,0);assert.equal(e.page_now(),p);wait(2);same(check('after help'),was,'help changed '+NAME[p])}
go(CROSS);e.btn(13,1);wait(.6);e.btn(13,0);assert.equal(e.page_now(),CROSS,'held, it does not sow');sow();
// undo: a knob's turn, on every page, is one step however many clicks; another knob is another step; a turn that changes nothing is none
for(let p=0;p<17;p++)for(let k=2;k<7;k++){go(p);if(p===TRAY){turn(2,-9);turn(4,99)}if(p===CROSS&&k===6)continue;if(p===KEPT||(p===OWN&&k===3)||(p===TRAY&&k!==4))continue;wait(2);const was=check('before');for(const d of[1,-1]){const n=p===LAND&&k===3||k===5&&p===CROSS?7:3;for(let i=0;i<n;i++)e.enc(k,d);wait(2);const now=check('turned');if(now.filter((v,i)=>v!==was[i]).length<=(p===LAND?14:0))continue;      // (LAND's stars twinkle, and a knob at its end turns nothing)
 if(p===TRAY){turn(4,99);wait(2);same(check('grown'),was,'GROW is only for listening');break}press(12,1);wait(2);same(check('undone'),was,`undo ${NAME[p]} knob ${k} by ${d}`);break}}
go(HOME);wait(2);{const a=check('a');turn(3,4);wait(2);const b=check('b');turn(4,4);turn(5,-4);wait(2);press(12,1);press(12,1);wait(2);same(check('b'),b,'two knobs, two steps');press(12,1);wait(2);same(check('a'),a,'and the first');turn(0,3);wait(2);press(12,1);wait(2);same(check('a'),a,'the tempo');press(13);wait(2);press(12,1);wait(2);same(check('a'),a,'the octave')}
turn(3,200);wait(2);turn(3,1);wait(2);press(12,1);wait(2);assert(words().includes('50'),'a turn at the end of a knob is no step: '+words());
// the install page's picture never fails to draw
if(O)for(const[n,...a]of[['install-half',.5,0,0,0],['install-done',1,1,0,0],['install-failed',.6,0,1,0]]){const p=e.install(...a);fs.writeFileSync(`${O}/${shots++}-${n}.raw`,Buffer.concat([M().slice(p,p+14400),cols()]))}
// the sound stays inside its limits: four players, everything up, every echo time at the slowest and quickest tempo
let pk=0;const loud=()=>{for(let k=0;k<260;k++){const p=e.mix(2048),f=new Float32Array(e.memory.buffer,p,4096);for(const v of f){assert(Number.isFinite(v));pk=Math.max(pk,Math.abs(v))}}};
e.go(0);e.boot(44100,3);draw(3);press(10);for(let p=0;p<4;p++){turn(2,2);turn(1,1)}loud();go(VERB);for(let k=4;k<7;k++)turn(k,99);for(let p=0;p<4;p++){turn(1,-9);turn(1,p);turn(3,99)}go(ECHO);turn(4,99);turn(5,99);for(let p=0;p<4;p++){turn(1,-9);turn(1,p);for(const g of[HOME,TONE,ENV]){go(g);for(let k=3;k<7;k++)e.enc(k,99)}}for(const b of[-200,200]){go(HOME);e.enc(0,b);go(ECHO);turn(6,-9);for(let t=0;t<5;t++){loud();e.enc(6,1)}}assert(pk<1,'peak '+pk);
console.log(`${seen} screens looked at, ${cards.size} help cards, ${bad.size} kinds with a fault, peak with four players, all up ${pk.toFixed(2)}`);for(const[k,v]of bad)console.log('  ',k,'|',v);if(bad.size)process.exitCode=1;
