// Uno Line. X is the distance from the physical car centre. No part of the
// flexible guards is allowed to pass the mating plane of the metal coupler.
// Profile and finish estimates from the views listed in docs/UnoCabProfiles.md.
function enamelPot(m,F,s,u,z,r,d,cap){
 const n=m.L(24,14,8);
 const loop=(depth,radius)=>samples(0,tau,n).map(t=>F(u+radius*cos(t),z+radius*sin(t),depth));
 const shades=[.44,.78,.99,.83,.61],shape=[[.002,r*1.19],[.027,r*1.12],[d-.019,r],[d,r*.93],[d+.009,r*.71]];
 m.grid('white',shape.map(([v,w])=>loop(v,w)),false,true,([,,h],i)=>faceTone(s,z).map(c=>c*shades[i]*(.84+.16*map(h,z-r,z))));
 if(cap){
  m.grid('white',[loop(d+.006,r*.78),loop(d+.014,r*.36),loop(d+.016,.0001)],false,true,faceTone(s,z));
 }else lens(m,F,u,z,r*.805,d+.015,cap===false?(s.back?'marker':'warm'):(s.back?'tail':'unlit'));
}
// The cable sockets are behind the thin white apron on the older cars.
// Only one end carries the hanging jumpers with the yellow covers.
function jnrJumpers(m,s,F,a,x){
 const driver=a>0,open=s.back;
 const sockets=driver?[.677,.862,1.047]:[.614,.764,.918,1.072];
 m.part='jumper-bay';
 m.patch('well',F,driver?.463:-1.149,driver?1.149:-.463,.595,1.023,.004,.023,12,2);
 if(!m.mid)return;
 for(const y of sockets){
  const v=a*y,h=driver?.807:.791;
  m.panel('cast',0,x+.026,v,h,.137,.208,.019,.118);
  m.rod('steel',[x+.074,v,h+.006],[x+.136,v,h+.006],.056,m.sides);
  m.rod('gunmetal',[x+.136,v,h+.006],[x+.161,v,h+.006],.052,m.sides);
  if(m.near){
   m.rod('cast',[x+.163,v,h+.006],[x+.17,v,h+.006],.039,8);
   for(const d of [-1,1])m.rod('steel',[x+.13,v+d*.051,h-.069],[x+.149,v+d*.051,h-.069],.01,6);
  }
 }
 if(!open || !driver)return;
 m.part='jumper-hoses';
 for(const y of [.756,.94,1.123]){
  const face=faceMap(s),p=face(y,1.075,.052);
  const x0=p[0],u=p[1];
  m.patch('white',face,y-.075,y+.075,1.023,1.132,.028,.019,4,2,false,s.tone);
  m.rod('ochre',[x0-.045,u,p[2]],[x0+.096,u,p[2]],.063,10);
  m.rod('gold',[x0+.025,u,p[2]],[x0+.115,u,p[2]],.056,10);
  m.rod('gunmetal',[x0+.099,u,p[2]],[x0+.116,u,p[2]],.037,8);
  const extra=.045*Math.cos(y*24);
  const run=[[x0+.064,u,1.054],[x0+.099,u-.005,.951],[x0+.108,u-.011,.783],
    [x0+.125,u-.03,.568],[x0+.078,u-.064,.388+extra],[x0+.015,u-.12,.336+extra],
    [x0-.048,u-.132,.42],[x0-.076,u-.12,.578],[x0-.083,u-.049,.681]];
  m.path('tar',run,.023,7);
  m.rod('cast',run[0],run[1],.036,8);
  m.rod('bogie',run[7],run[8],.03,7);
 }
}
// The bib: the upper colour runs down beside the gangway below the lamps.
const bib=u=>1.85-.53*Math.pow(map(1.03-abs(u),0,.56),1.45);
function okayamaSteel(m,s,F){
 const split=s.splitSash;
 if(s.kintaro){
  m.part='front-livery';
  for(const a of both)m.ribbon('white',F,samples(a*.44,a*1.06,m.L(18,10,6)),u=>[u,bib(u)],u=>[u,1.862],.0035,a<0,([x,u,z])=>s.doorTint);
 }
 for(const a of both){
  // The rounded front windows turn the corner before the crew entrance.
  const low=split?2.344:2.369,top=split?3.035:3.009;
  wingGlass(m,F,a,.481,1.443,low,top,'rubber',.061,.078);
  wrapPane(m,s,F,a,1.273,low+.002,top,split?9.336:9.367,.042,.012);
  if(s.kintaro&&m.mid){
   // Air slits in the lower corners of the JR East cars.
   m.part='step-ledges';
   for(let i=0;i<5;i++)m.patch('white',F,a*1.085-.21,a*1.085+.21,1.060+.030*i,1.076+.030*i,.012,.004,6,1,false,faceTone(s,1.2).map(v=>v*.42));
  }
  m.part='lamps';
  const x=(split?1.012:.994)*a;
  enamelPot(m,F,s,x,2.021,.125,.12,false);
  enamelPot(m,F,s,x,1.508,.086,.095,null);
  m.part='typhon';
  if(s.lowTyphon){
   enamelPot(m,F,{...s,faceRows:null,tone:s.doorTint},.655*a,1.405,.088,.075,true);
   if(m.mid)for(let i=-3;i<=3;i++){const h=sqrt(.0050-(i*.019)**2);m.patch('liner',F,.655*a+i*.019-.004,.655*a+i*.019+.004,1.405-h,1.405+h,.094,.002,1,3)}
  }else enamelPot(m,F,s,.643*a,2.02,.105,.092,true);
  if(split && m.mid && !s.lowTyphon){
   for(let i=-2;i<=2;i++){
    const w=.066-.007*abs(i);
    m.patch('liner',F,.643*a-w,.643*a+w,2.014+i*.024,2.025+i*.024,.112,.004,3,1);
   }
  }
  m.part='step-ledges';
  for(const [z,c,w,depth] of [[1.24,.941,.641,.117],[1.596,.566,.148,.052],[2.243,.932,.664,.057]]){
   const l=a*c-w*.5,h=a*c+w*.5;
   m.patch('white',F,l,h,z-.061,z+.006,.005,.016,7,2,false,([,,y])=>faceTone(s,z).map(v=>v*(1-.51*map(y,z-.061,z))));
   for(const b of [-.014,.009])
    m.surface('white',(u,d)=>F(u,z+b,d),samples(l,h,7),[.002,depth],b>0,true,faceTone(s,z));
   m.patch('white',F,l,h,z-.014,z+.01,depth,.008,8,1,false,faceTone(s,z));
   if(m.mid && z>1.3)for(const u of [l+.015,h-.015])
    m.rod('gold',F(u,z,depth),F(u,z+.031,.002),.009,5);
  }
  if(m.mid){
   m.rod('polish',F(a*.514,3.161,.044),F(a*.196,3.161,.106),.015,6);
   m.rod('gold',F(a*.567,3.255,.008),F(a*.567,3.332,.042),.012,6);
  }
 }
 localMoulding(m,F,s);
 // The blank curtains in the form-specific reference views are recessed
 // into a projecting enamel housing. Fleet plates sit behind the wipers.
 m.part='roof-equipment';
 const roof=(v,u,h)=>[v,u,s.roof-crown(u/s.half)+h];
 for(const [x,y,h] of [[8.864,.64,.21],[8.512,-.594,.199]]){
  const light=y>0?'ochre':'gunmetal';
  m.rod('gunmetal',roof(x,y,-.022),roof(x,y,.043),.087,9);
  m.rod(light,roof(x,y,.022),roof(x,y,h),.045,9);
  m.rod(light,roof(x,y,h),roof(x,y,h+.032),.063,9,.044);
 }
 m.part='destination';
 paneReturn(m,F,-.384,.384,3.176,3.52,.065,[
  ['',-.025,.002,.051],['ochre',-.011,.075],['gold',.004,.091],['rubber',.028,.094],['seal',.046,.074]]);
 m.patch('liner',F,-.369,.369,3.194,3.511,.061,.046,8,3);
 m.patch(split?'edge':'white',F,-.336,.336,3.215,3.477,.068,.033,8,3,false,split?[.26,.28,.29]:s.tone.map(c=>c*.681));
 if(s.plain){
  m.patch('ivory',F,-.31,.31,3.235,3.457,.074,.02,8,3);
  if(s.blind)m.patch('white',F,-.30,.30,3.245,3.447,.077,.016,8,3,false,paintB3(s.blind[0]));
  else if(m.mid)lettering(m,F,'普通',0,3.346,.36,.155,.08,'panel');
 }
 m.part='cab-placard';
 m.patch('panel',F,-1.205,-.871,2.419,2.521,.065,.01,6,2);
 if(m.mid&&s.number!=='')lettering(m,F,s.number||(split?'D-22':'B-11'),-1.036,2.465,.243,.074,.078,'frost');
 if(!split&&s.back){
  m.part='bridge-plate';
  const k=z=>.303-.079*map(z,1.239,1.419);
  m.patch('gold',F,z=>-k(z),k,1.17,1.419,.114,.016,9,4);
  m.patch('white',F,z=>-k(z)+.013,z=>k(z)-.013,1.176,1.405,.119,.015,9,3,false,s.tone);
  if(m.mid)for(const a of both){
   m.rod('steel',F(.168*a,1.166,.131),F(.247*a,1.166,.131),.015,6);
   m.rod('gold',F(.21*a,1.166,.131),F(.21*a,1.257,.119),.011,5);
  }
 }
}

