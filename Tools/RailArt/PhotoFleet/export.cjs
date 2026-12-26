// Offline data preparation only. Nothing in the packaged game requires Node.
'use strict';
const fs=require('node:fs'),path=require('node:path'),{Worker,isMainThread,parentPort,workerData}=require('node:worker_threads');
const parts=require('./order.json');
const code=parts.map(part=>fs.readFileSync(path.join(__dirname,part+'.js'),'utf8')).join('\n');
const {assets,buildMesh,shadeMesh,palette,stock}=new Function(code+'\nreturn {assets,buildMesh,shadeMesh,palette,stock}')();
const out=isMainThread?process.argv[2]:workerData;
const prefixes=(process.env.OT_EXPORT_ONLY||'').split(',');
const keys=Object.keys(palette),matId=Object.fromEntries(keys.map((k,i)=>[k,i]));
if(keys.length>256)throw Error('regional material page full');
function write(name){
 const records=[];
 for(const level of [0,1,2]){
  const mesh=buildMesh(name,level),faces=shadeMesh(mesh.faces),rows=new Float32Array(faces.length*3*11);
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
 return records;
}
if(!isMainThread)parentPort.on('message',name=>parentPort.postMessage([name,write(name)]));
else{
 const names=Object.keys(assets).filter(n=>prefixes.some(p=>n.startsWith(p)));
 if(!names.length)throw Error('Empty selection');
 // Keep the order of the asset table: the shared index must not depend on timing.
 const manifest={palette,stock,meshes:Object.fromEntries(names.map(n=>[n,null]))};
 let next=0,left=names.length;
 for(let i=0;i<Math.min(+process.env.OT_EXPORT_WORKERS||2,names.length);i++){
  const w=new Worker(__filename,{workerData:out});
  const give=()=>next<names.length?w.postMessage(names[next++]):w.terminate();
  w.on('error',e=>{console.error(e);process.exit(1)});
  w.on('message',([name,records])=>{
   manifest.meshes[name]=records;console.log(name,records.map(r=>r.count).join('/'));
   if(!--left)fs.writeFileSync(path.join(out,'assets.json'),JSON.stringify(manifest));
   give();
  });
  give();
 }
}
