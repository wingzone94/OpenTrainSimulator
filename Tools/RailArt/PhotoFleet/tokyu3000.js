function three(m,s,back){
 const F=faceMap(s),W=s.half,R=!!s.renewed;
 const tint=([x,y,z])=>{
  const d=clamp((abs(y)-1.17)/.21)*map(9.604-x,.014,.519);
  const ratio=smooth((z-1.141+d*.315)/.312);
  const edge=smooth((z-1.777+d*.456)/.819);
  const white=linColour('renew','white',edge);
  const base=linColour('renew','panel',ratio);
  return lerp(base,white,Math.max(smooth((abs(y)-1.350)/.044),smooth((z-3.385)/.03)));
 };
 baseNose(m,s,F,R?'gleam':'bright',R?'gleam':'polish',R?tint:null);
 const width=1.366;
 // Rounded white forehead, followed by three separate lights and glazing panes.
 m.part='forehead';
 m.patch('porcelain',F,-W,W,3.379,s.roof,.013,0,m.L(38,20,10),6);
 m.patch(R?'panel':'satin',F,-width,width,1.894,3.443,.022,[.019,.069],m.L(36,21,12),6);
 m.patch('obsidian',F,-1.374,1.374,1.902,2.113,.03,[.021,.013],m.L(32,16,10),2);
 m.part='glazing';
 const panes=[[-1.339,-.864],[-.759,-.148],[-.022,1.345]];
 for(const [lo,hi] of panes){
  const cols=m.L(12,9,6);
  m.patch('seal',F,lo-.034,hi+.029,2.113,3.398,.037,[.017,.036],cols,4);
  m.patch('windscreen',F,lo+.004,hi-.004,2.147,3.354,.045,[.011,.022],cols,4);
  m.patch('visor',F,lo+.004,hi-.005,2.736,3.347,.056,.009,cols,3);
 }
 m.patch('screen',F,-1.294,-.902,3.088,3.347,.069,.009,6,1);
 if(m.mid)lettering(m,F,'27K',-1.102,3.222,.275,.136,.078,'amber',false,m.near);
 countBadge(m,F,-.464,3.173,.069);
 m.part='windscreen-wipers';
 wiper(m,F,[-.574,2.046],[-.737,2.305],[-.713,2.63],.077);
 wiper(m,F,[.599,1.931],[.22,2.33],[.183,2.747],.077);
 for(const x of [-1.136,.281,1.008])m.patch('rubber2',F,x-.136,x+.136,1.964,2.003,.043,.009,4,1);
 m.part='band';
 if(R){
  const ts=samples(-.491,.546,m.L(23,14,8));
  m.ribbon('white',F,ts,u=>[u,1.474+.10*u*u],u=>[u,1.474+.10*u*u+.030*Math.sqrt(Math.max(0,1-((u-.027)/.52)**2))],.036);
  number(m,F,back?s.tail:s.head,.493,1.601,.277,.089,.045,'white',false,0,.103);
 }else{
  for(const [b,t,mat] of [[1.265,1.374,'indigo'],[1.374,1.408,'white'],[1.408,1.763,'tky']]){
   // 3104 on the Meguro line: the belt stops at the corner of the cab.
   m.patch(mat,F,-W,W,b,t,.023,0,m.L(46,28,14),2);
  }
  number(m,F,back?s.tail:s.head,.969,1.317,.352,.087,.048,'white',false,0,.145);
 }
 for(const u of [-.817,-.071])noseSeam(m,F,u,1.151,3.451,.046,'seam',R?.01:.005);
 m.part='lighting';
 for(const a of both){
  const x=a*1.079;
  const plate=(center,w,h,d,r,mat)=>m.patch(mat,F,center-w*.5,center+w*.5,1.595-h*.5,1.595+h*.5,d,r,8,2);
  plate(x,.492,.297,.036,.021,R?'rubber':'edge');
  plate(x,.469,.283,.041,.022,R?'seam':'tin');
  plate(x,.408,.239,.056,.014,'rubber');
  plate(x,.393,.223,.062,.014,'grill');
  plate(x+a*.104,.124,.142,.079,.021,back?'tail':'unlit');
  plate(x-a*.089,.175,.135,.083,.033,'marker');
  plate(x-a*.089,.153,.109,.092,.039,back?'shade':'warm');
  if(m.near)for(const j of [-.035,.035])plate(x-a*.089+j,.053,.077,.099,.02,back?'grill':'beam');
 }
 m.part='bumper';
 flange(m,F,W-.002,.928,1.119,R?'renew':'bright',.093,.019);
 m.patch('well',F,-.349,.349,.899,1.045,.108,[.001,.022],8,1);
 plough(m,s,{mat:R?'renew':'white',tint:R?undefined:'5d646b',width:1.365,b:.209,t:.927,x:9.804,lip:.040,fold:[.787,.62,.14],reach:.35,rake:.104,hole:.604,cut:.611,taper:.115,rad:.074,sweep:.012});
 coupling(m,9.961,.829);
}
