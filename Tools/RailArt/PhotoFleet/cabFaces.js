// Face details of the Shizuoka and Okayama families, in metres. Each piece
// follows the same longitudinal sections as its shell. Windows are cut later
// by throughGlass so trim hidden by the glass cannot obstruct the driving eye.
function cabRim(m,F,w,b,t,r,sections,group='gangway-surround'){
 m.part=group;
 const outline=(scale,depth)=>profile(2*(w-scale),t-b-2*scale,Math.max(.004,r-scale),m.round+1)
  .map(([u,v])=>F(u,v+(t+b)*.5,depth));
 for(const [mat,a,d0,c,d1] of sections){
  m.loft(mat,[outline(a,d0),outline(c,d1)],false,false,true);
 }
}
// The folded bellows up close; further off, its outline and colours in four plain bands.
function hungBellows(m,F,o){
 if(m.near)return gangwayFrame(m,F,o);
 const {w,b,t,r,d,metal,cloth}=o,face=o.rubber?[1,1,1]:o.face;
 for(const [mat,tint,...rim] of [
  ['roof',cloth,-.030,.004,-.008,d-.060],[o.rubber?'rubber':'white',face,-.008,d-.060,.009,d+.010],
  [o.rubber?'rubber':'white',face,.009,d+.010,.064,d+.010],['white',metal,.064,d+.010,.080,d-.080]
 ]){const k=m.faces.length;cabRim(m,F,w,b,t,r,[[mat,...rim]]);tintFaces(m,k,tint,mat)}
}
function nearRectangularLight(m,F,u,z,w,h,d,material){
 const ring=(f,offset)=>profile(2*w*f,2*h*f,h*.24,5).map(([x,y])=>F(u+x,z+y,d+offset));
 const clear=clearLamp(material),on=clear&&material!=='marker';
 m.patch('seal',F,u-w*.59,u+w*.59,z-h*.59,z+h*.59,d,h*.24,4,2);
 m.loft('mirror',[[.545,.001],[.541,.013],[.525,.017],[.504,.015],[.478,.003]].map(([f,o])=>ring(f,o)),false,false,true);
 if(!clear){
  // Coloured cover with fine moulded ridges.
  const rows=clamp(Math.round(h/.012),5,12),bow=(x,o)=>d+o+.004*(1-4*x*x);
  for(let i=0;i<rows;i++){
   const lo=-.48+.96*i/rows,hi=lo+.96/rows;
   m.surface(material,(x,k)=>F(u+x*w,z+h*mix(lo,hi,k),bow(x,.005+.0018*k)),samples(-.48,.48,4),[0,1]);
  }
  return;
 }
 // One reflector bowl for each bulb; the count follows the proportions of the lamp.
 const cells=clamp(Math.round(w/h),1,4),cw=.95*w/cells,rx=cw*.47,rz=h*.45;
 m.patch(on?'halo':'mirror',F,u-.48*w,u+.48*w,z-.48*h,z+.48*h,d+.003,h*.20,4,2);
 for(let i=0;i<cells;i++){
  const c=u+(i-(cells-1)/2)*cw,oval=(k,o)=>samples(0,tau,20).slice(0,-1).map(a=>F(c+rx*k*cos(a),z+rz*k*sin(a),d+o));
  m.loft('mirror',[oval(1,.0035),oval(.95,.007),oval(.89,.0035)],false,false,true);
  m.loft(on&&material!=='led'?'beam':material,[oval(.64,.0035),oval(.58,.008),oval(.40,.012),oval(.18,.0135)],true,false,true);
 }
}
function rectangularLight(m,F,u,z,w,h,d,material){
 if(m.near)return nearRectangularLight(m,F,u,z,w,h,d,material);
 const plate=(mat,f,offset)=>m.patch(mat,F,u-w*f,u+w*f,z-h*f,z+h*f,d+offset,h*.18,4,2);
 plate('seal',.59,0);
 if(m.mid)plate('mirror',.524,.006);
 plate(material,.45,.013);
}
// The flexible hood on the 313 projects in front of the white centre door.
// Its outer folds are not painted onto either of the cab windows.
// Carry a belt at the same rail height through the tangent of the
// nose. The two surfaces share the last station instead of crossing at 90°.
function returnBelt(m,s,F,a,from,b,t,tint,depth=.009,stop=null){
 const W=s.half,part=m.part;
 const skin=(u,z)=>{
  if(u<=1){
   const f=u*pi*.5,p=F(a*mix(from,W,sin(f)),z);
   return [p[0]+depth*cos(f),p[1]+a*depth*sin(f),p[2]];
  }
  const p=F(a*W,z);
  return [mix(p[0],stop?Math.min(p[0],stop(z)):s.join,u-1),p[1]+a*depth,p[2]];
 };
 m.part='belt-return';
 const U=samples(0,1,m.L(13,8,5)).concat([1.25,1.74,2]);
 m.surface('white',skin,U,profileRows(s,b,t,false),a<0,true,tint);
 m.part=part;
}

