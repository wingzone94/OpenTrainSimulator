// Profile at centreline, plan-view curvature, radius of return, and crown.
// Only these surfaces are shared. Each family has its own stations and mask.
const e233Sheet=eastSections.E233.map((v,i,k)=>i%2?k[i-1]>3.62?9.430:k[i-1]>3.6?9.500:k[i-1]>3.55?9.545:v-.030:v);
function form(s){
 if(s.profile)return s.profile;
 switch(s.design){
 case 'three':return {knots:[.915,9.795,1.092,9.847,1.175,9.818,1.586,9.791,1.827,9.802,1.98,9.827,2.154,9.828,2.762,9.777,3.332,9.734,3.442,9.716,3.522,9.683,3.601,9.607,3.642,9.51,3.65,9.445],curve:.040,rad:.080,cap:.189,fold:[.787,.62,.14]};
 case 'five':return {knots:[.925,9.689,1.051,9.761,1.146,9.802,1.447,9.827,1.83,9.822,2.123,9.8,2.864,9.757,3.224,9.726,3.40,9.692,3.50,9.628,3.575,9.520,3.625,9.398,3.645,9.310],curve:.091,rad:.194,cap:.197};
 case 'wedge':return {knots:[.98,9.613,1.183,9.697,1.5,9.824,1.597,9.863,1.638,9.87,1.68,9.864,1.983,9.796,2.663,9.647,3.323,9.502,3.5,9.466,3.587,9.440,3.657,9.405,3.695,9.365],curve:.062,rad:.114,cap:.179};
 case 'naval':return {knots:[.974,9.732,1.132,9.777,1.349,9.802,1.678,9.817,1.947,9.814,2.26,9.794,2.814,9.722,3.186,9.662,3.438,9.602,3.56,9.548,3.631,9.465,3.684,9.360,3.705,9.250],curve:.080,rad:.150,cap:.182};
 case 'east':
  // 11000 has a longer crew bay and its own rolled blue pillar.
  if(s.longCab&&!s.localStock)return {knots:[.962,9.757,1.144,9.790,1.354,9.813,1.66,9.827,1.965,9.813,2.428,9.763,3.147,9.661,3.393,9.614,3.5,9.552,3.594,9.483,3.646,9.306],curve:.045,rad:.085,cap:.16};
  return s.longCab?
  // Keep a standing lower rim. The upper third of the E233 screen
  // recedes faster than the sill, unlike the return on a 205.
  // On the side elevation of KuHa E233-1009 (RailFile) the white frame is the
  // outline and the black sheet lies behind it: this is the plane of the sheet.
  {knots:e233Sheet,curve:.060,rad:.120,cap:.125}:
  {knots:[.987,9.755,1.232,9.800,1.526,9.824,1.849,9.813,2.062,9.787,2.578,9.718,2.956,9.655,3.194,9.605,3.441,9.512,3.539,9.455,3.598,9.400,3.63,9.350],curve:.060,rad:.110,cap:.168};
 }
}
// A nearly flat centre whose side panes fold back: [half width, slope, softness].
function foldBack(k,u){
 if(!k)return 0;
 const soft=d=>.5*(d+sqrt(d*d+k[2]*k[2])),d=abs(u)-k[0];
 return k[1]*(soft(d)-soft(-k[0]));
}
// Monotone Hermite interpolation preserves the flange shoulders and the
// designed station ordinates, without long, flat segments reflecting the sky.
function forebody(knots){
 const D=[],V=[];
 for(let i=0;i<knots.length-2;i+=2)
  D.push((knots[i+3]-knots[i+1])/(knots[i+2]-knots[i]));
 V.push(D[0]);
 for(let i=1;i<D.length;i++){
  const a=D[i-1],b=D[i];
  V.push(a*b>0?2*a*b/(a+b):0);
 }
 V.push(D[D.length-1]);
 return z=>{
  if(z<=knots[0])return knots[1];
  for(let j=0;j<D.length;j++){
   const i=j*2,h=knots[i+2]-knots[i];
   if(z>knots[i+2])continue;
   const t=(z-knots[i])/h;
   return mix(knots[i+1],knots[i+3],smooth(t))+h*t*(1-t)*((1-t)*V[j]-t*V[j+1]);
  }
  return knots[knots.length-1];
 };
}
function faceMap(s){
 if(s.prow)return prowMap(s);
 const P=form(s),W=s.half,H=s.roof,X=forebody(P.knots);
 return (u,z,d=0)=>{
  const q=abs(u)/W,f=map(z,2.57,H);
  const drop=s.hoop?(.045*q*q+.16*q**14)*f*f:P.cap*(.58*q*q+.42*q**9)*f*f;
  // On a raked front the upper corners would sweep behind the joint with
  // the car body and fold over its roof. They end at the joint instead.
  // The sleeper's shoulders draw back above the lamp housings. The
  // gangway remains nearly flat, and the flare dies out below the glass.
  const cheek=P.cheeks?smooth(map(z,1.47,1.98))*(1-smooth(map(z,2.87,3.19))):0;
  const x=X(z)-P.curve*q*q-cornerOffset(W,P.rad*(1-.326*f**5),u)-foldBack(P.fold,u)
          -.136*cheek*smooth(map(q,.45,.96));
  // Ease the cab into the roof instead of collapsing the last strips
  // of the return onto x = join. The rolled edge retains positive depth.
  const offset=x-s.join;
  const front=P.cheeks?s.join+.5*(offset+sqrt(offset*offset+.0064)):
   s.localStock?Math.max(x,s.join):Math.max(x,s.join+.004);
  const near=s.localStock?smooth((s.join+.13-x)/(P.cheeks?.13:.17)):0; // take the arch of the body there
  const height=z-mix(drop,crown(q)*f*f,near);
  // A double-deck cab has a strong shoulder taper. At the return use
  // the physical height, otherwise the edge ends inside the side wall.
  const sectionZ=P.cheeks?mix(z,height,smooth(map(q,.83,1))):z;
  return [front+d,u*radiusAt(s,sectionZ)/W,height];
 };
}
// Cab roof in its own colour, with the arch of the 15000 along its edges.
const capPaint=(s,p)=>s.capEdge&&abs(p[1])>s.capEdge[0]?s.capEdge[1]:s.capTint;
function baseNose(m,s,F,paint,edgePaint=paint,tint=null){
 m.part='moulding';
 const H=s.roof,J=s.join,W=s.half;
 const shoulder=form(s).cheeks;
 const stations=form(s).knots.filter((z,i)=>i%2===0);
 const Z=[...stations];
 if(m.mid)for(let i=1;i<stations.length;i++){
  const l=stations[i-1],r=stations[i];
  if(r-l>.24 || (m.near && r>3.27))Z.push((l+r)*.5);
 }
 const U=samples(-pi/2,pi/2,m.L(52,26,14)).map(v=>W*sin(v));
 for(const k of sectionKnees(s))if(k>Z[0]&&k<H)Z.push(k);
 if(s.localStock&&m.mid)for(const k of sharpKnees(s))if(k>Z[0]+.05&&k<H-.05)Z.push(k-.04,k+.04);
 if(s.faceRows)for(const [z] of s.faceRows)if(z>Z[0])Z.push(z-.0025,z+.0005);
 if(s.hue&&m.near)Z.push(1.225,1.26,1.295,1.33,1.37,1.41,1.45,1.50,1.61,3.425,3.445);
 // A painted front only needs rows where its colour changes.
 if(tint)Z.push(...(s.tintRows||[1.2,1.339,1.562,1.67,1.84,1.978,2.096,2.483,2.82,3.136,3.278]));
 Z.sort((a,b)=>a-b);
 for(let n=Z.length-1;n>=1;n--)if(abs(Z[n]-Z[n-1])<.0004)Z.splice(n,1);
 if(s.faceRows)tint=(p,j)=>faceTone(s,Z[j]);
 // 15113: only the rolled corner is sky blue, the cheek behind it is bare metal.
 const cheek=s.cheekTint?paintB3(s.cheekTint):null,ks=cheek?[0,.50,.85,.90,1]:s.lightSeam&&!m.near?[0,.27,.64,1]:[0,.041,.27,.64,1];
 const dye=edge=>(p,i,j)=>mouldTone(s,p,edge&&cheek&&j<3&&Z[i]<3.26?cheek:typeof tint==='function'?tint(p,i,j):tint,edge);
 m.surface(paint,(u,z)=>F(u,z),U,Z,false,true,dye(false));
 for(const a of both){
  m.surface(edgePaint,(k,z)=>{
   const p=F(a*W,z);
   const height=s.hoop?p[2]:mix(z-crown(1)*map(z,2.57,H)**2,p[2],k);
   return [mix(J,p[0],k),shoulder?a*radiusAt(s,height):p[1],height];
  },ks,Z,a>0,true,dye(true));
  if(m.mid&&!s.jnr&&kinOf(s)!=='U227')m.path('edge',Z.map(z=>{
   const height=z-crown(1)*map(z,2.57,H)**2;
   return [J,a*radiusAt(s,shoulder?height:z),height];
  }),.007,5);
 }
 // The hoop of the E235 is a flat-topped ring that ends in a step on the roof.
 if(s.hoop){
  const top=stations[stations.length-1];
  m.surface('white',(u,v)=>{const p=F(u,top);return [mix(p[0],J,v),p[1],p[2]]},U,[0,1],false,true,s.hoopTone);
  m.surface('white',(u,v)=>{const p=F(u,top);return [J,p[1],mix(p[2],H-crown(u/W)-.012,v)]},U,[0,1],false,false,s.hoopTone);
 }else m.surface(s.capTint?'white':s.design==='naval'?'night':s.design==='east'||s.design==='wedge'?'tin':s.design==='five'&&!s.renewed?paint:'white',(u,v)=>{
  const p=F(u,H),y=shoulder?mix(p[1],eaveRadius(s)*u/W,v):p[1];
  const rise=shoulder?.013*(1-(u/W)**2):.013;
  return [mix(p[0],J,v),y,mix(p[2],H-crown(u/W),smooth(v))+rise*sin(v*pi)];
 },U,[0,.16,.49,.82,1],false,true,s.capTint?p=>capPaint(s,p):s.faceRows?faceTone(s,9):s.jnr?s.tone:s.face?paintB3('8b8e91'):null);
 m.surface('gunmetal',(u,v)=>{const p=F(u,Z[0]);return [mix(p[0],J,v),p[1],p[2]]},U,[0,1],true);
}
function flange(m,F,w,b,t,col,depth=.072,lift=.014){
 const U=samples(-pi*.5,pi*.5,m.L(40,20,10)).map(x=>w*sin(x));
 const row=(z,d,w=1)=>U.map(u=>F(u*w,z,d));
 m.grid(col,[row(b,.003,.997),row(b+.004,depth-lift,.999),row(b+lift,depth),row(t-lift,depth),row(t-.004,depth-lift,.999),row(t,.003,.997)],false,true);
 if(m.mid)m.surface('seam',(u,z)=>F(u,z,.011),U,[t+.002,t+.009]);
}
function noseSeam(m,F,u,b,t,d=.045,mat='seam',r=.008){
 lineOn(m,F,samples(b,t,m.L(14,8,4)).map(z=>[u,z]),d,r,mat);
}
function plough(m,s,args={}){
 const {mat='satin',width=s.half-.048,b=.276,t=.949,x=9.762,lip=.092,rake=.043,
      hole=.573,cut=.623,taper=.087,rad=.071,small=false,access=true,sweep=.041,fold=null,reach=.581,tail=.11}=args,dye=args.tint?paintB3(args.tint):undefined;
 m.part='pilot';
 const F=(u,z,d=0)=>{
  const v=map(z,b,t),q=abs(u/width);
  return [x-rake*(1-v)-lip*q*q-cornerOffset(width,fold?.08:.154,u)-foldBack(fold,u)+d,u*(1-taper*(1-v)**2),z+sweep*q*q*(1-v)];
 };
 const U=samples(-pi/2,pi/2,m.L(32,16,8)).map(q=>width*sin(q));
 const gap=z=>hole-inset(z,cut,t,rad,0);
 const Z=roundedRows(cut,t,rad,0,m.round,2);
 const y0=gap(cut);
 m.surface(mat,(u,z)=>F(u,z),U,[b,b+.023,(b+cut)*.5,cut],false,true,dye);
 m.surface('under',(u,d)=>F(u,b,d),U,[-.072,0]);
 m.surface('edge',(u,d)=>F(u,cut,d),samples(-y0,y0,10),[-.073,0],true);
 for(const a of both){
  m.surface(mat,(q,z)=>F(a*mix(gap(z),width,q),z),samples(0,pi*.5,m.L(16,8,5)).map(sin),Z,a<0,true,dye);
  m.surface('edge',(q,z)=>F(a*gap(z),z,-q),[0,.091],Z,a>0);
  const pTop=F(a*width,t,0);
  m.surface(mat,(v,z)=>{
   const p=F(a*width,z),q=map(z,b,t);
   return [mix(p[0],pTop[0]-tail-reach*q,v),p[1],mix(p[2],z+(1-q)*sweep,v)];
  },[0,.37,.67,1],[b,.496,cut,t],a<0,true,dye);
  if(access&&m.mid){
   const u=a*(width+hole)*.5,w=(width-hole)*.72;
   m.patch('edge',F,u-w*.5,u+w*.5,b+.197,t-.026,.009,.029,5,2);
   m.patch(mat,F,u-w*.5+.009,u+w*.5-.009,b+.212,t-.022,.013,.023,5,2,false,dye);
   if(m.near)for(const k of both)m.patch('cast',F,u+k*w*.313-.034,u+k*w*.313+.034,b+.202,b+.224,.019,.003,2,1);
  }
 }
 m.box('well',x-.395,0,.804,.121,hole*2+.423,.415);
 if(m.mid){
  for(const a of both){
   noseSeam(m,F,a*(hole-.174),b,cut,.011,'edge',.004);
   if(!small)m.box('steel',x-.268,a*.517,.723,.141,.169,.229);
  }
 }
}
function doorBlade(m,F,x,b,t,w,mat,d=.034){
 m.patch(mat,F,x-w/2,x+w/2,b,t,d,.008,6,6);
 for(const a of both)noseSeam(m,F,x+a*w/2,b,t,d+.006,'seam',.006);
}
