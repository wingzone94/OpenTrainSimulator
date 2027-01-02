// 3121F, plain Meguro Line colour. The mask wraps around four low lamps.
// The white arc above the coupler and the blue skirt pinstripe are separate.
const crown=(q)=>.113*q*q+.106*Math.pow(q,6)+.112*Math.pow(q,20);
function eggFace(m,s){
 const W=s.half,H=s.roof;
 function taper(z){return .911+.089*smooth((z-.245)/1.18)}
 // 3121 keeps its distinctive sloping upper windscreen, with the
 // line of the waist and the lower door much closer to vertical.
 const edge=forebody([.245,9.708,.337,9.744,.62,9.774,1.07,9.813,1.32,9.855,1.596,9.841,1.84,9.823,2.172,9.78,2.42,9.735,2.77,9.64,3.064,9.528,3.2,9.463,3.425,9.344,3.53,9.272,3.613,9.18,H,9.071]);
 function F(u,z,d=0){
  const q=abs(u/W),b=map(z,2.36,H),k=map(1.315-z,0,1.07);
  const r=.130-.045*b**4+.040*k;
  return [edge(z)-.070*q*q-cornerOffset(W,r,u)+d,u*taper(z),z-crown(q)*b*b+.101*q*q*q*k*k];
 }
 return F;
}
function eggHull(m,s,F){
 const W=s.half,H=s.roof,J=s.join;
 const lo=.245,z0=.572,z1=1.094;
 const gap=z=>.756-inset(z,z0,z1,.083,.102);
 const n=m.L(44,26,14);
 const across=samples(-pi/2,pi/2,n).map(v=>W*sin(v));
 const Z=[lo,.314,.42,.506,z0,.617,.666,.77,.935,1.037,1.079,z1,1.213,1.333,1.578,1.84,2.172,2.42,2.77,3.064,3.2,3.425,3.53,3.572,3.613,H];
 const half=samples(0,pi/2,n/2).map(Math.sin);
 // Below the floor the apron is cut away behind in a curve.
 const heel=z=>z>1.0?J:at(z,[.245,9.34,.314,9.25,.425,9.13,.617,9.05,.98,9.0]);
 const belt=[.245,.314,.425,.502,.532,z0];
 m.part='moulding';
 m.surface('white',(u,z)=>F(u,z),across,belt);
 m.surface('white',(u,z)=>F(u,z),across,Z.filter(z=>z>=z1));
 const zs=roundedRows(z0,z1,.083,.102,m.round,3);
 for(const a of both){
  m.surface('white',(i,z)=>F(a*mix(gap(z),W,i),z),half,zs,a<0);
  m.surface('panel',(i,z)=>F(a*gap(z),z,-i),[-.012,.35],zs,a>0);
  const flank=(x,z,off)=>{
   const p=F(a*W,z),t=map(x,J,p[0]);
   return [x,mix(a*W*(1-.094*(1-smooth((z-.255)/.777))),p[1],t)+off*a,mix(z+.112*(1-smooth((z-.245)/.697))-crown(1)*map(z,H-1.28,H)**2,p[2],t)];
  };
  m.surface('white',(t,z)=>flank(mix(heel(z),F(a*W,z)[0],t),z,0),[0,.5,1],Z,a>0);
  // Cab-side teardrop quarter light seated flush with the FRP.
  const lx=z=>9.030+.014*map(z,2.04,3.21);
  const rx=z=>Math.min(at(z,[1.5,9.60,2.0,9.55,2.42,9.46,2.87,9.33,3.17,9.19]),F(a*W,z)[0]-.018);
  const light=(x,z,d)=>flank(x,z+.337*(1-smooth((x-9.035)/.50))*(1-smooth((z-1.64)/.492)),d);
  m.patch('seal',light,lx,rx,1.471,3.168,.009,[.119,.087],5,8,a>0);
  m.patch('sea',light,z=>lx(z)+.022,z=>rx(z)-.019,1.539,3.137,.015,[.09,.068],5,8,a>0);
  if(m.near){
   m.patch('rubber',flank,z=>lx(z)+.018,z=>rx(z)-.016,2.096,2.135,.017,.006,1,1,a>0);
   m.patch('seam',flank,J+.002,J+.014,1.02,3.285,.006,0,1,2,a>0);
  }
  // Painted return of the lower pinstripe. The bend is defined in three
  // dimensions so the meeting point stays continuous on the rounded cheek.
  const stripe=(k,v)=>{
   const z=.425+.077*v+.664*(1-k)**1.40;
   return flank(mix(J,F(a*W,z)[0],k),z,.011);
  };
  m.surface('meguro',stripe,samples(0,1,14),[0,1],a>0);
  m.grid('meguro',[[stripe(.999,0),F(a*W,.425,.007)],[stripe(.999,1),F(a*W,.502,.007)]],a>0,true);
  m.grid('meguro',[[F(a*W,.425,.007),F(a*(W-.009),.425,.007)],[F(a*W,.502,.007),F(a*(W-.009),.502,.007)]],a>0,true);
  m.patch('seal',flank,J+.004,z=>F(a*W,z)[0],.982,.997,.006,0,4,1,a>0);
  const skirt=(t,z)=>{
   const p=flank(J,z,0);
   return [mix(heel(z),9.24-.24*smooth((z-.4)/.511),t),a*mix(abs(p[1]),1.124,t),p[2]];
  };
  m.surface('white',skirt,[0,1],[lo,.445,.546,.817,1.021],a<0);
  m.surface('well',(v,z)=>[J+.012,mix(.68,W*.865,v)*a,z], [0,1],[.365,1.084],a<0);
 }
 // Soft top cap, bottom return and a genuine recess through the mask.
 m.surface('white',(u,v)=>{
  const p=F(u,H);return [mix(Math.max(J+.014,p[0]),J,v),u,p[2]+.014*sin(v*pi)];
 },across,[0,.18,.45,.7,1]);
 m.surface('satin',(u,v)=>{const p=F(u,lo);return [mix(p[0],heel(lo),v),p[1],mix(p[2],.359,v)]},across,[0,1],true);
 for(const z of [z0,z1]){
  m.surface('panel',(u,v)=>F(u,z,-v),samples(-gap(z),gap(z),n),[0,.254],z===z1);
 }
 m.box('well',9.414,0,.839,.14,1.754,.658);
 m.part='skirt';
 for(const [b,t,col] of [[.425,.502,'meguro']])
  m.surface(col,(u,z)=>F(u,z,.007),across,[b,t]);
}
function eggMask(m,s,F,back=false){
 const W=s.half,H=s.roof;
 const width=z=>at(z,[.511,.458,.531,.644,.573,.741,.67,.829,.788,.89,1,.957,1.142,1.026,1.21,1.107,1.263,1.207,1.31,1.257,1.412,1.284,1.562,1.303,1.832,1.344,2.43,1.366,2.912,1.36,3.31,1.352,3.457,1.339,3.53,1.32,3.568,1.296,3.586,1.236,3.595,1.191,3.603,1.074,3.607,.942]);
 const zz=[.511,.531,.572,.59,.618,.655,.67,.696,.73,.788,.95,.992,1.015,1.057,1.086,1.094,1.142,1.185,1.21,1.263,1.31,1.372,1.483,1.562,1.66,1.84,2.172,2.42,2.77,3.064,3.2,3.31,3.457,3.53,3.568,3.586,3.595,3.603,3.607];
 m.part='black-mask';
 for(const a of both){
  const ss=samples(0,pi/2,m.L(21,15,9)).map(Math.sin);
  for(const [b,t] of [[.511,.572],[.572,1.094],[1.094,3.607]]){
   m.surface('obsidian',(k,z)=>{
    const q=b===.572?.756-inset(z,b,t,.083,.102):0;
    return F(a*mix(q,Math.max(q,width(z)),k),z,.016);
   },ss,zz.filter(z=>z>=b&&z<=t),a<0);
  }
  if(m.mid){
   const trim=zz.filter(z=>z>=.613);
   lineOn(m,F,trim.map(z=>[a*width(z),z]),.015,.009,'seal',5);
  }
 }
 const arc=u=>1.192+.142*(u/.73)**2;
 m.ribbon('porcelain',F,samples(-.73,.73,m.L(24,14,8)),u=>[u,arc(u)],u=>[u,arc(u)+.026*sqrt(clamp(1-(u/.73)**6))],.034);
 m.part='glazing';
 const left=z=>-1.174+.031*map(z,2.13,3.12);
 const right=z=>1.171-.026*map(z,2.13,3.12);
 const mid=-.483;
 m.patch('rubber2',F,-1.252,mid-.016,1.881,3.098,.021,.027,8,5);
 m.patch('panel',F,-1.224,mid-.046,1.909,3.084,.027,.018,8,5);
 m.patch('sea',F,z=>left(z)+.021,mid-.093,2.117,3.022,.039,[.028,.027],8,6);
 m.patch('seal',F,mid+.013,right,1.906,3.129,.021,[.036,.045],14,6);
 m.patch('windscreen',F,mid+.087,z=>right(z)-.029,2.121,3.116,.035,[.035,.029],16,7);
 m.patch('visor',F,-.393,1.104,2.775,3.096,.042,[.006,.025],14,1);
 m.patch('visor',F,-1.145,-.585,2.841,3.015,.048,[.012,.021],7,1);
 // Individual emergency door edges, bottom crease and lock.
 lineOn(m,F,[[mid,3.177],[mid,2.91],[mid,2.38],[mid,1.997],[mid,1.541],[mid-.008,1.226]],.04,.014,'rubber2');
 keyhole(m,F,-.372,2.984,.044);
 countBadge(m,F,.679,3.011,.056);
 for(const [l,r] of [[-1.066,-.55],[-.449,.94]]){
  m.patch('seal',F,l,r,1.854,1.893,.026,.014,8,1);
  m.patch('shade',F,l+.009,r-.009,1.865,1.895,.033,.012,8,1);
 }
 for(const a of both){
  m.surface('seam',(u,z)=>F(u,z,.016),samples(1.015,W,28).map(x=>a*x),[.983,.995],a<0);
 }
 m.part='windscreen-wipers';
 wiper(m,F,[-.858,1.959],[-1.056,2.316],[-1.068,2.814]);
 wiper(m,F,[-.021,1.966],[-.313,2.346],[-.316,2.793]);
 wiper(m,F,[.569,1.971],[.151,2.395],[.123,2.781]);
 m.part='lighting';
 for(const a of both){
  for(const [u,z] of [[1.119,1.445],[.925,1.347]]){
   lens(m,F,a*u,z,.061,.038,back?'marker':'beam',.98);
  }
  m.patch('screen',F,z=>a===1?.849+.164*map(z,3.16,3.44):-1.228,z=>a===1?1.228:-.849-.164*map(z,3.16,3.44),3.155,3.428,.024,.042,4,3);
  m.rod(back?'tail':'grill',F(a*1.045,3.327,.031),F(a*1.045,3.327,.044),.056,m.L(16,10,6));
  if(m.near)for(let n=0;n<3;n++)washer(m,F,a*(.522+n*.088),1.113,.018,.009,'steel');
 }
 if(m.mid){
  number(m,F,back?s.tail:s.head,.484,1.342,.226,.088,.045,'frost',false,.26,.108);
 }
 topBeacon(m,8.346,H-.018,0,1);
 coupling(m,9.968,.869);
}
function egg(m,s,back){
 const F=eggFace(m,s);eggHull(m,s,F);eggMask(m,s,F,back);
}
