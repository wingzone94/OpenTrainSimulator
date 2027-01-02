// Fronts of the Metro 07 and the Toyo Rapid 2000, read from straight telephoto views
// (Commons: Tokyo-Metro_Series07R-76.jpg, Toyo-Rapid-Railway_Series2000-2009.jpg)
// scaled on the body width. TokyoMetro-07-102F-20220712-111841.jpg gave the curved
// belt beside the cab door. The slope of the 07 screen is an estimate.
// The signs hang behind the head of the screen, so the driver sees 10 degrees upwards
// through the 07 and 12 through the 2000. The former window gave 16 degrees.
// Panes behind one dark sheet; l(z) and r(z) give the cut corners of each.
function metroPanes(m,F,list,d=.026){
 m.part='screen-frame';
 for(const [l,r,b,t,round=.04] of list){
  const L=typeof l==='function'?l:()=>l,R=typeof r==='function'?r:()=>r;
  m.patch('seal',F,z=>L(z)-.012,z=>R(z)+.012,b-.012,t+.012,d,round+.01,12,12);
  m.patch('windscreen',F,L,R,b,t,d+.006,round,12,12);
 }
}
trunkFronts.m07=(m,s,F)=>{
 const sky='58aee2',navy='2b3f8f',back=s.back,w=z=>1.335-.055*map(z,1.9,3.20);
 m.part='upper-mask';
 m.patch('gunmetal',F,z=>-w(z)-.018,z=>w(z)+.018,1.715,3.225,.012,[.215,.135],32,14);
 m.patch('obsidian',F,z=>-w(z),w,1.733,3.207,.020,[.200,.120],32,14);
 metroPanes(m,F,[[z=>-w(z)+.030,-.735,1.770,3.160,[.16,.09]],[-.600,-.045,1.770,3.160,.02],[.095,z=>w(z)-.030,1.770,3.160,[.16,.09]]]);
 if(m.mid){
  for(const u of [-.668,.025])noseSeam(m,F,u,1.745,3.195,.028,'gunmetal',.012);
  m.part='front-lettering';lettering(m,F,'07 103',-.325,3.050,.43,.100,.040,'frost');
  m.part='gangway-surround';for(const u of [-.668,.035])noseSeam(m,F,u,1.055,1.715,.014,'seam',.006);
  m.patch('seam',F,-.668,.035,1.050,1.058,.014,.001,6,1);
  m.part='step-ledges';
  for(const a of both){m.patch('satin',F,a*.975-.205,a*.975+.205,1.652,1.684,.040,.010,8,2);for(const q of both)m.rod('satin',F(a*.975+q*.15,1.664,.0),F(a*.975+q*.15,1.664,.038),.011,8)}
 }
 m.part='front-livery';
 beltAll(m,s,F,1.172,1.397,sky,.012);
 beltAll(m,s,F,1.088,1.152,navy,.012);
 m.part='lamps';
 for(const a of both)for(const [u,lit,r] of [[.895,back?'marker':'warm',.094],[1.160,back?'tail':'redglass',.082]]){
  m.patch('gunmetal',F,a*u-.116,a*u+.116,1.118,1.350,.016,.115,10,10);
  m.patch('tar',F,a*u-.104,a*u+.104,1.130,1.338,.022,.103,10,10);
  lens(m,F,a*u,1.234,r,.030,lit);
 }
 // Dark stainless lip, open above the coupler.
 m.part='bumper';
 for(const a of both){
  m.surface('tin',(q,z)=>F(a*mix(.45+.07*map(z,.99,.86),1.255-.05*map(z,1.04,.84),q),z,.050-.035*map(z,.94,.84)),samples(0,1,m.L(18,10,6)),[.840,.900,.960,1.035],a<0);
  m.surface('satin',(q,d)=>F(a*mix(.45,1.255,q),1.035,d),samples(0,1,m.L(18,10,6)),[.006,.050],a>0);
 }
 m.surface('tin',(q,z)=>F(mix(-.46,.46,q),z,.050),samples(0,1,m.L(12,6,4)),[.985,1.035]);
};
trunkFronts.m05n=(m,s,F)=>{
 const back=s.back,w=()=>1.290;
 m.part='upper-mask';
 const top=z=>1.290-.14*map(z,3.20,3.47)**1.4;
 m.patch('obsidian',F,z=>-top(z),top,1.664,3.470,.016,[.01,.03],32,14);
 metroPanes(m,F,[
  [z=>-1.245+.42*(1-map(z,1.945,2.130))+.13*map(z,3.20,3.42),-.785,1.945,3.415,.02],
  [-.650,-.050,1.860,3.415,.02],
  [.055,z=>1.245-.40*(1-map(z,1.860,2.190))-.13*map(z,3.20,3.42),1.860,3.415,.02]],.022);
 if(m.mid){
  m.part='gangway-surround';for(const u of [-.715,.005])noseSeam(m,F,u,1.165,3.46,.020,'gunmetal',.007);
  m.patch('seam',F,-.715,.005,1.160,1.168,.014,.001,6,1);
  for(const a of both)noseSeam(m,F,a*1.296,1.165,3.20,.010,'seam',.006);
  m.part='front-lettering';lettering(m,F,'TOYO RAPID RAILWAY',-.345,1.735,.62,.050,.030,'frost');lettering(m,F,'2009',.285,1.730,.36,.105,.030,'frost');
  m.part='front-mark';
  m.surface('frost',(q,z)=>F(-.38+mix(-.17,.17,q)+.02*(z-3.20),z+.055*q,.040),samples(0,1,8),[3.205,3.250]);
  m.patch('frost',F,z=>-.415+.22*(z-3.14),z=>-.390+.8*(z-3.14),3.075,3.215,.040,.004,2,4);
 }
 m.part='front-livery';
 beltAll(m,s,F,1.490,1.578,'f08a1c',.012);
 beltAll(m,s,F,1.578,1.604,'f4f4f2',.012);
 beltAll(m,s,F,1.604,1.664,'d23f36',.012);
 m.part='lamps';
 for(const a of both){
  m.patch('gunmetal',F,a*.935-.108,a*.935+.108,1.680,1.896,.018,.107,10,10);
  lens(m,F,a*.935,1.788,.092,.028,back?'marker':'beam');
  m.patch('gunmetal',F,a*1.165-.066,a*1.165+.066,1.872,2.004,.018,.065,8,8);
  lens(m,F,a*1.165,1.938,.055,.028,back?'tail':'redglass');
 }
 // Stepped lower sheet and the dull lip with its opening for the coupler.
 m.part='bumper';
 m.patch('tin',F,-1.300,1.300,1.146,1.162,.030,.002,26,1);
 for(const a of both)m.surface('tin',(q,z)=>F(a*mix(.40+.06*map(z,1.00,.93),1.305,q),z,.040),samples(0,1,m.L(18,10,6)),[.930,1.040,1.148],a<0);
 m.surface('tin',(q,z)=>F(mix(-.41,.41,q),z,.040),samples(0,1,m.L(10,6,4)),[1.105,1.148]);
};
Object.assign(localShapes.P07,{scheme:[[1.600,1.850,localShapes.P07.scheme[0][2]],[1.866,1.918,localShapes.P07.scheme[1][2]]],bandStopX:7.50,
 frontWindows:[[-1.19,-.755,1.92,2.965],[-.58,-.065,1.82,2.965],[.115,1.19,1.92,2.965]],flushGlass:true,
 profile:{...localShapes.P07.profile,knots:[1,9.60,1.12,9.68,1.4,9.765,1.68,9.762,2.12,9.68,2.56,9.58,3.0,9.47,3.21,9.402,3.35,9.345,3.48,9.27,3.58,9.18,3.65,9.06],curve:.04,rad:.12,fold:[.70,.72,.16]},join:9.00,
 signAt:{run:[-.965,3.060,.36,.155,'97S','snow'],to:[.64,3.060,.95,.165],d:.040,ink:'snow'},
 guard:{...localShapes.P07.guard,tone:'e9ecee',bar:.367,post:.925,slant:.01,W:1.360,low:1.300,b:.230,lip:.05,fold:[.86,.36,.12]},
 wipers:[[[.667,1.617],[.86,1.86],[1.075,2.075],.05,true]]});