function face313(m,s,F){
 const orange='f4683a',end=s.back;
 m.part='screen-frame';
 for(const a of both){
  wingGlass(m,F,a,.456,1.431,2.122,3.156,'seal',.083,.084);
  wrapPane(m,s,F,a,1.333,2.126,3.154,9.232,.063,.018);
  for(const [b,t,c] of s.scheme.filter(row=>row[0]<2)){
   if(t<1.665||b>1.869)continue;
   returnBelt(m,s,F,a,1.251,b,t,c,.026);
  }
  const u=.935*a;
  m.patch('panel',F,u-.453,u+.453,2.124,2.193,.057,.026,11,2);
  if(m.mid){
   m.patch('satin',F,u-.415,u+.41,2.094,2.115,.061,.006,10,1);
   m.rod('steel',F(a*.728,2.083,.039),F(a*1.202,2.083,.043),.011,6);
  }
 }
 frontStripe(m,F,-1.272,1.272,1.665,1.868,orange,.028);
 m.part='gangway';
 m.patch('well',F,-.483,.483,1.196,3.266,.04,.108,9,8);
 m.patch('porcelain',F,-.368,.368,1.309,3.175,.057,.039,8,6);
 m.patch('seal',F,-.356,.356,2.145,3.131,.071,.047,9,5);
 m.patch('windscreen',F,-.317,.317,2.185,3.075,.083,.038,8,5);
 frontStripe(m,F,-.366,.366,1.665,1.868,orange,.069);
 hungBellows(m,F,{w:.490,b:1.203,t:3.269,r:.147,d:.165,face:paintB3('c9c6bd'),metal:paintB3('a5a29b'),cloth:paintB3('8f867a'),lugs:false});
 m.part='bridge-plate';
 m.patch('edge',F,-.366,.366,1.276,1.484,.093,.037,9,3);
 m.patch('gunmetal',F,-.339,.339,1.301,1.469,.102,[.018,.086],9,2);
 m.patch('steel',F,-.321,.321,1.315,1.461,.107,[.014,.083],11,3);
 m.patch('rubber',F,-.349,.349,1.269,1.304,.104,.003,14,1);
 m.patch('steel',F,-.413,.413,1.213,1.254,.139,.01,9,1);
 if(m.mid){
  m.patch('cast',F,-.32,-.248,1.98,2.11,.086,.015,3,2);
  m.rod('polish',F(-.283,2.048,.096),F(-.158,2.048,.097),.012,6);
  for(const a of both){
   m.rod('satin',F(.269*a,1.307,.118),F(.269*a,1.413,.119),.019,6);
  }
 }
 // Two rectangular lamps over the passage. The outer dark apertures below
 // are the unlit tail lenses, not an additional pair of white headlights.
 m.part='lamps';
 m.patch('edge',F,-.312,.312,3.302,3.488,.03,.06,9,2);
 m.patch('seal',F,-.294,.294,3.312,3.477,.044,.047,9,2);
 for(const a of both){
  m.part='lamps';
  rectangularLight(m,F,.117*a,3.394,.173,.107,.054,end?'visor':'led');
  const u=a*.943;
  m.patch('edge',F,u-.240,u+.240,1.671,1.863,.047,.023,7,3);
  m.patch('seal',F,u-.234,u+.234,1.677,1.857,.057,.021,7,3);
  m.patch('glass',F,u-.221,u+.221,1.689,1.844,.064,.015,7,3);
  rectangularLight(m,F,a*.834,1.767,.190,.108,.071,end?'marker':'warm');
  if(end)rectangularLight(m,F,a*1.059,1.767,.153,.095,.071,'tail');
  else m.patch('shade',F,a*1.059-.092,a*1.059+.092,1.713,1.812,.066,.019,6,3);
  if(m.near && a===-1){
   m.part='cab-placard';
   m.patch('shade',F,-1.305,-1.135,2.228,2.317,.061,.012,5,2);
   lettering(m,F,s.id==='C313'?'Y104':'V13',-1.22,2.275,s.id==='C313'?.17:.134,.053,.065,'frost');
  }
  if(m.mid)m.patch('edge',F,u-.009,u+.009,1.699,1.833,.079,.002,1,1);
  // The white moulded buffers overhang the skirt and turn backward at
  // the outer corner. The narrow upper reveal catches light at low sun.
  m.part='cheek';
  const Q=(v,z,d)=>F(v,z,d+.022*map(z,1.033,1.316));
  const c=.997*a;
  m.patch('edge',Q,c-.329,c+.329,1.332,1.359,.027,.012,18,2);
  m.patch('porcelain',Q,c-.389,c+.389,1.009,1.345,.032,[.032,.077],19,4,false,
   ([,,z])=>{const q=.87+.13*map(z,1.03,1.276);return [q,q,q]});
  if(m.mid)m.surface('frost',(v,d)=>Q(c+v,1.021,d),samples(-.365,.365,12),[-.024,.033]);
  if(m.mid)m.patch('bright',Q,c-.299,c+.299,1.324,1.333,.036,.004,9,2);
 }
}
// Photograph of C101: the stripes end on one slanted line.
const face315Stripes=[[1.575,1.605,1.272],[1.642,1.690,1.312],[1.720,1.865,1.37]];
function face315(m,s,F){
 // Silver cab with a white mask set into it. The passage door stands inside
 // a deep metal hood; the panes stop short of the corner on either side.
 m.part='front-livery';
 m.patch('seam',F,-1.421,1.421,1.302,3.141,.006,[.262,.155],34,10);
 m.patch('porcelain',F,-1.413,1.413,1.310,3.133,.013,[.26,.15],34,10);
 for(const [b,t,w] of face315Stripes){
  const left=z=>-w+Math.min(.124,.35*(t-z));
  frontStripe(m,F,left,z=>-left(z),b,t,'f2791c',.022);
 }
 // The orange window block carries on behind the crew door and ends in a
 // swept edge on the cheek.
 for(const a of both){
  const W=s.half,ends=z=>9.20+.23*Math.sqrt(map(z,3.027,1.95));
  const strip=(l,r,b,t,mat,tint,d)=>m.surface(mat,(k,z)=>{const p=F(a*W,z);return [mix(l,r(z),k),p[1]+a*d,p[2]]},[0,.5,1],samples(b,t,m.L(8,5,3)),a>0,true,tint);
  strip(9.06,ends,1.941,3.027,'white',paintB3('f4683a'),.012);
  for(const z of [1.831,1.879])strip(9.06,()=>9.43,z,z+.021,'white',paintB3('f4683a'),.013);
 }
 m.part='screen-frame';
 m.patch('seal',F,-1.212,1.212,3.180,3.530,.024,[.150,.170],28,5);
 m.patch('obsidian',F,-1.200,1.200,3.190,3.520,.034,[.145,.160],28,5);
 m.patch('panel',F,-1.175,1.175,3.213,3.502,.042,[.125,.140],26,4);
 for(const a of both){
  wingGlass(m,F,a,.476,1.357,1.945,3.062,'seal',.115,.095);
  m.patch('panel',F,a*.917-.40,a*.917+.40,1.985,2.098,.057,[.08,.012],14,3);
  if(m.mid)m.patch('edge',F,a*.917-.36,a*.917+.36,2.100,2.108,.060,.002,10,1);
  m.part='lamps';
  const v=a*.930;
  m.patch('rubber2',F,v-.222,v+.222,1.540,1.776,.052,.117,9,4);
  m.patch('seal',F,v-.212,v+.212,1.550,1.766,.064,.107,9,4);
  m.patch('obsidian',F,v-.200,v+.200,1.562,1.754,.074,.095,9,4);
  rectangularLight(m,F,a*.835,1.658,.125,.072,.084,s.back?'tail':'unlit');
  lens(m,F,a*1.025,1.658,.058,.083,s.back?'marker':'led');
  if(m.mid){
   if(m.near&&a<0)lettering(m,F,'C101',-1.18,2.265,.19,.055,.065,'frost');
   // Moulded step and grab bar at the foot of the silver cheek.
   m.part='cheek';
   m.patch('tin',F,a*.98-.30,a*.98+.30,1.075,1.112,.030,.012,12,2);
   m.patch('gunmetal',F,a*.98-.30,a*.98+.30,1.060,1.074,.020,.004,12,1);
  }
 }
 m.part='gangway';
 m.patch('well',F,-.44,.44,1.150,3.175,.030,.07,9,8);
 m.patch('porcelain',F,-.392,.392,1.170,3.135,.050,.05,8,8);
 for(const [b,t] of face315Stripes)frontStripe(m,F,-.390,.390,b,t,'f2791c',.057);
 m.patch('seal',F,-.352,.352,1.995,3.085,.070,.052,9,5);
 m.patch('windscreen',F,-.315,.315,2.080,3.047,.082,.040,8,5);
 hungBellows(m,F,{w:.476,b:1.130,t:3.183,r:.105,d:.140,face:paintB3('c4c5c4'),metal:paintB3('a3a5a5'),cloth:paintB3('8d8880'),lugs:false});
 m.part='bridge-plate';
 m.patch('satin',F,-.359,.359,1.190,1.425,.076,.060,9,3);
 m.patch('tin',F,-.340,.340,1.208,1.410,.086,.050,9,3);
 if(m.mid){
  m.patch('steel',F,-.29,.29,1.350,1.370,.091,.008,7,1);
  for(const a of both){
   m.patch('gunmetal',F,a*.25-.045,a*.25+.045,1.185,1.228,.094,.01,3,1);
  }
  m.patch('steel',F,-.336,-.262,1.905,1.985,.086,.012,3,2);
  m.rod('polish',F(-.300,1.945,.098),F(-.190,1.945,.099),.011,6);
 }
}

