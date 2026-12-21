// Expand the commuter photo meshes to player trains. Keep passing-car faces
// untouched. The driving windshield has a true opening through all FRP layers.
const throughStock=['T3020','T50504000','T3000','T3000R','T5080'];
function throughGlass(m,s,source){
 const windows=s.frontWindows|| (s.design==='egg'?[[-1.064,-.605,2.153,2.861],[-.383,1.096,2.148,2.821]]:
  s.design==='three'?[[-1.307,-.897,2.178,2.947],[-.738,-.163,2.17,2.944],[.002,1.297,2.175,3.00]]:
  [[s.top==='sakura'?-1.174:-1.212,-.876,2.041,2.99],[-.719,-.151,2.04,3.006],[.05,s.top==='sakura'?1.155:1.19,2.041,2.98]]);
 const clip=(poly,axis,t,positive)=>{
  const out=[];
  for(let i=0;i<poly.length;i++){
   const a=poly[i],b=poly[(i+1)%poly.length];
   const u=a[axis]-t,v=b[axis]-t;
   if(positive?u>=0:u<=0)out.push(a);
   if(u*v<0){
    const k=u/(u-v);
    const p=a.map((x,j)=>x+(b[j]-x)*k);
    const n=unit(p.slice(3,6));
    out.push([...p.slice(0,3),...n,...p.slice(6)]);
   }
  }
  return out;
 };
 const bottom=s.localStock?Math.min(...windows.map(w=>w[2])):2;
 const top=s.localStock?Math.max(...windows.map(w=>w[3])):3.05;
 for(const [mat,a,b,c,part] of source.faces){
  m.part=part;
  if(Math.max(a[2],b[2],c[2])<bottom || Math.min(a[2],b[2],c[2])>top ||
     Math.min(a[0],b[0],c[0])<s.join-.012 || part.includes('wiper') ||
     (s.localStock?(part==='lamps'||part==='cab-placard'):['grill','wire','steel','snow','led','tin','warm','beam','tail','tky'].includes(mat))){
   m.faces.push([mat,a,b,c,part]);continue;
  }
  let pieces=[[a,b,c]];
  for(const [l,r,lo,hi] of windows){
   const rest=[];
   for(let poly of pieces){
    if(poly.every(p=>p[1]<=l)||poly.every(p=>p[1]>=r)||poly.every(p=>p[2]<=lo)||poly.every(p=>p[2]>=hi)){
     rest.push(poly);continue;
    }
    for(const [axis,t,side] of [[1,l,true],[1,r,false],[2,lo,true],[2,hi,false]]){
     const outside=clip(poly,axis,t,!side);
     if(outside.length>=3)rest.push(outside);
     poly=clip(poly,axis,t,side);
     if(poly.length<3)break;
    }
   }
   pieces=rest;
  }
  for(const p of pieces)for(let j=1;j+1<p.length;++j)m.tri(mat,p[0],p[j],p[j+1]);
 }
 const F=s.design==='egg'?eggFace(m,s):faceMap(s);
 // A wraparound reveal avoids exposed edges on the cab side.
 m.part='windscreen';
 for(const [l,r,b,t] of windows){
  const G=(u,z,d=0)=>{
   const p=F(u,z,d);
   return [p[0],u,z];
  };
  m.patch('cabclear',G,l-.01,r+.01,b-.01,t+.01,.022,.009,14,6);
  for(const u of [l,r]){
   m.surface('rubber',(d,z)=>G(u,z,d),[-.088,.067],samples(b,t,7),u===r);
   m.patch('liner',G,u-.021,u+.021,b-.03,t+.03,-.091,0,2,5,true);
  }
  for(const z of [b,t]){
   m.surface('rubber',(u,d)=>G(u,z,d),samples(l,r,12),[-.088,.067],z===t);
   m.patch('liner',G,l-.01,r+.01,z-.022,z+.023,-.091,0,9,1,true);
  }
 }
}
function limitedSigns(m,s,city){
 const F=s.design==='egg'?eggFace(m,s):faceMap(s);
 const dest=city?['横浜','YOKOHAMA']:['海老名','EBINA'];
 m.part='destination';
 switch(s.design){
  case 'egg':display(m,F,0,3.269,1.474,.202,...dest,'特急',.042);break;
  case 'three':display(m,F,.681,3.195,1.006,.245,...dest,'特急',.068);break;
  case 'five':
   display(m,F,-.446,3.237,.664,.201,'特急','LTD EXP','',.078,'amber');
   display(m,F,.439,3.237,.76,.201,...dest,'',.078);break;
 }
}
function throughBody(m,id,role){
 const back=role==='Rear',lead=role==='End'||back;
 const base=stock[id];
 const s={...base,head:back?base.tail:base.head,rider:true,operable:true};
 if(role==='Leaf')return navyLeaf(m,s);
 if(role==='Inland'||role==='City')return limitedSigns(m,s,role==='City');
 frameBody(m,s,lead);
 running(m,s,lead,!lead,back);overhead(m,s,lead,role==='Pan',back);
 if(lead){
  sideMark(m,s,back);
  const front=new Mesh(m.lod);
  ({egg,three,five})[s.design](front,s,back);
  throughGlass(m,s,front);
  m.part='partition';
  const x=s.doors[3]+.86;
  m.panel('liner',0,x,0,2.1,s.half*2-.17,2.032,.046,.076);
  m.panel('cabclear',0,x-.049,0,2.46,.594,.768,.069,.019);
 }
}
