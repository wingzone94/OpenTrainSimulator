// Profile at centreline, plan-view curvature, radius of return, and crown.
// Only these surfaces are shared. Each family has its own stations and mask.
function form(s){
 if(s.profile)return s.profile;
 switch(s.design){
 case 'three':return {knots:[.915,9.816,1.093,9.841,1.166,9.817,1.837,9.801,2.16,9.823,2.83,9.764,3.41,9.721,3.496,9.703,3.557,9.654,3.612,9.574,3.65,9.444],curve:.151,rad:.127,cap:.221};
 case 'five':return {knots:[.925,9.767,1.14,9.801,1.424,9.815,1.817,9.783,2.219,9.737,3.21,9.599,3.443,9.556,3.538,9.493,3.601,9.384,3.645,9.258],curve:.083,rad:.184,cap:.274};
 case 'wedge':return {knots:[.96,9.539,1.507,9.846,1.648,9.877,1.986,9.765,3.343,9.397,3.542,9.286,3.663,9.154,3.695,9.064],curve:.065,rad:.104,cap:.243};
 case 'naval':return {knots:[.961,9.604,1.172,9.728,1.672,9.835,1.941,9.842,2.132,9.823,3.255,9.579,3.51,9.491,3.635,9.384,3.705,9.186],curve:.123,rad:.211,cap:.244};
 case 'east':return s.longCab?
  {knots:[.96,9.644,1.14,9.799,1.42,9.868,1.951,9.844,3.066,9.676,3.372,9.594,3.485,9.54,3.556,9.451,3.62,9.315,3.646,9.168],curve:.183,rad:.258,cap:.274}:
  {knots:[.97,9.654,1.13,9.766,1.39,9.839,1.957,9.84,2.135,9.799,3.19,9.724,3.451,9.693,3.538,9.621,3.595,9.513,3.63,9.329],curve:.145,rad:.233,cap:.209};
 }
}
function faceMap(s){
 const P=form(s),W=s.half,H=s.roof;
 return (u,z,d=0)=>{
  const q=abs(u)/W,f=map(z,2.57,H);
  const drop=P.cap*(.58*q*q+.42*q**9)*f*f;
  return [at(z,P.knots)-P.curve*q*q-cornerOffset(W,P.rad*(1-.326*f**5),u)+d,
          u*radiusAt(s,z)/W,z-drop];
 };
}
function baseNose(m,s,F,paint,edgePaint=paint,tint=null){
 m.part='moulding';
 const H=s.roof,J=s.join,W=s.half;
 const Z=form(s).knots.filter((z,i)=>i%2===0);
 const U=samples(-pi/2,pi/2,m.L(52,26,14)).map(v=>W*sin(v));
 if(!Z.includes(1.885))Z.push(1.885);
 if(tint)Z.push(1.2,1.339,1.562,1.67,1.84,1.978,2.096,2.483,2.82,3.136,3.278);
 Z.sort((a,b)=>a-b);
 m.surface(paint,(u,z)=>F(u,z),U,Z,false,true,tint);
 for(const a of both){
  m.surface(edgePaint,(k,z)=>{
   const p=F(a*W,z);
   return [mix(J,p[0],k),p[1],mix(z-crown(1)*map(z,2.57,H)**2,p[2],k)];
  },[0,.28,.65,1],Z,a>0,true,tint);
  if(m.mid)m.path('edge',Z.map(z=>[J,a*radiusAt(s,z),z-crown(1)*map(z,2.57,H)**2]),.007,5);
 }
 m.surface(s.design==='naval'?'night':s.design==='east'||s.design==='wedge'?'tin':'white',(u,v)=>{
  const p=F(u,H);return [mix(p[0],J,v),u,mix(p[2],H-crown(u/W),smooth(v))+.013*sin(v*pi)];
 },U,[0,.25,.65,1]);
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
      hole=.573,cut=.623,taper=.087,rad=.071,small=false,access=true,sweep=.041}=args;
 m.part='pilot';
 const F=(u,z,d=0)=>{
  const v=map(z,b,t),q=abs(u/width);
  return [x-rake*(1-v)-lip*q*q-cornerOffset(width,.154,u)+d,u*(1-taper*(1-v)**2),z+sweep*q*q*(1-v)];
 };
 const U=samples(-pi/2,pi/2,m.L(32,16,8)).map(q=>width*sin(q));
 const gap=z=>hole-inset(z,cut,t,rad,0);
 const Z=roundedRows(cut,t,rad,0,m.round,2);
 const y0=gap(cut);
 m.surface(mat,(u,z)=>F(u,z),U,[b,b+.023,(b+cut)*.5,cut]);
 m.surface('under',(u,d)=>F(u,b,d),U,[-.072,0]);
 m.surface('edge',(u,d)=>F(u,cut,d),samples(-y0,y0,10),[-.073,0],true);
 for(const a of both){
  m.surface(mat,(q,z)=>F(a*mix(gap(z),width,q),z),samples(0,pi*.5,m.L(16,8,5)).map(sin),Z,a<0);
  m.surface('edge',(q,z)=>F(a*gap(z),z,-q),[0,.091],Z,a>0);
  const pTop=F(a*width,t,0);
  m.surface(mat,(v,z)=>{
   const p=F(a*width,z),q=map(z,b,t);
   return [mix(p[0],pTop[0]-.11-.581*q,v),p[1],mix(p[2],z+(1-q)*sweep,v)];
  },[0,.37,.67,1],[b,.496,cut,t],a<0);
  if(access&&m.mid){
   const u=a*(width+hole)*.5,w=(width-hole)*.72;
   m.patch('edge',F,u-w*.5,u+w*.5,b+.197,t-.026,.009,.029,5,2);
   m.patch(mat,F,u-w*.5+.009,u+w*.5-.009,b+.212,t-.022,.013,.023,5,2);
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
