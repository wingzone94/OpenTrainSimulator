function five(m,s,back){
 const F=faceMap(s),W=s.half,Y=s.top==='sakura'||!!s.renewed,R=s.renewed?s.hue:null;
 // The ten car sets after Tokyu_Railways_5050-4000_Series_4115F_set.jpg (Commons).
 const ten=s.cars>9;
 // Renewed: the black mask runs down into the line colour, the white shoulders
 // too, and the skirt is painted.
 const tint=([x,y,z])=>{
  const base=linColour(R,'panel',smooth((z-1.25)/.44)),edge=linColour(R,'white',smooth((z-1.31)/.62));
  return lerp(base,edge,smooth((abs(y)-1.17)/.13));
 };
 baseNose(m,s,F,R?'gleam':'white',R?'gleam':'white',R?tint:null);
 m.part='mask';
 const w=Y?1.232:1.268;
 const U=samples(-pi/2,pi/2,m.L(36,24,14)).map(q=>w*sin(q));
 m.patch('rubber',F,-w-.016,w+.016,1.691,3.444,.02,[.042,.148],m.L(35,20,11),7);
 m.patch(R?'panel':'obsidian',F,-w,w,1.722,3.426,.03,[.041,.143],m.L(34,20,11),7);
 const red=u=>1.657+.046*(u/w)**6;
 if(R){
  const smile=u=>1.462+.052*((u+.21)/.62)**2,thick=u=>.021*Math.sqrt(Math.max(0,1-((u+.21)/.64)**2));
  m.ribbon('white',F,samples(-.83,.41,m.L(24,14,8)),u=>[u,smile(u)-thick(u)],u=>[u,smile(u)+thick(u)*.6],.04);
  number(m,F,back?s.tail:s.head,.60,1.548,.29,.098,.045,'white',false,0,.103);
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
  noseSeam(m,F,u,1.153,3.426,.052,'seal',.008);
  noseSeam(m,F,u-.016,1.194,3.409,.052,'edge',.003);
 }
 m.patch('seam',F,div[0],div[1],1.154,1.164,.043,0,6,1);
 countBadge(m,F,.827,2.98,.072,s.cars,R||'pale');
 m.part='windscreen-wipers';
 wiper(m,F,[-.429,1.877],[-.658,2.234],[-.666,2.703],.077);
 wiper(m,F,[.802,1.862],[.442,2.176],[.283,2.603],.077);
 if(m.mid){
  if(ten){
   m.patch(s.top,F,.852,.930,1.841,1.919,.040,.004,2,1);
   number(m,F,back?s.tail:s.head,1.082,1.880,.245,.100,.042,'snow',false,0,.170);
  }else m.patch('liner',F,.774,1.213,1.784,1.946,.055,.023,6,1);
  if(!R&&!ten)number(m,F,back?s.tail:s.head,1.009,1.865,.306,.087,.067,'tin',false,0,.144);
 }
 m.part='lighting';
 for(const a of both){
  const u=a*(Y?1.013:1.054);
  lens(m,F,u,3.205,.059,.066,back?'shade':'beam',1.047);
  const light=(left,right,b,t,d,mat)=>{
   const row=(z,k)=>F(a*mix(left+.079*map(z,b,t),right,k),z,d);
   m.surface(mat,(k,z)=>row(z,k),samples(0,1,8),[b,t],a<0);
  };
  light(.717,1.343,1.188,1.345,.015,R?'seam':'satin');
  light(.767,1.336,1.195,1.332,.023,'seam');
  light(.818,1.323,1.222,1.292,.03,back?'tail':R?'marker':ten?'tin':'redglass');
  if(m.near)light(.842,1.31,1.267,1.282,.037,back?'tail':R?'frost':'unlit');
  if(!R)m.surface(s.top,(k,z)=>[mix(s.join,F(a*W,z)[0]-.066,k),a*(radiusAt(s,z)+.004),z],[0,1],[1.214,1.338],a>0);
 }
 m.box('well',9.325,0,.653,.181,2.493,.451);
 m.part='bumper';
 flange(m,F,W-.018,.952,1.142,R||'satin',.032,.014);
 const notch=z=>ten?mix(.495,.385,map(z,.941,1.113)):.387;
 m.patch('well',F,z=>-notch(z),notch,.941,1.113,.061,[.002,.056],7,1);
 plough(m,s,{mat:R||'satin',width:1.302,b:.222,t:.679,x:9.809,lip:.058,rake:-.061,hole:.551,cut:.369,taper:.13,rad:.053,small:true,access:false});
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
