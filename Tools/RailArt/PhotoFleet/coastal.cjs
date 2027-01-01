// Export the existing original PhotoFleet shells in the route-specific liveries.
// OTD3 uses millimetres, signed unit normals and a small PBR palette per section.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const out=path.resolve(process.argv[2]);
fs.mkdirSync(out,{recursive:true});
const code=require('./order.json').map(n=>fs.readFileSync(path.join(__dirname,n+'.js'),'utf8')).join('\n');
const {localCar,Mesh,localShapes,materials,paintB3,kanji}=new Function(code+'\nreturn {localCar,Mesh,localShapes,materials,paintB3,kanji}')();
// Original 11-dot glyphs missing from the shared destination alphabet.
Object.assign(kanji,{
 蘇:'088 7ff 088 383 51e 7c4 55f 7c4 54e 7d5 554',
 西:'7ff 088 088 7ff 489 489 509 61f 401 401 7ff',
 幕:'088 7ff 088 1fc 104 1fc 7ff 288 5fd 114 130',
 張:'73f 420 7be 0a0 7be 43f 7d4 0d5 0d2 0dc 731',
 加:'200 200 7df 251 251 251 251 251 251 29f 590',
 茂:'088 7ff 088 012 3ff 210 212 214 28c 495 621'
});
const families={W201:'C201',K103:'B103',K201:'C201',K205:'Y205',K209:'S2095',U205:'Y205',U209:'S2095',U231:'S231'};
const targets={Tokyo:['東京','TOKYO'],Soga:['蘇我','SOGA'],Fuchu:['府中本町','FUCHUHOMMACHI'],
 Nishi:['西船橋','NISHI-FUNABASHI'],Omiya:['大宮','OMIYA'],Hachioji:['八王子','HACHIOJI'],Makuhari:['海浜幕張','KAIHIMMAKUHARI']};
function encode(name,faces){
 const groups=new Map(),seen=new Set();
 const cross=(a,b,c)=>a.map((_,i)=>{const k=(i+1)%3,l=(i+2)%3;return (b[k]-a[k])*(c[l]-a[l])-(b[l]-a[l])*(c[k]-a[k]);});
 const dot=(a,b)=>a.reduce((s,x,i)=>s+x*b[i],0);
 for(const [mat,a,b,c] of faces){
  const v=[a,b,c], xyz=v.map(q=>q.slice(0,3).map(x=>Math.round(x*1000)));
  const N=cross(...xyz);
  if(!dot(N,N))continue;
  const key=xyz.map(p=>p.join(',')).sort().join('/');
  if(seen.has(key))continue;
  seen.add(key);
  const plain=cross(...v.map(q=>q.slice(0,3))),reverse=dot(N,plain)<0;
  const info=materials[mat];assert(info,mat);
  const col=info.slice(0,3).map((x,i)=>Math.round(255*Math.min(1,x*(Math.max(0,(a[i+6]+b[i+6]+c[i+6])/3)**(1/2.2)))));
  const glow=info[5]||0,metal=info[4],rough=info[3];
  const glass=mat==='clear'||mat==='cabclear';
  const k=glass?'glass':col.map(x=>Math.round(x/20)).join(',')+'|'+(metal>.47)+'|'+(glow>0);
  if(!groups.has(k))groups.set(k,{rgb:col[0]*65536+col[1]*256+col[2],metal,rough,glow,tri:[]});
  const buf=Buffer.alloc(36);
  for(const [i,j] of (reverse?[0,2,1]:[0,1,2]).entries()){
   const p=xyz[j],normal=v[j].slice(3,6),len=Math.hypot(...normal);
   assert(len>.01 && p.every(x=>Math.abs(x)<14000),name);
   const packed=p.concat(normal.map(x=>Math.round(32760*x/len)));
   for(let l=0;l<6;l++)buf.writeInt16LE((l%3===1?-1:1)*packed[l],12*i+2*l);
  }
  groups.get(k).tri.push(buf);
 }
 const glass=groups.get('glass');groups.delete('glass');
 const list=[...groups.values()].sort((a,b)=>b.tri.length-a.tri.length);
 // Collapse small color variations into the nearest retained finish; retain lights.
 const keep=list.filter((g,i)=>i<12||g.glow>0);
 const dist=(a,b)=>[0,8,16].reduce((s,k)=>s+(((a.rgb>>k)&255)-((b.rgb>>k)&255))**2,2000*(a.metal-b.metal)**2);
 for(const g of list.filter(g=>!keep.includes(g))){
  const nearest=keep.filter(x=>!(x.glow>0)).reduce((x,y)=>dist(g,x)<dist(g,y)?x:y);
  for(const t of g.tri)nearest.tri.push(t);
 }
 if(glass)keep.splice(1,0,glass);
 assert(keep.length&&keep.length<=128 && seen.size,name);
 const h=Buffer.alloc(8);h.writeUInt32LE(0x3344544f);h.writeUInt32LE(keep.length,4);
 const blocks=[h];
 for(const g of keep){
  const b=Buffer.alloc(20);b.writeUInt32LE(g.rgb);[g.metal,g.rough,g.glow].forEach((x,i)=>{assert(Number.isFinite(x));b.writeFloatLE(x,4+4*i)});
  b.writeUInt32LE(g.tri.length,16);blocks.push(b,Buffer.concat(g.tri));
 }
 const data=Buffer.concat(blocks);assert(data.length<10000000);
 fs.writeFileSync(path.join(out,name+'.otm'),data);
 console.log(name,seen.size,keep.length,!!glass);
}
for(const [prefix,id] of Object.entries(families)){
 const stock=localShapes[id],je=prefix[0]==='K',solid=['W201','K103','K201'].includes(prefix);
 const color=je?'bb2149':'e65d1a';
 const spec={...stock,cars:prefix==='W201'?6:je?10:8,pan:je?(prefix==='K209'?132:146):prefix==='W201'?10:34};
 if(solid){spec.paint=prefix==='W201'?'86ba43':'098cb9';spec.tone=paintB3(spec.paint)}
 else{
  const band=je?[[1.46,1.8,color],[3.09,3.23,color]]:
    [[1.42,1.48,'492d23'],[1.48,1.56,'f4f1e8'],[1.56,1.82,color],[3.09,3.23,color]];
  spec.scheme=band.map(([a,b,t])=>[a,b,paintB3(t)]);
  spec.leafBelt=spec.scheme.filter(([a])=>a<2);spec.canary=color;
 }
 localShapes[id]=spec;
 for(const part of ['End','Rear','Pan','Mid','Leaf']){
  const m=new Mesh(1);localCar(m,id,part);encode(prefix+'_'+part,m.faces);
 }
 localShapes[id]=stock;
}
// Keep the lit panels independent of the shell so turnbacks cannot retain
// a destination from another line. Production builds stage these as NonUFS.
for(const [prefix,id] of Object.entries({...families,K5L:'KE5',K1L:'N233',W201:'C201'})){
 const stock=localShapes[id];
 const places=prefix==='W201'?['Kamo','Namba']:prefix[0]==='K'?['Tokyo','Soga']:['Nishi','Fuchu','Omiya','Hachioji','Makuhari','Tokyo'];
 for(const place of places){
  const words=targets[place]||({Kamo:['加茂','KAMO'],Namba:['JR難波','JR NAMBA']})[place];
  localShapes[id]={...stock,signs:{Board:['各停',...words]}};
  const m=new Mesh(0);localCar(m,id,'Board');encode(prefix+'_'+place,m.faces);
 }
 localShapes[id]=stock;
}