// Plain mixed-case lettering on the training model, drawn as fine strokes.
function uraraType(m,F,u,z,w,h,d,mat){
 const shape=(x,y)=>F(u+w*((x+.21*(y-.5))/5.52-.5),z+h*(y-.5),d);
 const line=(x0,y0,x1,y1,weight)=>{
  const dx=x1-x0,dy=y1-y0,t=.5*weight/Math.max(.001,Math.hypot(dx,dy));
  const a=shape(x0-dy*t,y0+dx*t),b=shape(x1-dy*t,y1+dx*t);
  const c=shape(x1+dy*t,y1-dx*t),e=shape(x0+dy*t,y0-dx*t);
  m.quad(mat,e,c,b,a);
 };
 const path=(offset,pairs,r=.144)=>{
  for(let i=2;i<pairs.length;i+=2)
   line(offset+pairs[i-2],pairs[i-1],offset+pairs[i],pairs[i+1],r);
 };
 path(.148,[0,.97,0,.29,.05,.148,.207,.063,.55,.063,.725,.185,.766,.336,.766,.97],.18);
 for(const offset of [1.379,3.472]){
  path(offset,[0,.005,0,.686],.177);
  path(offset,[0,.297,.114,.526,.33,.638,.578,.638]);
  const loop=[0,.141,.313,.451,.58,.721,.873,1].map(t=>t*tau);
  path(offset+.833,loop.flatMap(a=>[.351+.345*cos(a),.35+.29*sin(a)]),.143);
  path(offset+.833,[.694,0,.694,.684],.18);
 }
}
function uraraWing(m,s,a){
 // Pink fixed spine, with a radiused rubber edge ahead of the windshield.
 const width=s.half+.005;
 const levels=[1.31,1.326,1.35,1.423,1.562,1.888,2.174,2.356,2.422,2.441,2.449];
 const side=(d,z,h=0)=>{
  const T=map(z,1.31,2.449);
  const toe=.049*(1-T)**4+.042*T**7;
  const inset=.008*(2*T-1)**2+.023*(2*T-1)**18;
  return [mix(9.532+toe,9.953-toe,d),a*(width+.009*sin(pi*d)+h-inset),z];
 };
 m.part='deflector';
 const c=paintB3('f06c73');
 for(const [l,r,mat] of [[0,.561,'white'],[.561,1,'rubber']]){
  const rows=samples(l,r,m.L(9,6,3));
  const tint=mat==='white'?([,,z])=>c.map(k=>k*(1-.24*Math.pow((z-1.88)/.572,14))):null;
  m.surface(mat,(u,z)=>side(u,z),rows,levels,a>0,true,tint);
  m.surface('tar',(u,z)=>side(u,z,-.063),rows,levels,a<0);
  for(const z of [1.31,2.449])
   m.surface(mat,(u,h)=>side(u,z,h),rows,[-.062,.001],(a<0)!==(z===1.31),true,tint);
 }
 for(const v of [0,1]){
  m.surface(v?'rubber':'rubber2',(h,z)=>side(v,z,h),[-.063,-.052,-.008,0],levels,(a<0)!==(v===0));
 }
 if(!m.mid)return;
 for(const z of [1.53,1.91,2.24])
  m.panel('tar',0,9.549,a*(width-.096),z,.13,.135,.017,.176);
 // Recessed fastening flange, a separate rubber seam and the vertical name.
 m.path('seal',levels.map(z=>side(.563,z,.002)),.007,5);
 m.path('rubber2',levels.map(z=>side(.958,z,.001)),.006,5);
 const script=(u,v,d)=>side(.297+a*v*2.38,1.792+u,d+.013);
 uraraType(m,script,0,0,.431,.078,.004,'frost');
}
function uraraFront(m,s,F){
 const back=s.back;
 m.part='upper-mask';
 m.patch('obsidian',F,-1.448,1.448,2.078,3.569,.024,[.136,.122],32,12);
 for(const a of both){
  wingGlass(m,F,a,.454,1.443,2.105,3.5,'shade',.074,.091);
  wrapPane(m,s,F,a,1.288,2.182,3.473,z=>9.255+.167*(1-smooth(map(z,2.189,2.767))),.06,.018);
  uraraWing(m,s,a);
  m.part='lamps';
  const G=(u,z,d)=>F(u,z+.236*(abs(u)-.866),d);
  const centre=a*.886,shape=v=>centre+a*v*.311;
  // The outboard tip is higher. Sink a stepped lens behind the perimeter.
  for(const [mat,d,inset] of [['edge',.018,.008],['rubber',.039,0],['shade',.047,-.019]]){
   const low=v=>1.422-.023*cos(v*pi*.5)-.011*sin(v*pi*.7);
   const top=v=>1.614+.027*sin(v*2);
   m.ribbon(mat,G,samples(-1,1,20),
    v=>[shape(v),mix(low(v)-inset,1.502,abs(v)**9)],
    v=>[shape(v),mix(top(v)+inset,1.502,abs(v)**9)],d,a<0);
  }
  // Amber inner lamp and the red cover of the tail lamp, Commons JRW_Series227-500_L01.jpg.
  if(m.mid)m.ribbon('redglass',G,samples(.06,.90,m.L(10,6,4)),v=>[shape(v),1.446-.020*cos(v*pi*.5)+.060*v**6],v=>[shape(v),1.590+.020*sin(v*2)-.085*v**6],.050,a<0,[.55,.55,.55]);
  fogLamp(m,G,a*.706,1.495,.082,.082,.064,back,'f08a2c');
  lens(m,G,a*.821,1.524,.054,.068,back?'marker':'beam');
  lens(m,G,a*1.025,1.53,.038,.065,back?'tail':'unlit');
  if(m.mid)for(const h of [-1,1]){
   const x=a*.69+h*.066;
   m.rod('steel',F(x,1.879,.058),F(x,1.879,.081),.008,5);
  }
  m.rod('tin',F(a*.69-.066,1.879,.082),F(a*.69+.066,1.879,.082),.009,5);
 }
 localMoulding(m,F,s);
 // One continuous peach arc, split at the working gangway and its jambs.
 m.part='front-livery';
 const low=u=>1.664+.438*abs(u/1.323)**1.76;
 for(const [l,r,d] of [[-1.323,-.441,.056],[-.431,-.349,.11],[-.338,.338,.122],[.349,.431,.11],[.441,1.323,.056]]){
  m.ribbon('white',F,samples(l,r,m.L(18,10,6)),u=>[u,low(u)],u=>[u,2.113],d,false,paintB3('ec5f6b'));
 }
 m.part='gangway-surround';
 m.patch('seal',F,-.275,.275,1.885,3.038,.128,.086,9,7);
 m.patch('windscreen',F,-.255,.255,1.903,3.025,.131,.067,9,7);
 for(const a of both){
  noseSeam(m,F,.348*a,1.108,3.121,.133,'seal',.008);
  for(const z of [1.277,2.091,3.014])keyhole(m,F,.393*a,z,.151);
 }
 if(m.mid){
  m.part='front-name';
  uraraType(m,F,0,1.766,.373,.069,.142,'frost');
  m.part='cab-placard';
  m.patch('shade',F,-.964,-.81,2.21,2.309,.074,.017,4,2);
  lettering(m,F,'L12',-.888,2.259,.134,.061,.08,'frost');
  m.rod('tin',F(-.329,1.833,.137),F(-.211,1.833,.139),.012,6);
 }
 flange(m,F,s.half-.082,.994,1.123,'satin',.031,.014);
}

