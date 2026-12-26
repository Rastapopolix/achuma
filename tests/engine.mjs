// make test: the engine alone. Inheritance, crested, the coin toss for ties, silence, and the sound's level.
import fs from 'fs';import assert from 'assert';
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
const mem=()=>new Uint8Array(e.memory.buffer);e.init(44100);const N=e.founders();assert.equal(N,4);assert.equal(e.plant_size(),106);
for(let i=0;i<N;i++)e.founder(i,i);
const see=i=>{const p=e.see(i),m=mem();return{ribs:m[p],crest:m[p+1],from:[...m.slice(p+3,p+11)],step:[...m.slice(p+11,p+43)],snd:[...m.slice(p+43,p+53)],lead:m[p+53],kind:m[p+54],pale:m[p+55]}};
assert.deepEqual([0,1,2,3].map(i=>see(i).ribs),[6,5,7,8]);
const raw=i=>[...mem().slice(e.plant(i),e.plant(i)+106)];
// without mutation, every rib a seedling has is one of its parent's two copies, whole
for(let k=0;k<600;k++){const a=k%4,b=(k+1+(k>>2)%3)%4;e.cross(a,b,20,k*31+7,0);const c=raw(20),P=[raw(a),raw(b)];
 for(let h=0;h<2;h++)for(let r=0;r<8;r++){const rib=x=>x.slice(10+r*4,14+r*4).map(v=>v&63).join();const mine=rib(c.slice(h*53,h*53+53));assert([0,1].some(q=>rib(P[h].slice(q*53,q*53+53))===mine),`rib ${r} of cross ${k}`)}}
// the same seed gives the same plant
e.cross(0,1,21,99,20);e.cross(0,1,22,99,20);assert.deepEqual(raw(21),raw(22));
const share=(n,f)=>{let c=0;for(let k=0;k<n;k++)c+=f(k);return 100*c/n};
const cr=share(4000,k=>{e.cross(0,2,23,k*97+3,0);return see(23).crest});assert(cr>21&&cr<29,`crested ${cr}%`);
const fa=share(4000,k=>{e.cross(2,1,23,k*97+3,0);return see(23).lead});assert(fa>45&&fa<55,`the father leads ${fa}%`);
const kind=(a,b,k,mu=0)=>{e.cross(a,b,23,k*97+3,mu);return see(23).kind};
const mo=share(4000,k=>kind(2,3,k)>>1&1);assert(mo>21&&mo<29,`monstrose ${mo}%`);assert.equal(share(4000,k=>kind(1,3,k)),0,'nothing rare where neither or one carries it');
const fresh=share(20000,k=>kind(0,1,k,20)>>2);assert(fresh>1.2&&fresh<3,`variegated by chance ${fresh}%`);
{const q=e.plant(30);e.cross(0,1,30,5,0);mem()[q+1]|=4;const mum=share(4000,k=>kind(30,1,k)>>2),dad=share(4000,k=>kind(1,30,k)>>2);assert(mum>45&&mum<55,`from a variegated mother ${mum}%`);assert.equal(dad,0,'a father gives none');const l=see(30);assert(l.pale>0&&l.pale<(1<<l.ribs)-1,'both tissues show')}
let pk=0,quiet=9;for(let k=0;k<44;k++){const i=k<4?k:24;if(k>3)e.cross(k%4,(k+1+k%3)%4,24,k*13+5,30);const l=see(i);assert(l.ribs>=4&&l.ribs<=8);assert(l.step.slice(0,l.ribs*4).some(s=>s&48),'a silent plant');
 e.play(0,i,1);e.go(1);let sq=0,n=0;for(let b=0;b<130;b++){const p=e.render(2048),f=new Float32Array(e.memory.buffer,p,6144);for(let j=0;j<4096;j++){assert(Number.isFinite(f[j]));pk=Math.max(pk,Math.abs(f[j]));sq+=f[j]*f[j];n++}}quiet=Math.min(quiet,Math.sqrt(sq/n))}
assert(pk<1,`peak ${pk}`);assert(quiet>.05,`quietest ${quiet}`);
console.log(`ok: crested ${cr.toFixed(1)}%, monstrose ${mo.toFixed(1)}%, variegated by chance ${fresh.toFixed(1)}%, father leads ${fa.toFixed(1)}%, peak ${pk.toFixed(2)}, quietest ${quiet.toFixed(3)}`);