Object.assign(localShapes.P20,{join:9.02,crew:8.62,
 // The renewed front of 05-143 in side view; the 2000 shares it.
 profile:{...localShapes.P20.profile,knots:[1.0,9.730,1.06,9.745,1.40,9.752,1.95,9.745,2.40,9.690,2.85,9.605,3.08,9.535,3.31,9.425,3.45,9.335,3.56,9.180,3.65,9.030]},
 scheme:[[1.490,1.578,localShapes.P20.scheme[0][2]],[1.578,1.604,localShapes.P20.scheme[1][2]],[1.604,1.664,localShapes.P20.scheme[2][2]],localShapes.P20.scheme[3]],
 frontWindows:[[-1.21,-.805,2.15,3.02],[-.63,-.07,1.89,3.02],[.075,1.21,2.20,3.02]],flushGlass:true,
 signAt:{run:[-1.010,3.130,.34,.190,'02T','snow'],to:[.620,3.130,1.00,.195],d:.034,ink:'snow'},
 guard:{...localShapes.P20.guard,tone:'eceef0',bar:.450,post:.800,slant:.10,W:1.350,low:1.170,knee:.55,b:.215},
 wipers:[[[.565,1.810],[.83,2.07],[1.105,2.360],.05,true]]});
// 05 after renewal, read from Tokyo-Metro_Series05R-120F.jpg (Commons): three framed
// panes up to the roof curve, royal over sky belts that step down round the corner.
// Belt with its own heights on the face and on the flank, joined by a slant.
function slantBelt(m,s,F,a,from,[b,t],[lo,hi],tint,depth){
 const W=s.half;
 m.part='belt-return';
 const skin=(u,v)=>{
  const k=map(u,1,1.9),z=mix(mix(b,lo,k),mix(t,hi,k),v);
  if(u<=1){const f=u*pi*.5,p=F(a*mix(from,W,sin(f)),z);return [p[0]+depth*cos(f),p[1]+a*depth*sin(f),p[2]]}
  const p=F(a*W,z);return [mix(p[0],s.join,u-1),p[1]+a*depth,p[2]];
 };
 m.surface('white',skin,samples(0,1,m.L(13,8,5)).concat([1.3,1.9,2]),[0,.5,1],a<0,true,paintB3(tint));
}
trunkFronts.m05=(m,s,F)=>{
 const back=s.back;
 m.part='upper-mask';
 m.patch('seal',F,-1.285,1.285,1.985,3.435,.014,[.11,.14],32,14);
 m.part='screen-frame';
 for(const [l,r] of [[-1.265,-.715],[-.697,.032],[.050,1.265]]){
  const round=r<0&&l<-1||l>0?[.085,.12]:.02;
  m.patch('gunmetal',F,l,r,2.005,3.415,.024,round,12,12);
  m.patch('windscreen',F,l+.046,r-.046,2.046,3.378,.030,Array.isArray(round)?[.05,.08]:.015,12,12);
 }
 m.part='front-livery';
 for(const [face,side,tint] of [[[1.441,1.628],[1.573,1.729],'3aa5d3'],[[1.628,1.677],[1.729,1.766],'f2f4f4'],[[1.677,1.875],[1.766,1.854],'1f34b2']]){
  frontStripe(m,F,-1.2,1.2,face[0],face[1],paintB3(tint),.012);
  for(const a of both)slantBelt(m,s,F,a,1.17,face,side,tint,.0115);
 }
 for(const a of both)trunkLamps(m,s,F,a,{u:1.003,z:1.582,w:.430,h:.150,out:!!s.passing,frame:'seal',warm:'led'});
 if(m.mid){
  m.part='front-lettering';lettering(m,F,'05',-.475,1.503,.105,.070,.026,'frost');lettering(m,F,'120',-.245,1.517,.265,.100,.026,'frost');
  m.part='gangway-surround';for(const u of [-.680,.040])noseSeam(m,F,u,1.20,1.985,.014,'seam',.006);
  m.patch('seam',F,-.680,.040,1.195,1.203,.014,.001,6,1);
  m.part='step-ledges';
  for(const a of both)m.patch('white',F,a*.905-.190,a*.905+.190,1.835,1.868,.045,.008,8,2,false,paintB3('1f34b2'));
 }
 // Stainless ledges over a dark gap, open above the coupler.
 m.part='bumper';
 m.patch('gunmetal',F,-1.270,1.270,.990,1.185,.010,.01,26,2);
 for(const a of both){
  m.surface('tin',(q,z)=>F(a*mix(.40,1.255,q),z,.300-.030*map(z,1.08,1.035)),samples(0,1,m.L(18,10,5)),[1.035,1.080,1.150],a<0);
  m.surface('satin',(q,d)=>F(a*mix(.40,1.255,q),1.150,d),samples(0,1,m.L(18,10,6)),[.006,.300],a>0);
 }
};
Object.assign(localShapes.P05,{join:9.02,crew:8.58,
 // 05-015 in side view: glass behind the belt, a nose cut back above the step.
 profile:{...localShapes.P05.profile,knots:[1,9.57,1.17,9.60,1.45,9.67,1.65,9.735,1.92,9.755,2.05,9.675,3.03,9.505,3.35,9.412,3.48,9.335,3.59,9.210,3.65,9.060]},
 scheme:[[1.573,1.729,'3aa5d3'],[1.729,1.766,'f2f4f4'],[1.766,1.854,'2b3aa4']],
 frontWindows:[[-1.18,-.775,2.15,3.20],[-.64,-.025,2.20,3.28],[.105,1.18,2.15,3.20]],flushGlass:true,
 signAt:{run:[-1.000,3.300,.33,.160,'55S','snow'],to:[.600,3.300,.94,.160],d:.040,ink:'snow'},
 guard:{...localShapes.P05.guard,bar:.485,post:.970,slant:.33,low:1.09,knee:.60,box:false},
 hiDetail:{...localShapes.P05.hiDetail,skirt:{hatches:false,bolts:false}},
 wipers:[[[.760,1.930],[.930,2.110],[1.150,2.360],.05,true]]});
