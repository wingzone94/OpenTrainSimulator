// Export unshaded geometry to a temporary inspection cache, without touching Art.
const fs=require('node:fs'),path=require('node:path');
const [src,out,...names]=process.argv.slice(2);
const source=JSON.parse(fs.readFileSync(path.join(src,'order.json'))).map(
  f=>fs.readFileSync(path.join(src,f+'.js'),'utf8')).join('\n');
const {buildMesh,palette}=new Function(source+'\nreturn {buildMesh,palette}')();
const colors=Object.fromEntries(Object.entries(palette).map(([k,[hex]])=>[k,[0,2,4].map(i=>parseInt(hex.slice(i,i+2),16))]));
// The quick FBX pass carries authored vertex colours but skips the costly
// ray bake. Production export.cjs remains the authority for cooked assets.
if(names[0]==='--fbx'){
 const index=Object.fromEntries(Object.keys(palette).map((m,i)=>[m,i]));
 fs.writeFileSync(path.join(out,'palette.json'),JSON.stringify(palette));
 for(const name of names.slice(1))for(let level=0;level<3;level++){
  const m=buildMesh(name,level),data=new Float32Array(m.faces.length*33);
  let i=0;
  for(const [mat,a,b,c] of m.faces)for(const v of [a,b,c]){
   data.set(v,i);
   data[i+9]=index[mat];
   i+=11;
  }
  if(!data.every(Number.isFinite))throw Error(name);
  fs.writeFileSync(path.join(out,name+'_L'+level+'.f32'),Buffer.from(data.buffer));
 }
 process.exit(0);
}
for(const name of names){
 const dest=path.join(out,name+'.bin');
 if(fs.existsSync(dest))continue;
 const m=buildMesh(name,0);
 const data=new Float32Array(m.faces.length*27);
 const parts={};
 let i=0;
 for(const [mat,a,b,c,part] of m.faces){
  parts[part]=(parts[part]||0)+1;
  for(const p of [a,b,c]){
   for(let j=0;j<6;j++)data[i++]=p[j];
   for(let j=0;j<3;j++)data[i++]=colors[mat][j]*Math.sqrt(Math.max(0,p[6+j]));
  }
 }
 if(!data.every(Number.isFinite))throw Error(name);
 fs.writeFileSync(dest+'.json',JSON.stringify(parts));
 fs.writeFileSync(dest+'.tmp',Buffer.from(data.buffer));
 fs.renameSync(dest+'.tmp',dest);
}
