// Deterministic checks on the original generators, independent of production AO.
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const code = require('./order.json').map(n => fs.readFileSync(path.join(__dirname,n+'.js'),'utf8')).join('\n');
const {buildMesh, localShapes, assets} = new Function(code+'\nreturn {buildMesh,localShapes,assets}')();
// Compare the source stock table and the mesh generator without treating
// either as a reference for the other.
const stock=fs.readFileSync(path.join(__dirname,'../../../Source/OTGame/Private/Drive/BranchStock.h'),'utf8');
for(const [id,mask] of Object.entries({P209:132,K2095:132,S2095:132,S2319:132,J231:132,P05:292,P07:330,P15:292,P20:292,T231:292})){
 assert.equal(localShapes[id].pan,mask,id);
 assert(stock.includes('"'+id+'",'+mask+'}'),id+' runtime');
 for(const role of ['Pan','Mid'])assert(assets['RSO_B3'+id+'_'+role],id+' '+role);
}
// Coastal shells reuse other shapes with a different length and collector mask.
const coastal=require('./coastal_stock.cjs');
assert.deepEqual(Object.keys(coastal).sort(),['K103','K201','K205','K209','U205','U209','U231','W201']);
for(const [key,{shape,cars,pan}] of Object.entries(coastal)){
 assert(localShapes[shape],key+' source shape '+shape);
 const entries=stock.split('\n').filter(line=>line.includes('"'+key+'"') && line.includes('data::TrainSeries::'));
 assert.equal(entries.length,1,key+' runtime definition');
 const row=entries[0].split(',').map(field=>field.trim());
 assert.equal(Number(row[3]),cars,key+' car count');
 assert.equal(Number(row[9].replace('}','')),pan,key+' collector cars');
 assert(pan>0 && pan<(1<<(cars-1)) && !(pan&1),key+' collectors on intermediate cars');
}
console.log('PASS coastal car counts and collector masks',Object.keys(coastal).length);
assert.equal(localShapes.W285.pan,(1<<2)|(1<<4));
assert.equal(localShapes.W321.pan,(1<<1)|(1<<4)|(1<<6));
assert(stock.includes('"W321",82}'));
for(const role of ['End','Rear','Mid','EndPan','RearPan','Pan'])for(let level=0;level<3;++level){
 const faces=buildMesh('RSO_B3W321_'+role,level).faces;
 const powered=role.endsWith('Pan');
 for(const part of ['cross-collector','folded-cross']){
  const vertices=faces.filter(f=>f[4]===part).flatMap(f=>f.slice(1,4)).filter(v=>v[2]>3.90);
  assert.equal(vertices.length>0,powered,role+' '+part+' L'+level);
  if(!powered)continue;
  // The two air conditioners end at x = ±5.05 m.
  const raised=part==='cross-collector';
  assert(vertices.every(v=>raised?v[0]<-5.05:v[0]>5.05),role+' AC clearance');
  const peak=vertices.reduce((z,v)=>Math.max(z,v[2]),0);
  assert(raised?peak>4.95&&peak<5.05:peak>4.15&&peak<4.40,role+' collector height '+peak);
 }
}
console.log('PASS W321 raised and parked collectors, both cab directions and three levels');
// Keiyo E233-5000: collectors on cars 3, 5 and 9, spare on 5 and on split-set 9.
assert.equal(localShapes.KE5.pan,(1<<2)|(1<<4)|(1<<8));
assert(!localShapes.KE5.idle,'KE5 side signs must stay lit outside the coupled ends');
assert(assets['RSO_B3KE5_Idle'],'KE5 unlit cab for joined cars 6 and 7');
assert(assets['RSO_B3KE5_PanSpare'],'KE5 PanSpare role');
{
  const plain=buildMesh('RSO_B3KE5_Pan',2).faces;
  const spare=buildMesh('RSO_B3KE5_PanSpare',2).faces;
  assert(spare.length>plain.length,'KE5 spare collector adds geometry');
  assert(spare.some(f=>f[4]==='spare-collector'),'KE5 spare collector part');
  for(const [,a,b,c] of spare)for(const v of [a,b,c])assert(v.every(Number.isFinite));
}
// Body-shell half widths, excluding rain gutters, side lamps and mirrors.
// E127/B127 2.800 m, B131 2.778 m, 313 2.930 m, 373/HC85 2.900 m,
// 285 2.935 m, E353 2.920 m and KiHa 11-300 2.800 m.
for (const [id,half] of Object.entries({
  E127:1.4,B127:1.4,B131:1.389,G313:1.465,C313:1.465,C373:1.45,
  C85:1.45,W285:1.4675,C353:1.46
})) assert.equal(localShapes[id].half,half,id+' body half width');
for (const id of ['E127','B127','B131','G313','C313','C373','C85','W285','C353']) {
  for (const role of ['End','Mid','Pan','Leaf'].filter(role=>assets['RSO_B3'+id+'_'+role])) {
    const faces=buildMesh('RSO_B3'+id+'_'+role,2).faces;
    assert(faces.length,id+' '+role);
    for (const [,a,b,c] of faces)
      for (const v of [a,b,c]) assert(v.every(Number.isFinite),id+' '+role);
  }
}
for (const role of ['End','Leaf']) {
  const faces=buildMesh('RSO_B3D11_'+role,2).faces;
  assert(faces.length,'D11 '+role);
  for (const [,a,b,c] of faces)
    for (const v of [a,b,c]) assert(v.every(Number.isFinite),'D11 '+role);
}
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
    if(name.startsWith('RSO_B3W285_')){
      assert.equal(localShapes.W285.roof,4.09);
      if(lod<2 && /_(End|Mid|Pan)$/.test(name))
        assert(faces.some(f=>f[4]==='berth'),name+' missing berths');
      if(/_(End|Rear|Idle)$/.test(name)){
        const lamps=faces.filter(f=>f[4]==='lamps').map(f=>f[0]);
        assert(lamps.length,name+' missing lamps');
        assert.equal(lamps.includes('tail'),name.endsWith('_Rear'),name+' tail');
        assert.equal(lamps.some(m=>['beam','warm','led','halo'].includes(m)),name.endsWith('_End'),name+' headlights');
      }
    }
    if(name==='RSO_B3KE5_Idle' || name==='RSO_B3KE5_Rear'){
      const lamps=faces.filter(f=>f[4]==='lamps');
      assert(lamps.length,name+' missing lamp housing at LOD '+lod);
      if(name.endsWith('_Idle')){
        assert(!lamps.some(f=>['beam','tail','warm','led','halo'].includes(f[0])),name+' illuminated coupled cab');
      }else assert(lamps.some(f=>f[0]==='tail'),name+' missing outer tail lamps');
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
      // Set M7 (Commons, JR_East_115-Suka-color.jpg): the blue rounds off towards the
      // gangway on the 115 and the 113 alike, and the bellows stand before the door.
      for(const id of ['Y115','Y113'])assert(buildMesh('RSO_B3'+id+'_End',0).faces.some(f=>f[4]==='front-livery'),id);
      assert(localShapes.Y115.cars===6 && localShapes.Y115.number==='M7');
      assert(faces.some(f=>f[4]==='gangway-surround' && f[0]==='white'));
      assert(faces.some(f=>f[4]==='gangway-bellows'));
    }
    counts.push(faces.length);
    total++;
  }
  console.log(name,counts.join('/'));
}
console.log('PASS',keys.length,'modules',total,'LODs (source only)');
