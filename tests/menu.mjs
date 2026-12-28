// node tests/menu.mjs [folder]: the settings, HOME held: how they open and shut, every row and value, ABOUT, help, undo, and what is saved
import fs from 'fs';import assert from 'assert';const O=process.argv[2];
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e,n=0;
const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(44100,7);for(let k=0;k<80;k++)e.draw(.05)};
const press=(b,save)=>{if(save)e.btn(7,1);e.btn(b,1);e.btn(b,0);if(save)e.btn(7,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},wait=s=>{for(let k=0;k<s*20;k++)e.draw(.05)},hold=b=>{e.btn(b,1);wait(.5);e.btn(b,0)};
const words=()=>{e.draw(0);const p=e.lint_text(),m=new Uint8Array(e.memory.buffer);let c='';for(let i=0;i<500;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('||')[0].split('|')};
const look=w=>{const p=e.draw(0),f=new Uint8Array(e.memory.buffer).slice(p,p+14400);assert.equal(e.lint(),0,w+': '+words());assert(!f.some(v=>v>127||(v>>3&7)>4||v===(v&56)+3),'ink '+w);if(O)fs.writeFileSync(`${O}/${String(n++).padStart(2,'0')}-${w}.raw`,Buffer.concat([f,new Uint8Array(e.memory.buffer,e.colours(),384)]))};
const HOME=6,row=r=>{turn(3,-9);turn(3,r)},val=r=>{row(r);const w=words();return w[2+2*r]};
await boot();
// HOME acts when it is let go; held, it opens the settings over any page, and HOME held or OCT- goes back there
for(const b of[1,4,0,9,5]){press(b);const p=e.page_now();e.btn(HOME,1);assert.equal(e.page_now(),p);assert.equal(e.menu_now(),0);e.btn(HOME,0);assert.equal(e.page_now(),0,'a tap goes home');
 press(b);const q=e.page_now();hold(HOME);assert.equal(e.menu_now(),1);assert.equal(e.page_now(),q);hold(HOME);assert.deepEqual([e.menu_now(),e.page_now()],[0,q]);hold(HOME);press(12);assert.deepEqual([e.menu_now(),e.page_now()],[0,q]);hold(HOME);press(HOME);assert.deepEqual([e.menu_now(),e.page_now()],[0,0],'tapped in it: home')}
// a page's button goes to its page; PLAY plays; keys and the other knobs do nothing
hold(HOME);press(1);assert.deepEqual([e.menu_now(),e.page_now()],[0,5]);const key=words();hold(HOME);for(let k=0;k<27;k++)e.key_(k,1);turn(1,2);turn(5,3);turn(6,3);press(11);assert.equal(e.menu_now(),1);press(10);assert.equal(e.lights()&&new Uint8Array(e.memory.buffer)[e.lights()+10],2,'it plays');press(10);press(12);wait(2);assert.deepEqual(words(),key,'nothing else changed');
// the rows: KNOB 2 sets, OCT+ steps, each is a step of undo but for day and night, as on SAVE + GLO
hold(HOME);assert.equal(words()[0],'SETTINGS');look('list');assert.deepEqual([0,1,2,3,4].map(val),['GARDEN','NIGHT','OFF','OFF','>']);
for(let r=1;r<4;r++){const was=val(r);turn(4,1);const now=val(r);look('row'+r);assert.notEqual(now,was);turn(4,1);assert.equal(val(r),now,'it stops');turn(4,-1);assert.equal(val(r),was);press(13);assert.equal(val(r),now,'OCT+ steps');press(13);assert.equal(val(r),was)}
row(1);turn(4,1);assert.equal(e.is_day(),1);look('day');turn(4,-1);wait(2);row(2);turn(4,1);wait(2);row(3);turn(4,1);wait(2);press(12,1);assert.deepEqual([val(2),val(3)],['ON','OFF']);press(12,1);assert.deepEqual([val(2),val(3)],['OFF','OFF']);
for(const k of[0,2,3]){row(0);turn(k,9);turn(4,1);assert.equal(e.menu_now(),2,`knob ${k} to the last row, KNOB 2 goes in`);press(12);assert.equal(e.menu_now(),1)}
// ABOUT: the mark, the build, the code, and back
row(4);press(13);look('mark');wait(4);look('mark-bare');turn(3,1);assert.equal(e.menu_now(),3);look('words');assert(!words().includes('LOAD'));e.load_is(100);look('words-load');assert(words().includes('100%'));e.load_is(42);turn(3,1);assert.equal(e.menu_now(),4);look('code');turn(3,3);assert.equal(e.menu_now(),4);turn(3,-9);assert.equal(e.menu_now(),2);press(12);assert.equal(e.menu_now(),1);
press(5,1);for(const t of[0,1,2]){row(4);press(13);turn(3,t);wait(4);look('day-about'+t);press(12)}press(5,1);
// help: every control's card is whole, and changes nothing
const v=()=>[0,1,2,3].map(val).join();const v0=v();row(1);for(const what of['page',...Array(7).keys(),'keys',...[...Array(13).keys()].map(b=>'b'+b)]){e.btn(13,1);if(what==='page')wait(.6);else if(what==='keys')e.key_(3,1);else if(typeof what==='number')e.enc(what,1);else e.btn(+what.slice(1),1),e.btn(+what.slice(1),0);const w=words();assert(w.includes('OCT+')&&!w.includes('...'),`${what}: ${w}`);look('help-'+what);e.btn(13,0);assert.equal(e.menu_now(),1)}assert.equal(v(),v0);
// kept with the garden
e.save_open(1);row(0);turn(4,4);row(1);turn(4,1);row(2);turn(4,1);row(3);turn(4,1);press(7);assert.equal(words()[0],'SAVING');look('saving');const im=new Uint8Array(e.memory.buffer).slice(e.save_buf(),e.save_buf()+3840);await boot();new Uint8Array(e.memory.buffer).set(im,e.save_buf());assert.equal(e.save_open(1),1);hold(HOME);assert.deepEqual([0,1,2,3].map(val),['BLUE','DAY','ON','ON']);
// anything at all, for a while
let h=9;for(let i=0;i<60000;i++){h=h*1103515245+12345>>>0;const a=h>>>16,k=a%10;if(k<4)e.enc(a>>4&7,a&8?1:-1);else if(k<8)e.btn((a>>4)%14,a&1);else e.key_((a>>4)%27,a&1);if(i%7===0){e.draw((a&15)*.03);assert.equal(e.lint(),0,'anything: '+words())}if(i%50===0)e.mix(256)}
console.log('settings: opened, shut, set, undone, explained and saved');