// The pink field sits between the crew and leading passenger doors. The
// narrow horizontal stripes continue over the moving leaves at waist level.
function uraraPanel(m,s,a,F,l,r){
 const reverse=a>0,h=s.roof-crown(1);
 const cx=(l+r)*.5,span=r-l;
 m.part='crew-livery';
 const skin=(x,y,b,t,col,d=.017)=>m.patch('white',F,x,y,b,t,d,0,1,3,reverse,paintB3(col));
 const levels=[s.base+.046,1.22,1.61,1.885,1.974,2.281,2.821,3.019,h];
 m.surface('white',(x,z)=>F(x,z,.016),[l,r],levels,reverse,true,([,,z])=>{
  const t=map(z,1.01,3.311);
  return paintB3('e76672').map((c,i)=>mix(c,paintB3('f09899')[i],t));
 });
 const blocks=[[2.326,2.629,'24242e'],[2.629,2.681,'67352a'],[2.681,2.749,'cb7441'],
  [2.749,2.817,'f8ac44'],[2.817,2.872,'f8cf68'],[2.872,2.922,'fff6ea']];
 for(const [b,t,c] of blocks)skin(l,r,b,t,c,.022);
 if(m.mid){
  skin(l,r,1.817,1.83,'efada5',.019);
  skin(l,r,1.859,1.869,'a25659',.019);
  m.path('liner',[1.034,1.885,h].map(z=>F(r,z,.02)),.008,5);
  m.part='crew-livery';
  const mini=(u,z,d)=>F(cx-a*u,z,d);
  lettering(m,mini,'WEST',.056,3.074,.188,.042,.03,'frost');
  lettering(m,mini,'JAPAN',.056,3.019,.2,.038,.03,'frost');
  for(const [r,col] of [[.106,'f8be4f'],[.074,'d0637b'],[.037,'67c4ba']]){
   const arc=(t,w)=>mini(-.155+cos(t)*w,2.479+sin(t)*w,.031);
   for(let i=0;i<4;i++){
    const start=i*pi*.5+.123;
    m.surface('white',(t,w)=>arc(t,w),samples(start,start+1.331,8),[r-.013,r],true,true,paintB3(col));
   }
  }
  lettering(m,mini,'CITY',.088,2.514,.13,.034,.031,'frost');
  lettering(m,mini,'NETWORK',.125,2.47,.203,.027,.031,'frost');
  lettering(m,mini,'OKAYAMA',.125,2.431,.21,.026,.031,'frost');
  lettering(m,mini,'227',-.145,1.296,.135,.042,.036,'rubber');
  m.patch('panel',mini,-.031,.131,1.072,1.145,.033,.005,2,2);
  lettering(m,mini,'PS',.049,1.11,.122,.051,.037,'satin');
  for(const side of both){
   const x=s.crew+.319*side;
   m.surface('edge',(k,z)=>F(x+side*.047*k,z,.019+.012*k),[0,1],[1.256,2.391],reverse!==(side<0));
  }
 }
 // Continue over the rounded eaves, without a visible bare steel gap.
 const arc=samples(.926,1,9);
 m.surface('white',(x,u)=>[x,a*(s.half*u+.011),s.roof-crown(u)+.009],[l,r],arc,a<0,true,paintB3('e37f83'));
}
function pilotReturn(m,s,F,a,w,base,top){
 const peach=kinOf(s)==='U227';
 const corner=z=>F(a*w,z);
 const A=z=>peach?8.395+.218*(1-map(z,base,.779)):8.712+.237*(1-map(z,base,top));
 const station=(u,z,d=0)=>{
  const [x,y,h]=corner(z);
  return [mix(x,A(z),u),y+a*d,h];
 };
 const height=[base,...[.412,.596,.715,.934].filter(t=>t>base&&t<top),top];
 m.part='skirt-return';
 // Local X on this wall runs toward the rear, so its winding differs
 // from the side sheets of the passenger compartment.
 const panel=(lo,hi,b,t,mat=s.skirtTint?'white':'satin',d=0)=>{
  const Z=[b,...height.filter(z=>z>b&&z<t),t];
  m.surface(mat,(u,z)=>station(u,z,d),[lo,hi],Z,a<0,true,([,,z])=>{const k=.64+.34*map(z,base,top);return s.skirtTint?s.skirtTint.map(c=>c*k):k});
 };
 if(peach){
  panel(0,.588,base,top);panel(.588,1,base,.45);
  panel(.588,1,.94,top);panel(.924,1,.45,.94);
  panel(.588,.924,.45,.94,'well',-.093);
  panel(.588,.924,.685,.719,'steel',-.009);
  if(m.mid){
   for(const k of [.588,.924])
    m.surface('steel',(d,z)=>station(k,z,d),[-.098,0],[.45,.69,.94],(k>.7)!==(a<0));
   panel(.272,.537,.439,.641,'edge',.007);
   panel(.284,.524,.453,.626,'tin',.013);
   for(const k of [.29,.508])m.rod('gunmetal',station(k,.543,.01),station(k,.543,.021),.013,6);
  }
 }else panel(0,1,base,top);
 m.surface('cast',(v,z)=>station(1,z,v),[-.11,0],height,a<0);
 m.surface('gunmetal',(u,d)=>station(u,base,d),[0,.7,1],[-.105,0],a<0);
}

