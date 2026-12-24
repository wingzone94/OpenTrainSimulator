// In-memory survey before baking the non-branch fleet. Limits describe the
// selected photographic fits, not tolerances of the full-size vehicles.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const dir=path.resolve(__dirname,'../../Tools/RailArt/PhotoFleet');
const src=require(path.join(dir,'order.json')).map(f=>fs.readFileSync(path.join(dir,f+'.js'),'utf8')).join('\n');
const {stock,assets,buildMesh,materials,faceMap,eggFace,hfF,navyF,odawaraForm}=
 new Function(src+'\nreturn {stock,assets,buildMesh,materials,faceMap,eggFace,hfF,navyF,odawaraForm};')();
const max={HF01:.08,T3020:.34,T3000:.105,T3000R:.105,T50504000:.092,T5080:.092,
 S11000:.153,S10000:.15,S8000:.24,S9000:.14,S12000:.12,S20000:.065,
 Joban:.052,Chiyoda:.074,Odakyu:.063};
for(const [id,t] of Object.entries(max)){
 const s=stock[id],F=!s?odawaraForm(id):id==='HF01'?hfF:id==='T3020'?eggFace(null,s):s.rider?navyF(s):faceMap(s);
 const x=z=>F(0,z)[0],rake=x(2.15)-x(3.15);
 assert(rake>.005&&rake<t,id+' setback '+rake);
 for(let z=2.15;z<3.15;z+=.025){
  const [x1,u1,h1]=F(.895,z),[x2,u2,h2]=F(-.895,z);
  assert(Math.abs(x1-x2)+Math.abs(u1+u2)+Math.abs(h1-h2)<1e-6,id+' reflective symmetry of shell');
  assert(x(z+.02)<=x(z)+.0001,id+' folded return');
 }
 console.log(id,(rake*1000).toFixed(1)+' mm');
}
const entries=Object.keys(assets).filter(k=>!/^RSO_(B3|RV_)/.test(k));
assert.equal(entries.length,151);
// Cars and buses beside the line: on the ground, legal size, light far LOD.
const road=Object.keys(assets).filter(k=>k.startsWith('RSO_RV_'));
assert.equal(road.length,10);
for(const k of road)for(let i=0;i<3;i++){
 const {faces}=buildMesh(k,i),lo=[9,9,9],hi=[-9,-9,-9];
 for(const f of faces)for(const p of f.slice(1,4)){
  assert(p.slice(0,6).every(Number.isFinite),k);
  for(let c=0;c<3;c++){lo[c]=Math.min(lo[c],p[c]);hi[c]=Math.max(hi[c],p[c])}
 }
 assert(lo[2]>-.03 && lo[2]<.03,k+' ground '+lo[2]);
 assert(hi[0]-lo[0]<(k.includes('Bus')?11.6:5.1) && hi[2]<3.4 && hi[1]<1.6 && lo[1]>-1.6,k+' size '+[lo,hi]);
 assert(faces.length<[13000,6500,3400][i],k+' LOD'+i+' '+faces.length);
}
let n=0,fronts=0;
for(const k of entries)for(let i=0;i<3;i++){
 const {faces}=buildMesh(k,i);
 // Opaque passing stock uses the blue 'sea' material on the gangway
 // window or (Ebina) the panorama. The driver's aperture in the
 // operating model must still carry the transparent cab material.
 const sea=/^(Meet(T3020|S8000|S9000)|RSO_Ebina)/.test(k);
 const driving=/^(R521_|RSO_[TS])/.test(k);
 let left=false,right=false,clear=false;
 for(const f of faces){
  if(!Object.hasOwn(materials,f[0]))throw Error(k+' material '+f[0]);
  for(let a=1;a<=3;a++){
   const v=f[a];
   if(v.length!==9||!v.every(Number.isFinite))throw Error(k+' invalid vertex '+v);
   const [x,y,z,nx,ny,nz]=v;
   const r=nx*nx+ny*ny+nz*nz;
   if(r<.99||r>1.01)throw Error(k+' normal '+r);
   if((f[0]==='windscreen'||f[0]==='cabclear'||(sea&&f[0]==='sea'))&&x>7.3&&Math.abs(y)<1.29&&z>2.14&&z<3.46){
    if(y>.4)right=true;
    if(f[0]==='cabclear'&&y>.4)clear=true;
    if(y<-.4)left=true;
   }
  }
 }
 if(/_(End|Rear|Cab)$/.test(k)||/^R521_[MT]$/.test(k)){
  assert(left&&right,k+' L'+i+' cab glazing '+left+' '+right);
  assert(!driving||clear,k+' missing driver aperture');
  fronts++;
 }
 n++;
}
assert.equal(n,453);
assert(fronts>=120);
console.log('PASS',n,'mesh levels;',fronts,'cab levels');
