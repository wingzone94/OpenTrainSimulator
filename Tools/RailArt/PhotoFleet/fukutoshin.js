// Guests of the Toyoko Line from beyond Shibuya: Tokyo Metro 10000 and 17000,
// Seibu 6000 and 40000, Tobu 9000 and 50070. Drawn from photographs scaled to
// the body width; there is no drawing behind them, so heights are estimates.
Object.assign(trunkFronts,{
 // Wraps the corner post in the line colour, from the face back to the joint.
 cornerPost(m,s,F,from,b,t,tint,d=.022){
  // The colour covers the post only. It widens under the eaves into the upper belt.
  const c=paintB3(tint),Z=samples(b,t,m.L(30,16,8)),back=(x,z)=>Math.max(s.join,x-.24-smooth(map(z,2.95,3.30)));
  for(const a of both){
   m.surface('white',(q,z)=>{const p=F(a*mix(from(z),s.half,sin(q*pi/2)),z,d);return [p[0],p[1]+a*.010*q**3,p[2]]},samples(0,1,m.L(8,5,3)),Z,a<0,true,c);
   m.surface('white',(v,z)=>{const p=F(a*s.half,z,d);return [mix(p[0],back(p[0],z),v),a*(mix(abs(p[1])+.010,radiusAt(s,z)+.016,v)+.014*map(z,3.1,3.35)),mix(p[2],z-crown(1)*map(z,2.57,s.roof)**2,v)]},[0,.12,.25,.4,.6,.8,1],Z,a>0,true,c);
  }
 },
 // The belts go on past the crew door as far as the cab.
 foreBands(m,s,low){
  m.part='livery';
  for(const [b,t,c] of s.scheme)for(const a of both){
   const run=(l,r,d)=>m.surface('white',(x,z)=>[x,a*(radiusAt(s,z)+d),z],[l,r],[b,t],a>0,true,c);
   if(b>3)run(s.crew-.34,s.join,.012);
   else if(low){run(s.crew+.32,s.join,.012);run(s.crew-.262,s.crew+.262,.022)}
  }
 },
 panes(m,F,list,d=.034){
  m.part='screen-frame';
  for(const [l,r,b,t] of list){
   m.patch('seal',F,l-.014,r+.014,b-.014,t+.014,d-.006,[.05,.05],12,8);
   m.patch('windscreen',F,l,r,b,t,d,[.04,.04],12,8);
  }
 },
 m100(m,s,F){
  trunkFronts.foreBands(m,s,false);
  const T=trunkFronts,brown='a4532c',w=z=>1.335-.030*map(z,1.4,1.1)-.11*map(z,3.2,3.62)**1.5;
  m.part='front-livery';
  T.cornerPost(m,s,F,z=>w(z)-.01,1.40,3.60,brown);
  T.cornerPost(m,s,F,z=>w(z)-.01,1.0,1.40,'b9bcbe');
  m.patch('white',F,z=>-w(z),w,1.655,1.975,.022,.01,30,4,false,paintB3('f3f4f2'));
  m.patch('white',F,z=>-w(z),w,1.625,1.655,.022,0,30,1,false,paintB3('d9ad2c'));
  m.patch('white',F,z=>-w(z),w,1.435,1.625,.022,0,30,2,false,paintB3(brown));
  m.patch('white',F,z=>-w(z),w,1.225,1.435,.022,0,30,2,false,paintB3('59636b'));
  m.part='upper-mask';
  m.patch('edge',F,z=>-w(z)-.012,z=>w(z)+.012,1.950,3.605,.014,[.01,.10],34,16);
  m.patch('obsidian',F,z=>-w(z),w,1.965,3.592,.024,[.01,.09],34,16);
  T.panes(m,F,s.frontWindows,.036);
  for(const a of both){const u=a*.855;m.patch('panel',F,u-.40,u+.40,3.165,3.475,.034,[.02,.05],10,3)}
  if(m.mid){
   m.part='gangway-surround';
   for(const u of [-.385,.385])noseSeam(m,F,u,1.24,3.56,.040,'gunmetal',.009);
   m.patch('gunmetal',F,-1.26,-.40,3.125,3.140,.038,0,10,1);m.patch('gunmetal',F,.40,1.26,3.125,3.140,.038,0,10,1);
  }
  // Keyhole lamps: head lamp above, red marker in the slot under it.
  m.part='lamps';
  for(const a of both){
   const u=a*1.185;
   m.patch('white',F,u-.125,u+.125,1.545,1.965,.030,[.08,.02],8,5,false,paintB3('f3f4f2'));
   m.patch('obsidian',F,u-.036,u+.036,1.640,1.86,.036,.030,5,4);
   m.patch('obsidian',F,u-.078,u+.078,1.748,1.908,.038,.075,8,6);
   lens(m,F,u,1.828,.056,.044,s.back?'marker':'beam');
   lens(m,F,u,1.690,.032,.044,s.back?'tail':'redglass');
  }
  m.part='chin';
  m.patch('satin',F,-1.36,1.36,1.03,1.215,.050,[.03,.04],30,3);
  if(m.near)m.patch('well',F,-.370,.370,1.032,1.130,.053,[.004,.02],8,2);
  if(m.mid){m.part='front-lettering';number(m,F,s.back?'10021':'10102',0,1.805,.46,.150,.030,'panel',false,0,.105)}
 },
 m170(m,s,F){
  trunkFronts.foreBands(m,s,false);
  const T=trunkFronts,orange='e2652c',W=s.half;
  // The black glass narrows towards a round lower edge inside the orange, and
  // runs on over the head of the roof. Read from Tokyo-Metro_Series17000-17188.jpg.
  const w=z=>1.235-.40*Math.max(0,(2.50-z)/.60)**2.2-.06*map(z,3.3,3.62)**1.5;
  m.part='front-livery';
  T.cornerPost(m,s,F,z=>Math.min(1.24,Math.max(.9,w(z)-.03)),1.830,3.60,orange,.018);
  m.patch('white',F,-1.02,1.02,1.583,1.86,.012,0,30,2,false,paintB3(orange));
  m.patch('white',F,-1.25,1.25,1.800,2.02,.013,0,30,2,false,paintB3(orange));
  m.patch('white',F,-.825,.825,1.500,1.585,.016,0,30,1,false,paintB3('e9d22a'));
  m.part='upper-mask';
  m.surface('panel',(q,z)=>F(q*w(z),z,.030),samples(-1,1,m.L(34,20,10)),samples(1.90,3.60,m.L(26,14,7)));
  m.surface('panel',(q,k)=>F(q*w(1.90),mix(1.880+.018*q*q,1.905,k),.030),samples(-1,1,m.L(20,10,6)),[0,1]);
  m.surface('panel',(q,z)=>F(q*w(z),z,.036),samples(-1,1,m.L(28,12,4)),samples(3.46,3.649,m.L(12,4,2)));
  if(m.near)for(const a of both)m.surface('white',(q,z)=>F(a*mix(w(z)-.01,1.345,q),z,.034),samples(0,1,5),samples(3.36,3.625,12),a<0,true,paintB3(orange));
  m.part='screen-frame';
  for(const [l,r,b,t] of s.frontWindows)m.patch('white',F,l-.045,r+.045,b-.040,t+.020,.033,[.04,.04],m.L(12,5,2),m.L(8,4,2),false,paintB3('85898c'));
  T.panes(m,F,s.frontWindows,.042);
  if(m.mid){
   m.part='gangway-surround';
   for(const u of [-.680,.040])noseSeam(m,F,u,1.160,3.40,.038,'edge',.008);
   for(const a of both)lineOn(m,F,samples(1.160,1.885,5).map(z=>[a*mix(.775,.860,map(z,1.160,1.885)),z]),.020,.005,'edge');
   m.patch('edge',F,-.680,.040,1.155,1.163,.018,.001,8,1);
  }
  m.part='lamps';
  for(const a of both){
   // Round glass: the large lamp outside above, the small one inside below.
   const c=a*1.135,disc=(r,d,mat)=>m.surface(mat,(q,k)=>F(c+q*r*sin(k),1.716-r*cos(k),d),samples(-1,1,m.L(10,6,4)),samples(.03,pi-.03,m.L(20,10,6)));
   disc(.202,.020,'satin');disc(.187,.030,'obsidian');
   lens(m,F,c+a*.050,1.760,.064,.040,s.back?'marker':'beam');
   lens(m,F,c-a*.085,1.662,.044,.040,s.back?'tail':'beam');
  }
  // Ledges at the sides, a thin one between them over the open coupler pocket.
  m.part='chin';
  m.patch('well',F,-.77,.77,1.002,1.100,.020,0,10,1);
  m.patch('tin',F,-.78,.78,1.098,1.145,.042,.008,20,2);
  for(const a of both)m.patch('tin',F,a*1.065-.305,a*1.065+.305,1.004,1.145,.046,[.01,.01],12,3);
  if(m.mid){
   m.part='front-lettering';number(m,F,s.cars>8?(s.back?'17001':'17101'):s.back?'17088':'17188',-.315,1.690,.35,.112,.030,'tin',false,0,.150);
   m.patch('white',F,-.560,-.080,1.985,2.130,.036,.070,10,4,false,paintB3('f1f1ef'));
   m.patch('white',F,-.343,-.093,1.997,2.118,.040,.058,8,4,false,paintB3('dd5a3c'));
   lettering(m,F,String(s.cars),-.450,2.058,s.cars>8?.17:.10,.100,.044,'redglass');lettering(m,F,'CARS',-.225,2.058,.19,.062,.046,'snow');
  }
 },
 // Heights from Seibu-Series6000-6055F.jpg (Commons), scaled on the coupler and the width.
 // The screen starts at -.27 on the train; the driver's opening keeps it at -.44 here.
 s600(m,s,F){
  trunkFronts.foreBands(m,s,true);
  const T=trunkFronts,blue=paintB3('1b36a6'),lit=paintB3('2450bd'),white=paintB3('f0f1ee');
  m.part='upper-mask';
  m.patch('edge',F,-.455,1.285,1.780,3.520,.014,[.02,.12],24,16);
  m.patch('obsidian',F,-.440,1.270,1.795,3.505,.024,[.01,.11],24,16);
  m.patch('edge',F,-1.215,-.510,3.165,3.475,.014,[.03,.08],10,4);
  m.patch('obsidian',F,-1.200,-.525,3.180,3.460,.024,[.02,.07],10,4);
  m.part='screen-frame';
  m.patch('seal',F,-1.145,-.600,2.020,2.985,.030,[.05,.05],8,8);
  m.patch('windscreen',F,-1.128,-.617,2.037,2.968,.036,[.04,.04],8,8);
  m.patch('satin',F,-.400,1.225,2.030,2.042,.032,0,12,1);
  T.panes(m,F,s.frontWindows,.042);
  m.part='front-livery';
  m.patch('white',F,-.440,1.270,1.225,1.645,.018,.02,24,4,false,blue);
  m.patch('white',F,-.440,1.270,1.643,1.795,.018,0,24,1,false,lit);
  m.patch('white',F,-1.215,-.525,1.620,1.802,.022,.004,10,1,false,lit);
  if(m.mid){
   m.part='gangway-surround';
   for(const u of [-1.215,-.525])noseSeam(m,F,u,1.150,3.115,.022,'seam',.006);
   for(const z of [1.147,3.112])m.patch('seam',F,-1.215,-.525,z,z+.008,.022,.001,8,1);
   m.rod('steel',F(-1.275,1.45,.030),F(-1.275,2.30,.030),.012,6);
  }
  // White lip under the face, open above the coupler.
  m.part='chin';
  m.patch('white',F,-1.340,1.340,1.050,1.112,.042,.012,28,2,false,white);
  m.patch('well',F,-.345,.345,1.002,1.050,.022,0,8,1);
  m.part='lamps';
  for(const c of [-.880,.895]){
   m.patch('tin',F,c-.255,c+.255,1.325,1.595,.024,.055,10,5);
   m.patch('gunmetal',F,c-.222,c+.222,1.352,1.568,.030,.022,10,4);
   const a=c<0?-1:1;
   rectangularLight(m,F,c-a*.110,1.460,.185,.150,.038,s.back?'marker':'warm');
   rectangularLight(m,F,c+a*.110,1.460,.185,.140,.038,s.back?'tail':'redglass');
  }
  if(m.mid){m.part='front-lettering';number(m,F,s.back?'6154':'6054',-.870,1.711,.37,.100,.028,'snow',false,0,.150)}
 },
 // Read from Seibu40050.jpg (Commons, set 40153), scaled on the coupler and the width.
 s400(m,s,F){
  const T=trunkFronts;
  const w=z=>1.225-.325*Math.max(0,(2.0-z)/.87)**1.7-.06*map(z,3.35,3.64)**1.4;
  const bottom=()=>1.122,sill=q=>1.795+.190*q*q;
  m.part='upper-mask';
  m.surface('panel',(q,z)=>F(q*w(z),z,.020),samples(-1,1,m.L(36,20,10)),samples(1.115,3.60,m.L(34,18,9)));
  m.surface('panel',(q,z)=>F(q*w(z),z,.032),samples(-1,1,m.L(28,12,4)),samples(3.48,3.649,m.L(12,4,2)));
  T.panes(m,F,s.frontWindows,.040);
  // Shield below the glass: light blue, green beside the door, then deep blue.
  m.part='front-livery';
  const blue=paintB3('1b9fe4'),deep=paintB3('1f62d6'),green=paintB3('4fd23e');
  const hue=u=>mix3(mix3(green,blue,smooth(map(abs(u-.10),.04,.40))),deep,.95*smooth(map(u,.30,1.0)));
  const U=samples(-1,1,m.L(48,24,12));
  m.surface('white',(q,k)=>{const z=mix(bottom(),sill(q),k),h=w(z)-.110;return F(q*h,z,.030)},U,samples(0,1,m.L(12,7,4)),false,true,p=>hue(p[1]));
  if(m.mid)for(let i=0;i<5;i++){const z=1.172+i*.050;m.patch('white',F,-w(z)+.115,w(z)-.115,z,z+.006,.034,0,24,1,false,paintB3('bfe9ee'))}
  // Tail lamps run along the slanted edges of the shield, nearly black when dark.
  m.part='lamps';
  for(const a of both){
   m.surface(s.back?'tail':'white',(q,z)=>F(a*mix(w(z)-.100,w(z)-.022,q),z,.034),[0,1],samples(1.160,1.930,m.L(14,8,4)),a<0,!s.back,s.back?null:paintB3('33191f'));
   m.patch('seal',F,a*.677-.050,a*.677+.050,3.190,3.335,.036,.045,5,4);
   m.patch(s.back?'marker':'beam',F,a*.677-.026,a*.677+.026,3.212,3.313,.044,.024,4,4);
  }
  // Raised frame round the destination sign.
  m.part='sign-arch';
  if(m.mid){
   m.path('satin',samples(-pi/2,pi/2,m.L(36,18,10)).map(v=>F(.965*sin(v),3.150+.345*cos(v)**.85,.030)),.015,6);
   lineOn(m,F,samples(-.965,.965,m.L(20,10,6)).map(u=>[u,3.150]),.030,.013,'satin',6);
  }
  if(m.mid){
   m.part='gangway-surround';
   for(const u of [-.637,.075])noseSeam(m,F,u,1.125,3.11,.040,'edge',.008);
   for(const [u,z,k] of [[-.855,1.830,-.10],[.365,1.725,.06],[.830,1.800,.10]])m.path('polish',[F(u-.120,z-.010-k*.12,.036),F(u-.09,z-k*.09,.075),F(u+.09,z+k*.09,.075),F(u+.120,z-.010+k*.12,.036)],.011,6);
   m.part='front-lettering';number(m,F,s.back?'40155':'40055',-.855,1.600,.26,.068,.040,'snow',false,0,.150);
  }
  // Dark pocket for the coupler between the silver corners with their steps.
  m.part='chin';
  m.surface('gunmetal',(q,z)=>F(q*mix(.800,.560,map(z,1.002,1.112)),z,.018),samples(-1,1,m.L(18,8,4)),[1.002,1.055,1.112]);
  m.patch('well',F,-.340,.340,1.002,1.095,.026,0,8,1);
  if(m.mid)for(const a of both)m.patch('satin',F,a*.985-.205,a*.985+.205,1.006,1.034,.050,.006,8,1);
 },
 // Read from Tobu-51076_Toyoko-Line.jpg (Commons), scaled on the roof and the skirt.
 t507(m,s,F){
  const T=trunkFronts,orange=paintB3('f58212'),w=z=>1.315-.10*map(z,3.35,3.62)**1.5;
  const foot=z=>1.300-.12*(1-map(z,1.035,1.155))**2;
  m.part='front-livery';
  m.patch('tin',F,z=>-w(z)-.030,z=>w(z)+.030,1.180,3.625,.010,[.01,.17],34,18);
  m.patch('white',F,-1.300,1.300,1.170,1.900,.020,0,32,5,false,orange);
  for(const a of both)m.surface('white',(q,z)=>F(a*mix(.515,foot(z),q),z,.020),samples(0,1,m.L(14,8,4)),samples(1.035,1.170,m.L(7,4,2)),a<0,true,orange);
  m.patch('well',F,-.485,.485,1.002,1.130,.016,[.004,.04],10,3);
  m.part='upper-mask';
  m.patch('obsidian',F,z=>-w(z),w,1.890,3.595,.024,[.01,.15],32,16);
  T.panes(m,F,s.frontWindows,.040);
  m.patch('panel',F,-.43,1.19,3.150,3.440,.036,[.02,.08],18,3);
  if(m.mid){
   m.part='gangway-surround';noseSeam(m,F,-.625,1.135,3.56,.036,'edge',.007);
   m.patch('seam',F,-1.270,-.625,1.130,1.138,.024,.001,8,1);
   m.part='step-ledges';
   for(const [u,z] of [[-.935,1.930],[.020,1.925],[.975,1.930]]){
    m.rod('tar',F(u-.165,z,.060),F(u+.165,z,.060),.010,6);
    for(const q of both)m.rod('tar',F(u+q*.155,z,.022),F(u+q*.155,z,.060),.008,5);
   }
  }
  // Large dark cases: head lamps inside, tail lamps outside.
  m.part='lamps';
  for(const a of both){
   const c=a*.940;
   m.patch('edge',F,c-.295,c+.295,1.205,1.545,.026,.070,10,5);
   m.patch('obsidian',F,c-.255,c+.255,1.242,1.508,.032,.050,10,5);
   lens(m,F,a*.835,1.385,.056,.042,s.back?'marker':'beam');
   rectangularLight(m,F,a*1.060,1.385,.175,.120,.040,s.back?'tail':'redglass');
  }
  if(m.mid){m.part='front-lettering';number(m,F,s.back?'50072':'51072',-.970,1.800,.37,.098,.028,'rubber',false,0,.105)}
  trunkFronts.tobuBar(m,.385,.500,[-.890,.630,.44,.42]);
  if(m.mid)m.patch('frost',(u,z,d=0)=>[9.582+d,u,z],-1.02,-.80,.610,.650,.001,0,2,1);
 },
 // The low skirt of the Tobu cars rises in the middle and hangs on two slim straps.
 tobuBar(m,side,mid,[u,z,w,h]){
  m.part='pilot';
  const grey=paintB3('777d82'),S=(u,z,d=0)=>[9.700-.085*(u/1.20)**2+d,u,z];
  m.surface('white',(q,z)=>S(q*mix(.560,.420,map(z,side,mid)),z,.006),samples(-1,1,m.L(14,6,4)),[side,mid],false,true,grey);
  for(const a of both)m.surface('white',(q,z)=>[9.60,a*(mix(1.175,1.270,map(z,side,.99))-.045*q),z],[0,1],[side,.99],a>0,true,grey);
  if(m.mid)m.box('gunmetal',9.50,u,z,.16,w,h);
 },
 // Read from Tobu-Series9000-9102.jpg (Commons), scaled on the roof, coupler and width.
 t900(m,s,F){
  trunkFronts.foreBands(m,s,true);
  const T=trunkFronts;
  m.part='upper-mask';
  for(const [l,r] of [[-1.265,-.805],[.090,1.265]]){
   m.patch('edge',F,l-.012,r+.012,2.118,3.442,.012,[.04,.10],12,12);
   m.patch('obsidian',F,l,r,2.130,3.430,.022,[.03,.09],12,12);
  }
  T.panes(m,F,s.frontWindows,.040);
  m.part='front-livery';
  frontStripe(m,F,-1.285,1.285,1.725,2.035,paintB3('a5182f'),.014);
  // Pale kick plates, and the riveted sill with its gap for the coupler.
  m.part='chin';
  for(const [l,r] of [[-1.290,-.810],[.000,1.290]])m.patch('tin',F,l,r,1.155,1.285,.030,.008,14,2);
  m.patch('gunmetal',F,-1.265,1.265,1.003,1.140,.008,.004,26,2);
  m.patch('tin',F,-1.245,1.245,1.022,1.128,.014,.004,26,1);
  m.patch('well',F,-.440,.440,1.002,1.095,.020,[.004,.03],10,2);
  if(m.mid){
   m.path('seam',[[-1.300,1.16],[-1.300,3.28],[-1.20,3.47],[-.80,3.53],[0,3.55],[.80,3.53],[1.20,3.47],[1.300,3.28],[1.300,1.16]].map(([u,z])=>F(u,z,.010)),.008,6);
   m.part='gangway-surround';
   m.path('seam',[[-.740,1.15],[-.740,2.99],[-.700,3.03],[-.080,3.03],[-.040,2.99],[-.040,1.15],[-.740,1.15]].map(([u,z])=>F(u,z,.018)),.008,6);
   for(const [l,r] of [[-1.120,-.800],[.110,.780]]){
    m.rod('steel',F(l,2.078,.055),F(r,2.078,.055),.010,6);
    for(const u of [l,r])m.rod('steel',F(u,2.078,.012),F(u,2.078,.055),.010,6);
   }
  }
  // Upright cases: white lamp above, red one below.
  m.part='lamps';
  for(const a of both){
   const c=a*1.035;
   m.patch('tin',F,c-.135,c+.135,1.305,1.675,.024,.045,8,6);
   m.patch('obsidian',F,c-.098,c+.098,1.345,1.635,.032,.028,6,5);
   lens(m,F,c,1.548,.060,.040,s.back?'marker':'beam');
   rectangularLight(m,F,c,1.405,.140,.090,.040,s.back?'tail':'redglass');
  }
  if(m.mid){m.part='front-lettering';number(m,F,s.back?'9002':'9102',-.385,3.225,.33,.105,.008,'panel',false,0,.105)}
  trunkFronts.tobuBar(m,.320,.440,[-1.040,.650,.24,.36]);
 }
});
