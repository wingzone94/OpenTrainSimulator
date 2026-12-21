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
function rectangularLight(m,F,u,z,w,h,d,material){
 const plate=(mat,f,offset)=>m.patch(mat,F,u-w*f,u+w*f,z-h*f,z+h*f,d+offset,h*.18,4,2);
 plate('seal',.59,0);
 if(m.mid)plate('mirror',.524,.006);
 plate(material,.45,.013);
 if(m.near && (material==='warm'||material==='led')){
  plate('beam',.332,.015);
  m.patch('halo',F,u-w*.392,u+w*.392,z-h*.41,z-h*.374,d+.018,.001,2,1);
 }
}
// The flexible hood on the 313 projects in front of the white centre door.
// Its outer folds are not painted onto either of the cab windows.
// Carry a belt at the same rail height through the tangent of the
// nose. The two surfaces share the last station instead of crossing at 90°.
function returnBelt(m,s,F,a,from,b,t,tint,depth=.009){
 const W=s.half,part=m.part;
 const skin=(u,z)=>{
  if(u<=1){
   const f=u*pi*.5,p=F(a*mix(from,W,sin(f)),z);
   return [p[0]+depth*cos(f),p[1]+a*depth*sin(f),p[2]];
  }
  const p=F(a*W,z);
  return [mix(p[0],s.join,u-1),p[1]+a*depth,p[2]];
 };
 m.part='belt-return';
 const U=samples(0,1,m.L(13,8,5)).concat([1.25,1.74,2]);
 m.surface('white',skin,U,b<1.885&&t>1.885?[b,1.885,t]:[b,t],a<0,true,tint);
 m.part=part;
}

