// Offline data preparation only. Nothing in the packaged game requires Node.
'use strict';
const fs=require('node:fs'),path=require('node:path');
const parts=require('./order.json');
const code=parts.map(part=>fs.readFileSync(path.join(__dirname,part+'.js'),'utf8')).join('\n');
const {assets,buildMesh,palette,stock}=new Function(code+'\nreturn {assets,buildMesh,palette,stock}')();
const out=process.argv[2];
const prefixes=(process.env.OT_EXPORT_ONLY||'').split(',');
const keys=Object.keys(palette),matId=Object.fromEntries(keys.map((k,i)=>[k,i]));
const manifest={palette,stock,meshes:{}};
if(keys.length>256)throw Error('regional material page full');
for(const name in assets){
 if(!prefixes.some(p=>name.startsWith(p)))continue;
 const records=manifest.meshes[name]=[];
 for(const level of [0,1,2]){
  const mesh=buildMesh(name,level),faces=mesh.faces,rows=new Float32Array(faces.length*3*11);
  const parts=[],counts={};
  let k=0;
  for(const [mat,a,b,c,group] of faces){
   if(matId[mat]===undefined)throw Error('Unknown material '+mat);
   if(counts[group]===undefined){parts.push(group);counts[group]=0}
   counts[group]++;
   for(const vertex of [a,b,c]){
    if(vertex.length!==9 || !vertex.every(Number.isFinite))throw Error(name+' invalid vertex');
    rows.set(vertex,k);k+=9;rows[k++]=matId[mat];rows[k++]=parts.indexOf(group);
   }
  }
  fs.writeFileSync(path.join(out,name+'_L'+level+'.f32'),Buffer.from(rows.buffer));
  records.push({count:faces.length,parts,counts});
 }
 console.log(name,records.map(r=>r.count).join('/'));
}
if(!Object.keys(manifest.meshes).length)throw Error('Empty selection');
fs.writeFileSync(path.join(out,'assets.json'),JSON.stringify(manifest));
