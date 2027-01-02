'use strict';
// 251 series, measured by eye from photographs of 29 December 2026: a rounded
// turquoise bow, three lamps behind a single lens and a divided windscreen that
// runs round into the cab doors, with a pair of observation lights above the driving cab.
const view251={green:'23968f',violet:'5f68b0',dark:'2d3548'};
// Flank of the leading car, from Commons JREast251-Kuro250.JPG and
// JREast-251-RE-1-20180104-140246.jpg: a dark field sweeps up from the corner glass
// over the cab door to three arched lights, and the body hangs low between the trucks.
// The lengths are fitted between the existing doors of the shortened car.
function superViewFlank(m,s,base){
 const J=s.join,W=s.half,dark=paintB3(view251.dark),green=paintB3(view251.green),violet=paintB3(view251.violet);
 const line=(pts,x)=>{for(let i=1;i<pts.length;i++)if(x<=pts[i][0])return mix(pts[i-1][1],pts[i][1],map(x,pts[i-1][0],pts[i][0]));return pts.at(-1)[1]};
 const low=x=>line([[3.95,2.34],[4.9,2.30],[5.8,2.18],[6.5,2.06],[7.15,1.90],[7.27,1.60],[7.42,1.545],[8.20,1.545],[8.38,1.62],[8.46,1.80]],x);
 const high=x=>line([[3.95,2.36],[4.10,2.90],[4.25,3.36],[4.50,3.42],[5.5,3.40],[6.0,3.35],[6.6,3.26],[7.2,3.10],[7.75,2.90],[8.10,2.64],[8.30,2.34],[8.46,1.86]],x);
 for(const a of both){
  const S=(x,z,d=0)=>{
   if(x<=J)return [x,a*(W+d),z];
   const p=base(a*W,z),v=Math.min(1,(x-J)/Math.max(.02,p[0]-J));
   return [x,mix(a*W,p[1],v)+a*d,z];
  };
  const rev=a>0,field=(l,r,lo,hi,n)=>m.surface('white',(x,v)=>S(x,mix(lo(x),hi(x),v),.014),samples(l,r,n),samples(0,1,m.L(8,3,3)),rev,true,dark);
  const c=s.crew,g=s.crewWin;
  m.part='front-livery';
  m.surface('white',(x,z)=>S(x,z,.010),[5.45,5.95],[3.30,s.roof-.331],rev,true,s.tone);
  field(3.95,c-g[0],low,high,m.L(16,7,6));field(c+g[0],8.46,low,high,m.L(28,12,9));
  field(c-g[0],c+g[0],low,()=>Math.max(g[1],low(c)+.002),2);field(c-g[0],c+g[0],()=>g[2],high,2);
  // Sheets of glass in rubber. Top and foot may slope with the field.
  const pane=(x0,x1,b,t,r,slope=0)=>{
   const k=(typeof x1==='number'?(typeof x0==='number'?(x0+x1)/2:x1):x0),G=(x,z,d)=>S(x,z+slope*(x-k),d);
   const off=(f,e)=>typeof f==='number'?f+e:z=>f(z)+e;
   m.part='quarter-light';
   m.patch('seal',G,x0,x1,b,t,.020,r,m.L(6,3,2),m.L(6,2,2),rev);
   if(m.near)m.patch('edge',G,off(x0,.016),off(x1,-.016),b+.016,t-.016,.023,r,6,6,rev);
   m.patch('windscreen',G,off(x0,.026),off(x1,-.026),b+.026,t-.026,.026,r,m.L(6,3,2),m.L(6,2,2),rev);
  };
  pane(7.36,z=>8.36-.60*map(z,1.85,2.80)**1.5,1.60,2.75,[.16,.10]);
  pane(6.72,7.16,2.58,2.98,.05,-.20);pane(6.72,z=>7.16-.06*map(z,2.0,2.5),2.06,2.50,.05,-.20);
  pane(5.24,5.72,2.34,3.27,[.10,.13],-.13);pane(4.68,5.12,2.42,3.32,[.10,.13],-.08);pane(z=>4.16+.10*map(z,2.5,3.3),4.56,2.47,3.34,[.10,.13],-.04);
  // Cab door: a turquoise rail either side.
  m.part='cab-access';
  if(m.mid)for(const h of both){
   const f=m.faces.length,v=c+h*(s.crewHalf+.055);
   m.path('white',[S(v,1.24,.012),S(v,1.30,.060),S(v,2.30,.060),S(v,2.36,.012)],.019,6);tintFaces(m,f,green);
  }
  if(!m.mid){lowBody();continue}
  // Louvred cover behind the door and the sloping end of the dark panel below.
  m.part='side-louvre';
  m.patch('seam',S,4.02,5.02,1.22,1.96,.010,.05,3,3,rev);
  m.patch('white',S,4.035,5.005,1.235,1.945,.014,.05,3,3,rev,paintB3('d9dddd'));
  m.patch('white',S,4.035,5.005,1.235,1.80,.017,[.05,.001],3,2,rev,green);
  m.patch('white',S,4.035,5.005,1.80,1.86,.018,.001,2,1,rev,violet);
  for(const x of [4.10,4.55])for(let k=0;k<7;k++){
   const z=1.30+k*.066;m.patch('well',S,x,x+.39,z,z+.036,.021,.004,1,1,rev);
  }
  lowBody();
  function lowBody(){
   m.part='front-livery';
   // Dark panel of the lower saloon with its raised front end.
   const d=.013,P=(l,r,b,t)=>m.surface('white',(x,z)=>S(x,z,d),[l,r],[b,t],rev,true,dark);
   const X=[[-5.86,-3.98],[-3.85,-1.93],[-1.80,.12],[.25,2.17],[2.50,2.84]];
   P(-5.95,3.10,1.12,1.19);P(-5.95,3.10,1.84,1.92);
   let q=-5.95;for(const [l,r] of X){P(q,l,1.19,1.84);q=r}P(q,3.10,1.19,1.84);
   m.surface('white',(k,z)=>S(mix(2.56+.16*map(z,1.92,2.28),3.10+.10*map(z,1.92,2.28),k),z,d),[0,1],[1.92,2.28],rev,true,dark);
   // The sides hang between the trucks.
   m.part='low-body';
   const Z=m.mid?[.38,.50,.72,s.base+.05]:[.38,.72,s.base+.05],deep=z=>W+.016-.10*map(z,.90,.38)**2;
   const end=(h,z)=>h*(4.78+.14*map(z,.38,s.base));
   m.surface('white',(k,z)=>[mix(end(-1,z),end(1,z),k),a*deep(z),z],samples(0,1,m.L(6,3,2)),Z,rev,true,green);
   for(const h of both)m.surface('white',(k,z)=>[end(h,z),a*(deep(z)-k),z],[0,.45],Z,(h>0)!==rev,true,green);
   m.surface('under',(x,k)=>[x,a*(deep(.38)-k),.38],[-4.78,4.78],[0,.60],!rev);
  }
 }
}
Object.assign(trunkFronts,{
 x251(m,s,base){
  // Near the corners the skin faces sideways: lift coatings that way too.
  const F=(u,z,d=0)=>{const p=base(u,z,d);p[1]+=(u<0?-1:1)*d*smooth(map(abs(u),s.half*.86,s.half));return p};
  const green=paintB3(view251.green),violet=paintB3(view251.violet),dark=paintB3(view251.dark);
  const J=s.join,W=s.half;
  m.part='front-livery';
  const U=samples(-pi/2,pi/2,m.L(48,32,18)).map(k=>W*sin(k));
  // The belt runs level round the bow; the dark apron lies over it.
  m.surface('white',(u,v)=>F(u,mix(.98,1.80,v),.014),U,samples(0,1,9),false,true,green);
  m.surface('white',(u,v)=>F(u,1.80+v*.060,.015),U,[0,1],false,true,violet);
  for(const a of both){
   const wall=(v,z,d)=>{const p=F(a*W,z);return [mix(J,p[0]+.022,v),mix(a*radiusAt(s,z),p[1],v)+a*d,mix(z,p[2],v)]};
   m.surface('white',(v,k)=>wall(v,mix(.985,1.80,k),mix(.006,.0135,v)),samples(0,1,m.L(10,6,3)),[0,.25,.5,.75,1],a>0,true,green);
   m.surface('white',(v,k)=>wall(v,1.80+k*.060,mix(.007,.0145,v)),samples(0,1,m.L(10,6,3)),[0,1],a>0,true,violet);
  }
  superViewFlank(m,s,base);
  // Dark apron under the windscreen, as wide as the glass, with round lower corners.
  m.part='upper-mask';
  const maskWidth=z=>1.304-.087*map(z,2.68,3.16)**2-.25*map(z,3.16,3.70)**2;
  const rim=u=>1.46+.46*(abs(u)/1.31)**7;
  m.surface('white',(u,v)=>F(u,mix(rim(u),1.99,v),.024),samples(-pi/2,pi/2,m.L(48,32,18)).map(k=>1.31*sin(k)),samples(0,1,7),false,true,dark);
  const edge=z=>maskWidth(z);
  const pane=(mat,g,b,t,d)=>m.patch(mat,F,z=>-edge(z)+g,z=>edge(z)-g,b,t,d,.037,m.L(38,26,16),m.L(12,9,6));
  pane('seal',0,1.945,3.677,.035);
  pane('windscreen',.035,1.985,3.088,.055);
  // Upper observation deck has its own split glass, separate from the driver's sightline.
  m.patch('white',F,z=>-edge(z)+.052,z=>edge(z)-.052,3.143,3.632,.062,.038,26,12,false,paintB3('536474'));
  pane('windscreen',.052,3.143,3.632,.081);
  m.part='wipers';
  m.patch('gunmetal',F,-.022,.022,3.138,3.642,.099,0,2,8);
  m.patch('rubber',F,-1.20,1.20,3.092,3.138,.082,.014,26,2);
  m.part='lamps';
  m.patch('tin',F,-.462,.462,1.560,1.815,.043,.020,16,4);
    for(const k of [-1,0,1]){
   rectangularLight(m,F,k*.274,1.688,.196,.160,.052,s.back?'marker':'warm');
  }
  for(const a of both){
   rectangularLight(m,F,a*1.03,1.030,.27,.066,.044,s.back?'tail':'unlit');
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