function face313(m,s,F){
 const orange='ff6e0e',end=s.back;
 m.part='screen-frame';
 for(const a of both){
  wingGlass(m,F,a,.456,1.431,2.122,3.156,'seal',.083,.084);
  wrapPane(m,s,F,a,1.333,2.126,3.154,9.232,.063,.051);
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
 cabRim(m,F,.49,1.203,3.269,.147,[
  ['rubber',0,.025,0,.081],['edge',0,.081,.016,.094],['polish',.016,.094,.029,.104],
  ['rubber',.029,.104,.044,.092],['seal',.044,.092,.064,.136],
  ['satin',.064,.136,.08,.14],['polish',.08,.14,.091,.139],
  ['rubber2',.091,.139,.112,.098],['seal',.112,.098,.132,.061]
 ]);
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
   for(const z of [1.429,1.815,2.048,2.704,3.078])washer(m,F,a*.411,z,.146,.014,'gunmetal');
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
  m.patch('satin',F,u-.244,u+.244,1.664,1.868,.047,.027,7,3);
  m.patch('seal',F,u-.234,u+.234,1.677,1.857,.057,.021,7,3);
  m.patch('glass',F,u-.221,u+.221,1.689,1.844,.064,.015,7,3);
  lens(m,F,a*.804,1.769,.066,.073,end?'marker':'warm');
  if(end)rectangularLight(m,F,a*1.059,1.767,.153,.095,.071,'tail');
  else m.patch('shade',F,a*1.059-.092,a*1.059+.092,1.713,1.812,.066,.019,6,3);
  if(m.near && a===-1){
   m.part='cab-placard';
   m.patch('shade',F,-1.305,-1.135,2.228,2.317,.061,.012,5,2);
   lettering(m,F,'V13',-1.22,2.275,.134,.053,.065,'frost');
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
const face315Stripes=[[1.543,1.565,1.162],[1.608,1.633,1.237],[1.701,1.865,1.37]];
function face315(m,s,F){
 m.part='screen-frame';
 // The upper destination display and the three panes have separate seals.
 // Continuous dark backing, including between the panes, with no bright
 // vertical handrails across the glass.
 m.patch('obsidian',F,-1.361,1.361,3.191,3.529,.034,[.053,.171],28,5);
 m.patch('panel',F,-1.328,1.328,3.215,3.509,.042,[.039,.145],26,4);
 m.patch('seal',F,-1.421,1.421,1.987,3.086,.021,[.183,.151],34,10);
 m.patch('windscreen',F,-1.377,1.377,2.015,3.057,.043,[.149,.109],32,8);
 m.patch('shade',F,-1.291,1.291,2.029,2.105,.052,.033,19,2);
 m.patch('porcelain',F,-.359,.359,1.086,1.983,.039,.014,8,4);
 for(const [b,t,w] of face315Stripes){
  const left=z=>-w+Math.min(.124,.841*(t-z));
  frontStripe(m,F,left,z=>-left(z),b,t,'fa7018',.052);
 }
 m.part='gangway-surround';
 for(const a of both){
  m.part='gangway-surround';
  wrapPane(m,s,F,a,1.314,2.075,3.053,9.257,.096,.044);
  m.part='gangway-surround';
  const x=.367*a;
  m.patch('steel',F,x-.012,x+.012,1.062,1.993,.066,.005,2,3);
  m.patch('seal',F,x-.056,x+.056,1.986,3.078,.069,.011,4,6);
  m.patch('rubber2',F,x-.024,x+.024,1.996,3.071,.079,.008,2,6);
  m.patch('edge',F,x-.009,x+.009,1.995,3.072,.085,.004,2,5);
  if(m.mid)for(const z of [1.201,1.408,1.925])washer(m,F,a*.339,z,.069,.011,'satin');
  m.part='lamps';
  const v=a*1.031;
  m.patch('rubber2',F,v-.255,v+.255,1.509,1.772,.068,.126,9,4);
  m.patch('seal',F,v-.239,v+.239,1.519,1.761,.079,.117,9,4);
  m.patch('obsidian',F,v-.218,v+.218,1.536,1.744,.089,.098,9,4);
  rectangularLight(m,F,a*.931,1.637,.131,.076,.099,s.back?'tail':'unlit');
  lens(m,F,a*1.136,1.644,.058,.098,s.back?'marker':'led');
 }
 m.part='bridge-plate';
 m.patch('satin',F,-.359,.359,1.065,1.278,.055,.041,9,3);
 m.patch('frost',F,-.348,.348,1.085,1.263,.063,.032,9,3);
 if(m.mid){
  m.patch('white',F,-.279,.279,1.219,1.247,.067,.008,7,1);
  for(const a of both)m.patch('bright',F,a*.228-.045,a*.228+.045,1.057,1.092,.075,.01,3,1);
 }
}

// One-piece lower plough with a narrow bottom bridge on the 313 and a
// shallower square socket on the 315. The coupler datum remains at +9.964.
function tokaiSkirt(m,s){
 const high=s.id==='G315',top=s.base+.023;
 const W=high?1.35:1.318,B=high?.254:.242,cut=high?.594:.329;
 const X=high?9.616:9.702;
 const front=(u,z,d=0)=>{
  const q=abs(u)/W,t=map(z,B,top);
  return [X-(high?.066:.099)*q*q-(high?.043:.093)*(1-t)**2-cornerOffset(W,.151,u)+d,
    u*(1-(high?.052:.103)*(1-t)**1.8),z+(1-t)*(high?.037:.064)*q**5];
 };
 const throat=z=>high?.539-.118*map(z,.631,.907):.605+.027*map(z,.35,.723);
 const side=high?'tin':'steel';
 const tint=([,y,z])=>{
  const k=(high?.88:.59)+.068*map(z,B,top)-.18*map(z,top-.126,top)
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
 const rows=high?[cut,.63,.645,.894,.913,top]:[cut,.363,.469,.759,top];
 for(const a of both){
  m.surface(side,(v,z)=>front(a*mix(throat(z),W,v),z),samples(0,pi/2,m.L(15,9,6)).map(sin),rows,a<0,true,tint);
  m.surface('edge',(v,z)=>front(a*throat(z),z,v),[-.419,0],rows,a>0);
  m.surface(side,(v,z)=>{
   const p=front(a*W,z);return [p[0]-v,p[1],p[2]+v*(1-map(z,B,top))*.227];
  },[0,.542,.875],[B,cut,top],a>0,true,tint);
  if(m.mid){
   const v=.847*a;
   m.patch('edge',front,v-.013,v+.013,top-.141,top-.109,.009,.005,2,1);
   if(high){
    for(const x of [.941,1.087]){
     m.patch('seal',front,a*x-.043,a*x+.043,.842,.889,.015,.021,5,2);
     m.patch('steel',front,a*x-.037,a*x+.037,.842,.852,.019,.005,4,1);
    }
   }
  }
 }
 coupling(m,9.964,.843,false,s.back);
 m.part='socket';
 if(!high){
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
  // Original Hineno cars have the faded blue stripe only along the body.
  // The front is continuous silver below the glass, with a narrow sill.
  wrapPane(m,s,F,a,1.245,1.972,3.437,z=>9.193+.083*(1-smooth(map(z,1.99,2.265))),.042,.034);
  m.surface('satin',(u,z)=>F(a*u,z,.028),[.36,.94,1.218,1.381],[1.061,1.087],a<0);
  m.part='lamps';
  const u=a*.941;
  const discs=(d0,d1,r,k)=>m.rod(k,F(u,1.434,d0),F(u,1.434,d1),r,m.L(32,18,9));
  discs(.021,.052,.184,'edge');
  discs(.052,.066,.167,'bright');
  discs(.066,.082,.138,'rubber');
  lens(m,F,u,1.434,.104,.094,s.back?'marker':'warm');
  const x=.924*a;
  m.patch('edge',F,x-.247,x+.247,1.119,1.229,.058,.029,9,3);
  m.patch('polish',F,x-.256,x+.256,1.207,1.241,.084,.011,9,2);
  m.patch('rubber',F,x-.209,x+.209,1.143,1.205,.074,.015,9,2);
  m.patch(s.back?'tail':'redglass',F,x-.162,x+.162,1.151,1.194,.085,.013,7,2);
  if(m.near){
   for(const v of both)washer(m,F,x+.221*v,1.164,.073,.012);
   m.rod('polish',F(u-.134,1.938,.072),F(u+.147,1.938,.072),.009,6);
  }
 }
 m.part='gangway-surround';
 m.patch('gunmetal',F,-.388,.388,1.048,3.148,.053,.063,9,8);
 m.patch('bright',F,-.354,.354,1.092,3.112,.07,.049,9,7);
 m.patch('seal',F,-.332,.332,1.907,3.115,.082,.044,9,6);
 m.patch('windscreen',F,-.269,.269,2.056,2.992,.091,.035,9,5);
 m.patch('tin',F,-.352,.352,1.104,1.918,.073,.02,8,4);
 m.rod('polish',F(-.238,1.841,.099),F(.238,1.841,.099),.012,7);
 if(m.mid){
  noseSeam(m,F,-.369,1.14,3.014,.084,'steel',.011);
  noseSeam(m,F,.369,1.14,3.014,.084,'steel',.011);
  m.patch('steel',F,-.326,-.249,1.776,1.878,.108,.015,3,2);
  m.rod('polish',F(-.292,1.831,.119),F(-.169,1.831,.119),.011,6);
  m.patch('satin',F,-.303,.303,1.151,1.425,.108,.034,7,4);
  m.patch('edge',F,-.226,.226,1.218,1.302,.118,.017,7,2);
 }
}
