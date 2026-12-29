// Fronts of the Chuo, Yamanote, Tozai through, Tsurumi and Nambu branch trains.
Object.assign(trunkFronts,{
 // 103 and 101: three panes in one row, blinds in the forehead, twin lamps.
 f103(m,s,F){
  const b=2.235,t=2.905,W=1.150,paint=(u0,u1,z0,z1,d,k=.02,nu=8,nz=2,tone=s.tone)=>m.patch('white',F,u0,u1,z0,z1,d,k,nu,nz,false,tone);
  m.part='upper-mask';
  m.patch('polish',F,-W-.052,W+.052,b-.052,t+.052,.016,.12,30,8);
  m.patch('satin',F,-W-.030,W+.030,b-.030,t+.030,.024,.10,30,8);
  for(const [l,r] of [[-W,-.420],[-.375,.375],[.420,W]]){
   m.patch('rubber',F,l-.012,r+.012,b-.012,t+.012,.030,.07,10,6);
   m.patch('windscreen',F,l,r,b,t,.036,.06,10,6);
  }
  m.part='front-livery';
  if(s.belt)beltAll(m,s,F,s.belt[0],s.belt[1],s.belt[2],.010);
  if(m.mid){
   // Weld line under the window and the shadow of the drip rail above it.
   m.part='step-ledges';
   paint(-1.26,1.26,2.105,2.117,.010,.004,30,1,s.tone.map(v=>v*.72));
   paint(-1.16,1.16,3.005,3.020,.026,.004,30,1);
   for(const a of both)paint(a*.36-.055,a*.36+.055,1.80,1.835,.030,.012);
   m.rod('steel',F(-1.31,1.62,.028),F(-1.31,2.05,.028),.011,6);m.rod('steel',F(1.31,1.62,.028),F(1.31,2.05,.028),.011,6);
  }
  // Two sealed beams side by side in the round housing of the old single lamp.
  m.part='lamps';
  enamelPot(m,F,s,0,3.420,.172,.115,true);
  for(const a of both){
   lens(m,F,a*.080,3.420,.064,.140,s.back?'marker':'warm');
   enamelPot(m,F,s,a*1.045,1.440,.082,.075,null);
   lens(m,F,a*1.045,1.440,.056,.082,s.back?'tail':'redglass');
  }
  if(m.mid&&!s.belt){m.part='front-mark';railMark(m,F,.80,1.80,.46,.016,.015,'steel')}
 },
 // 201: a black face let into the painted front. The tall pane on the left
 // reaches up past the run number, the lamps sit right of the middle, and the
 // big box with the type of train hangs over the coupler.
 f201(m,s,F){
  m.part='upper-mask';
  m.patch('edge',F,-1.285,1.285,2.035,3.475,.012,[.05,.13],32,12);
  m.patch('obsidian',F,-1.265,1.265,2.055,3.457,.022,[.04,.12],32,12);
  for(const [l,r,b,t] of s.frontWindows){
   m.patch('seal',F,l-.014,r+.014,b-.014,t+.014,.030,.05,12,6);
   m.patch('windscreen',F,l,r,b,t,.038,.045,12,6);
  }
  if(m.mid){m.part='front-mark';railMark(m,F,.70,2.110,.62,.034,.017)}
  m.part='lamps';
  for(const u of [-.135,.265])lens(m,F,u,3.262,.088,.050,s.back?'marker':'warm');
  for(const a of both){
   enamelPot(m,F,s,a*1.07,1.315,.080,.085,null);
   lens(m,F,a*1.07,1.315,.056,.090,s.back?'tail':'redglass');
   if(m.mid){m.part='step-ledges';m.path('white',[F(a*1.07-.075,1.47,.012),F(a*1.07-.075,1.505,.055),F(a*1.07+.075,1.505,.055),F(a*1.07+.075,1.47,.012)],.012,5,s.tone);m.part='lamps'}
  }
  // The type display: a painted case whose lower corners are cut off, a hood
  // over it, a deep black rim and the blind (trunkSign fills it in).
  m.part='type-display';
  const T=s.typeBox,half=T.w/2,out=.105,foot=z=>half-.075*(1-map(z,T.b,T.b+.10)),Z=[T.b,T.b+.05,T.b+.10,(T.b+T.t)/2,T.t];
  m.surface('white',(q,z)=>F(q*foot(z),z,out-.030*(1-map(z,T.b,T.b+.10))),samples(-1,1,m.L(14,8,4)),Z,false,true,s.tone);
  for(const a of both)m.surface('white',(d,z)=>F(a*foot(z),z,d*(1-.29*(1-map(z,T.b,T.b+.10)))),[0,out],Z,a>0,true,s.tone.map(v=>v*.86));
  m.surface('white',(q,d)=>F(q*half,T.t,d),samples(-1,1,m.L(14,8,4)),[0,out],false,true,s.tone);
  m.surface('white',(q,d)=>F(q*foot(T.b),T.b,d),samples(-1,1,m.L(14,8,4)),[0,out-.030],true,true,s.tone.map(v=>v*.6));
  if(m.mid){
   m.rod('white',F(-half-.02,T.t+.035,.030),F(half+.02,T.t+.035,.030),.014,6,s.tone);
   m.patch('steel',F,-.10,.10,T.b-.055,T.b-.035,.050,.004,4,1);
   for(const a of both)for(const z of [T.b+.16,T.t-.06])washer(m,F,a*(half-.045),z,out+.002,.010,'cast');
  }
  m.patch('seal',F,-T.iw/2-.022,T.iw/2+.022,T.z-T.ih/2-.022,T.z+T.ih/2+.022,out+.004,.03,10,3);
 },
 // 205-1000 and -1100: rebuilt middle cars with one large pane.
 f205n(m,s,F){
  m.part='upper-mask';
  const W=1.245;
  m.patch('edge',F,-W-.022,W+.022,1.392,3.500,.010,[.09,.16],32,14);
  m.patch('obsidian',F,-W,W,1.412,3.480,.020,[.08,.15],32,14);
  m.patch('seal',F,-1.180,1.180,1.990,3.130,.028,.05,28,8);
  m.patch('panel',F,-W+.04,W-.04,3.170,3.455,.026,[.02,.12],28,3);
  m.part='front-livery';
  for(const [b,t,c] of s.sash209)m.patch('white',F,-W+.012,W-.012,b,t,.030,.003,30,2,false,paintB3(c));
  if(m.mid){m.part='front-mark';railMark(m,F,.78,1.585,.50,.038,.0125,s.markInk||'frost')}
  m.part='lamps';
  for(const a of both){
   lens(m,F,a*1.020,3.315,.062,.044,s.back?'marker':'beam');
   lens(m,F,a*.860,3.315,.050,.044,s.back?'tail':'redglass');
  }
  m.part='chin';
  m.patch('satin',F,-1.30,1.30,1.10,1.13,.020,.006,24,1);
 },
 // E231-500: the line colour lies inside the black frame, lamps below it.
 e231_500(m,s,F){
  m.part='upper-mask';
  const w=z=>1.262+.040*map(z,1.60,2.5)-.050*map(z,2.9,3.5);
  m.patch('edge',F,z=>-w(z)-.024,z=>w(z)+.024,1.512,3.535,.014,[.08,.16],32,14);
  m.patch('obsidian',F,z=>-w(z),w,1.535,3.512,.024,[.07,.15],32,14);
  m.patch('panel',F,z=>-w(z)+.03,z=>w(z)-.03,3.165,3.475,.040,[.02,.12],26,3);
  m.part='front-livery';
  m.patch('white',F,z=>-w(z)+.010,z=>w(z)-.010,1.548,1.905,.034,[.06,.004],30,3,false,paintB3('86c232'));
  if(m.mid){m.part='front-mark';railMark(m,F,.84,1.605,.50,.042,.0125)}
  m.part='lamps';
  cityLamps(m,s,F,1.325);
 },
 // E231-800: a narrow and a wide pane beside an escape door, and the lamps
 // set in the two blues of the belt, which stays between the corner posts.
 e231_800(m,s,F){
  m.part='upper-mask';
  const w=z=>1.265+.035*map(z,1.85,2.6)-.050*map(z,2.9,3.5);
  m.patch('edge',F,z=>-w(z)-.026,z=>w(z)+.026,1.812,3.535,.014,[.03,.16],32,12);
  m.patch('obsidian',F,z=>-w(z),w,1.836,3.512,.024,[.02,.15],32,12);
  m.patch('panel',F,z=>-w(z)+.03,z=>w(z)-.03,3.165,3.475,.040,[.02,.12],26,3);
  m.patch('obsidian',F,-.515,-.425,1.90,3.20,.052,.01,3,8);
  m.part='front-livery';
  m.patch('white',F,-1.285,1.285,1.432,1.662,.012,[.02,0],30,3,false,paintB3('58b8e6'));
  m.patch('white',F,-1.285,1.285,1.662,1.770,.012,0,30,2,false,paintB3('2347a5'));
  if(m.mid){
   m.part='gangway-surround';noseSeam(m,F,-.452,1.10,3.49,.056,'edge',.007);
   m.part='front-mark';railMark(m,F,.90,1.880,.46,.044,.012);
  }
  m.part='lamps';
  for(const a of both){
   m.patch('edge',F,a*.965-.272,a*.965+.272,1.450,1.700,.016,.022,10,3);
   m.patch('obsidian',F,a*.965-.256,a*.965+.256,1.466,1.684,.024,.018,10,3);
   rectangularLight(m,F,a*1.090,1.575,.165,.125,.034,s.back?'tail':'redglass');
   rectangularLight(m,F,a*.870,1.575,.190,.140,.034,s.back?'marker':'beam');
  }
 },
 // E353: a dark shield, widest at the shoulder and narrowing to the coupler,
 // under a dark canopy. Lamp columns stand in its slanted flanks and a violet
 // edge runs from the roof line down into the white skirt.
 e353(m,s,F){
  const edge=[[.98,.80],[1.40,.865],[1.90,.955],[2.40,1.055],[2.80,1.140],[3.00,1.185],[3.16,1.185],[3.40,1.08],[3.62,.93]];
  const w=z=>{if(z<=edge[0][0])return edge[0][1];for(let i=1;i<edge.length;i++)if(z<=edge[i][0])return mix(edge[i-1][1],edge[i][1],map(z,edge[i-1][0],edge[i][0]));return edge[edge.length-1][1]};
  const Z=[.98,1.20,1.40,1.65,1.90,2.15,2.40,2.60,2.80,2.95,3.05,3.16,3.28,3.40,3.52,3.62];
  m.part='front-livery';
  const violet=paintB3('4b46c8'),pale=paintB3('8d8ae0');
  const band=z=>.085+.095*smooth(map(z,1.4,3.0))-.05*map(z,3.16,3.6);
  for(const a of both)m.surface('white',(q,z)=>F(a*(w(z)+q*band(z)),z,.020),[0,.5,1],Z,a<0,true,([,,z])=>mix3(violet,pale,.35*map(z,2.4,3.2)));
  m.part='upper-mask';
  m.surface('white',(q,z)=>F(q*w(z),z,.028),samples(-1,1,m.L(30,18,10)),Z.filter(z=>z<=3.05),false,true,([,y,z])=>mix3(paintB3('2c3038'),paintB3('474d58'),.8*smooth(map(z,1.1,2.7))*(1-.5*map(abs(y),.5,1.1))));
  m.surface('obsidian',(q,z)=>F(q*w(z),z,.030),samples(-1,1,m.L(30,18,10)),Z.filter(z=>z>=3.05));
  m.part='screen-frame';
  const pane=g=>z=>Math.min(1.075,w(z)-.045)+g;
  m.patch('seal',F,z=>-pane(.018)(z),pane(.018),3.075,3.525,.036,[.05,.06],26,8);
  m.patch('windscreen',F,z=>-pane(0)(z),pane(0),3.095,3.505,.042,[.04,.05],26,8);
  if(m.mid){
   m.part='gangway-surround';
   for(const a of both)noseSeam(m,F,a*.66,1.02,3.04,.034,'gunmetal',.007);
   noseSeam(m,F,0,1.02,2.36,.034,'gunmetal',.004);
   m.patch('gunmetal',F,-.86,.86,3.052,3.064,.036,0,18,1);
   for(const [l,r,b,t] of [[-.42,-.05,1.30,1.62],[.03,.27,1.98,2.20]])m.patch('panel',F,l,r,b,t,.033,.01,4,3);
   m.part='chin';m.patch('gunmetal',F,-.24,.24,1.00,1.115,.040,.03,8,3);
  }
  // Glazed flank: from the shoulder down to a point level with the coupler.
  m.part='lamps';
  const inn=z=>mix(.80,.92,map(z,1.30,2.85));
  for(const a of both){
   m.surface('obsidian',(q,z)=>F(a*mix(inn(z),w(z)-.012,q),z,.036),[0,.5,1],[1.36,1.60,1.90,2.20,2.50,2.75,2.90],a<0);
   for(let k=0;k<9;k++){
    const z=1.555+k*.135,u=a*(inn(z)+.055);
    m.patch('gunmetal',F,u-.036,u+.036,z-.063,z+.063,.040,.010,2,2);
    m.patch(s.back?(k<3?'tail':'marker'):(k>1?'led':'redglass'),F,u-.026,u+.026,z-.053,z+.053,.046,.010,2,2);
   }
   if(m.mid)m.path('steel',[F(a*(inn(2.86)+.01),2.84,.044),F(a*(w(2.90)-.03),2.93,.044)],.007,4);
  }
  // The wide winged lettering on the nose.
  m.part='front-lettering';
  if(m.mid){
   lettering(m,F,'E353',0,2.560,.66,.120,.036,'frost');
   for(const a of both)for(const k of [-1,1])m.path('frost',[F(a*.36,2.560+k*.054,.038),F(a*.43,2.560+k*.054,.038),F(a*.50,2.560,.038)],.008,4);
   if(m.near)lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.13,2.475,.44,.018,.036,'steel');
  }
 }
});
Object.assign(trunkFronts,{
 // Toyo Rapid 2000, sister of the last 05s: lamps in the foot of the black face.
 m05n(m,s,F){
  trunkFronts.metroSheet(m,F,1.835,3.520,1.270,[-.50,.06],{foot:[.12,.17]});
  m.part='front-livery';
  beltAll(m,s,F,1.560,1.700,'f08a1c',.012);
  beltAll(m,s,F,1.700,1.722,'f4f4f2',.012);
  beltAll(m,s,F,1.722,1.790,'d23f36',.012);
  m.part='lamps';
  for(const a of both){
   lens(m,F,a*1.100,1.965,.074,.044,s.back?'marker':'beam');
   lens(m,F,a*.945,1.915,.052,.044,s.back?'tail':'redglass');
  }
  if(m.mid){
   m.part='gangway-surround';for(const u of [-.50,.06])noseSeam(m,F,u,1.14,1.83,.014,'seam',.006);
   m.part='front-lettering';lettering(m,F,'TOYO RAPID RAILWAY',-.02,1.862,.50,.034,.040,'frost');lettering(m,F,'2009',.50,1.868,.24,.054,.040,'frost');
   // The company's white bird on the door between the two blinds.
   m.part='front-mark';
   m.surface('frost',(q,z)=>F(-.22+mix(-.15,.15,q)+.02*(z-3.42),z+.055*q,.060),samples(0,1,8),[3.425,3.462]);
m.patch('frost',F,z=>-.255+.22*(z-3.365),z=>-.235+.8*(z-3.365),3.362,3.436,.060,.004,2,4);
  }
 }
});
// Commuter lamp unit: red marker outside, head lamp inside, one dark bezel.
function cityLamps(m,s,F,z,inside=false){
 for(const a of both){
  m.patch('edge',F,a*.945-.235,a*.945+.235,z-.090,z+.090,.016,.022,10,3);
  m.patch('obsidian',F,a*.945-.220,a*.945+.220,z-.076,z+.076,.024,.018,10,3);
  rectangularLight(m,F,a*1.055,z,.150,.105,.034,s.back?'tail':'redglass');
  rectangularLight(m,F,a*.860,z,.170,.120,.034,s.back?'marker':'beam');
 }
}
