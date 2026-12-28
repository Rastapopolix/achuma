// node tests/clean.mjs: one to four players together stay clean. The limiter turns the level down; it must hardly ever have to round a wave off.
import fs from 'fs';import assert from 'assert';
const wasm=fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)),out=[];
for(let n=1;n<=4;n++){let bent=0,all=0,pk=0,sum=0;for(let s=0;s<4;s++){const {instance:{exports:e}}=await WebAssembly.instantiate(wasm);e.boot(44100,7);e.new_tunes(s*77+1);for(let p=0;p<4;p++)e.play(p,(p+s)%4,p<n);e.go(1);
 for(let b=0;b<44100*10/256;b++){const f=new Float32Array(e.memory.buffer,e.mix(256),512);for(const v of f){const a=Math.abs(v);pk=Math.max(pk,a);if(a>.85)bent++;sum+=v*v;all++}}}
 assert(pk<1);assert(bent/all<.001,`${n} players: ${(100*bent/all).toFixed(2)}% bent`);out.push(`${n}: ${(100*bent/all).toFixed(3)}%, ${(10*Math.log10(sum/all)).toFixed(1)} dB`)}
console.log('clean: wave rounded off, loudness, by players: '+out.join('; '));
