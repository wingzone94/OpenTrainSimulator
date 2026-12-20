// Run from project root before Blender export. These tests exercise the
// geometry sent to the importer, including material names and cab sightlines.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const dir=path.resolve(__dirname,'../../Tools/RailArt/PhotoFleet');
const source=require(path.join(dir,'order.json')).map(f=>fs.readFileSync(path.join(dir,f+'.js'),'utf8')).join('\n');
const {buildMesh,assets,localShapes,palette,sub,dot,cross}=new Function(source+
 '\nreturn {buildMesh,assets,localShapes,palette,sub,dot,cross};')();
// Segment/triangle, both windings. The driving eye in OTWorld is at -215
// cm from the front. Blender U is reflected once by Unreal's FBX reader.
function intersects(origin,dir,a,b,c){
 const e=sub(b,a),f=sub(c,a),h=cross(dir,f),det=dot(e,h);
 if(Math.abs(det)<1e-12)return false;
 const r=sub(origin,a),u=dot(r,h)/det;
 if(u<0||u>1)return false;
 const q=cross(r,e),v=dot(dir,q)/det;
 if(v<0||u+v>1)return false;
 const t=dot(f,q)/det;
 return t>0&&t<1;
}
function pathTest(faces,name,origin,rays){
 let panes=0;
 for(const delta of rays){
  let glass=false;
  for(const [mat,a,b,c,part] of faces){
   if(Math.max(a[0],b[0],c[0])<origin[0])continue;
   if(part==='wipers')continue;
   if(!intersects(origin,delta,a,b,c))continue;
   if(mat==='clear'||mat==='cabclear'){glass=true;continue;}
   assert.fail([name,part,mat,'driver view obstructed',delta].join(' '));
  }
  if(glass)panes++;
 }
 return panes;
}
const expected={
 G313:'End Rear Leaf Desk Board Return',G211:'End Rear Leaf Desk Pan',
 G315:'End Rear Leaf Desk Mid Pan Board Return',N233:'End Rear Leaf Desk Mid Pan Omiya Urawa Return',
 Y233:'End Rear Leaf Desk Mid Pan Board Return',Y205:'End Rear Leaf Desk Mid Pan Board Return',
 U113:'End Rear Leaf Desk Mid Pan',U223:'End Rear Leaf Desk Board Return',
 U227:'End Rear Leaf Desk Board Return',A131:'End Rear Leaf Desk Board Return Chiba',
 MSE:'End Rear Mid Pan',RSE:'End Rear Mid Pan Upper'
};
const all=Object.entries(expected).flatMap(([id,r])=>r.split(' ').map(role=>'RSO_B3'+id+'_'+role)).sort();
assert.deepEqual(Object.keys(assets).filter(k=>k.startsWith('RSO_B3')).sort(),all);
const rays=[[-.19,-.144],[0,-.169],[.21,-.137],[0,.041],[-.22,.1]].map(([y,z])=>[2.28,y,z]);
let checked=0,count=0;
for(const name of all){
 const [,series,role]=name.split('_'),local=localShapes[series.slice(2)];
 if(process.argv.length>2&&!process.argv.slice(2).some(k=>series==='B3'+k))continue;
 const levels=[];
 for(let lod=0;lod<3;lod++){
  const {faces}=buildMesh(name,lod);
  assert(faces.length,name);
  const groups=new Set();
  let xmin=20,xmax=-20,zmin=8,zmax=0;
  for(const [mat,a,b,c,part] of faces){
   groups.add(part);
   assert(Object.hasOwn(palette,mat),mat);
   for(const u of [a,b,c]){
    if(u.length!==9 || !u.every(Number.isFinite))assert.fail(name+' invalid vertex '+mat);
    xmin=Math.min(xmin,u[0]);xmax=Math.max(xmax,u[0]);zmin=Math.min(zmin,u[2]);zmax=Math.max(zmax,u[2]);
   }
  }
  if(role==='End'||role==='Rear'){
   assert(xmin>=-10.6&&xmax<=10.6&&xmax>9.62&&zmin>=-.072&&zmax<5.55,name);
   if(local){
    assert(groups.has('windscreen')&&groups.has('saloon-shell'),name);
    if(lod<2)assert(groups.has('cab-lining'),name);
   }
  }
  if(role==='Desk'){
   assert(groups.has('speedometer')&&groups.has('controller-indicator')&&groups.has('control-binnacles'),name);
   assert(xmin>=-2.82&&xmax<-.124&&zmax<=2.77,name);
  }
  if(role==='Upper')assert(groups.has('observation-windows'));
  if(local&&['End','Desk','Board','Urawa','Omiya'].includes(role)){
   const origin=[role==='Desk'?-2.15:7.85,.82,2.655];
   const glass=pathTest(faces,name,origin,rays);
   if(role==='End')assert.equal(glass,rays.length,name+' holes in front glass');
   checked+=rays.length;
  }
  levels.push(faces.length);
 }
 assert(levels[2]<levels[0],name+' distant LOD too heavy');
 ++count;
 console.log(name,levels.join('/'));
}
assert(count>0);
console.log('PASS',count,'meshes x 3 LOD,',checked,'sight line checks');
