// E257-2500 after its conversion, read from Commons Series_E257-2500_NC-34_Shonan.jpg
// scaled on the body width and the foot of the skirt. Black face and hood, white
// cheeks that rise from the gangway, lamps in six-sided housings.
trunkFronts.e257u=(m,s,F)=>{
 const back=s.back,sky=paintB3('008ac0'),chin=paintB3('0b5c8a');
 const edge=[[1.18,.620],[1.25,.625],[1.77,1.315],[2.28,1.395],[2.43,1.405],[3.03,1.355],[3.20,1.305],[3.35,1.215],[3.46,1.085],[3.53,.93]];
 const w=z=>{for(let i=1;i<edge.length;i++)if(z<=edge[i][0])return mix(edge[i-1][1],edge[i][1],map(z,edge[i-1][0],edge[i][0]));return edge[edge.length-1][1]};
 m.part='upper-mask';
 const Z=m.mid?[1.18,1.25,1.42,1.60,1.77,2.0,2.28,2.43,2.70,3.03,3.20,3.35,3.46,3.53]:[1.18,1.25,1.77,2.28,3.03,3.35,3.53];
 m.surface('panel',(q,z)=>F(q*w(z),z,.014),samples(-1,1,m.L(34,20,10)),Z);
 for(const a of both){
  const l=a>0?.545:-1.350,r=a>0?1.350:-.545;
  m.patch('windscreen',F,l,r,2.440,3.160,.030,[.09,.13],14,8);
 }
 m.part='front-livery';
 for(const a of both){
  m.surface('white',(q,z)=>F(a*mix(.530,w(z)-.004,q),z,.026),samples(0,1,m.L(16,9,4)),[2.277,2.430],a<0,true,sky);
  // Blue lip under the cheeks only; it runs back to the flank.
  m.surface('white',(q,z)=>F(a*mix(.620,1.455,q),z,.030),samples(0,1,m.L(18,10,5)),[.985,1.045,1.104],a<0,true,chin);
  m.surface('white',(k,z)=>{const p=F(a*1.455,z,.030);return [p[0]-.14*k,mix(p[1],a*(radiusAt(s,z)+.001),k**.5),z]},[0,.3,.65,1],[.985,1.045,1.104],a<0,true,chin);
  m.surface('white',(q,d)=>F(a*mix(.620,1.455,q),1.104,d),samples(0,1,m.L(18,10,5)),[.002,.030],a>0,true,s.tone);
 }
 m.patch('panel',F,-.620,.620,.985,1.190,.014,.002,10,2);
 m.part='lamps';
 for(const a of both){
  const at=v=>a*mix(.895,1.275,v);
  const lo=v=>v<.12?mix(1.385,1.300,v/.12):v<.80?1.300:mix(1.300,1.455,(v-.80)/.20);
  const hi=v=>v<.52?mix(1.395,1.566,v/.52):mix(1.566,1.578,(v-.52)/.48);
  const V=m.mid?[0,.12,.32,.52,.66,.80,.92,1]:[0,.12,.52,.80,1];
  for(const [mat,g,d] of [['satin',.016,.014],['seal',.004,.022],['obsidian',-.008,.028]])
   m.surface(mat,(v,k)=>F(at(v)+a*g*(v*2-1),mix(lo(v)-g,hi(v)+g,k),d),V,[0,1],a<0);
  for(let i=0;i<4;i++)rectangularLight(m,F,a*(1.070+i*.053),1.522,.045,.048,.034,back?'marker':'led');
  for(let i=0;i<2;i++)for(let j=0;j<2;j++)rectangularLight(m,F,a*(.955+i*.055),1.385+j*.050,.040,.036,.034,back?'marker':'led');
  m.patch('gunmetal',F,a*.670-.084,a*.670+.084,1.329,1.497,.018,.083,8,8);
  lens(m,F,a*.670,1.413,.066,.026,back?'tail':'unlit');
 }
 m.patch('seal',F,-.205,.205,3.272,3.418,.018,[.070,.045],9,5);
 m.patch('gunmetal',F,-.190,.190,3.286,3.404,.024,[.058,.036],9,5);
 for(const a of both)rectangularLight(m,F,a*.072,3.345,.105,.066,.030,back?'marker':'led');
 // Gangway: proud black frame, narrow door, blind box and the folded step.
 m.part='gangway-surround';
 m.patch('seal',F,-.535,.535,1.165,3.095,.030,[.01,.05],10,10);
 m.patch('panel',F,-.515,.515,1.180,3.075,.058,[.01,.05],10,10);
 m.patch('seal',F,-.305,.305,1.195,3.030,.066,.025,8,10);
 m.patch('panel',F,-.290,.290,1.210,3.015,.072,.020,8,10);
 m.patch('satin',F,-.262,.262,2.045,2.985,.078,.030,6,7);
 m.patch('seal',F,-.250,.250,2.057,2.973,.083,.025,6,7);
 m.patch('windscreen',F,-.232,.232,2.075,2.955,.088,.02,5,7);
 if(m.mid){
  m.rod('polish',F(.235,1.985,.085),F(.285,1.985,.112),.012,6);
  m.rod('polish',F(.170,1.990,.112),F(.285,1.990,.112),.012,6);
  m.patch('satin',F,-.235,.235,1.385,1.420,.084,[.004,.016],8,2);
  for(const u of [-.20,-.02,.20])m.box('gunmetal',F(u,1.24,.092)[0],u,1.24,.035,.050,.055);
  for(const a of both){
   m.rod('rubber2',F(a*.72,2.205,.045),F(a*1.15,2.205,.045),.014,6);
   if(m.near)for(const [u,z] of [[1.24,2.355],[1.24,1.80],[.60,2.355]])washer(m,F,a*u,z,.030,.010,'steel');
  }
 }
 m.part='destination';
 m.patch('gunmetal',F,-.172,.172,1.445,1.925,.080,.012,4,4);m.patch('screen',F,-.156,.156,1.461,1.909,.086,.010,4,4);
 if(m.mid&&!back){lettering(m,F,'湘',0,1.790,.18,.18,.094,'tail',false,m.near);lettering(m,F,'南',0,1.570,.18,.18,.094,'tail',false,m.near)}
 m.part='front-mark';
 if(m.mid){
  for(let i=0;i<5;i++)m.patch('snow',F,.625,.715,2.062+i*.022,2.076+i*.022,.030,.001,2,1);
  lettering(m,F,'SERIES E257',.985,2.118,.47,.062,.030,'snow');
  if(m.near)lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.985,2.062,.47,.022,.030,'snow');
  lettering(m,F,'NC-31',-1.10,3.035,.26,.070,.044,'frost');
 }
 m.part='quarter-light';
 for(const a of both)for(const [mat,g,d] of [['seal',0,.009],['windscreen',.024,.013]])
  m.surface(mat,(k,v)=>{const x=mix(8.50+g,9.24-g,k),z=mix(mix(2.71,2.41,k)+g,3.11-g,v);return [x,a*(radiusAt(s,z)+d),z]},[0,.5,1],samples(0,1,m.L(6,4,2)),a>0);
};
Object.assign(localShapes.E257U,{front:'e257u',guard:undefined,capTint:[1,1,1],capEdge:undefined});
trunkWipers.e257u=trunkWipers.e2575;
