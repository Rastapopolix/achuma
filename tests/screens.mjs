// make screens: the pages as the C draws them, raw, for tests/png.py. Also checks every byte is a known ink.
import fs from 'fs';const O=process.argv[2];
const {instance:{exports:e}}=await WebAssembly.instantiate(fs.readFileSync(new URL('../build/achuma.wasm',import.meta.url)));
e.init(44100);for(let i=0;i<4;i++)e.founder(i,i);for(let k=0;k<8;k++)e.cross(2,1,100+k,1000+k*77,20);
const shot=(n,...a)=>{const p=e.screen(...a),b=new Uint8Array(e.memory.buffer,p,14400).slice();if(b.some(v=>(v&7)>5||v>>3>4))throw n;fs.writeFileSync(`${O}/${n}.raw`,b)};
for(let i=0;i<4;i++)shot('plant'+i,0,i,0,8,1);shot('cross',1,2,1,-1,3);shot('tray',2,100,103,4,0);shot('seedling',0,107,0,4,0);
let t=performance.now();for(let k=0;k<200;k++)e.screen(0,3,0,k,1);console.log('a plant page:',((performance.now()-t)/200).toFixed(2),'ms on this PC');
