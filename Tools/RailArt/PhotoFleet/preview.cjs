// Quick look at a class without Blender: node preview.cjs OUT.png ID[,ID...] [front|skew|side|rear|mid]
'use strict';
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib');
const parts=JSON.parse(fs.readFileSync(path.join(__dirname,'order.json'),'utf8')).concat('studio');
const {buildMesh,renderCPU,shadeMesh,Mesh,localCar}=new Function(parts.map(p=>fs.readFileSync(path.join(__dirname,p+'.js'),'utf8')).join('\n')+
 '\nreturn {buildMesh,renderCPU,shadeMesh,Mesh,localCar};')();
const views={front:[{yaw:0,span:4.4,target:[9.5,0,1.98]}],skew:[{yaw:-.5,span:4.4,target:[8.9,0,1.98]}],
 side:[{yaw:-Math.PI/2,span:6.2,target:[4,0,1.98],w:1100}],rear:[{yaw:0,span:4.4,target:[9.5,0,1.98]}],
 mid:[{yaw:-Math.PI/2,span:6.2,target:[4,0,1.98],w:1100}]};
function png(w,h,rgb){
 const crc=b=>zlib.crc32(b)>>>0,chunk=(t,d)=>{const b=Buffer.concat([Buffer.from(t),d]),o=Buffer.alloc(b.length+8);
  o.writeUInt32BE(d.length,0);b.copy(o,4);o.writeUInt32BE(crc(b),b.length+4);return o};
 const head=Buffer.alloc(13);head.writeUInt32BE(w,0);head.writeUInt32BE(h,4);head[8]=8;head[9]=2;
 const raw=Buffer.alloc((w*3+1)*h);
 for(let j=0;j<h;j++)for(let i=0;i<w*3;i++)raw[j*(w*3+1)+1+i]=rgb[j*w*3+i];
 return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',head),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);
}
const [dest,ids,mode='skew']=process.argv.slice(2);
if(mode==='blind')views.blind=[-1,1].map(a=>({yaw:a*Math.PI/2,pitch:0,ortho:true,w:750,h:280,span:.42,ss:2}));
const cache=new Map();
for(const view of mode==='all'?Object.keys(views):[mode]){
const out=mode==='all'?path.join(dest,view+'.png'):dest;
const role=view==='rear'||view==='blind'?'Rear':view==='mid'?'Mid':'End';
const shots=ids.split(',').flatMap(id=>{if(id==='D11'){views.rear[0].yaw=Math.PI;views.rear[0].target=[-8.5,0,1.98];views.mid[0].target=[0,0,1.98]}const key=id+'_'+role;
 if(!cache.has(key)){
 const m=['U223','A131','E127','G313'].includes(id)&&role==='Mid'?(()=>{const car=new Mesh(0);localCar(car,id,'Mid');return car})():buildMesh('RSO_B3'+id+'_'+(['C373','B131','G211','U115','K115','N115'].includes(id)&&role==='Mid'?'Pan':id==='F63'&&role==='Mid'?'End':id==='D11'?'End':role),0),faces=shadeMesh(m.faces||m);
 if(view==='blind')for(const [i,o] of views.blind.entries()){
  const pts=(m.faces||m).filter(f=>f[4]==='side-destination'&&f[1][1]*(i?1:-1)>0).flatMap(f=>f.slice(1,4));
  if(!pts.length)throw Error('No destination for '+id);
  const bound=j=>{const v=pts.map(p=>p[j]);return [Math.min(...v),Math.max(...v)]};
  o.target=[0,1,2].map(j=>{const [l,r]=bound(j);return (l+r)/2});
  const [l,r]=bound(0);o.span=Math.max(.37,(r-l+.12)*o.h/o.w);
 }
 cache.set(key,faces);
 }
 const faces=cache.get(key);
 if(view==='side')cache.delete(key);
 console.log(id,faces.length);
 return views[view].map(o=>{const q={w:520,h:560,...o},r=renderCPU({faces},q);return {w:q.w,h:q.h,px:r.pixels||r.rgb||r.data||r}})});
const W=shots.reduce((a,s)=>a+s.w,0),H=shots[0].h,all=Buffer.alloc(W*H*3);let x=0;
for(const s of shots){const n=s.px.length/(s.w*s.h);
 for(let j=0;j<H;j++)for(let i=0;i<s.w;i++)for(let c=0;c<3;c++)all[(j*W+x+i)*3+c]=Math.max(0,Math.min(255,s.px[(j*s.w+i)*n+c]));x+=s.w}
fs.writeFileSync(out,png(W,H,all));
}
