// Expand the commuter photo meshes to player trains. Keep passing-car faces
// untouched. The driving windshield has a true opening through all FRP layers.
const throughStock=['T3020','T50504000','T3000','T3000R','T5080'];
function throughGlass(m,s,source){
 const glassMats=new Set(['windscreen','clear','cabclear','glass','glaze','window']);
 const tintGlass=f=>{
  if(!s.glassTint)return f;
  const [mat,a,b,c,part]=f;
  if(!glassMats.has(mat))return f;
  if(a[6]<.99||a[7]<.99||a[8]<.99)return f;
  const g=glassColor(s.glassTint,mat);
  const T=v=>[v[0],v[1],v[2],v[3],v[4],v[5],v[6]*g[0],v[7]*g[1],v[8]*g[2]];
  return [mat,T(a),T(b),T(c),part];
 };
 if(s.dome||s.prow){for(const f of source.faces)m.faces.push(tintGlass(f));return} // the glass is part of the dome
 const windows=s.frontWindows|| (s.design==='egg'?[[-1.064,-.605,2.153,2.861],[-.383,1.096,2.148,2.821]]:
  s.design==='three'?[[-1.307,-.897,2.178,2.947],[-.738,-.163,2.17,2.944],[.002,1.297,2.175,3.00]]:
  [[s.top==='sakura'||s.renewed?-1.174:-1.212,-.876,2.041,2.99],[-.719,-.151,2.04,3.006],[.05,s.top==='sakura'||s.renewed?1.155:1.19,2.041,2.98]]);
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
 for(const raw of source.faces){
  const [mat,a,b,c,part]=tintGlass(raw);
  m.part=part;
  if(Math.max(a[2],b[2],c[2])<bottom || Math.min(a[2],b[2],c[2])>top ||
     Math.min(a[0],b[0],c[0])<s.join-.012 || part.includes('wiper') || part==='count-badge' ||
     (s.localStock?(part==='lamps'||part==='cab-placard'||part==='gangway-bellows'):['grill','wire','steel','snow','led','tin','warm','beam','tail','tky'].includes(mat))){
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
 const F=s.map||(s.design==='egg'?eggFace(m,s):faceMap(s));
 for(const [l,r,b,t] of windows)setWindscreen(m,s,F,l,r,b,t);
}
function limitedSigns(m,s,city,far){
 const type=far?'急行':'特急',en=far?'EXPRESS':'LTD EXP';
 const F=s.design==='egg'?eggFace(m,s):faceMap(s);
 const dest=far?['小川町','OGAWAMACHI']:city?['横浜','YOKOHAMA']:['海老名','EBINA'];
 m.part='destination';
 switch(s.design){
  case 'egg':display(m,F,0,3.269,1.474,.202,...dest,type,.042);break;
  case 'three':display(m,F,.681,3.195,1.006,.245,...dest,type,.068);break;
  case 'five':
   display(m,F,-.446,3.237,.664,.201,type,en,'',.078,'amber');
   display(m,F,.439,3.237,.76,.201,...dest,'',.078);break;
 }
}
// Trains of the Toyoko line: 'far' towards Motomachi-Chukagai, else Shibuya.
function toyokoSigns(m,s,type,far){
 const F=s.design==='egg'?eggFace(m,s):faceMap(s),en={'各停':'LOCAL','急行':'EXPRESS','特急':'LTD EXP'}[type];
 m.part='destination';
 const place=far==='日吉'?[far,'HIYOSHI']:far==='目黒'?[far,'MEGURO']:null;
 if(s.design==='egg')return display(m,F,0,3.269,1.474,.202,...place,type,.042);
 if(s.design==='three')return display(m,F,.681,3.195,1.006,.245,...place,type,.068);
 display(m,F,-.446,3.237,.664,.201,type,en,'',.078,'amber');
 display(m,F,.439,3.237,.76,.201,...(place||far==='桜木町'&&[far,'SAKURAGICHO']||(far?['元町・中華街','MOTOMACHI-CHUKAGAI']:['渋谷','SHIBUYA'])),'',.078);
}
const toyokoRoles={Board:['各停',true],Return:['各停',false],Express:['急行',true],ExpressUp:['急行',false],Sakuragicho:['各停','桜木町'],ExpressSakuragicho:['急行','桜木町'],Motomachi:['特急',true],Shibuya:['特急',false],Hiyoshi:['各停','日吉'],ExpressHiyoshi:['急行','日吉'],Meguro:['各停','目黒'],ExpressMeguro:['急行','目黒']};
function throughBody(m,id,role){
 const back=role==='Rear',lead=role==='End'||back;
 const base=stock[id];
 if(role==='Desk')return branchDesk(m,'G315'); // one lever for power and brake, like the MSE's stand-in
 const s={...base,head:back?base.tail:base.head,rider:true,operable:true};
 if(role==='Leaf')return navyLeaf(m,s);
 if(toyokoRoles[role])return toyokoSigns(m,s,...toyokoRoles[role]);
 if(role==='Inland'||role==='City'||role==='Ogawa')return limitedSigns(m,s,role==='City',role==='Ogawa');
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