// The belt of the 07 falls across the cab door: navy above on the flank, below in front.
function metroSwoosh(m,s){
 const sky=paintB3('58aee2'),navy=paintB3('2b3f8f'),white=paintB3('f2f4f4');
 m.part='livery';
 for(const a of both){
  const P=(d)=>(x,z)=>[x,a*(radiusAt(s,z)+d),z];
  const strip=(x0,x1,lo,hi,tint,d)=>m.surface('white',(k,q)=>{const x=mix(x0,x1,k);return P(d)(x,mix(lo(k),hi(k),q))},samples(0,1,m.L(16,9,5)),[0,.5,1],a>0,true,tint);
  const fall=k=>1.918-.418*k**2.4,low=k=>mix(1.600,1.500,k);
  const top=k=>Math.max(low(k)+.002,fall(k));
  strip(7.50,8.16,k=>Math.min(top(k)-.001,low(k)),k=>Math.max(low(k),fall(k)-.068),sky,.013);
  strip(7.50,8.16,k=>Math.max(low(k)-.03,fall(k)-.052),top,navy,.013);
  const rise=k=>1.088+.400*(1-k)**2.4,cap=k=>mix(1.480,1.397,k**.6);
  strip(8.24,s.join,rise,k=>rise(k)+.064,navy,.022);
  strip(8.24,s.join,k=>rise(k)+.084,k=>Math.max(rise(k)+.086,cap(k)),sky,.022);
 }
}
// The new fronts keep their full mesh for LOD0. Farther levels take fewer divisions,
// so that they stay within the budget of the fronts they replace.
for(const name of ['e209','e257u','m07','m05n','m05','s600','t507','t900','m50','kq']){
 const draw=trunkFronts[name];
 trunkFronts[name]=(m,s,F)=>{
  if(m.near)return draw(m,s,F);
  const patch=m.patch,k=m.mid?.62:.34;
  m.patch=(mat,G,u0,u1,b,t,d,r,nu=1,nv=1,...rest)=>patch.call(m,mat,G,u0,u1,b,t,d,r,Math.max(1,Math.round(nu*k)),Math.max(1,Math.round(nv*k)),...rest);
  try{draw(m,s,F)}finally{delete m.patch}
 };
}
// 15000 (Commons: Tokyo-Metro_Series15000-15013.jpg): plain skirt, no electric coupler.
Object.assign(localShapes.P15,{join:9.02,crew:8.66,cheekTint:'c6c8c9',
 profile:{...localShapes.P15.profile,knots:[1,9.68,1.06,9.72,1.4,9.785,1.8,9.785,2.35,9.755,2.9,9.620,3.2,9.495,3.42,9.335,3.54,9.20,3.61,9.11,3.65,9.04],curve:.05,rad:.13}});
