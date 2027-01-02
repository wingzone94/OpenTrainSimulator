// The Usui pass engines. EF63 from a photograph of No. 11 at Karuizawa, scaled on
// the 2.8 m face (219 px/m in the enlargement), EF62 from No. 47 with a passenger
// train, EF64-1000 from No. 1053 at Ueno and a repainted one on a freight train. All
// share the cab; depths and the undersides are estimates.
const usuiPaint={blue:paintB3('203f61'),cream:paintB3('dccda4'),slate:paintB3('6f7f89'),pale:paintB3('8794a5'),stone:paintB3('8b8880'),dark:paintB3('172b42')};
const usuiLength=kind=>kind==='64'?8.65:8.35;
const usuiName=(kind,back)=>kind==='62'?'EF62 47':kind==='64'?'EF64 1024':'EF63 '+(back?'19':'18');
function dyed(m,colour,draw){const n=m.faces.length;draw();tintFaces(m,n,colour)}
function usuiCab(m,e,back,kind){
 const six=kind==='62',big=kind==='64';
 const s=stock.F63,W=s.half,H=3.37,L=usuiLength(kind),{blue,cream,dark}=usuiPaint,slate=six?usuiPaint.pale:big?usuiPaint.stone:usuiPaint.slate;
 const lit=(e>0)!==back,top=2.240,foot=1.335;
 const flat=(u,z,d=0)=>{const q=abs(u)/W,rake=map(z,2.32,3.3);
  return [e*(L+.30-(big?.03:.13)*rake-.07*q*q-cornerOffset(W,.10,u)+d),e*u,z]};
 // Above the rain lip the sheet turns over into the domed roof.
 const F=(u,z,d=0)=>{const p=flat(u,z,d),k=map(z,3.085,H);return [p[0]-e*(big?.10:.42)*k*k,p[1],z-.10*(u/W)**2*k]};
 const tone=z=>z>=foot&&z<top?cream:blue;
 const U=samples(-pi/2,pi/2,m.L(28,14,8)).map(v=>W*sin(v));
 const Z=m.near?[1.03,foot-.0015,foot+.0015,1.8,top-.0015,top+.0015,2.32,2.7,3.085,3.17,3.26,3.33,H]:[1.03,foot-.0015,foot+.0015,top-.0015,top+.0015,3.085,3.26,H];
 m.part='cab-end';
 m.surface('white',(u,z)=>F(u,z),U,Z,false,true,(p,k)=>tone(Z[k]));
 m.surface('white',(u,v)=>{const p=F(u,H);return [mix(p[0],e*(L-1.2),v),p[1],mix(p[2],H+.05-.1*(u/W)**2,v)]},U,[0,.3,1],false,true,blue);
 for(const a of both)m.surface('white',(v,z)=>{const p=F(a*W,z);return [mix(e*(L-.5),p[0],v),p[1],mix(z,p[2],v)]},[0,1],Z,a>0,true,(p,k)=>blue);
 // Cream returns round the corner as far as the quarter light.
 for(const a of both)m.surface('white',(v,z)=>[e*mix(L-(big?.10:.06),L+.115,v),a*(W+.006),z],[0,1],[foot,top],a>0,false,cream);
 if(m.mid)dyed(m,blue,()=>m.path('white',samples(-1.37,1.37,m.L(18,10,6)).map(u=>flat(u,3.085,.030)),.017,m.L(6,4,3),false));
 if(big&&m.near){
  // Eave over the panes, the whole width of the front.
  const hood=samples(-1.30,1.30,m.L(14,8,4));
  m.surface('white',(u,v)=>flat(u,mix(3.20,3.345,v),.012+.13*v),hood,[0,1],false,true,blue);
  m.surface('white',(u,v)=>{const p=flat(u,mix(3.345,3.36,v),mix(.142,-.10,v));return p},hood,[0,1],false,true,blue);
 }
 for(const a of both){
  m.part='windscreen';
  const l=big?.255:.315,r=big?1.392:1.288,b=big?2.420:2.500,t=3.015,c=(l+r)/2,w=(r-l)/2,rad=six||big?.085:.030,rim=big?'rubber':six?'satin':'polish',nu=big?m.L(16,9,5):8;
  m.patch(rim,flat,a*c-w,a*c+w,b,t,.020,rad,nu,4);
  m.patch('seal',flat,a*c-w+.030,a*c+w-.030,b+.030,t-.030,.026,rad*.8,nu,4);
  m.patch('windscreen',flat,a*c-w+.040,a*c+w-.040,b+.040,t-.040,.032,rad*.7,nu,4);
  // The EF64 glass runs round the corner behind one slim post.
  if(big)m.patch('tin',flat,a*1.085-.014,a*1.085+.014,b+.04,t-.04,.036,.002,1,4);
  wiper(m,flat,[a*.98,3.00],[a*1.02,2.93],[a*1.14,2.66],.058,false);
  m.part='hand-rails';
  // One bright strip under each pane; the corner rails are cream and short.
  if(big)m.surface('gunmetal',(u,d)=>flat(u,2.300,d),samples(a*.30,a*1.385,m.L(10,6,3)),[0,.030],a>0);
  else m.rod('polish',flat(a*.34,2.345,.024),flat(a*1.31,2.345,.024),.012,m.L(6,5,3));
  // Long cream rails of the EF64, and the covered socket by the tail lamp.
  if(big&&m.mid){
   dyed(m,cream,()=>m.path('white',[flat(a*1.02,1.86,0),flat(a*1.02,1.88,.060),flat(a*1.02,1.14,.060),flat(a*1.02,1.12,0)],.016,6,false));
   dyed(m,cream,()=>m.rod('white',flat(a*.62,1.53,0),flat(a*.62,1.53,.10),.095,m.L(14,10,6),.082));
  }else
  if(m.mid){
   dyed(m,cream,()=>m.path('white',[flat(a*1.205,1.655,0),flat(a*1.205,1.690,.055),flat(a*1.205,1.640,.075),flat(a*1.205,1.240,.075),flat(a*1.205,1.190,.055),flat(a*1.205,1.185,0)],.014,6,false));
   dyed(m,slate,()=>m.path('white',[flat(a*.43,1.24,.010),flat(a*.43,1.255,.060),flat(a*1.14,1.255,.060),flat(a*1.14,1.24,.010)],.013,6,false));
  }
  m.part='lamps';
  const tl=big?.87:1.0,y=a*.75,p=flat(y,3.27,-.05);
  dyed(m,blue,()=>m.rod('white',[p[0]-e*.30,p[1],3.27],[p[0]+e*.045,p[1],3.27],.120,m.L(20,12,7),.126));
  const lamp=(u,z,d=0)=>[p[0]+e*(.035+d),e*u,z];
  if(m.mid)m.rod('polish',lamp(y,3.27,.005),lamp(y,3.27,.022),.126,m.L(20,12,7),.112);
  lens(m,lamp,y,3.27,.100,.028,lit?'warm':'marker');
  dyed(m,cream,()=>m.rod('white',flat(a*tl,1.565,.0),flat(a*tl,1.565,.030),.125,m.L(20,12,7),.110));
  dyed(m,cream,()=>m.rod('white',flat(a*tl,1.565,.03),flat(a*tl,1.565,.060),.088,m.L(18,10,6),.080));
  lens(m,flat,a*tl,1.565,.066,.062,lit?'unlit':'tail');
 }
 // Centre door, flush with the corner panes and blue above the cream.
 m.part='through-door';
 for(const [b,t,c] of [[foot,top,cream],[top,3.335,blue]]){
  const G=t>3?F:flat;
  m.patch('white',G,-.285,.285,b,t,.022,0,6,m.L(6,4,2),false,c.map(v=>v*.45));
  m.patch('white',G,-.272,.272,b,t,.032,0,6,m.L(6,4,2),false,c);
 }
 m.patch(six?'satin':'white',flat,-.190,.190,2.470,3.010,.040,.10,5,5,false,six?undefined:paintB3('9fa9a6'));
 m.patch('seal',flat,-.158,.158,2.502,2.978,.046,.085,5,5);
 m.patch('windscreen',flat,-.145,.145,2.515,2.965,.050,.08,5,5);
 if(m.mid){
  for(const z of [3.150,3.185,3.220])m.patch('white',F,-.225,.225,z,z+.014,.040,0,4,1,false,dark);
  m.patch('white',flat,-.180,.005,1.955,2.190,.036,.030,3,3,false,cream.map(v=>v*.62));
  m.patch('white',flat,-.165,-.010,1.970,2.175,.040,.026,3,3,false,cream.map(v=>v*.86));
  m.patch('gunmetal',flat,-.150,-.085,1.985,2.150,.046,.008,1,2);
  m.rod('gunmetal',flat(.05,1.425,.03),flat(.05,1.425,.060),.022,8);
  if(big){m.patch('gunmetal',flat,.31,1.14,1.985,2.165,.008,.012,5,1);m.patch('white',flat,.322,1.128,1.997,2.153,.012,.008,5,1,false,cream)}
  lettering(m,flat,usuiName(kind,back),big?.725:.755,2.075,big?.72:.61,.120,.016,'gunmetal');
 }
 // Step plate across the buffer beam.
 m.part='pilot';
 m.box('gunmetal',e*(L+.335),0,1.305,.10,.66,.030);
 const g=(u,z,d=0)=>{const q=abs(u)/1.33,k=map(z,.30,1.03);return [e*(L+.24-.10*(1-k)**2-.08*q*q-cornerOffset(1.33,.14,u)+d),e*u*(1-.085*(1-k)**1.3),z]};
 const shadeOf=([,,z])=>{const k=.80+.20*map(z,.30,.62)-.16*map(z,.93,1.03);return slate.map(c=>c*k)};
 const low=six?.40:.32,hole=.33;
 for(const a of both){
  const l=a>0?hole:-1.33,r=a>0?1.33:-hole;
  m.surface('white',(u,z)=>g(u,z),samples(l,r,m.L(14,8,5)),[low,.45,.62,.85,1.03],false,true,shadeOf);
  m.surface('white',(v,z)=>{const p=g(a*1.33,z);return [p[0]-e*v,p[1],p[2]+.22*v*map(1.03-z,0,.7)]},[0,.45,.9],[low,.62,1.03],a>0,true,shadeOf);
  m.surface('gunmetal',(d,z)=>g(a*hole,z,-d),[0,.4],[low,.62,1.03],a<0);
  if(m.mid)for(const [y0,sag] of [[.66,.44],[.90,.50]]){
   m.rod('satin',g(a*y0,.84,-.02),g(a*y0,.84,.10),.030,8);
   m.path('tar',[g(a*y0,.84,.10),g(a*(y0+.03),.74,.15),g(a*(y0+.02),sag,.15),g(a*(y0-.06),sag-.08,.12)],.022,m.L(7,5,3));
  }
 }
 m.surface('white',(u,z)=>g(u,z),samples(-hole,hole,6),[low,.48,.58],false,true,shadeOf);
 m.box('well',e*(L-.02),0,.80,.12,1.0,.46);
 m.box('gunmetal',e*(L+.30),0,.87,.5,.34,.30);
 m.box('cast',e*(L+.62),0,.88,.20,.28,.38);
 if(six){
  // Blade for the winter snow of the Shin'etsu line, below the apron.
  m.part='snow-plough';
  m.surface('gunmetal',(u,z)=>[e*(L+.16-.16*(u/1.3)**2+.10*map(.44-z,0,.26)),e*u,z],samples(-1.24,1.24,m.L(12,7,4)),[.18,.30,.44],false,true);
  m.surface('gunmetal',(u,z)=>[e*(L+.14-.16*(u/1.3)**2+.10*map(.44-z,0,.26)),e*u,z],samples(-1.24,1.24,m.L(8,5,3)),[.18,.44],true,true);
  if(m.mid)for(const a of both)for(const y of [.62,.86,1.06]){
   m.rod('cast',g(a*y,.975,-.02),g(a*y,.975,.07),.070,m.L(12,8,5));m.rod('tar',g(a*y,.975,.07),g(a*y,.975,.078),.050,m.L(12,8,5));
  }
 }else if(kind==='63'&&e<0&&m.near){
  // Karuizawa end: the jumpers that fitted every kind of train on the pass.
  m.part='jumpers';
  for(const [u,z,r,mat] of [[-1.02,1.10,.075,'satin'],[-.83,1.10,.075,'cast'],[-.50,1.13,.085,'satin']]){
   m.box(mat,g(u,z,.03)[0],e*u,z+.03,.14,.15,.16);m.rod(mat,g(u,z-.05,.05),g(u,z-.17,.09),r*.62,m.L(10,7,5),r*.45);
  }
  for(const [u,z,mat] of [[-1.06,.80,'sorange'],[-.64,.90,'sorange'],[-.84,.86,'satin'],[-.86,.63,'white']]){
   m.rod(mat,g(u,z,-.01),g(u,z,.060),.062,m.L(12,8,5),.052);m.rod('tar',g(u,z,.060),g(u,z,.066),.034,m.L(10,7,5));
  }
  for(const [a0,b0,z0,z1] of [[-1.02,-.90,.93,.50],[-.83,-.72,.93,.56],[-.50,-.66,.96,.44]])
   m.path('tar',[g(a0,z0,.09),g(a0,(z0+z1)/2,.15),g((a0+b0)/2,z1,.16),g(b0,z1+.02,.14),g(b0,z1+.20,.09)],.022,m.L(7,5,3));
  for(const u of [-1.04,-.90]){m.rod('tky',g(u,.41,0),g(u,.41,.07),.058,m.L(10,7,5));if(m.near)m.rod('satin',g(u,.41,.07),g(u,.41,.08),.014,6)}
 }
}
function usuiLoco(m,back,kind='63'){
 const six=kind==='62',big=kind==='64';
 const s=stock.F63,W=s.half,L=usuiLength(kind),H=3.36,{blue,dark}=usuiPaint;
 for(const e of both)usuiCab(m,e,back,kind);
 m.part='body';
 for(const a of both){
  const F=(x,z,d=0)=>[x,a*(W+d),z],rev=a>0;
  m.surface('white',(x,z)=>F(x,z),[-L+.5,L-.5],[1.03,1.7,2.4,3.0,H],rev,true,blue);
  m.patch('white',F,-L+.5,L-.5,1.03,1.10,.012,0,1,1,rev,dark);
  if(m.mid)dyed(m,blue,()=>m.rod('white',[-L-.02,a*(W+.022),3.085],[L+.02,a*(W+.022),3.085],.016,m.L(6,4,3),.016));
  for(const e of both){
   const x=e*(L-(big?1.70:1.18)),c=e*(L-(big?.70:.36)); // EF64: side view of No. 1031, RailFile.jp
   m.patch('white',F,x-.33,x+.33,1.14,3.03,.010,.03,2,3,rev,dark);m.patch('white',F,x-.315,x+.315,1.155,3.015,.016,.03,2,3,rev,blue);
   m.patch('tin',F,x-.20,x+.20,2.42,2.95,.024,.05,2,2,rev);m.patch('glass',F,x-.17,x+.17,2.45,2.92,.032,.04,2,2,rev);
   if(big&&m.near){
    // Glass returning round the corner, and the door step back from it.
    const l=e>0?L-.13:-L-.06,q=e>0?L+.06:-L+.13;
    m.patch('rubber',F,l,q,2.47,3.06,.012,.05,1,2,rev);m.patch('windscreen',F,l+.03,q-.03,2.50,3.03,.017,.04,1,2,rev);
   }
   // Quarter light against the corner post.
   const qw=big?.46:.30,qb=big?2.27:2.490,qt=big?3.045:3.005;
   m.patch('polish',F,c-qw,c+qw,qb,qt,.018,six?.06:.025,2,2,rev);m.patch('glass',F,c-qw+.030,c+qw-.030,qb+.030,qt-.030,.026,.02,2,2,rev);
   if(m.mid)m.patch('polish',F,c-.012,c+.012,qb+.030,qt-.030,.030,0,1,1,rev);
   for(const h of both){const q=x+h*.41;
    if(m.mid)dyed(m,blue,()=>m.path('white',[F(q,1.25,0),F(q,1.27,.055),F(q,2.52,.055),F(q,2.54,0)],.015,m.L(6,5,3),false));}
  }
  // Eight tall louvred bays, post to post, with skylights over them on the EF63.
  // The EF64-1000 gathers its louvres at one end and has square windows elsewhere.
  if(big)for(const x of [-6.05,1.05,2.95,4.85]){
   m.patch('rubber',F,x-.27,x+.27,2.27,2.83,.010,.05,2,2,rev);m.patch('glass',F,x-.235,x+.235,2.305,2.795,.016,.035,2,2,rev);
  }
  const lo=six?1.86:big?1.80:1.760,hi=six?2.985:2.870,bays=big?[-4.75,-3.25,-1.75,-.45]:samples(-3.5,3.5,7).map(i=>i*1.575);
  for(const x of bays){
   const half=big?(x>-1?.40:.62):.755;
   m.patch('white',F,x-half,x+half,lo,hi,.006,.01,1,1,rev,dark);
   const n=m.near?19:m.mid?8:0,h=(hi-lo-.03)/Math.max(1,n);
   for(let k=0;k<n;k++)m.surface('white',(p,v)=>F(p,lo+.015+h*(k+.70*v),.012+.020*(1-v)),[x-half+.02,x+half-.02],[0,1],rev,false,blue.map(c=>c*1.18));
   if(kind==='63'&&m.mid)for(const q of m.near?[-.38,.38]:[0]){
    m.patch('gunmetal',F,x+q-.215,x+q+.215,2.905,3.050,.008,.03,2,1,rev);m.patch('glass',F,x+q-.195,x+q+.195,2.922,3.034,.014,.02,2,1,rev);
   }
  }
  if(m.mid){
   lettering(m,(u,z,d)=>F(-a*u,z,d),usuiName(kind,back),0,1.45,.60,.12,.012,'frost',false);
   for(const x of [-3.15,0,3.15])m.patch('white',F,x-.004,x+.004,1.10,lo,.003,0,1,1,rev,dark);
  }
 }
 m.part='roof';
 m.surface('gunmetal',(x,u)=>[x,W*u,H+.05-.1*u*u],[-L+1.1,L-1.1],samples(-1,1,m.L(16,10,6)));
 for(const x of [-2.1,2.1]){m.panel('steel',2,x,0,H+.17,3.7,1.75,.10,.22);if(m.mid)for(let k=0;k<9;k++)m.box('gunmetal',x-1.6+k*.4,0,H+.285,.05,1.6,.02)}
 if(m.mid)for(const a of both)m.rod('gunmetal',[-L+1.3,a*1.16,H+.12],[L-1.3,a*1.16,H+.12],.014,m.L(6,4,3));
 const rs={...s,roof:H+.05,later:false};
 for(const x of big?[-6.2,6.2]:[-5.9,5.9])raiseCollector(m,rs,x,false,false);
 const ts={...s,later:false,wheelR:.56};
 if(six)for(const x of [-4.88,4.88]){
  truck(m,{...ts,truckPitch:1.95},x,true);
  // Centre axle of the three-axle bogie, in the same frame.
  for(const a of both){
   m.part='wheels';
   m.rod('wheel',[x,a*.474,.56],[x,a*.61,.56],.56,m.L(32,14,8));
   if(m.mid){m.rod('wheel',[x,a*.467,.56],[x,a*.485,.56],.577,m.L(32,14,8),.570);m.rod('hub',[x,a*.611,.56],[x,a*.632,.56],.45,m.L(28,12,8),.38)}
   m.part='axlebox';
   m.box('bogie',x,a*.987,.576,.36,.13,.32);if(m.near)m.rod('hub',[x,a*1.05,.576],[x,a*1.10,.576],.135,20,.12);
  }
 }else for(const x of big?[-5.9,0,5.9]:[-5.6,0,5.6])truck(m,{...ts,truckPitch:1.15},x,true);
 if(six)for(const a of both)for(const x of [-.95,.95])m.panel('gunmetal',1,x,a*1.1,.72,1.70,.58,.5,.04);
 else for(const a of both)for(const x of [-2.8,2.8])m.panel('gunmetal',1,x,a*1.1,.7,1.5,.55,.5,.04);
}
ef63=function(m,back){usuiLoco(m,back)};
freightAssets.F62_End=m=>usuiLoco(m,false,'62');
freightAssets.F64_End=m=>usuiLoco(m,false,'64');