// One-piece lower plough with a narrow bottom bridge. On the 315 the
// opening narrows below its middle and the lower corners are cut off. The coupler datum remains at +9.964.
function tokaiSkirt(m,s){
 const high=kinOf(s)==='G315',top=s.base+.023;
 const W=high?1.35:1.318,B=high?.232:.242,cut=high?.285:.329;
 const X=high?9.616:9.702;
 const front=(u,z,d=0)=>{
  const q=abs(u)/W,t=map(z,B,top);
  return [X-(high?.066:.099)*q*q-(high?.043:.093)*(1-t)**2-cornerOffset(W,.151,u)+d,
    u*(high?1-.19*(1-map(z,B,.53)):1-.103*(1-t)**1.8),z+(1-t)*(high?.037:.064)*q**5];
 };
 const throat=z=>high?.50+.12*map(z,.57,.70):.605+.027*map(z,.35,.723);
 const side=high?'tin':'satin';
 const tint=([,y,z])=>{
  const k=(high?.88:.80)+.068*map(z,B,top)-.18*map(z,top-.126,top)
   -.10*(1-map(z,B,B+.085))-.056*map(abs(y),W-.19,W);
  return [k*.93,k*.97,k];
 };
 m.part='pilot';
 m.box('well',X-.545,0,.707,.272,2*W-.294,.625);
 m.box('under',X-.257,0,top-.027,.462,2*W-.309,.088);
 const U=samples(-pi/2,pi/2,m.L(32,20,12)).map(v=>W*sin(v));
 const low=[B,B+.019,.5*(B+cut),cut];
 m.surface(side,(u,z)=>front(u,z,z===B?-.013:0),U,low,false,true,tint);
 m.surface('under',(u,d)=>front(u,B,d),U,[-.238,-.013]);
 m.surface('steel',(u,d)=>front(u,cut,d),U,[-.418,0],true);
 const rows=high?[cut,.53,.57,.70,.88,top]:[cut,.363,.469,.759,top];
 for(const a of both){
  m.surface(side,(v,z)=>front(a*mix(throat(z),W,v),z),samples(0,pi/2,m.L(15,9,6)).map(sin),rows,a<0,true,tint);
  m.surface('edge',(v,z)=>front(a*throat(z),z,v),[-.419,0],rows,a>0);
  m.surface(side,(v,z)=>{
   const p=front(a*W,z);return [p[0]-v,p[1],p[2]+v*(1-map(z,B,top))*.227];
  },[0,.542,.875],[B,high?.53:cut,top],a>0,true,tint);
  if(m.mid){
   const v=.847*a;
   m.patch('edge',front,v-.013,v+.013,top-.141,top-.109,.009,.005,2,1);
   if(high){
    for(const x of [.900,1.090]){
     m.patch('seal',front,a*x-.075,a*x+.075,.862,.928,.015,.030,5,2);
     m.patch('steel',front,a*x-.060,a*x+.060,.862,.870,.019,.003,4,1);
    }
   }
  }
 }
 coupling(m,9.964,.843,false,s.back);
 m.part='socket';
 if(!high||m.mid){
  m.panel('gunmetal',0,9.695,0,.534,.488,.315,.061,.411);
  for(const z of [.437,.634]){
   m.rod('satin',[9.887,-.185,z],[9.887,.185,z],.061,m.sides);
   if(m.mid)for(const a of both)m.box('steel',9.897,a*.193,z,.141,.063,.147);
  }
 }
}

