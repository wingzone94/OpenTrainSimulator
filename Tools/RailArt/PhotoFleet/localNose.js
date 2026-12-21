// Sculpted front ends. The windscreen is cut through every fairing layer in
// throughGlass. Keep the centre bulkheads, wipers and exposed rubber seals.
function frontStripe(m,F,l,r,b,t,tint,d=.031,round=0){
 m.part='front-livery';
 m.patch('white',F,l,r,b,t,d,round,m.L(28,16,8),3,false,typeof tint==='string'?paintB3(tint):tint);
}
function localWipers(m,s,F){
 m.part='wipers';
 for(const a of both){
  if(s.id==='Y205'){
   wiper(m,F,[.424+.421*a,2.252],[.413+.324*a,2.479],[.49+.11*a,2.78],.097,false);
  }else if(s.id==='G313'){
   wiper(m,F,[a*.721,2.078],[a*.691,2.336],[a*.674,2.881],.099,true);
  }else if(s.id==='G315'){
   wiper(m,F,[a*.677,2.059],[a*.921,2.103],[a*1.234,2.113],.093,true);
  }else if(s.jnr){
   wiper(m,F,[a*.903,2.337],[a*.922,2.521],[a*1.243,2.871],.122,false);
  }else if(s.id==='U227'){
   wiper(m,F,[a*.919,1.995],[a*.766,2.212],[a*.722,2.729],.123,true);
   wiper(m,F,[a*.679,1.99],[a*.629,2.269],[a*.571,2.798],.126,false);
  }else if(s.passage){
   wiper(m,F,[a*.563,2.009],[a*.82,2.212],[a*.737,2.797],.116,true);
  }else wiper(m,F,[a*.864,2.033],[a*.774,2.211],[a*.217,2.395],.112,true);
 }
}
function localSign(m,s,board){
 const F=faceMap(s),T=s.id;
 m.part='destination';
 const places={G211:['普通','LOCAL'],G313:['沼津','NUMAZU'],G315:['沼津','NUMAZU'],Y205:['八王子','HACHIOJI'],Y233:['八王子','HACHIOJI'],
  U113:['普通','LOCAL'],U115:['普通','LOCAL'],U223:['宇野','UNO'],U227:['宇野','UNO'],A131:['成田','NARITA'],
  N233:board==='Urawa'?['南浦和','MINAMI-URAWA']:['大宮','OMIYA']};
 const reverse=board==='Return'||board==='Chiba';
 const back=board==='Chiba'?['千葉','CHIBA']:T.startsWith('G')?['国府津','KOZU']:
  T.startsWith('U')?['岡山','OKAYAMA']:T==='A131'?['我孫子','ABIKO']:['大船','OFUNA'];
 const [ja,en]=reverse?back:places[T];
 if(s.design==='east'){
  display(m,F,0,3.285,1.423,.246,ja,en,'各停',.081,'snow');
  if(m.near&&!reverse){
   const run=T==='N233'?board==='Urawa'?'560A':'450B':'2131K';
   lettering(m,F,run,-.894,1.995,.334,.058,.078,'matrix');
  }
 }else if(T==='Y205'){
  display(m,F,.474,3.235,1.234,.203,ja,'','',.067,'amber');
  display(m,F,-.831,3.235,.511,.189,reverse?'32K':'31K','','',.067,'amber');
 }else if(s.jnr){
  m.patch('rubber2',F,-.351,.351,3.206,3.49,.051,.047,8,3);
  m.patch('white',F,-.32,.32,3.239,3.455,.063,.033,8,3,false,paintB3('f6c55c'));
  m.patch('ivory',F,-.299,.299,3.248,3.447,.069,.021,7,2);
  if(m.mid)lettering(m,F,ja,0,3.346,.35,.133,.078,'gunmetal');
  if(s.splitSash){
   m.part='cab-placard';
   m.patch('panel',F,-1.264,-.84,2.346,2.507,.102,.011,5,2);
   if(m.near)lettering(m,F,'D-22',-1.046,2.418,.299,.084,.11,'ivory');
  }
 }else if(T==='G211'){
  serviceBox(m,F,0,3.351,.601,.238,'普通','steel');
 }else if(T==='U227'||T==='A131'){
  const v=T==='A131';
  display(m,F,0,v?3.38:3.366,v?.976:.748,v?.242:.253,ja,en,'普通',.103,'snow',.37);
 }else if(T==='U223'){
  display(m,F,0,3.348,.753,.208,'普通','LOCAL','',.086,'jade');
  display(m,F,.852,3.267,.558,.198,ja,en,'',.084,'amber');
  m.patch('panel',F,-1.149,-.531,3.133,3.424,.07,.048,7,3);
 }else{
  const u=T==='G315'?.768:.912,z=T==='G315'?3.345:3.292;
  display(m,F,u,z,.556,.183,ja,en,'',.091,'snow');
  display(m,F,-u,z,.545,.183,'普通','LOCAL','',.091,T==='G315'?'snow':'jade');
 }
}
function localFace(m,s){
 const F=faceMap(s),W=s.half,T=s.id,back=s.back;
 const high=T==='G315',flat=T==='G211',west=T==='U227'||T==='U223';
 const east=s.design==='east',y205=T==='Y205',old=s.jnr,boso=T==='A131';
 const shell=old?'white':east?'frost':west?'tin':y205?'aluminium':flat?'frost':'porcelain';
 baseNose(m,s,F,shell,shell,s.tone);
 if(east){
  // Broad FRP cheeks at the waist taper into the narrow crown.
  // Keep the light cheeks visible all the way down to the metallic chin.
  const w=z=>1.135+.158*map(z,1.38,3.284)-.066*map(z,3.341,3.629)**2;
  const ns=z=>-w(z);
  m.patch('obsidian',F,ns,w,1.416,3.616,.026,[.033,.214],29,11);
  m.patch('glaze',F,z=>ns(z)+.062,z=>w(z)-.062,1.985,3.119,.044,[.036,.108],22,6);
  m.patch('seal',F,-1.067,1.067,1.854,2.027,.049,.029,20,2);
  if(m.mid){
   m.patch('seam',F,-1.119,1.119,2.069,2.098,.064,.006,24,1);
   for(const a of both)noseSeam(m,F,1.108*a,2.025,2.932,.051,'edge',.007);
  }
  for(const a of both){
   m.part='frp-cheek';
   m.surface('porcelain',(u,z)=>F(a*mix(w(z),W-.004,u),z,.024+.016*sin(pi*u)),[0,.1,.36,.61,.79,.897,.962,1],
    [1.396,1.446,1.887,2.116,2.748,3.253,3.451,3.528],a<0);
   if(m.mid)m.path('seal',[1.42,1.88,2.148,2.6,3.01,3.198,3.323].map(z=>F(a*w(z),z,.042)),.008,5);
   m.part='lamps';
   m.patch('shade',F,a*.968-.155,a*.968+.155,3.202,3.435,.051,.089,7,3);
   lens(m,F,a*.968,3.318,.067,.076,back?'marker':'beam');
   lens(m,F,a*1.073,3.314,.031,.079,back?'tail':'unlit');
  }
  for(const [b,t,tint] of s.scheme.filter(d=>d[1]<2))
   frontStripe(m,F,ns,w,b,t,tint,.063);
  flange(m,F,W-.009,1.113,1.402,'satin',.042,.029);
  flange(m,F,W-.031,.994,1.113,'aluminium',.037,.021);
  m.patch('seam',F,-1.331,1.331,1.168,1.187,.056,0,20,1);
  if(T==='Y233'&&m.near){
   m.part='side-lettering';
   lettering(m,F,'YOKOHAMA LINE',-.596,1.928,.773,.046,.059,'frost');
   for(let k=0;k<3;k++)frontStripe(m,F,-.174+.03*k,-.123+.03*k,1.929+.008*k,1.948+.008*k,'98bb52',.064,.005);
  }
 }else if(y205){
  m.patch('shade',F,-1.326,1.326,1.991,3.54,.023,[.008,.164],26,8);
  if(m.mid)for(const a of both){
   m.rod('satin',F(1.327*a,1.14,.021),F(1.327*a,3.329,.022),.012,6);
   m.patch('edge',F,a*.789-.362,a*.789+.362,1.083,1.145,.029,.011,9,2);
   m.patch('polish',F,a*.789-.355,a*.789+.355,1.115,1.14,.044,.006,9,1);
  }
  m.patch('windscreen',F,-1.251,-.451,2.245,3.419,.042,.066,7,4);
  m.patch('windscreen',F,-.372,1.257,2.245,3.419,.042,.071,13,4);
  noseSeam(m,F,-.415,2.203,3.443,.053,'seal',.025);
  for(const [b,t,tint] of s.scheme.filter(d=>d[1]<2))frontStripe(m,F,-1.303,1.303,b,t,tint,.048);
  flange(m,F,1.335,1.105,1.407,'bright',.039);
  m.patch('gunmetal',F,-.359,.359,.997,1.122,.046,.026,8,2);
  for(const a of both){
   m.part='lamps';
   lens(m,F,.991*a,1.627,.112,.088,back?'marker':'warm');
   lens(m,F,.991*a,1.297,.074,.073,back?'tail':'redglass');
  }
  if(m.mid){
   m.rod('polish',F(-.775,1.926,.046),F(.713,1.926,.046),.013,6);
   m.path('tar',[F(.818,1.126,.121),[9.954,.893,.641],[9.952,.911,.49],[9.942,.824,.416],[9.901,.736,.424],[9.842,.624,.711]],.027,6);
  }
 }else if(old||west)localOkayama(m,s,F);
 else if(boso)localBoso(m,s,F);
 else localTokai(m,s,F);
 localWipers(m,s,F);
 if(east){
  // The white outer deflectors taper sharply to a dark centre plate.
  plough(m,s,{mat:'gunmetal',b:.253,cut:.495,hole:.764,taper:.047,rad:.073,access:false,sweep:.018});
  m.part='pilot';
  for(const a of both){
   const guard=(u,z,d=0)=>{
    const q=abs(u)/1.421,h=map(z,.269,.841);
    return [9.816-.038*(1-h)-.078*q*q-cornerOffset(1.406,.132,u)+d,u*(1-.041*(1-h)**2),z+.021*(1-h)*q*q];
   };
   const row=z=>.294+.56*map(z,.372,.829);
   const outside=a>0?1.416:-1.416;
   m.patch('white',guard,a>0?row:outside,a>0?outside:z=>-row(z),.267,.843,.012,.021,14,4);
   m.surface('edge',(v,z)=>guard(a*row(z),z,v),[-.056,.012],[.267,.372,.829,.842],a<0);
   m.surface('satin',(u,v)=>guard(a*u,.275,v),samples(.309,1.389,11),[-.065,.011],a>0);
   m.patch('edge',guard,a>0?.97:-1.351,a>0?1.351:-.97,.832,.857,.002,.008,5,1);
   if(a>0)for(const z of [.612,.697])m.patch('well',guard,.992,1.262,z,z+.032,.021,.012,6,1);
  }
 }else if(y205)plough(m,s,{mat:'satin',b:.284,hole:.543,cut:.463,rad:.082,rake:.059,taper:.082,access:false});
 else if(high||T==='G313')return tokaiSkirt(m,s);
 else return pilot3(m,s);
 m.box('well',9.235,0,.721,.231,2.318,.656);
 m.box('under',9.448,0,.942,.534,2.588,.102);
 coupling(m,9.964,.843,false,back);
}
