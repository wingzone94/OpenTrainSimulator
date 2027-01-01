// Inspect the binary arrays written by this project's Blender FBX exporter.
// Only use this with the local, hash-checked RC5 export, not arbitrary FBX.
'use strict';
const fs=require('node:fs'),zlib=require('node:zlib'),assert=require('node:assert/strict');
const {meshes,palette}=JSON.parse(fs.readFileSync('Art/Regional.json','utf8'));
function decoder(bytes,name,limit){
 return function array(label,type) {
  const tag=Buffer.from(String.fromCharCode(label.length)+label+type);
  const index=bytes.indexOf(tag);
  assert(index>=0,name+' missing '+label);
  const i=index+tag.length;
  const n=bytes.readUInt32LE(i),mode=bytes.readUInt32LE(i+4),length=bytes.readUInt32LE(i+8);
  const T=type==='d'?Float64Array:Int32Array;
  assert(n>0 && n<=limit && mode<=1 && i+12+length<=bytes.length,name+' '+label);
  const stored=bytes.subarray(i+12,i+12+length);
  const raw=mode?zlib.inflateSync(stored,{maxOutputLength:n*T.BYTES_PER_ELEMENT}):stored;
  assert.equal(raw.length,n*T.BYTES_PER_ELEMENT,name+' '+label);
  return new T(raw.buffer.slice(raw.byteOffset,raw.byteOffset+raw.length));
 }
}
function inspect(key,lod) {
 const name=key+'_L'+lod,level=meshes[key][lod];
 const bytes=fs.readFileSync('Art/Export/'+name+'.fbx');
 const array=decoder(bytes,name,level.exported*12);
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
 // Match the UE 4.27 FBX reader's check on float centimetre coordinates.
 // A very thin clipped triangle can survive Blender but disappear in UE.
 const p=new Float32Array(points),f=Math.fround;
 for(let i=0;i<poly.length;i+=3){
  const a=3*poly[i],b=3*poly[i+1],c=3*~poly[i+2];
  const u=f(p[b]-p[c]),v=f(p[b+1]-p[c+1]),w=f(p[b+2]-p[c+2]);
  const x=f(p[a]-p[c]),y=f(p[a+1]-p[c+1]),z=f(p[a+2]-p[c+2]);
  const n2=(f(v*z)-f(w*y))**2+(f(w*x)-f(u*z))**2+(f(u*y)-f(v*x))**2;
  assert(n2>=1e-8,name+' UE degenerate face '+i/3);
 }
 console.log([name,level.exported,level.vertices,used.size,error.toExponential(4)].join(','));
}
const keys=Object.keys(meshes).filter(k=>k.startsWith('RSO_B3W285_')).sort();
assert.equal(keys.length,10);
console.log('file,triangles,vertices,palette_tiles,max_normal_error');
for(const key of keys)for(let i=0;i<3;++i)inspect(key,i);

// Project the moving CabMain FBX onto each dial face. Positions in cm in
// Unreal's left/right convention, relative to the raised desk. Keep stdout CSV.
function inspectHandles(){
 const name='CabMain_L0';
 const bytes=fs.readFileSync('Art/Export/'+name+'.fbx');
 const read=decoder(bytes,name,10000);
 const pos=read('Vertices','d'),poly=read('PolygonVertexIndex','i');
 assert(pos.length%3===0 && poly.length%3===0 && pos.every(Number.isFinite));
 const source=fs.readFileSync('Source/OTGame/Private/Drive/FleetView.cpp','utf8');
 const match=source.match(/constexpr float SunriseGripScale=([.0-9]+)f;/);
 assert(match,'285 grip calibration missing');
 const scale=Number(match[1]);
 assert(scale>=.65 && scale<=1);
 let checked=0;
 for(const eye of [[-215,-82,265.5],[-168,-82,261]]){
  for(const right of [false,true])for(let degree=0;degree<=(right?45:35);degree++){
   const angle=degree*Math.PI/180,c=Math.cos(angle),s=Math.sin(angle),sign=right?-1:1;
   const points=[];
   for(let i=0;i<pos.length;i+=3){
    const x=scale*pos[i],y=-scale*pos[i+1],z=scale*pos[i+2];
    const X=-124.8+sign*(x*c-z*s),Y=(right?-39.2:-114.9)+sign*y,Z=204+x*s+z*c;
    assert(X>eye[0]&&X< -104);
    points.push([X,Y,Z]);
   }
   for(const [cx,cy,radius] of [[-103.8,-111.5,7.4],[-104.1,-79.6,10.8],[-104.1,-56.1,7.8]]){
    const projected=points.map(([x,y,z])=>{
     const t=(cx-eye[0])/(x-eye[0]);
     return [eye[1]+t*(y-eye[1])-cy,eye[2]+t*(z-eye[2])-212.3];
    });
    // Every projected triangle must clear the entire circular face.
    for(let i=0;i<poly.length;i+=3){
     const tri=[projected[poly[i]],projected[poly[i+1]],projected[~poly[i+2]]];
     let left=false,rightSide=false;
     for(let j=0;j<3;j++){
      const [x,y]=tri[j],[u,v]=tri[(j+1)%3],dx=u-x,dy=v-y;
      const t=Math.min(1,Math.max(0,-(x*dx+y*dy)/(dx*dx+dy*dy||1)));
      const gap=Math.hypot(x+t*dx,y+t*dy)-radius;
      assert(gap>0,'285 handle obscures dial at '+[eye[0],degree,cy,gap]);
      const cross=x*v-y*u;
      left ||= cross>0;rightSide ||= cross<0;
     }
     assert(left&&rightSide,'285 handle covers dial centre');
    }
    checked++;
   }
  }
 }
 console.error('PASS',checked,'handle / dial clearance checks');
}
inspectHandles();