// Working drawhead for the Uno exercise. Both vehicles use the same face,
// reversed through 180 degrees. Only the tongue projects past the contact
// plane. Its opposite is a genuine recess, not a dark rectangle on the face.
function unoSocket(m){
 const x=9.964,z=.843;
 const n=m.L(5,3,1);
 const ring=(d,c,w,h,r)=>{
  const a=profile(w,h,r,n).map(([u,v])=>[x+d,c+u,z+v]);
  return a.concat([a[0]]);
 };
 const rear=ring(-.228,0,.357,.238,.049);
 const shoulder=ring(-.088,0,.411,.298,.055);
 const outer=ring(-.008,0,.393,.287,.049);
 const edge=ring(0,0,.376,.274,.043);
 const recess=ring(0,.083,.155,.161,.031);
 const hole=ring(-.022,.083,.138,.142,.021);
 const bottom=ring(-.138,.083,.137,.141,.021);
 m.part='coupler';
 m.box('well',x-.558,0,z,.494,.736,.373);
 m.panel('bogie',0,x-.38,0,z,.613,.304,.047,.253,.018);
 m.rod('cast',[x-.52,0,z],[x-.159,0,z],.153,m.L(15,9,5));
 m.grid('cast',[rear,shoulder,outer],false,true);
 m.grid('steel',[outer,edge]);
 m.part='mating-face';
 m.grid('gunmetal',[edge,recess]);
 m.part='receiver';
 m.grid('steel',[recess,hole]);
 m.grid('well',[hole,bottom]);
 m.box('well',x-.143,.083,z,.009,.161,.174);
 m.part='tongue';
 const root=ring(-.003,-.083,.128,.132,.021);
 const rim=ring(.012,-.083,.126,.13,.021);
 const tip=ring(.034,-.083,.094,.096,.018);
 m.grid('steel',[root,rim,tip],false,true);
 m.grid('cast',[tip,ring(.034,-.083,.055,.049,.017)]);
 m.rod('tar',[x+.016,-.083,z],[x+.033,-.083,z],.032,m.L(13,8,5));
 if(!m.mid)return;
 m.part='drawbar';
 for(const a of both){
  m.box('gunmetal',x-.276,a*.223,z,.104,.061,.339);
  m.box('steel',x-.131,.171*a,z+.101,.125,.047,.041);
  m.rod('cast',[x-.434,a*.291,z-.048],[x-.274,a*.291,z-.048],.049,7);
  m.rod('edge',[x-.054,a*.194,z-.015],[x-.054,a*.213,z-.015],.035,9);
  m.rod('steel',[x-.054,a*.214,z-.015],[x-.054,a*.224,z-.015],.021,6);
  m.path('tar',[[x-.269,a*.345,z+.052],[x-.196,a*.365,z-.109],[x-.305,a*.411,z-.258],[x-.554,a*.466,z-.206],[x-.636,a*.506,z-.054]],.021,7);
 }
}
