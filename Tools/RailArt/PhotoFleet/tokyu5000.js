function five(m,s,back){
 const F=faceMap(s),W=s.half,Y=s.top==='sakura'||!!s.renewed,R=s.renewed?s.hue:null;
 // The ten car sets after Tokyu_Railways_5050-4000_Series_4115F_set.jpg (Commons).
 const ten=s.cars>9;
 // Renewed: the black mask runs down into the line colour, the white shoulders
 // too, and the skirt is painted.
 const tint=([x,y,z])=>{
  // Press photograph of 5862: black closes 1.35 m up on the centreline and lifts
  // towards the cheeks. Above the mask the white runs right across the dome.
  const rise=.17*(y/1.25)**2,base=linColour(R,'panel',smooth((z-1.245-rise)/.13)),edge=linColour(R,'white',smooth((z-1.44)/.28));
  // Under the separate mask the white starts early, so no black leaks past its round corners.
  const hem=mix(mix(1.235,1.19,map(z,1.75,1.95)),1.04,map(z,3.18,3.32));
  return lerp(base,edge,Math.max(smooth((abs(y)-hem)/.035),smooth((z-3.31)/.05)));
 };
 baseNose(m,s,F,R?'gleam':'bright',R?'gleam':'bright',R?tint:null);
 m.part='mask';
 const w=Y?1.232:1.268;
 const U=samples(-pi/2,pi/2,m.L(36,24,14)).map(q=>w*sin(q));
 m.patch('rubber',F,-w-.016,w+.016,1.691,3.444,.02,[.042,.148],m.L(35,20,11),7);
 m.patch(R?'panel':'obsidian',F,-w,w,1.722,3.426,.03,[.041,.143],m.L(34,20,11),7);
 const red=u=>1.657+.046*(u/w)**6;
 if(R){
  const smile=u=>1.382+.066*((u+.07)/.70)**2,thick=u=>.024*Math.max(0,1-((u+.07)/.70)**2)**.8;
  m.ribbon('white',F,samples(-.76,.62,m.L(24,14,8)),u=>[u,smile(u)-thick(u)],u=>[u,smile(u)+thick(u)*.7],.04);
  number(m,F,back?s.tail:s.head,.66,1.520,.275,.098,.045,'white',false,0,.103);
 }else m.ribbon('tky',F,U,u=>[u,red(u)],u=>[u,red(u)+.069],.038);
 m.part='glazing';
 const div=[-.824,-.039];
 for(const [l,r] of [[-w+.033,div[0]-.026],[div[0]+.088,div[1]-.094],[div[1]+.059,w-.044]]){
  const n=l<-.82?6:10;
  m.patch('seal',F,l-.021,r+.021,1.966,3.108,.048,[.009,.018],n,4);
  m.patch('windscreen',F,l,r,1.998,3.078,.051,[.008,.014],n,4);
  m.patch('visor',F,l,r,2.755,3.073,.061,.008,n,3);
 }
 for(const u of div){
  noseSeam(m,F,u,R?1.207:1.153,3.426,.052,'seal',.008);
  noseSeam(m,F,u-.016,R?1.215:1.194,3.409,.052,'edge',.003);
 }
 m.patch('seam',F,div[0],div[1],R?1.203:1.154,R?1.213:1.164,.043,0,6,1);
 countBadge(m,F,R?.72:.827,R?2.915:2.98,R?.082:.072,s.cars,R?'sakura':'pale');
 m.part='windscreen-wipers';
 wiper(m,F,[-.429,1.877],[-.658,2.234],[-.666,2.703],.077);
 wiper(m,F,[.802,1.862],[.442,2.176],[.283,2.603],.077);
 if(m.mid){
  if(ten){
   m.patch(s.top,F,.852,.930,1.841,1.919,.040,.004,2,1);
   number(m,F,back?s.tail:s.head,1.082,1.880,.245,.100,.042,'snow',false,0,.170);
  }else m.patch('liner',F,.774,1.213,1.784,1.946,.055,.023,6,1);
  if(!R&&!ten)number(m,F,back?s.tail:s.head,1.000,1.865,.330,.098,.067,'white',false,0,.170);
 }
 m.part='lighting';
 for(const a of both){
  const u=a*(Y?1.013:1.054);
  lens(m,F,u,3.205,.059,.066,back?'shade':'beam',1.047);
  const light=(left,right,b,t,d,mat)=>{
   const row=(z,k)=>F(a*mix(left+.079*map(z,b,t),right,k),z,d);
   m.surface(mat,(k,z)=>row(z,k),samples(0,1,8),[b,t],a<0);
  };
  if(R){
   // A sunk tapering unit under a pressed brow, with ribs across its clear cover.
   light(.800,1.347,1.222,1.366,.010,R);
   light(.838,1.341,1.236,1.347,.020,'seam');
   light(.880,1.330,1.252,1.330,.027,back?'tail':'shade');
   if(m.near)for(let i=0;i<7;i++){const q=.965+i*.049;m.patch(back?'tail':'glass',F,a*q-.019,a*q+.019,1.262,1.321,.031,.004,1,1)}
   if(m.near)m.ribbon('white',F,samples(.76,1.34,10).map(q=>a*q),u=>[u,1.372+.030*smooth((abs(u)-.78)/.2)],u=>[u,1.385+.034*smooth((abs(u)-.78)/.2)],.012,a<0,linColour(R,'panel',.10));
  }else{
  light(.717,1.343,1.188,1.345,.015,'satin');
  light(.767,1.336,1.195,1.332,.023,'seam');
  light(.818,1.323,1.222,1.292,.03,back?'tail':ten?'tin':'redglass');
  if(m.near)light(.842,1.31,1.267,1.282,.037,back?'tail':'unlit');
  }
  if(!R)m.surface(s.top,(k,z)=>[mix(s.join,F(a*W,z)[0]-.066,k),a*(radiusAt(s,z)+.004),z],[0,1],[1.214,1.338],a>0);
 }
 m.box('well',9.325,0,.653,.181,2.493,.451);
 m.part='bumper';
 flange(m,F,W-.018,.952,R?1.196:1.142,R||'satin',.032,.014);
 if(R){
  // Splayed notch for the coupler, its cheeks turned in.
  const half=z=>mix(.535,.405,map(z,.941,1.117));
  m.surface('well',(k,z)=>F(half(z)*k,z,.036),samples(-1,1,7),[.941,1.117]);
  for(const a of both)m.surface('white',(k,z)=>F(a*(half(z)-.105*k),z,.037+.001*(1-k)),[0,1],[.941,1.110],a>0,true,linColour(R,'panel',.22));
  m.surface('white',(u,k)=>F(u,1.117-.016*k,.038),[-.400,.400],[0,1],true,false,linColour(R,'panel',.35));
 }else{
  const notch=z=>ten?mix(.495,.385,map(z,.941,1.113)):.387;
  m.patch('well',F,z=>-notch(z),notch,.941,1.113,.061,[.002,.056],7,1);
 }
 plough(m,s,{mat:'white',tint:R?'f05a4e':'5d646b',width:1.302,b:.222,t:.679,x:9.809,lip:.058,rake:-.061,hole:.551,cut:.369,taper:.13,rad:.053,small:true,access:false,reach:.21});
 if(R&&m.near){
  // Skirt: hinged flap on the left, long seam on the right, fold at two thirds height.
  const P=(u,z,d=0)=>{const v=map(z,.222,.679),q=abs(u/1.302);return [9.809+.061*(1-v)-.058*q*q-cornerOffset(1.302,.154,u)+d,u*(1-.13*(1-v)**2),z+.041*q*q*(1-v)]};
  const dark=paintB3('a83a33'),l=(p,q,w=.0045)=>{const v=p[0]===q[0];m.surface('white',(i,j)=>{const t=i,e=(j-.5)*w*2;return P(mix(p[0],q[0],t)+(v?e:0),mix(p[1],q[1],t)+(v?0:e),.004)},samples(0,1,6),[0,1],v,false,dark)};
  l([-1.235,.395],[-.760,.395]);l([-.760,.395],[-.700,.668]);
  l([.690,.520],[1.215,.520]);l([.690,.520],[.690,.668]);
  for(const u of [-1.16,-.835])m.patch('white',P,u-.045,u+.045,.378,.412,.010,.004,2,1,false,dark.map(v=>v*1.5));
  m.rod('white',P(-.735,.655,.016),P(-.665,.635,.020),.009,6);
 }
 for(const a of both){
  m.box('tar',9.436,a*.942,.823,.374,.59,.274);
  if(m.mid){
   m.rod('gunmetal',[9.687,a*.916,.79],[9.775,a*.916,.79],.069,8);
   m.box('steel',9.633,a*.899,.611,.188,.406,.056);
   m.path('tar',[[9.698,a*.658,.923],[9.767,a*.62,.694],[9.606,a*.758,.665]],.027);
  }
 }
 coupling(m,9.964,.844);
}