localShapes.P15.hiDetail={...localShapes.P15.hiDetail,skirt:{hatches:false,bolts:false}};
// 10000 (Commons: Front_of_Tokyo_Metro_10000_2.jpg): deeper bar,
// narrower mouth, tapering cheeks and no electric coupler.
localShapes.M100.guard={...localShapes.M100.guard,bar:.460,post:.965,slant:.32,W:1.310,low:1.05,knee:.64,box:false};
localShapes.M100.hiDetail={...localShapes.M100.hiDetail,skirt:{hatches:false,bolts:false}};

// 17000, Seibu 6000 and 40000: plain skirts on the photographs named in fukutoshin.js.
for(const id of ['M170','M17T','S600','S400','T507','T900'])localShapes[id].hiDetail={...localShapes[id].hiDetail,skirt:{hatches:false,bolts:false}};
// Side views of 10105, 17103, 16117, 6154, 40101, 9108 and 51071: where the nose
// falls back, where it joins the body and where the crew door stands.
for(const [ids,join,crew,knots] of [
 [['M100'],8.84,8.46,[1,9.62,1.2,9.66,1.45,9.745,1.75,9.775,2.10,9.775,2.58,9.70,2.90,9.585,3.16,9.43,3.33,9.28,3.50,9.04,3.65,8.90]],
 [['M170','M17T'],8.90,8.53,[1,9.75,1.06,9.78,1.35,9.815,1.58,9.812,1.80,9.765,2.11,9.625,3.06,9.372,3.24,9.297,3.38,9.185,3.53,9.02,3.65,8.92]],
 [['C160'],8.934,8.56,[1.012,9.64,1.09,9.685,1.138,9.701,1.215,9.68,1.44,9.803,1.76,9.816,2.166,9.752,2.652,9.650,3.19,9.515,3.33,9.400,3.46,9.190,3.58,9.03,3.651,8.937]],
 [['S600'],9.28,8.86,[1,9.68,1.1,9.71,1.31,9.745,1.53,9.775,1.75,9.77,2.24,9.72,2.95,9.65,3.31,9.60,3.50,9.573,3.61,9.50,3.65,9.35]],
 [['S400'],8.86,8.46,[1,9.70,1.06,9.745,1.4,9.79,1.9,9.785,2.4,9.725,3.0,9.585,3.27,9.45,3.44,9.28,3.54,9.14,3.61,9.02,3.65,8.93]],
 [['T900'],9.50,8.78,[1,9.735,1.06,9.755,1.4,9.765,1.9,9.765,2.1,9.752,3.30,9.752,3.44,9.80,3.53,9.825,3.59,9.80,3.63,9.72,3.65,9.60]],
 [['T507'],9.36,8.66,[1,9.755,1.06,9.77,1.40,9.775,1.95,9.772,2.08,9.745,3.0,9.74,3.30,9.74,3.45,9.74,3.55,9.715,3.61,9.66,3.65,9.56]]])
 for(const id of ids)Object.assign(localShapes[id],{join,crew,lightSeam:true,profile:{...localShapes[id].profile,knots}});
