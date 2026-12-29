'use strict';
// 251 series, measured by eye from photographs of 29 December 2026: a rounded
// turquoise bow, three lamps behind a single lens and a divided windscreen that
// runs round into the cab doors, with a pair of observation lights above the driving cab.
Object.assign(trunkFronts,{
 x251(m,s,base){
  // Near the corners the skin faces sideways: lift coatings that way too.
  const F=(u,z,d=0)=>{const p=base(u,z,d);p[1]+=(u<0?-1:1)*d*smooth(map(abs(u),s.half*.86,s.half));return p};
  const green=paintB3('49b4be'),violet=paintB3('5863a3'),dark=paintB3('303543');
  const J=s.join,W=s.half;
  m.part='front-livery';
  const U=samples(-pi/2,pi/2,m.L(48,32,18)).map(k=>W*sin(k));
  const rim=u=>1.46+.40*(abs(u)/W)**4;
  m.surface('white',(u,v)=>F(u,mix(.98,rim(u),v),.014),U,samples(0,1,9),false,true,green);
  m.surface('white',(u,v)=>F(u,rim(u)+v*.036,.017),U,[0,1],false,true,violet);
  for(const a of both){
   const wall=(v,z,d)=>{const p=F(a*W,z);return [mix(J,p[0],v),mix(a*radiusAt(s,z),p[1],v)+a*d,mix(z,p[2],v)]};
   // The green field drops from the side stripe to the bow.
   const hi=v=>mix(1.80,1.86,smooth(v));
   m.surface('white',(v,k)=>wall(v,mix(.985,hi(v),k),.006),samples(0,1,m.L(10,6,3)),[0,.25,.5,.75,1],a>0,true,green);
   m.surface('white',(v,k)=>wall(v,hi(v)+k*.058,.007),samples(0,1,m.L(10,6,3)),[0,1],a>0,true,violet);
   // Quarter glass between the windscreen and the cab door.
   m.part='quarter-light';
   for(const [mat,g,d] of [['seal',0,.010],['windscreen',.030,.016]])
    m.surface(mat,(v,k)=>{const z=mix(mix(2.10,1.98,v)+g,mix(3.02,2.05+.35*(1-v),v**.7)-g,k);return wall(mix(.06+g*.4,.86-g*.4,v),z,d)},samples(0,1,m.L(10,6,3)),samples(0,1,m.L(6,4,2)),a>0);
   m.part='front-livery';
  }
  // Dark wraparound apron under the cab. Its lower edge rises at the shoulders.
  m.part='upper-mask';
  const maskWidth=z=>1.304-.087*map(z,2.68,3.16)**2-.25*map(z,3.16,3.70)**2;
  m.surface('white',(u,v)=>F(u,mix(rim(u)+.031,1.99,v),.024),U,samples(0,1,7),false,true,dark);
  const edge=z=>maskWidth(z);
  const pane=(mat,g,b,t,d)=>m.patch(mat,F,z=>-edge(z)+g,z=>edge(z)-g,b,t,d,.037,m.L(38,26,16),m.L(12,9,6));
  pane('seal',0,1.945,3.677,.035);
  pane('windscreen',.035,1.985,3.088,.055);
  // Upper observation deck has its own split glass, separate from the driver's sightline.
  m.patch('white',F,z=>-edge(z)+.052,z=>edge(z)-.052,3.143,3.632,.062,.038,26,12,false,paintB3('536474'));
  pane('windscreen',.052,3.143,3.632,.081);
  m.part='wipers';
  m.patch('rubber',F,-.009,.009,1.962,3.642,.099,0,2,22);
  m.patch('rubber',F,-1.20,1.20,3.092,3.138,.082,.014,26,2);
  m.part='lamps';
  m.patch('edge',F,-.462,.462,1.546,1.828,.043,.036,16,4);
  m.patch('obsidian',F,-.438,.438,1.562,1.811,.051,.028,16,4);
  for(const k of [-1,0,1]){
   rectangularLight(m,F,k*.274,1.686,.239,.182,.067,s.back?'marker':'warm');
  }
  for(const a of both){
   rectangularLight(m,F,a*.877,1.744,.205,.042,.049,s.back?'tail':'unlit');
  }
  // Recess continues into the skirt. Narrow horizontal strip above the split.
  m.patch('well',F,-.412,.412,.985,1.188,.036,.046,14,4);
  m.patch('rubber',F,-1.40,1.40,.984,1.075,.028,.012,32,3);
  m.patch('well',F,-.398,.398,.688,1.102,.048,.027,14,5);
  if(m.mid){
   m.part='wipers';
   for(const a of both)wiper(m,F,[a*.72,1.905],[a*.43,2.017],[-a*.13,2.164],.106,true,true);
  }
 }
});
