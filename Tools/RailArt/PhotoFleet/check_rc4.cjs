// Deterministic checks on the original generators, independent of production AO.
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const code = require('./order.json').map(n => fs.readFileSync(path.join(__dirname,n+'.js'),'utf8')).join('\n');
const {buildMesh, localShapes, assets} = new Function(code+'\nreturn {buildMesh,localShapes,assets}')();
assert.equal(localShapes.W285.pan,(1<<2)|(1<<4));
const keys = Object.keys(assets).filter(k=>/^RSO_(?:Ebina(?:Blue|Red)|B3(?:P05|P07|P15|P20|T231|W285|Y115|KE5))_/.test(k));
let total = 0;
for (const name of keys) {
  const counts=[];
  for (let lod=0;lod<3;lod++) {
    const faces=buildMesh(name,lod).faces;
    assert(faces.length);
    for(const [material,a,b,c] of faces) {
      for (const v of [a,b,c]) assert(v.every(Number.isFinite),name);
      if (name.startsWith('RSO_EbinaBlue_')) assert(!['beam','warm','led','tail'].includes(material));
    }
    if(name.startsWith('RSO_EbinaRed_') && lod<2) {
      const top = faces.filter(f=>f[0]==='satin' && f[4]==='shell').flatMap(f=>f.slice(1,4).map(v=>v[2]));
      const grilles=faces.filter(f=>f[0]==='grill' && f[4]==='shell').flatMap(f=>f.slice(1,4).map(v=>v[2]));
      assert(top.length && grilles.length && Math.min(...grilles)<=Math.max(...top) && Math.max(...grilles)>Math.max(...top));
    }
    if(name==='RSO_EbinaRed_Cab'){
      const cap=faces.filter(f=>f[4]==='yard-cap').flatMap(f=>f.slice(1,4));
      const sides=faces.filter(f=>f[4]==='yard-flanks').flatMap(f=>f.slice(1,4));
      assert(cap.length && cap.every(v=>v[5]>0));
      assert(sides.length && sides.every(v=>v[1]*v[4]>0));
    }
    if(name==='RSO_EbinaBlue_Cab' && lod<2){
      const dest=faces.filter(f=>f[4]==='destination');
      assert(dest.length && dest.every(f=>['seal','screen'].includes(f[0])));
      assert(buildMesh('RSO_OdaOdakyu_End',lod).faces.filter(f=>f[4]==='destination').length>dest.length);
    }
    if(name==='RSO_B3Y115_End'&&lod===0){
      assert(!faces.some(f=>f[4]==='front-livery'));
      assert(buildMesh('RSO_B3Y113_End',0).faces.some(f=>f[4]==='front-livery'));
      assert(localShapes.Y115.cars===6 && localShapes.Y115.number==='M40');
      const door = faces.filter(f=>f[4]==='gangway-surround' && f[0]==='white');
      assert(door.length && door.every(f=>f.slice(1,4).every(v=>v[2]<=1.851)||f.slice(1,4).every(v=>v[2]>=1.849)));
    }
    counts.push(faces.length);
    total++;
  }
  console.log(name,counts.join('/'));
}
console.log('PASS',keys.length,'modules',total,'LODs (source only)');
