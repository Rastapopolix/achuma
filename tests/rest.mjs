// node tests/rest.mjs: REST. The same phrase, then so many beats of nothing, and round again; off, it is as it was; kept by SAVE and taken back by undo.
import fs from 'fs';import assert from 'assert';
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url));let e;const boot=async()=>{({instance:{exports:e}}=await WebAssembly.instantiate(wasm));e.boot(44100,7);for(let k=0;k<80;k++)e.draw(.05)};
const M=()=>new Uint8Array(e.memory.buffer),press=b=>{e.btn(b,1);e.btn(b,0);e.draw(.05)},turn=(k,n)=>{for(let i=0;i<Math.abs(n);i++)e.enc(k,Math.sign(n))},G=[6,4,4,2,3,1,8,9,9,9,9,9,5,5,5,5,0,0],go=p=>{for(let k=0;e.page_now()!==p;k++){assert(k<5);press(G[p])}};
const words=()=>{e.draw(.01);const p=e.lint_text(),m=M();let c='';for(let i=0;i<500;i++)c+=m[p+i]?String.fromCharCode(m[p+i]):'|';return c.split('|')};
const heard=n=>{let seen=e.wired(),l=[];e.go(1);while(e.now()<n-1||e.now()<0){e.mix(256);const w=new Uint32Array(e.memory.buffer,e.wire(),256);for(;seen!==e.wired();seen++){const m=w[seen&255];if((m&0xF0)===0x90)l.push(e.now()+':'+(m>>8&255))}}e.go(0);e.mix(256);return l};
await boot();go(14);turn(3,2);const T=24,one=heard(T),off=heard(3*T);assert(one.length>5);assert.deepEqual(off,[0,1,2].flatMap(k=>one.map(x=>{const[a,b]=x.split(':');return +a+k*T+':'+b})),'off: straight round');
go(3);assert(words().includes('OFF'));for(const g of[1,3,8]){turn(6,-9);turn(6,g);assert(words().includes(''+g),'says '+g);const c=T+4*g;assert.deepEqual(heard(3*c),[0,1,2].flatMap(k=>one.map(x=>{const[a,b]=x.split(':');return +a+k*c+':'+b})),'rest '+g)}
turn(6,20);assert(words().includes('8'));
// each player its own; kept by SAVE; an older garden has none
const im=()=>M().slice(e.save_buf(),e.save_buf()+3840);e.save_open(1);press(7);e.draw(.05);const kept=im();let part=null;for(let a=12;kept[a];a+=4+(kept[a+2]|kept[a+3]<<8))if(kept[a]===11)part=[...kept.slice(a+4,a+8)];assert.deepEqual(part,[8,0,0,0]);
await boot();M().set(kept,e.save_buf());assert.equal(e.save_open(1),1);go(3);assert(words().includes('8'));await boot();M().set(fs.readFileSync(new URL('garden-1.bin',import.meta.url)),e.save_buf());assert.equal(e.save_open(1),1);go(3);assert(words().includes('OFF'),'an older garden: none');
// a seedling on TRAY never waits
await boot();go(3);turn(6,8);go(14);turn(3,2);go(7);press(13);assert.equal(e.page_now(),8);e.draw(.05);const l=heard(60).map(x=>+x.split(':')[0]);let gap=0;for(let k=1;k<l.length;k++)gap=Math.max(gap,l[k]-l[k-1]);assert(gap<14,'on TRAY: a gap of '+gap);
console.log('rest: 0 to 8 beats after the phrase, kept, and none on TRAY');
