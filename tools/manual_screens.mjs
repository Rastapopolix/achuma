// The manual's screens: node tools/manual_screens.mjs FOLDER writes them raw (a screen, then its colours), night and day; tools/manual_screens.py makes
// docs/img/m-*.png of them (make manual). A garden is bred here, the same each time, and photographed.
import fs from 'fs';
const O=process.argv[2],{instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)},hold=b=>{e.btn(b,1);wait(.5);e.btn(b,0)};
const G=[6,4,4,2,3,1,8,9,9,9,9,9,5,5,5,5,0,0],go=p=>{for(let n=0;e.page_now()!==p&&n<5;n++)press(G[p])},play=n=>{while(e.now()<n)e.mix(256)};
const shot=n=>{for(const day of[0,1]){e.set_day(day);const p=e.draw(0),m=new Uint8Array(e.memory.buffer).slice(p,p+14400);fs.writeFileSync(`${O}/${n}${day?'-day':''}.raw`,Buffer.concat([m,new Uint8Array(e.memory.buffer).slice(e.colours(),e.colours()+384)]))}e.set_day(0)};
const player=p=>{turn(1,-9);turn(1,p)},cross=(a,b)=>{go(7);turn(3,-40);turn(3,a);turn(4,-40);turn(4,b)};
e.boot(44100,11);wait(4);
cross(0,3);e.key_(0,1);e.key_(4,1);wait(2);shot('cross');press(13);turn(2,2);press(13);turn(2,2);press(13);turn(2,1);wait(2);press(10);play(5);shot('tray');press(10);
for(const[a,b]of[[2,0],[1,3],[2,3]]){cross(a,b);press(13);turn(2,1);press(13);turn(2,3);press(13)}
go(0);for(let p=1;p<4;p++){player(p);turn(2,1)}for(const[p,n]of[[0,4],[2,7]]){player(p);turn(2,n)}player(0);wait(2);
press(10);play(117);go(0);wait(2);shot('home');go(1);wait(2);shot('plant');go(2);turn(3,14);wait(2);shot('tone');go(3);turn(5,-15);wait(2);shot('env');go(16);wait(2);shot('echo');go(17);turn(3,60);turn(4,15);wait(2);shot('verb');turn(3,-60);turn(4,-15);go(5);wait(2);shot('scale');
go(6);turn(3,2);wait(2);shot('open');turn(3,-9);go(9);turn(2,-30);turn(2,4);wait(2);shot('kept');go(12);wait(2);shot('mix');go(13);wait(3);shot('land');go(14);player(1);turn(3,1);player(3);turn(3,2);player(1);wait(2);shot('midi');turn(3,-9);player(3);turn(3,-9);
go(4);player(0);turn(3,1);turn(4,70);play(e.now()+21);wait(1);shot('lfo');turn(4,-70);turn(3,-1);go(5);turn(4,3);e.key_(11,1);e.key_(8,1);wait(2);shot('user');hold(6);wait(1);shot('settings');press(13);turn(4,10);shot('colors');turn(4,-10);press(12);turn(3,10);press(13);turn(3,2);shot('about');press(12);turn(3,-1);e.crow_is(1,1);e.heard(0x90,60,99);press(13);wait(1);shot('monitor');press(12);turn(3,-1);press(13);e.cc_in(0,41,64);e.cc_in(0,40,88);wait(2);e.cc_in(0,41,70);wait(2);shot('faders');e.cc_in(0,41,64);e.cc_in(0,40,64);wait(1);press(12);turn(3,-1);press(13);turn(3,4);turn(4,3);wait(1);shot('crow');turn(4,-9);e.crow_is(0,0);press(12);press(12);
press(10);go(10);player(0);turn(5,2);turn(3,-40);for(const k of[9,-1,12,16,-1,-1,14,-1,9,-1,-1,7,12,-1,-1,-1,19,-1,16,14])k<0?turn(3,1):e.key_(k,1);wait(2);turn(3,-6);wait(2);shot('own');go(11);turn(3,-40);turn(4,-40);turn(3,3);turn(4,1);wait(2);shot('graft');go(10);press(11);press(10);go(8);e.btn(13,1);wait(.5);e.enc(4,1);e.draw(.1);shot('help');e.btn(13,0);
go(15);e.key_(0,0);const keep=k=>{go(15);e.btn(7,1);e.key_([0,2,4,6,7,9,11,12][k],1);e.btn(7,0);e.draw(.05)},pick=(p,n)=>{go(0);player(p);turn(2,n)};
keep(0);pick(1,-9);keep(1);pick(3,-2);go(5);turn(3,3);keep(2);pick(0,2);pick(2,-9);keep(3);pick(1,3);pick(2,4);go(5);turn(3,-5);keep(4);go(15);player(0);e.key_(4,1);wait(5);shot('scene');
