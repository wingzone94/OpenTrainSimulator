'use strict';
// 251 series, measured by eye from photographs of 29 December 2026: a rounded
// green bow, three lamps behind one glass under a deep raked windscreen that
// runs round into the cab doors, and two projector lamps in its upper edge.
Object.assign(trunkFronts,{
 x251(m,s,base){
  // Near the corners the skin faces sideways: lift coatings that way too.
  const F=(u,z,d=0)=>{const p=base(u,z,d);p[1]+=(u<0?-1:1)*d*smooth(map(abs(u),s.half*.86,s.half));return p};
  const green=paintB3('12a79c'),violet=paintB3('5b63b8'),dark=paintB3('2b323d');
  const J=s.join,W=s.half;
  m.part='front-livery';
  m.surface('white',(u,z)=>F(u,z,.004),samples(-pi/2,pi/2,m.L(44,26,16)).map(k=>W*sin(k)),[.985,1.10,1.22,1.35,1.48,1.60],false,true,green);
  m.surface('white',(u,z)=>F(u,z,.005),samples(-pi/2,pi/2,m.L(44,26,16)).map(k=>W*sin(k)),[1.60,1.655],false,true,violet);
  for(const a of both){
   const wall=(v,z,d)=>{const p=F(a*W,z);return [mix(J,p[0],v),mix(a*radiusAt(s,z),p[1],v)+a*d,mix(z,p[2],v)]};
   // The green field drops from the side stripe to the bow.
   const hi=v=>mix(1.80,1.60,smooth(v));
   m.surface('white',(v,k)=>wall(v,mix(.985,hi(v),k),.006),samples(0,1,m.L(10,6,3)),[0,.25,.5,.75,1],a>0,true,green);
   m.surface('white',(v,k)=>wall(v,hi(v)+k*.058,.007),samples(0,1,m.L(10,6,3)),[0,1],a>0,true,violet);
   // Quarter glass between the windscreen and the cab door.
   m.part='quarter-light';
   for(const [mat,g,d] of [['seal',0,.010],['windscreen',.030,.016]])
    m.surface(mat,(v,k)=>{const z=mix(mix(2.10,1.98,v)+g,mix(3.02,2.05+.35*(1-v),v**.7)-g,k);return wall(mix(.06+g*.4,.86-g*.4,v),z,d)},samples(0,1,m.L(10,6,3)),samples(0,1,m.L(6,4,2)),a>0);
   m.part='front-livery';
  }
  m.part='upper-mask';
  m.patch('white',F,-1.400,1.400,1.700,1.985,.012,[.10,.05],m.L(34,20,10),4,false,dark);
  m.patch('seal',F,-1.360,1.360,1.965,3.330,.014,[.12,.30],m.L(34,20,10),m.L(12,8,5));
  m.patch('windscreen',F,-1.315,1.315,2.000,3.290,.030,[.10,.27],m.L(34,20,10),m.L(12,8,5));
  // Shade across the top of the glass, where the two projectors sit.
  m.patch('obsidian',F,-1.10,1.10,3.150,3.275,.040,.06,m.L(20,12,6),2);
  for(const a of both){
   m.part='lamps';
   lens(m,F,a*.88,3.215,.040,.050,s.back?'marker':'beam');
   m.part='upper-mask';
  }
  m.part='lamps';
  m.patch('edge',F,-.390,.390,1.725,1.905,.022,.030,12,3);
  m.patch('obsidian',F,-.372,.372,1.740,1.890,.028,.024,12,3);
  for(const k of [-1,0,1]){
   rectangularLight(m,F,k*.235,1.815,.190,.110,.036,s.back?'marker':'beam');
  }
  for(const a of both){m.patch('edge',F,a*.98-.17,a*.98+.17,1.752,1.858,.020,.02,6,2);
   rectangularLight(m,F,a*.98,1.805,.290,.074,.028,s.back?'tail':'redglass')}
  if(m.mid){
   m.part='gangway-surround';
   m.patch('seam',F,-.42,.42,1.02,1.52,.010,.04,10,4);m.patch('white',F,-.408,.408,1.032,1.508,.014,.035,10,4,false,green);
   m.part='front-lettering';lettering(m,F,'SUPER VIEW',0,1.565,.52,.044,.014,'frost');
  }
 }
});
