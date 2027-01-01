// Inspect the binary arrays written by this project's Blender FBX exporter.
// Only use this with the local, hash-checked RC5 export, not arbitrary FBX.
'use strict';
const fs=require('node:fs'),zlib=require('node:zlib'),assert=require('node:assert/strict');
const {meshes,palette}=JSON.parse(fs.readFileSync('Art/Regional.json','utf8'));
function inspect(key,lod) {
 const name=key+'_L'+lod,level=meshes[key][lod];
 const bytes=fs.readFileSync('Art/Export/'+name+'.fbx');
 function array(label,type) {
  const tag=Buffer.from(String.fromCharCode(label.length)+label+type);
  const index=bytes.indexOf(tag);
  assert(index>=0,name+' missing '+label);
  const i=index+tag.length;
  const n=bytes.readUInt32LE(i),mode=bytes.readUInt32LE(i+4),length=bytes.readUInt32LE(i+8);
  const T=type==='d'?Float64Array:Int32Array;
  assert(n>0 && n<=level.exported*12 && mode<=1 && i+12+length<=bytes.length,name+' '+label);
  const stored=bytes.subarray(i+12,i+12+length);
  const raw=mode?zlib.inflateSync(stored,{maxOutputLength:n*T.BYTES_PER_ELEMENT}):stored;
  assert.equal(raw.length,n*T.BYTES_PER_ELEMENT,name+' '+label);
  return new T(raw.buffer.slice(raw.byteOffset,raw.byteOffset+raw.length));
 }
 const points=array('Vertices','d'),poly=array('PolygonVertexIndex','i');
 const normals=array('Normals','d'),ni=array('NormalsIndex','i');
 const uv=array('UV','d'),ui=array('UVIndex','i');
 const colors=array('Colors','d'),ci=array('ColorIndex','i');
 assert.equal(points.length,level.vertices*3,name);
 assert.equal(poly.length,level.exported*3,name);
 for(const indices of [ni,ui,ci])assert.equal(indices.length,poly.length,name);
 assert(points.every(Number.isFinite) && colors.every(Number.isFinite),name);
 assert(normals.length%3===0 && uv.length%2===0 && colors.length%4===0,name);
 let error=0;
 for(let i=0;i<normals.length;i+=3)
  error=Math.max(error,Math.abs(Math.hypot(normals[i],normals[i+1],normals[i+2])-1));
 assert(error<.01,name+' non-unit normals '+error);
 const used=new Set(),size=Object.keys(palette).length;
 for(let i=0;i<poly.length;++i){
  const vertex=i%3===2?~poly[i]:poly[i];
  assert(vertex>=0 && vertex<level.vertices && ni[i]>=0 && ni[i]<normals.length/3 &&
         ci[i]>=0 && ci[i]<colors.length/4 && ui[i]>=0 && ui[i]<uv.length/2,name+' bad index');
  const u=uv[2*ui[i]],v=uv[2*ui[i]+1];
  const tile=Math.floor(16*u)+16*Math.floor(16*(1-v));
  assert(u>=0 && u<1 && v>0 && v<=1 && tile>=0 && tile<size,name+' bad palette UV');
  used.add(tile);
 }
 console.log([name,level.exported,level.vertices,used.size,error.toExponential(4)].join(','));
}
const keys=Object.keys(meshes).filter(k=>k.startsWith('RSO_B3W285_')).sort();
assert.equal(keys.length,10);
console.log('file,triangles,vertices,palette_tiles,max_normal_error');
for(const key of keys)for(let i=0;i<3;++i)inspect(key,i);
