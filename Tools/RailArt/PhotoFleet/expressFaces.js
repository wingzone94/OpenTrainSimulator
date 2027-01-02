// Limited expresses of JR Central, JR West and the Chizu line. Proportions
// come from straight-on and side photographs, as for the commuter fronts.
function namePlate(m,s,F,o){
 const {u=0,z,w,h,d=.05,bg='seal',tint=null,text,ink='snow',th=h*.56}=o;
 m.part='headmark';
 m.patch('gunmetal',F,u-w/2-.018,u+w/2+.018,z-h/2-.018,z+h/2+.018,d,.03,9,3);
 m.patch(bg,F,u-w/2,u+w/2,z-h/2,z+h/2,d+.008,.02,9,3,false,tint?paintB3(tint):null);
 if(m.mid&&!s.back)lettering(m,F,text,u,z,w*.80,th,d+.015,ink,false,m.near);
}
Object.assign(trunkFronts,{
 // 373: two deep panes beside a dark working gangway, white hood and chin.
 x373(m,s,F){
  m.part='upper-mask';
  for(const a of both)m.patch('obsidian',F,a*.90-.51,a*.90+.51,1.93,3.235,.018,[.07,.16],m.L(20,16,12),m.L(10,8,6));
  cornerWindows(m,s,F,.415,1.385,1.955,3.205,{wrap:8.92,rt:.10,head:3.09,sill:2.02});
  m.part='front-livery';
  beltAll(m,s,F,1.63,1.78,'e8772e',.012);
  beltAll(m,s,F,1.55,1.59,'e8772e',.012);
  beltAll(m,s,F,1.815,1.905,'56565a',.012);
  m.part='gangway-surround';
  // Pale frame, dark door down to the belt and white below it. The frame
  // stops at the edge of the windscreen openings.
  m.patch('tin',F,-.425,.425,1.06,3.50,.030,.10,m.L(10,8,6),m.L(12,8,7));
  trunkDoor(m,F,{w:.318,b:1.13,t:3.33,d:.044,mat:'gunmetal',rim:'seal',win:[.225,2.08,3.02],handle:0});
  m.patch('white',F,-.312,.312,1.145,1.810,.056,.02,4,2,false,s.tone);
  for(const [b,t] of [[1.55,1.59],[1.63,1.78]])m.patch('white',F,-.312,.312,b,t,.059,0,4,1,false,paintB3('e8772e'));
  if(m.mid){
   for(const a of both)for(const z of [1.33,2.25,3.08])m.patch('well',F,a*.378-.011,a*.378+.011,z-.036,z+.036,.033,.003,1,1);
   m.patch('well',F,.190,.308,1.865,2.000,.056,.05,4,3);
   m.rod('polish',F(.295,1.945,.072),F(.205,1.945,.072),.011,6);
  }
  if(m.near){
   m.patch('white',F,-.285,.285,1.185,1.420,.074,.02,6,2,false,s.tone);
   m.patch('satin',F,-.245,.245,1.428,1.446,.066,.004,6,1);
  }
  namePlate(m,s,F,{z:1.665,w:.44,h:.30,d:.066,bg:'white',tint:'2d78b8',text:'東海'});
  for(const a of both)trunkLamps(m,s,F,a,{u:.90,z:1.26,w:.56,h:.180,out:false,frame:'white'});
  m.part='lamps';
  for(const a of both){m.patch('seal',F,a*.78-.165,a*.78+.165,3.365,3.500,.018,.03,7,3);rectangularLight(m,F,a*.78,3.432,.27,.095,.028,s.back?'marker':'warm')}
  m.part='chin';m.patch('shade',F,-1.30,1.30,1.075,1.092,.014,.004,24,1);
 },
 // 383: a panoramic windscreen in a black field that runs round the corners.
 // Its lower edge is flat across the lamps and climbs to the side windows,
 // with a thin orange line below it that widens into the band of the flank.
 x383(m,s,F){
  const W=s.half,H=s.roof,J=s.join;
  // Front mask & orange stripe: crisp 28mm white gap below mask at center,
  // smoothly climbing around the corner and sweeping up along the side to meet the waist bands.
  const climb=u=>map(abs(u),.84,W)**1.85;
  const foot=u=>1.430+.135*climb(u),head=u=>2.845-.040*(u/W)**2;
  const bandTop=u=>mix(1.402,1.538,climb(u)),bandBot=u=>mix(1.358,1.475,climb(u));
  const U=samples(-pi/2,pi/2,m.L(56,28,14)).map(v=>(W-.002)*sin(v));
  const strip=(mat,lo,hi,d,n,tint=null)=>m.surface(mat,(u,k)=>F(u,mix(lo(u),hi(u),k),d),U,samples(0,1,n),false,!!tint,tint);
  const sideAt=(a,x,z,d=0)=>{
   const p=F(a*W,z),t=map(x,J,p[0]);
   return [x+d*t**5,p[1]+a*d,mix(z-crown(1)*map(z,2.57,H)**2,p[2],t)];
  };
  const cabBand=paintB3('585b5e'),orange=paintB3('ee7a2c'),whiteTint=paintB3(s.noseTint||'f0f0ed');
  m.part='upper-mask';
  strip('obsidian',foot,head,.012,m.L(16,10,6));
  for(const a of both){
   // Dark grey cab window band on the nose return, meeting side zones cleanly at s.join.
   const xFront=z=>F(a*W,z)[0];
   m.surface('white',(k,z)=>sideAt(a,mix(J,xFront(z),k),z,.010),[0,.25,.65,1],[1.730,1.75,2.05,2.40,2.65,2.75,2.808],a>0,true,cabBand);
   // Black panoramic mask side return: follows the curved sweep from xBack down to corner foot(W)=1.565.
   const xBack=a>0?8.24:7.88;
   const maskLo=x=>mix(1.735,foot(W),smooth(map(x,8.20,F(a*W,1.565)[0])));
   m.surface('obsidian',(k,v)=>{
    const zRef=mix(1.565,2.805,v),xRef=F(a*W,zRef)[0];
    const x0=Math.min(xBack,xRef-.005),x=mix(x0,xRef,k);
    const z=mix(maskLo(x),2.805,v);
    const p=F(a*W,z),cx=Math.min(x,p[0]),t=map(cx,J,p[0]);
    return [cx+.012*t**5,p[1]+a*.012,mix(z-crown(1)*map(z,2.57,H)**2,p[2],t)];
   },samples(0,1,m.L(10,6,4)),[0,.08,.25,.5,.75,.92,1],a>0);
  }
  // Driver's side (left, a=+1) small vertical cab window ahead of the crew door.
  const FL=flank(s,1);
  m.patch('seal',FL,7.835,8.155,2.035,2.615,.014,.052,2,4,true);
  m.patch('windscreen',FL,7.855,8.135,2.055,2.595,.019,.036,2,4,true,s.glassTint?glassColor(s.glassTint,'windscreen'):null);
  m.patch('seal',F,-1.165,1.165,1.770,2.810,.024,[.05,.07],34,10);
  m.patch('windscreen',F,-1.145,1.145,1.790,2.790,.036,[.04,.06],34,10);
  for(const a of both)wrapPane(m,s,F,a,1.19,1.79,2.79,a>0?8.27:7.91,.045,.020);
  m.part='front-livery';
  strip('white',bandBot,bandTop,.013,2,orange);
  for(const a of both){
   // Smooth diagonal sweep of the thick orange band from horizontal waist (x<=8.18) down to nose corner (bandBot(W)..bandTop(W)).
   const xSweep0=8.18,ns=m.L(14,8,4);
   m.surface('white',(k,v)=>{
    const t=k<=1?0:smooth((k-1)/ns);
    const zLo=mix(1.592,bandBot(W),t),zHi=mix(1.712,bandTop(W),t),z=mix(zLo,zHi,v);
    const xEnd=F(a*W,z)[0];
    const x=k===0?J:k===1?xSweep0:mix(xSweep0,xEnd,(k-1)/ns);
    return sideAt(a,x,z,.013);
   },Array.from({length:ns+2},(_,i)=>i),[0,1],a>0,true,orange);
   // Thin lower orange stripe: runs horizontally from s.join past crew door and tapers out where main band sweeps down.
   const xThin1=8.62;
   m.surface('white',(k,v)=>{
    const x=k<=1?mix(J,8.22,k):mix(8.22,xThin1,k-1);
    const fade=k<=1?0:smooth(k-1);
    const zLo=mix(1.532,1.560,fade*.5),zHi=mix(1.560,1.560-.002,fade*.5);
    return sideAt(a,x,mix(zLo,zHi,v),.013);
   },[0,1,1.35,1.7,2],[0,1],a>0,true,orange);
  }
  // White cab roof sheet from noseFrom to s.join matching the white nose cap.
  if(s.noseFrom&&s.noseFrom<J){
   m.part='roof';
   const E=eaveRadius(s),Q=samples(-pi/2,pi/2,m.L(28,16,8)).map(sin);
   m.surface('white',(x,q)=>[x,E*q,H-crown(q)+.008],[s.noseFrom,J+.008],Q,false,true,whiteTint);
  }
  // Green Car four-leaf clover emblem beside the rear door on Kuro 383.
  if(m.mid){
   m.part='livery';
   const green=paintB3('2ea843');
   for(const a of both){
    const S=flank(s,a),rev=a>0,cx=-5.90,cz=2.28;
    for(const [dx,dz] of [[0,.068],[0,-.068],[.064,0],[-.064,0]])
     m.patch('white',S,cx+dx-.052,cx+dx+.052,cz+dz-.052,cz+dz+.052,.016,.042,2,2,rev,green);
    m.patch('white',S,cx-.018,cx+.018,cz-.145,cz-.05,.016,.004,1,1,rev,green);
    if(m.near){
     m.patch('porcelain',S,cx-.085,cx+.085,cz-.007,cz+.007,.018,.002,1,1,rev);
     m.patch('porcelain',S,cx-.007,cx+.007,cz-.085,cz+.085,.018,.002,1,1,rev);
    }
   }
  }
  // Smoked flush round lamps (no thick white chrome ring): warm halogen head / red tail / dark smoked off.
  const smokedLens=(u,z,r,mode)=>{
   const n=m.L(24,12,7);
   const ring=(d,w)=>samples(0,tau,n).slice(0,-1).map(th=>F(u+cos(th)*r*w,z+sin(th)*r*w,.022+r*d));
   m.loft('seal',[ring(-.08,1.12),ring(.02,1.06)],false,false,true);
   if(mode==='head'){
    m.loft('halo',[ring(.02,1.02),ring(.07,.86)],false,false,true);
    m.loft('warm',[ring(.07,.86),ring(.13,.52)],true,false,true);
    if(m.near)m.loft('beam',[ring(.13,.52),ring(.15,.26)],true,false,true);
   }else if(mode==='tail'){
    m.loft('redglass',[ring(.02,1.00),ring(.09,.78)],false,false,true);
    m.loft('tail',[ring(.09,.78),ring(.14,.42)],true,false,true);
   }else{
    m.loft('shade',[ring(.02,1.02),ring(.06,.86)],false,false,true);
    m.loft('visor',[ring(.06,.86),ring(.10,.40)],true,false,true);
   }
  };
  m.part='lamps';
  for(const a of both){
   smokedLens(a*.650,1.570,.104,s.back?'off':'head');
   smokedLens(a*.910,1.570,.085,s.back?'tail':'off');
  }
  namePlate(m,s,F,{z:1.570,w:.57,h:.20,d:.026,text:'しなの',ink:'panel',bg:'white',tint:'9cc7d2'});
  if(m.mid&&s.back)lettering(m,F,'しなの',0,1.570,.57*.80,.20*.56,.041,'panel',false,m.near);
  if(m.mid){m.part='cab-placard';lettering(m,F,'A2',-.96,1.93,.15,.065,.046,'frost',false,m.near)}
  // Upper headlamps embedded smoothly closer to the windscreen top: warm halogen lit / dark smoked off.
  m.part='lamps';
  for(const a of both){
   const u=a*.85,z=2.985,w=.215,h=.112;
   m.patch('shade',F,u-w*.54,u+w*.54,z-h*.55,z+h*.55,.018,.024,7,3);
   if(s.back){
    m.patch('obsidian',F,u-w*.48,u+w*.48,z-h*.46,z+h*.46,.023,.018,6,3);
    m.patch('visor',F,u-w*.38,u+w*.38,z-h*.34,z+h*.34,.026,.014,5,2);
   }else{
    m.patch('halo',F,u-w*.48,u+w*.48,z-h*.46,z+h*.46,.022,.018,6,3);
    m.patch('warm',F,u-w*.42,u+w*.42,z-h*.40,z+h*.40,.026,.015,6,2);
    if(m.near)m.patch('beam',F,u-w*.28,u+w*.28,z-h*.26,z+h*.26,.029,.010,4,2);
   }
  }
  // Curved bulbous white lower chin bowl (z=0.68..0.91) overhanging the recessed grey skirt.
  m.part='chin';
  const chinPt=(u,k,d=0)=>{
   const p=F(u,s.base),q=abs(u)/W,bend=(1-k)**1.65;
   return [p[0]-.21*bend*(1-.15*q*q)+d,p[1]*(1-.045*bend),mix(.68+.04*q**4,p[2],k)];
  };
  const chinShade=p=>mouldTone(s,[p[0],p[1],Math.max(s.base,p[2])],whiteTint);
  m.surface('white',(u,k)=>chinPt(u,k),U,[0,.25,.55,.8,1],false,true,chinShade);
  for(const a of both){
   const rBase=radiusAt(s,s.base);
   m.surface('white',(t,k)=>{
    const c=chinPt(a*W,k);
    return [mix(J,c[0],t),mix(a*rBase,c[1],t),mix(s.base,c[2],t)];
   },[0,.45,1],[0,.35,.7,1],a>0,true,chinShade);
  }
  // Continuous swept cool-grey side skirt fairing seamlessly joining frameSkirt's outer edge back to the bogie.
  m.part='pilot';
  const skirtTone=paintB3('8a8e92');
  for(const a of both){
   const gW=1.18,gLow=1.00,gKnee=.66,gB=.18,gT=.84;
   const outerY=z=>mix(gLow,gW,map(z,gB,gKnee));
   const frontEdgeX=z=>9.54-.14*(1-map(z,gB,gT))-.07-.11+.045*(1-map(z,gB,gB+.14))**1.5;
   m.surface('white',(t,k)=>{
    const zBot=mix(gB,.84,t**1.45),zTop=mix(gT,.90,t),z=mix(zBot,zTop,k);
    const x=mix(frontEdgeX(z)-.45,8.12,t),y=a*mix(outerY(z),1.17,t);
    return [x,y,z];
   },[0,.28,.62,1],[0,.35,.7,1],a<0,true,skirtTone);
  }
  if(m.mid){
   m.part='chin';
   m.patch('steel',F,-.60,.60,1.144,1.150,.012,.002,14,1);
   for(const a of both){
    m.patch('steel',F,a*.60-.003,a*.60+.003,s.base,1.150,.012,.001,1,4);
    m.surface('steel',(v,k)=>chinPt(a*.60+v,k,.012),[-.003,.003],[0,.33,.67,1],false);
   }
   if(m.near)m.rod('gunmetal',F(.46,1.09,.004),F(.46,1.09,.014),.011,8);
  }
 },
 // HC85: black mask from the roof to the lamps, cut in at a low chin.
 x85(m,s,F){
  m.part='upper-mask';
  // The cheeks close in under the screens and turn down round a small corner (D3).
  const edge=[[1.50,.470],[1.56,.490],[1.61,.550],[1.69,.720],[1.77,.945],[1.89,1.200],[1.98,1.320],[2.07,1.385]];
  const w=z=>{if(z>2.07)return 1.385-.04*map(z,2.9,3.3);for(let k=1;k<edge.length;k++)if(z<=edge[k][0])return mix(edge[k-1][1],edge[k][1],map(z,edge[k-1][0],edge[k][0]));return .47};
  m.patch('obsidian',F,z=>-w(z),w,1.005,3.285,.020,[.02,.09],m.L(34,25,15),m.L(20,14,9));
  m.part='lamps';
  // One long lamp along the edge of the brown roof.
  m.ribbon('edge',F,samples(-.70,.70,m.L(20,12,6)),u=>[u,3.392-.010-.052*Math.sqrt(Math.max(0,1-(u/.705)**2))],u=>[u,3.392+.010+.052*Math.sqrt(Math.max(0,1-(u/.705)**2))],.016,false);
  m.ribbon(s.back?'tail':'led',F,samples(-.67,.67,m.L(20,12,6)),u=>[u,3.392-.050*Math.sqrt(Math.max(0,1-(u/.672)**2))],u=>[u,3.392+.050*Math.sqrt(Math.max(0,1-(u/.672)**2))],.024,false);
  cornerWindows(m,s,F,.395,1.375,1.955,3.23,{wrap:z=>9.87-(z<2.3?mix(.50,.76,map(z,1.95,2.3)):mix(.76,1.06,map(z,2.3,3.23))),rt:.13,head:3.15});
  m.part='gangway-surround';
  for(const a of both)m.patch('edge',F,a*.385-.011,a*.385+.011,1.04,3.27,.038,.004,2,10);
  m.patch('obsidian',F,-.365,.365,1.04,3.27,.032,.02,8,9);
  for(const a of both)m.patch('windscreen',F,a*.16-.13,a*.16+.13,1.975,3.135,.044,.026,5,6);
  m.patch('seal',F,-.012,.012,1.05,3.25,.048,0,1,6);
  for(const a of both)for(const [mat,d,g] of [['seal',.007,0],['windscreen',.010,.02]])
   m.surface(mat,(x,z)=>[x,a*(radiusAt(s,z)+d),z],[7.99+g,8.63-g],[2.19+g,2.98-g],a>0);
  m.part='lamps';
  for(const a of both){
   const at=v=>a*(.930+.225*v),G=(u,z,d)=>F(u,z+.17*(abs(u)-.93),d);
   for(const [mat,d,n] of [['edge',.022,.014],['obsidian',.032,0]])
    m.ribbon(mat,G,samples(-1,1,m.L(16,9,5)),v=>[at(v),1.505-(.088+.016*v)*Math.sqrt(Math.max(0,1-v*v*.94))-n],v=>[at(v),1.505+(.088+.016*v)*Math.sqrt(Math.max(0,1-v*v*.94))+n],d,a<0);
   lens(m,G,a*.840,1.505,.060,.040,s.back?'marker':'led');
   lens(m,G,a*1.030,1.507,.056,.040,s.back?'tail':'unlit');
  }
  m.part='front-livery';
  beltAll(m,s,F,1.130,1.178,'e8602c',.012);beltAll(m,s,F,1.040,1.088,'e8602c',.012);
 },
 // HOT7000: deep blue nose, raked windscreen, headlamps under its top edge.
 x7000(m,s,F){
  m.part='upper-mask';
  const w=z=>1.22+.05*map(z,2.0,2.4)-.16*map(z,2.6,3.2);
  m.patch('seal',F,z=>-w(z)-.006,z=>w(z)+.006,2.035,3.222,.018,[.19,.12],m.L(34,28,18),m.L(13,9,6));
  m.patch('windscreen',F,z=>-w(z)+.02,z=>w(z)-.02,2.060,3.03,.036,[.18,.05],32,10);
  m.part='lamps';
  for(const u of [-.49,-.13,.13,.49])lens(m,F,u,3.125,.050,.034,s.back?(abs(u)>.3?'tail':'marker'):'led');
  // White underbody and one white line. They run level across the nose and climb
  // along the cheek to the belts of the side.
  m.part='front-livery';
  const white=paintB3('eceef0'),bow=u=>.085*(abs(u)/1.20)**3;
  const bands=[[.984,1.285,.984,1.600,m.L(6,5,4)],[1.400,1.462,1.710,1.800,2]];
  for(const [lo,hi,sl,sh,n] of bands){
   const V=samples(0,1,n);
   m.surface('white',(u,q)=>F(u,mix(lo+(lo>1?bow(u):0),hi+bow(u),q),.012),samples(-1.20,1.20,m.L(30,18,9)),V,false,true,white);
   for(const a of both)m.surface('white',(u,q)=>{
    const k=smooth(u/2)**.8,z=mix(mix(lo+(lo>1?bow(1.2):0),sl,k),mix(hi+bow(1.2),sh,k),q);
    if(u<=1){const f=u*pi*.5,p=F(a*mix(1.17,s.half,sin(f)),z);return [p[0]+.0115*cos(f),p[1]+a*.0115*sin(f),p[2]]}
    const p=F(a*s.half,z);return [mix(p[0],s.join,u-1),mix(p[1],a*radiusAt(s,z),u-1)+a*.0115,z];
   },samples(0,1,m.L(12,7,4)).concat(samples(1,2,m.L(10,6,4)).slice(1)),V,a<0,true,white);
  }
  if(m.near)m.path('seam',samples(-.80,.80,21).map(u=>F(u,1.0+.150*Math.sqrt(Math.max(0,1-(u/.80)**2)),.014)),.004,5);
 },
 // 285: rounded cream nose, high windscreen, covered passage door.
 x285(m,s,F){
  // Proportions fitted to a front and a three-quarter view. Keep all
  // edges on the same curved surface, including the joints at LOD2.
  const half=.688,lo=1.106,hi=3.106;
  m.part='gangway-surround';
  const steps=m.L(26,18,12);
  const seam=(pts,r=.005)=>m.path('rubber',pts,r,m.L(7,5,4));
  for(const a of both){
   const path=samples(lo,hi-.065,m.L(18,12,9)).map(z=>F(a*half,z,.011));
   for(const t of samples(0,pi/2,6).slice(1))
    path.push(F(a*(half-.065+.065*cos(t)),hi-.065+.065*sin(t),.012));
   seam(path);
  }
  for(const [w,z] of [[half,lo],[half-.065,hi]])
   seam(samples(-w,w,steps).map(u=>F(u,z,.012)));
  // The original stylised sun is split by the joint of two flush leaves.
  m.part='front-mark';
  const ink=paintB3('713138');
  for(let i=0;i<10;i++){
   const z=2.387+i*.045,span=.394*Math.sqrt(1-((i-3.7)/7.1)**2);
   m.patch('white',F,-span,span,z,z+.009+.0026*i,.017,.004,m.L(14,10,6),1,false,ink);
  }
  if(m.mid)lettering(m,F,'SUNRISE EXPRESS',0,2.261,1.245,.104,.021,'rubber');
  m.part='gangway-surround';
  seam(samples(lo,hi,m.L(20,14,9)).map(z=>F(0,z,.022)),.0045);
  m.part='upper-mask';
  const width=z=>1.355-.191*map(z,3.156,3.85)**1.6;
  const pane=(mat,b,t,g,d)=>m.patch(mat,F,z=>-width(z)+g,z=>width(z)-g,b,t,d,[.038,.11],m.L(42,30,19),m.L(13,9,6));
  pane('seal',3.168,3.856,0,.019);
  // Metallic wiper tray ends below the opening, clear of the driver's view.
  m.patch('steel',F,-1.32,1.32,3.155,3.223,.041,.025,m.L(38,26,18),3);
  if(m.mid)m.patch('gunmetal',F,-1.31,1.31,3.216,3.227,.047,0,34,1);
  // Leave 39 mm of return below the 3.24 m aperture. A 38 mm return
  // clipped the rounded row 0.05 mm from its edge, producing slivers
  // removed by UE4 at L0 and L2. Keep the aperture and wipers fixed.
  pane('windscreen',3.201,3.830,.021,.032);
  m.patch('rubber',F,-.014,.014,3.180,3.852,.045,0,1,10);
  for(const a of both){
   // Curved corner light separated by an ivory rake pillar.
   const side=(k,z,d=0)=>{
    const t=map(z,3.23,3.72),u=width(z)+.049;
    const p=F(a*u,z),q=F(a*s.half,z);
    const back=Math.min(q[0]-.012,mix(8.79,8.755,t));
    if(k<.63){
     const v=k/.63,h=v*pi*.5;
     const point=F(a*mix(u,s.half,sin(h)),z);
     return [point[0]+d*cos(h),point[1]+a*d*sin(h),point[2]];
    }
    return [mix(q[0],back,(k-.63)/.37),q[1]+a*d,q[2]];
   };
   m.part='wrap-glass';
   m.patch('seal',side,0,1,3.235,3.740,.012,[.035,.14],m.L(20,14,9),8,a<0);
   m.patch('windscreen',side,.023,.964,3.261,3.709,.021,[.026,.125],m.L(20,14,9),8,a<0);
  }
  m.part='lamps';
  // Flush common cover over the two small upper lamps.
  m.patch('edge',F,-.150,.150,3.885,4.011,.015,.050,12,5);
  m.patch('gunmetal',F,-.141,.141,3.895,4.001,.024,.047,10,5);
  for(const a of both){
   m.patch(s.back?'marker':'warm',F,a*.063-.057,a*.063+.057,3.907,3.982,.041,.035,5,4);
   // Separate optical wells, amber inboard, clear outboard. Only the
   // horizontal lamps below them carry the tail aspect.
   for(const [u,z,lit] of [[.864,1.428,'warm'],[1.187,1.443,'beam']]){
    const ring=(radius,depth)=>samples(0,tau,m.L(24,14,9)).slice(0,-1)
     .map(t=>F(a*u+radius*cos(t),z+radius*sin(t),depth));
    // The dark bezel returns into the reflector. Keep the optical axis
    // clear of the shell even on the curved outboard corner.
    m.loft('rubber',[ring(.132,.004),ring(.129,.024),ring(.117,.031)],false,false,true);
    m.loft('gunmetal',[ring(.117,.031),ring(.098,.014)],false,false,true);
    if(m.mid)m.loft('mirror',[ring(.098,.014),ring(.082,.023)],false,false,true);
    const lamp=s.back?(lit==='warm'?'brass':'gunmetal'):lit;
    m.loft(lamp,[ring(m.mid?.082:.098,m.mid?.023:.014),ring(.059,.032),ring(.032,.035)],true,false,true);
   }
   const u=a*1.024;
   m.patch('seal',F,u-.282,u+.282,1.162,1.270,.018,.053,14,4);
   m.patch(s.back?'tail':'redglass',F,u-.248,u+.248,1.185,1.246,.027,.030,14,3);
   if(m.near)for(let i=-6;i<=6;i++){
    const y=u+i*.034;
    m.patch(s.back?'tail':'unlit',F,y-.004,y+.004,1.192,1.238,.030,0,1,1);
   }
  }
  m.part='front-livery';
  beltAll(m,s,F,.985,1.095,'9d2b40',.012);
  // Recess over the coupler, with two stepped suspension brackets
  // visible through the open centre of the split skirt.
  m.part='sunrise-carrier';
  m.patch('well',F,-.392,.392,.982,1.061,.022,.032,12,3);
  if(m.mid){
   m.box('steel',9.599,0,.654,.101,1.156,.059);
   for(const a of both){
    m.panel('steel',0,9.569,a*.474,.810,.124,.317,.013,.097,.008);
    m.box('edge',9.632,a*.474,.853,.045,.105,.202);
    m.box('gunmetal',9.62,a*.474,.704,.103,.128,.034);
    if(m.near)for(const z of [.65,.89])
     m.rod('cast',[9.646,a*.474,z],[9.669,a*.474,z],.018,8);
   }
  }
 }
});
Object.assign(trunkWipers,{x373:[[.93,2.02],[.70,2.18],[.60,2.62]],x85:[[.90,2.02],[.70,2.16],[.52,2.60]]});