// Early Hineno cars. One round sealed beam per side, with its red marker
// below on the step. The later integrated light clusters are a different face.
function face223(m,s,F){
 m.part='screen-frame';
 m.patch('panel',F,-1.394,1.394,1.908,3.577,.024,[.083,.255],30,11);
 for(const a of both){
  wingGlass(m,F,a,.399,1.366,1.968,3.448,'seal',.076,.162);
  m.patch('panel',F,.873*a-.453,.873*a+.453,1.912,2.045,.055,.033,11,2);
  m.patch('shade',F,.842*a-.432,.842*a+.432,3.104,3.422,.06,.041,11,2);
  // The faded blue stripe runs along the body only. Lamps, shelf and guards are
  // read from Commons Series223-102.jpg.
  wrapPane(m,s,F,a,1.245,1.972,3.437,z=>9.193+.083*(1-smooth(map(z,1.99,2.265))),.042,.016);
  m.part='lamps';
  const u=a*1.055,z=1.480,disc=(d0,d1,r,k)=>m.rod(k,F(u,z,d0),F(u,z,d1),r,m.L(32,18,9));
  disc(.006,.022,.147,'gunmetal');
  disc(.022,.028,.136,'rubber');
  lens(m,F,u-a*.030,z,.082,.036,s.back?'marker':'warm');
  if(m.near)m.rod('polish',F(a*.941-.134,1.938,.072),F(a*.941+.147,1.938,.072),.009,6);
  m.part='deflector';
  const p=F(a*1.39,1.90,0),y=a*1.415;
  m.panel('edge',1,p[0]+.09,y,1.92,.170,1.08,.040,.070,.015,m.L(3,2,1));
  m.panel('rubber',1,p[0]+.205,y,1.92,.080,1.06,.035,.060,.016,m.L(3,2,1));
  fallStay(m,F,a,p[0]);
 }
 // The tail lamps lie in the shelf, which opens over the coupler.
 m.part='step-ledges';
 flange(m,F,1.17,1.040,1.190,'satin',.062,.014);
 if(m.mid)m.patch('well',F,-.345,.345,1.036,1.110,.066,.012,8,2);
 m.part='lamps';
 for(const a of both){
  m.patch('edge',F,a*.900-.150,a*.900+.150,1.066,1.156,.064,.030,8,3);
  m.patch(s.back?'tail':'redglass',F,a*.900-.118,a*.900+.118,1.082,1.140,.069,.022,7,2);
 }
 m.part='gangway-surround';
 m.patch('seal',F,-.388,.388,1.200,3.148,.053,.020,9,8);
 m.patch('white',F,-.374,.374,1.900,3.134,.070,.018,9,7,false,paintB3('5b626b'));
 m.patch('seal',F,-.300,.300,1.975,3.060,.082,.030,9,6);
 m.patch('windscreen',F,-.269,.269,2.056,2.992,.091,.035,9,5);
 m.patch('tin',F,-.374,.374,1.212,1.905,.072,.01,8,4);
 m.rod('polish',F(-.238,1.841,.099),F(.238,1.841,.099),.012,7);
 if(m.mid){
  noseSeam(m,F,-.369,1.14,3.014,.084,'steel',.011);
  noseSeam(m,F,.369,1.14,3.014,.084,'steel',.011);
  m.patch('steel',F,-.326,-.249,1.776,1.878,.108,.015,3,2);
  m.rod('polish',F(-.292,1.831,.119),F(-.169,1.831,.119),.011,6);
 }
}
