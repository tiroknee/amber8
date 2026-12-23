const fs = require('node:fs');
const {execFileSync} = require('node:child_process');
const assert = require('node:assert/strict');
const size = 640*360;
const report = {};
async function run(name, events) {
  const wasm = await require('../../build/web/'+name+'.js')();
  const input = events.map(e=>e.join(' ')).join('\n');
  const native = execFileSync('build/web/oracle-native',{input,maxBuffer:64*1024*1024});
  let offset=0,frames=0;
  for (const [i,event] of events.entries()) {
    const ptr = wasm._step(...event);
    assert.equal(+!!ptr,native[offset++],name+' update '+i);
    if (!ptr) continue;
    const pixels = wasm.HEAPU32.subarray(ptr>>>2,(ptr>>>2)+size);
    const fixture = ['','','text','menu','redraw'][event[0]];
    const rgb = fixture && fs.readFileSync('baseline/'+fixture+'.ppm').subarray(-3*size);
    for (let p=0;p<size;p++) {
      const expected = native.readUInt32LE(offset+4*p);
      if (expected!==pixels[p] || (rgb && rgb.readUIntBE(p*3,3)!==expected))
        throw Error(name+' event '+i+' '+event+' pixel ('+p%640+','+Math.floor(p/640)+') native '+expected+' wasm '+pixels[p]+' baseline '+(rgb && rgb.readUIntBE(p*3,3)));
    }
    offset+=size*4;
    frames++;
  }
  assert.equal(offset,native.length);
  report[name]={events:events.length,frames,idle:events.length-frames};
}
(async()=>{
  const keys=(s,...codes)=>codes.map(k=>[s,k,-1]);
  await run('show',[
    ...keys(0,-1,-1,8,1,9,4,8,8,7,8,6,5,0,2,3,10),
    [0,-1,1],[0,-1,1],[0,-1,2],[0,-1,3],[0,-1,3],
    ...keys(1,-1,-1,3,8,9,9,7,1,0,6),[1,-1,0],[1,-1,1],[1,-1,3],
    ...keys(9,-1,-1,3,7,6,8,8),[9,-1,1],[9,-1,2],[9,-1,3],
    ...keys(8,-1,-1),[8,-1,1],[8,-1,2],[8,-1,3],
    ...keys(7,-1,-1),[7,-1,1],[7,-1,2],[7,-1,3],
    ...keys(6,-1,-1),[6,-1,1],[6,-1,2],[6,-1,3],
    ...keys(5,-1,-1,1,2,3,4),[5,-1,1],[5,-1,2],[5,-1,3],
    ...keys(10,-1,-1),[10,-1,0],[10,-1,1],[10,-1,2],[10,-1,3],
    ...keys(2,-1,-1),...keys(0,-1),...Array(1000).fill([0,-1,-1])
  ]);
  await run('oracle',[...keys(3,-1,-1,8,-1),...keys(4,-1,-1,8,-1)]);
  fs.writeFileSync('build/web/parity.json',JSON.stringify(report,null,2));
  console.log(report);
})().catch(e=>{console.error(e);process.exitCode=1});
