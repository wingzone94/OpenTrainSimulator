// Fronts of the Tokaido, Sagami and Tsurumi trains. Proportions are read from
// straight-on photographs scaled to the body width; none is a drawing.
const inkB3=c=>typeof c==='string'?paintB3(c):c;
// Belt over the whole face that turns the corner as one surface.
function beltAll(m,s,F,b,t,tint,d=.016,from=1.2){
 frontStripe(m,F,-from,from,b,t,inkB3(tint),d);
 for(const a of both)returnBelt(m,s,F,a,from-.03,b,t,inkB3(tint),d-.0005);
}
function trunkDoor(m,F,o){
 const {w=.40,b=1.12,t=3.17,d=.050,mat='white',tint=null,rim='shade',win=[.25,1.98,3.03],round=.045,handle=1.82,hi=false}=o;
 m.part='gangway-surround';
 if(m.near&&hi)panelSeam(m,F,-w-.010,w+.010,b-.012,t+.012,d-.002,round+.012);
 m.patch(rim,F,-w-.014,w+.014,b-.016,t+.016,d,round+.01,8,8);
 m.patch(mat,F,-w,w,b,t,d+.010,round,8,8,false,inkB3(tint));
 if(m.near&&hi){
  // Crisp thin shadow groove separating the gangway door from the front plate.
  for(const a of both)noseSeam(m,F,a*(w+.002),b+.02,t-.02,d+.013,'well',.005);
  m.patch('well',F,-w+.02,w-.02,t-.003,t+.006,d+.013,0,6,1);
  m.patch('well',F,-w+.02,w-.02,b-.005,b+.003,d+.013,0,6,1);
 }
 if(win){
  const [u,lo,hi]=win;
  m.patch(o.trim||'gunmetal',F,-u-.040,u+.040,lo-.045,hi+.045,d+.017,.070,7,6);
  m.patch('seal',F,-u-.022,u+.022,lo-.026,hi+.026,d+.024,.060,7,6);
  m.patch('windscreen',F,-u,u,lo,hi,d+.030,.050,7,6);
 }
 if(!m.mid)return;
 for(const a of both){
  noseSeam(m,F,a*(w-.010),b+.05,t-.05,d+.016,'seam',.006);
  for(const z of [b+.16,mix(b,t,.36),mix(b,t,.66),t-.14])washer(m,F,a*(w-.040),z,d+.014,.011,'steel');
 }
 if(handle){m.patch('steel',F,-w+.05,-w+.115,handle-.03,handle+.03,d+.020,.010,3,2);m.rod('polish',F(-w+.06,handle,d+.034),F(-w+.19,handle,d+.034),.011,6)}
}
// Deep folded hood of the working gangway.
function trunkHood(m,F,w,b,t,mats=['steel','edge','rubber2']){
 cabRim(m,F,w,b,t,.10,[[mats[0],0,.05,.018,.112],[mats[1],.018,.112,.058,.122],[mats[0],.058,.122,.072,.100],[mats[2],.072,.100,.088,.050]]);
 m.part='bridge-plate';
 m.patch('satin',F,-w+.13,w-.13,b+.07,b+.26,.096,.05,8,3);
 m.patch('edge',F,-w+.17,w-.17,b+.09,b+.13,.103,.015,7,2);
}
// Two lamps in one dark aperture. The head lamp is on the side given by "out".
function trunkLamps(m,s,F,a,o){
 const {u=.87,z=1.46,w=.56,h=.22,frame='edge',out=true,square=true,r=.058,d=.026}=o,c=a*u,back=s.back;
 const hiL=m.near?hiCfg(s,'lamps'):null;
 m.part='lamps';
 m.patch(frame,F,c-w/2-.022,c+w/2+.022,z-h/2-.022,z+h/2+.022,d,.05,9,3);
 m.patch('seal',F,c-w/2,c+w/2,z-h/2,z+h/2,d+.012,.036,9,3);
 m.patch('obsidian',F,c-w/2+.014,c+w/2-.014,z-h/2+.014,z+h/2-.014,d+.020,.028,9,3);
 if(hiL){
  const su=w*.5+.008,sz=h*.5+.008;
  for(const sx of both)for(const szs of both)washer(m,F,c+sx*(su-.022),z+szs*(sz-.018),d+.004,.0065,'cast');
 }
 const g=a*(out?1:-1)*w*.24,hw=w*.36,hh=h*.62;
 if(square){
  rectangularLight(m,F,c+g,z,hw,hh,d+.026,back?'marker':o.warm||'warm');
  rectangularLight(m,F,c-g,z,hw,hh,d+.026,back?'tail':o.fog||'unlit');
  if(hiL){
   if(o.led||o.warm==='led')ledCluster(m,F,c+g,z,hw*.76,hh*.68,d+.039,back?'marker':o.warm||'led',4,2);
   ledCluster(m,F,c-g,z,hw*.76,hh*.68,d+.039,back?'tail':o.fog||'unlit',4,2);
  }
 }else{
  lens(m,F,c+g,z,r,d+.030,back?'marker':o.warm||'warm');
  lens(m,F,c-g,z,r,d+.030,back?'tail':o.fog||'unlit');
 }
}
// Broad rounded stay that carries the guard of the 223 down to the shelf, with the
// rubber bracket at the sill, from Commons Series223-2000-V7.jpg.
function fallStay(m,F,a,x){
 const shelf=Math.max(...[1.02,1.06,1.10,1.14].map(z=>F(a*1.18,z)[0]))+.066,hi=x+.10,n=m.near?8:4;
 const ring=(c,y,z,rx,ry)=>samples(0,tau,n).slice(0,-1).map(v=>{
  const k=m.near?1.08:1.414,f=v+pi/n;return [c+rx*k*cos(f),y+ry*k*sin(f),z]});
 const mid=Math.max(mix(shelf,hi,.35),F(a*1.255,1.25)[0]+.045);
 m.loft('tin',[ring(shelf,a*1.18,1.01,.030,.036),ring(shelf+.004,a*1.19,1.05,.036,.060),ring(shelf-.006,a*1.215,1.14,.040,.064),
  ring(mid,a*1.265,1.26,.046,.060),ring(hi,a*1.375,1.43,.052,.044)].filter((_,i)=>m.mid||i!==1),true,false,m.near);
 if(m.near)m.patch('rubber',F,a*1.285-.105,a*1.285+.105,1.765,1.885,.046,.030,5,3);
}
// Yellow fog lamp, rounded, with the clear cover of the head lamp beside it.
function fogLamp(m,F,u,z,w,h,d,back,tint='f0b41c'){
 m.patch('seal',F,u-w/2-.010,u+w/2+.010,z-h/2-.010,z+h/2+.010,d,h*.36,m.L(5,2,1),m.L(3,2,1));
 m.patch(back?'ochre':'amber',F,u-w/2,u+w/2,z-h/2,z+h/2,d+.008,h*.32,m.L(5,2,1),m.L(3,2,1),false,toTint(back?'c9a03a':tint,back?'ochre':'amber'));
}
function trunkSkirt(m,s,o){
 plough(m,s,o);
 m.box('well',9.235,0,.721,.231,2.318,.656);
 m.box('under',9.29,0,.942,.46,2.34,.102);
 coupling(m,9.964,.843,false,s.back,m.near?hiCfg(s,'coupler'):false);
 if(!m.mid)return;
 m.part='pilot';
 for(const a of both){
  m.panel('bogie',0,9.58,a*.54,.80,.14,.22,.10,.05);
 }
}
// Kind and destination for the classes that run several sorts of train.
const kindTint={各停:'2b7fc0',新快速:'2a78c4',快速:'d9601f',普通:'1a1d24'};
const kindRoman={各停:'LOCAL',新快速:'SPECIAL RAPID',快速:'RAPID',普通:'LOCAL',急行:'EXPRESS',特急:'LTD EXP'};
function kindBox(m,F,u,z,w,h,kind,d,tint){
 m.part='destination';
 m.patch('seal',F,u-w/2-.018,u+w/2+.018,z-h/2-.016,z+h/2+.016,d,.022,8,2);
 m.patch('white',F,u-w/2,u+w/2,z-h/2,z+h/2,d+.004,.014,8,2,false,paintB3(tint||kindTint[kind]));
 if(!m.mid)return;
 lettering(m,F,kind,u,z+h*.10,w*(kind.length>2?.86:.62),h*.56,d+.010,'snow',false,false);
 if(m.near)lettering(m,F,kindRoman[kind],u,z-h*.34,w*.66,h*.15,d+.010,'snow');
}
// Two big characters and two small ones, as on the blinds of the 201.
const typeBlinds={
 中央特快:[['中',-.335,0,.25,.80,'indigo'],['央',-.145,-.20,.12,.40,'tky'],['特',.110,0,.27,.80,'indigo'],['快',.335,-.20,.12,.40,'tky']],
 青梅特快:[['青',-.335,0,.25,.80,'indigo'],['梅',-.145,-.20,.12,.40,'tky'],['特',.110,0,.27,.80,'indigo'],['快',.335,-.20,.12,.40,'tky']]
};
function trunkSign(m,s,board){
 const F=faceMap(s),k=s.signs[board]||s.signs.Board,[kind,ja,en]=k,p=s.signAt;
 if(p.run){
  m.part='destination';
  const [ru,rz,rw,rh,txt,col]=p.run;
  m.patch('seal',F,ru-rw/2-.018,ru+rw/2+.018,rz-rh/2-.016,rz+rh/2+.016,p.d,p.pale?.085:.022,6,2);
  m.patch(p.pale?'frost':'screen',F,ru-rw/2,ru+rw/2,rz-rh/2,rz+rh/2,p.d+.004,p.pale?.077:.014,6,2);
  if(m.mid)lettering(m,F,txt||'A0234',ru,rz,rw*.78,rh*.52,p.d+.010,col||'snow',false,m.near);
 }
 if(p.type){
  // The wide blind over the coupler: plain orange cloth unless it is a
  // limited-stop train, whose two big characters lean to the right.
  m.part='destination';const [z,w,h,d]=p.type,mark=typeBlinds[kind];
  m.patch('white',F,-w/2,w/2,z-h/2,z+h/2,d,.012,10,3,false,mark?paintB3('f4f4f0'):s.tone.map(v=>v*.62));
  if(mark&&m.mid){
   const L=(u,q,k=0)=>F(u+.20*(q-z),q,k);
   for(const [c,u,dz,cw,ch,ink] of mark)lettering(m,L,c,u*w,z+dz*h,cw*w,ch*h,d+.008,ink,false,m.near);
  }
 }
 if(p.line){
  const [u,z,w,h,a,b]=p.line;m.part='destination';
  m.patch('screen',F,u-w/2,u+w/2,z-h/2,z+h/2,p.d+.004,.014,6,2);
  if(m.mid)lettering(m,F,a,u,z+h*.12,w*.90,h*.50,p.d+.010,'snow',false,m.near);
  if(m.near)lettering(m,F,b,u,z-h*.30,w*.84,h*.15,p.d+.010,'snow');
 }
 if(p.kind)kindBox(m,F,p.kind[0],p.kind[1],p.kind[2],p.kind[3],kind,p.d,p.tint&&p.tint[kind]);
 if(p.to&&p.pale){
  // A cloth blind behind glass with rounded corners, dark on white.
  m.part='destination';const [u,z,w,h]=p.to;
  m.patch('seal',F,u-w/2-.018,u+w/2+.018,z-h/2-.016,z+h/2+.016,p.d,.075,8,4);
  m.patch('frost',F,u-w/2,u+w/2,z-h/2,z+h/2,p.d+.004,.065,8,4);
  if(m.mid)lettering(m,F,ja,u,z+(m.near?.022:0),Math.min(w*.72,ja.length*h*.82),h*.56,p.d+.010,p.ink,false,m.near);
  if(m.near)lettering(m,F,en,u,z-.355*h,Math.min(w*.76,en.length*.15*h),.14*h,p.d+.010,p.ink);
 }else if(p.to){m.part='destination';display(m,F,p.to[0],p.to[1],p.to[2],p.to[3],ja,en,'',p.d,p.ink||'amber')}
}
function cornerWindows(m,s,F,l,r,b,t,o={}){
 for(const a of both){
  wingGlass(m,F,a,l,r,b,t,o.border||'seal',o.rb||.09,o.rt||.12);
  if(o.wrap)wrapPane(m,s,F,a,o.from||1.24,b+.004,t-.004,o.wrap,.05,.013);
  m.part='screen-frame';
  if(o.head)m.patch('panel',F,a*(l+r)/2-(r-l)/2+.05,a*(l+r)/2+(r-l)/2-.05,o.head,t-.055,.057,[.02,o.rt||.10],12,4);
  if(o.sill)m.patch('panel',F,a*(l+r)/2-(r-l)/2+.05,a*(l+r)/2+(r-l)/2-.05,b+.04,o.sill,.057,[.07,.01],12,2);
 }
}
// Rubber blades that close the gap between two coupled sets.
function fallGuard(m,F,a,b,t){
 m.part='deflector';
 const p=F(a*1.43,(b+t)/2,0),x=p[0]-.02,y=a*1.452;
 m.path('gunmetal',[[x-.10,y,b],[x+.055,y,b+.10],[x+.075,y,(b+t)/2],[x+.055,y,t-.12],[x-.10,y,t]],.034,m.L(8,6,4));
 m.box('rubber2',x-.045,y,(b+t)/2,.20,.040,t-b-.13);
}
const trunkFronts={
 // 221: one dark mask from corner to corner, white sill, brown-blue-gold belt.
 // Read from Commons JRW_Series221_NB809.jpg.
 f221(m,s,F){
  const gold='9c9070',brown='7c634c',blue='2857bd',W=s.half;
  m.part='upper-mask';
  m.patch('obsidian',F,-1.41,1.41,1.925,3.555,.020,[.05,.22],m.L(32,24,16),m.L(11,8,6));
  // Dark backing under the glass that goes round the cheek.
  for(const a of both)m.surface('obsidian',(k,z)=>{
   if(k<=1){const f=k*pi*.5,p=F(a*mix(1.24,W,sin(f)),z);return [p[0]+.005*cos(f),p[1]+a*.005*sin(f),p[2]]}
   const p=F(a*W,z);return [mix(p[0],9.115,k-1),p[1]+a*.005,p[2]];
  },samples(0,1,m.L(10,6,3)).concat([2]),samples(1.965,3.500,m.L(9,6,4)),a<0,true);
  cornerWindows(m,s,F,.405,1.40,1.955,3.51,{wrap:9.10,rt:.20,head:3.17,sill:2.03});
  m.part='front-livery';
  beltAll(m,s,F,1.332,1.618,gold,.012);
  beltAll(m,s,F,1.618,1.663,blue,.014);
  beltAll(m,s,F,1.663,1.716,brown,.014);
  for(const a of both){
   const c=a*.905,z=1.474;
   m.part='lamps';
   m.patch('white',F,c-.325,c+.325,z-.138,z+.138,.024,.050,10,3,false,paintB3('8f8564'));
   m.patch('seal',F,c-.292,c+.292,z-.104,z+.104,.036,.022,10,3);
   m.patch('obsidian',F,c-.280,c+.280,z-.093,z+.093,.042,.016,10,3);
   fogLamp(m,F,a*.725,z,.122,.086,.046,s.back);
   lens(m,F,a*.885,z,.050,.046,s.back?'marker':'beam');
   lens(m,F,a*1.090,z,.050,.046,s.back?'tail':'unlit');
  }
  m.part='gangway-surround';
  m.patch('gunmetal',F,-.395,.395,1.185,3.565,.034,.03,9,9);
  trunkDoor(m,F,{w:.375,b:1.20,t:3.16,d:.040,mat:'gunmetal',tint:'5d6166',win:[.250,1.98,3.03],handle:0});
  m.part='front-livery';
  for(const [b,t,c] of [[1.205,1.332,'f1eee4'],[1.332,1.618,gold],[1.618,1.663,blue],[1.663,1.716,brown],[1.716,1.905,'f1eee4']])frontStripe(m,F,-.372,.372,b,t,c,.055);
  if(m.mid){
   m.rod('steel',F(-.27,1.875,.082),F(.27,1.875,.082),.012,6);
   m.part='step-ledges';
   m.surface('steel',(u,d)=>F(u,1.190,d),samples(-1.17,1.17,m.L(20,10,5)),[0,.065]);
   m.patch('steel',F,-1.17,1.17,1.158,1.191,.065,.006,20,1);
   m.part='front-mark';railMark(m,F,.98,2.14,.44,.066,.012,'sblue');
  }
 },
 // 223-2000: bright silver steel cab block, 4-colour waist belt dipping ~100 mm
 // across the nose over a dark metallic grey undercut, outer HID + inner yellow
 // fog + lower slit red LED tail lamps, two-tone fall-prevention hoods and ledge.
 f223(m,s,F){
  const W=s.half,from=1.24;
  const dipBelt=(bS,tS,bF,tF,hex,dF,dS,V=[0,.5,1])=>{
   const tint=inkB3(hex);
   frontStripe(m,F,-from,from,bF,tF,tint,dF);
   const U=samples(0,1,m.L(10,6,4)).concat([1.3,1.7,2]);
   for(const a of both){
    m.part='belt-return';
    m.surface('white',(k,v)=>{
     const w=smooth(k*.5),z=mix(mix(bF,bS,w),mix(tF,tS,w),v);
     const d=k<=1?dF:mix(dF,dS,k-1);
     if(k<=1){
      const f=k*pi*.5,p=F(a*mix(from-.02,W,sin(f)),z);
      return [p[0]+d*cos(f),p[1]+a*d*sin(f),p[2]];
     }
     const p=F(a*W,z);
     return [mix(p[0],s.join,k-1),p[1]+a*d,p[2]];
    },U,V,a<0,true,tint);
   }
  };
  m.part='upper-mask';
  m.patch('obsidian',F,-1.40,1.40,1.875,3.495,.016,[.06,.16],28,10);
  // Seamless panoramic front + corner wraparound glass at uniform flush depth (0.036).
  for(const a of both){
   const mid=a*.90,hw=.485;
   m.part='screen-frame';
   m.patch('seal',F,mid-hw,mid+hw,1.895,3.475,.026,[.07,.12],11,7);
   m.patch('windscreen',F,mid-hw+.030,mid+hw-.030,1.92,3.45,.036,[.05,.10],11,7);
   wrapPane(m,s,F,a,1.24,1.92,3.45,8.98,.06,.030);
  }
  m.part='front-livery';
  // Medium-dark metallic gunmetal lower apron across undercut + below bumper ledge.
  const dgZ=[1.118,1.13,1.15,1.20,1.28,1.36,1.43,1.485];
  m.surface('white',(u,z)=>F(u,z,.013),samples(-from,from,m.L(28,16,8)),dgZ,false,true,inkB3('626568'));
  const dgU=samples(0,1,m.L(10,6,4)).concat([1.3,1.7,2]);
  for(const a of both){
   m.part='belt-return';
   m.surface('white',(k,v)=>{
    const w=smooth(k*.5),z=mix(mix(1.118,.990,w),mix(1.485,1.455,w),v);
    const d=k<=1?.013:mix(.013,.0078,k-1);
    if(k<=1){const f=k*pi*.5,p=F(a*mix(from-.02,W,sin(f)),z);return [p[0]+d*cos(f),p[1]+a*d*sin(f),p[2]]}
    const p=F(a*W,z);return [mix(p[0],s.join,k-1),p[1]+a*d,p[2]];
   },dgU,[0,.04,.10,.22,.45,.72,1],a<0,true,inkB3('626568'));
  }
  m.part='front-livery';
  frontStripe(m,F,-from,from,.992,1.062,'626568',.013);
  // 4-colour waist belt dipping smoothly around the front corners.
  dipBelt(1.455,1.666,1.485,1.601,'beb69a',.0145,.0066,[0,.25,.5,.75,1]);
  dipBelt(1.666,1.704,1.601,1.638,'2b62b5',.0155,.0054);
  dipBelt(1.704,1.760,1.638,1.678,'6a4a3a',.0155,.0042);
  dipBelt(1.760,1.844,1.678,1.730,'f0ede4',.0155,.003);
  // Lamp clusters: outer white HID headlight, inner yellow rectangular fog lamp,
  // bottom horizontal slit red LED tail lamp.
  for(const a of both){
   const c=a*.88,uOut=a*1.005,uIn=a*.755,zHi=1.388;
   m.part='lamps';
   m.patch('gunmetal',F,c-.295,c+.295,1.224,1.488,.018,.048,9,3);
   m.patch('seal',F,c-.275,c+.275,1.244,1.469,.026,.038,9,3);
   m.patch('obsidian',F,c-.260,c+.260,1.258,1.455,.032,.030,9,3);
   // Outer HID projector inside rectangular housing.
   m.patch('mirror',F,uOut-.102,uOut+.102,zHi-.054,zHi+.054,.036,.016,4,2);
   lens(m,F,uOut,zHi,.046,.040,s.back?'marker':'beam');
   // Inner yellow fog lamp (lit simultaneously with HID, yellow glass when unlit).
   m.patch('seal',F,uIn-.104,uIn+.104,zHi-.054,zHi+.054,.036,.016,4,2);
   if(s.back){
    m.patch('ochre',F,uIn-.090,uIn+.090,zHi-.044,zHi+.044,.043,.014,4,2);
   }else{
    m.patch('warm',F,uIn-.090,uIn+.090,zHi-.044,zHi+.044,.043,.014,4,2,false,toTint('ffcc0a','warm'));
    if(m.near)m.patch('amber',F,uIn-.065,uIn+.065,zHi-.028,zHi+.028,.046,.010,3,2,false,toTint('ffe030','amber'));
   }
   // Lower horizontal red LED slit tail lamp.
   m.patch('seal',F,c-.235,c+.235,1.262,1.310,.036,.012,8,2);
   m.patch(s.back?'tail':'redglass',F,c-.220,c+.220,1.270,1.302,.044,.008,8,2);
  }
  // Gangway column: unified dark metallic grey frame around door window + upper
  // kind-rollsign; silver ONLY in the horizontal handrail strip below window
  // (Z=1.73..1.875); clean thin vertical panel seams (no protruding grey posts).
  m.part='gangway-surround';
  if(m.mid)for(const a of both)noseSeam(m,F,a*.388,1.14,3.49,.028,'seam',.007);
  m.patch('white',F,-.385,.385,3.13,3.50,.034,.025,8,3,false,inkB3('505358'));
  // Lower dark metallic grey half of gangway door follows the undercut knots cleanly (flush at d=0.034).
  const gdZ=[1.135,1.16,1.20,1.28,1.36,1.43,1.49];
  m.surface('white',(u,z)=>F(u,z,.034),samples(-.375,.375,m.L(8,5,3)),gdZ,false,true,inkB3('626568'));
  if(m.mid)for(const a of both)noseSeam(m,F,a*.372,1.14,1.49,.038,'seam',.006);
  // Upper dark metallic grey gangway door window frame + bright silver handrail strip below.
  trunkDoor(m,F,{w:.375,b:1.87,t:3.14,d:.024,mat:'white',tint:'505358',rim:'seal',win:[.255,1.93,3.04],handle:0,round:.02});
  m.part='gangway-surround';
  m.patch('tin',F,-.375,.375,1.725,1.875,.034,.006,8,2);
  m.part='front-livery';
  for(const [b,t,c] of [[1.485,1.601,'beb69a'],[1.601,1.638,'2b62b5'],[1.638,1.678,'6a4a3a'],[1.678,1.730,'f0ede4']])
   frontStripe(m,F,-.372,.372,b,t,c,.036);
  if(m.mid){
   m.part='gangway-surround';
   m.rod('polish',F(-.24,1.80,.056),F(.24,1.80,.056),.010,6);
   for(const a of both)m.rod('steel',F(a*.24,1.80,.034),F(a*.24,1.80,.056),.010,5);
   // Formation tag (lower-right of gangway glass, clear of flush zglass=0.036) and bold JR mark.
   m.part='cab-placard';
   m.patch('obsidian',F,.06,.23,1.95,2.04,.046,.01,3,2);
   lettering(m,F,'W30',.145,1.995,.13,.056,.050,'frost');
   railMark(m,F,.94,2.01,.44,.048,.020,'frost');
  }
  // Two-tone fall-prevention hoods flush with body width (Z=1.38..2.45):
  // ~60% rear silver FRP cover + ~40% front matte black rubber cushion,
  // with streamlined lower silver stay hugging the lower corner (Z=1.06..1.40).
  m.part='deflector';
  for(const a of both){
   const p=F(a*1.39,1.90,0),y=a*1.415;
   m.panel('tin',1,p[0]+.09,y,1.915,.170,1.07,.040,.088,.015,m.L(3,2,1));
   m.panel('rubber',1,p[0]+.215,y,1.915,.100,1.05,.040,.076,.016,m.L(3,2,1));
   fallStay(m,F,a,p[0]);
  }
  // Sturdy satin-metallic horizontal bumper shelf (Z=1.055..1.125).
  m.part='step-ledges';
  flange(m,F,W-.05,1.055,1.125,'satin',.058,.014);
 },
 // 225-0: grey shield between the panes, slit lamps on silver cheeks.
 // 225-0, read from Commons JR-Series225-0_U3.jpg scaled on the blind and the
 // bumper line. The glass keeps its former foot, 25 cm lower than on the
 // photograph, because the driver looks through it at 2.66 m.
 f225(m,s,F){
  const slate=paintB3('3f4550'),edge=u=>1.635+.445*map(abs(u),.45,1.375)**1.6;
  m.part='upper-mask';
  const U=samples(-1.40,1.40,m.L(36,22,12));
  m.surface('white',(u,v)=>F(u,mix(edge(u),2.30,v),.016),U,samples(0,1,m.L(5,3,2)),false,true,slate);
  m.patch('white',F,-1.40,1.40,2.30,3.535,.016,[.001,.17],m.L(34,20,10),m.L(10,6,4),false,slate);
  cornerWindows(m,s,F,.440,1.395,2.105,3.485,{wrap:9.14,rt:.17,rb:.13,head:3.19});
  // White, brown and blue lines over an olive field. Past the cheek they climb
  // to the belt of the flank.
  const lines=[[1.330,1.398,1.503,1.653,'a9a387'],[1.398,1.428,1.653,1.691,'3168b4'],[1.428,1.462,1.691,1.736,'7a543c'],[1.462,1.494,1.736,1.804,'f1efe8']];
  for(const [b,t,sb,st,c] of lines){
   frontStripe(m,F,-1.27,1.27,b,t,c,.014);
   for(const a of both)m.surface('white',(u,q)=>{
    const v=Math.max(0,u-1),k=v*v*(3-2*v),z=mix(mix(b,sb,k),mix(t,st,k),q);
    if(u<=1){const f=u*pi*.5,p=F(a*mix(1.24,s.half,sin(f)),z);return [p[0]+.0135*cos(f),p[1]+a*.0135*sin(f),z]}
    return [mix(F(a*s.half,z)[0],s.join,v),a*(radiusAt(s,z)+.0135),z];
   },samples(0,1,m.L(13,7,4)).concat(samples(1,2,m.L(9,5,3)).slice(1)),[0,1],a<0,true,paintB3(c));
  }
  flange(m,F,s.half-.06,1.04,1.17,'satin',.045,.016);
  for(const a of both){
   // Triangular housing: tall at the cheek, a point towards the door.
   m.part='lamps';
   const at=v=>a*mix(.800,1.300,v);
   for(const [mat,d,n] of [['satin',.014,.016],['rubber',.026,.004],['obsidian',.034,-.010]])
    m.ribbon(mat,F,samples(0,1,m.L(18,10,6)),
     v=>[at(v),1.560-.018*sin(v*pi)+.055*(1-v)**6+.05*v**14-n],
     v=>[at(v),1.622+.215*map(v,.03,.90)-.05*v**16+n],d,a<0);
   lens(m,F,a*.945,1.622,.050,.046,s.back?'marker':'warm');
   lens(m,F,a*1.120,1.628,.058,.046,s.back?'marker':'beam');
   lens(m,F,a*1.205,1.755,.040,.044,s.back?'tail':'unlit');
   m.part='deflector';
   fallGuard(m,F,a,1.36,2.36);
   // Bright fin that carries the guard down to the bumper.
   if(m.mid){
    const pts=samples(0,1,8).map(v=>F(a*(1.395-.10*v**1.5),mix(1.50,1.11,v),.085-.03*v));
    m.path('satin',pts,.040,m.L(8,6,4));
   }
  }
  trunkDoor(m,F,{w:.375,b:1.20,t:3.17,d:.036,mat:'white',tint:'3f4550',win:[.285,1.90,3.04],handle:1.72});
  m.part='front-livery';
  m.patch('satin',F,-.362,.362,1.215,1.635,.0505,[.03,.002],6,2);
  for(const [b,t,,,c] of lines.slice(1))frontStripe(m,F,-.362,.362,b,t,c,.053);
  if(m.mid){m.part='bridge-plate';m.patch('white',F,-.27,.27,1.235,1.345,.066,.05,8,3,false,paintB3('a39a8c'));for(const u of [-.2,0,.2])m.patch('gunmetal',F,u-.018,u+.018,1.225,1.285,.072,.004,1,1)}
 },
 // 207-1000 after refurbishment, read from Commons Series-207-1000R-S16_(2022-01-20).jpg:
 // navy apron, a ribbed slate panel about the lamps, orange over white below it.
 f207(m,s,F){
  const navy='18244a',slate=paintB3('43474e'),belts=[[1.190,1.262,navy],[1.262,1.285,'f0eee8'],[1.285,1.322,'f08428'],[1.622,1.925,navy]];
  m.part='upper-mask';
  m.patch('obsidian',F,-1.37,1.37,1.900,3.500,.020,[.04,.13],m.L(30,22,15),m.L(11,8,6));
  cornerWindows(m,s,F,.420,1.355,1.94,3.465,{rt:.11,rb:.06,head:3.17});
  m.part='front-livery';
  m.patch('white',F,-1.34,1.34,3.44,3.637,.012,[.001,.05],m.L(28,18,10),m.L(6,4,2),false,paintB3(navy));
  for(const [b,t,c] of belts)frontStripe(m,F,-1.375,1.375,b,t,c,.014);
  frontStripe(m,F,-1.375,1.375,1.322,1.622,slate,.014);
  for(const a of both){
   const c=a*.965;
   m.part='lamps';
   m.patch('white',F,c-.335,c+.335,1.332,1.608,.024,.006,9,2,false,slate);
   m.patch('seal',F,c-.282,c+.282,1.360,1.572,.032,.024,9,3);
   m.patch('obsidian',F,c-.270,c+.270,1.370,1.562,.038,.020,9,3);
   fogLamp(m,F,a*.790,1.466,.088,.088,.042,s.back,'f08a2c');
   lens(m,F,a*.945,1.466,.046,.042,s.back?'marker':'beam');
   lens(m,F,a*1.135,1.466,.046,.042,s.back?'tail':'unlit');
  }
  m.part='gangway-surround';
  for(const a of both)noseSeam(m,F,a*.412,1.19,3.49,.030,'seal',.012);
  trunkDoor(m,F,{w:.390,b:1.195,t:3.15,d:.030,mat:'gunmetal',win:[.255,1.99,3.02],handle:0});
  m.part='front-livery';
  for(const [b,t,c] of belts)frontStripe(m,F,-.386,.386,b,t,c,.054);
  frontStripe(m,F,-.386,.386,1.322,1.622,slate,.054);
  if(m.near){
   m.part='front-ribs';
   for(let k=0;k<7;k++){const z=1.350+k*.040;
    m.patch('gunmetal',F,-.375,.375,z,z+.006,.056,0,8,1);
    for(const a of both)m.patch('gunmetal',F,a*.52-.10,a*.52+.10,z,z+.006,.016,0,3,1);
   }
  }
  if(m.mid){m.rod('polish',F(-.25,1.885,.066),F(.25,1.885,.066),.013,6);m.part='front-mark';railMark(m,F,.98,2.12,.42,.066,.012);}
  flange(m,F,s.half-.04,1.02,1.180,'satin',.034,.014);
 },
 // 321, read from Commons Series-321-D17_(2021-11-25).jpg: the navy sheet ends in
 // cut corners above a deep lip that opens over the coupler.
 f321(m,s,F){
  const navy=paintB3('16213f'),cut=z=>mix(1.10,1.375,map(z,1.155,1.510));
  m.part='upper-mask';
  const w=z=>1.31+.045*map(z,1.3,3.3);
  m.patch('steel',F,z=>-w(z)-.02,z=>w(z)+.02,1.510,3.530,.012,[0,.15],m.L(30,22,16),m.L(13,9,7));
  m.surface('white',(q,z)=>F(q*Math.min(cut(z),w(z)),z,.020),samples(-1,1,m.L(28,18,10)),[1.155,1.34,1.510,1.77,2.03],false,true,navy);
  m.patch('obsidian',F,z=>-w(z),w,2.02,3.512,.020,[0,.14],28,8);
  cornerWindows(m,s,F,.405,1.325,1.965,3.480,{rt:.13,rb:.05,head:3.18});
  m.part='front-livery';
  for(const [b,t,c] of [[1.238,1.252,'f0eee8'],[1.252,1.292,'f08a34']])
   m.surface('white',(q,z)=>F(q*(cut(z)-.006),z,.030),samples(-1,1,m.L(28,18,10)),[b,t],false,true,paintB3(c));
  m.part='lamps';
  for(const a of both){
   const c=a*.905;
   m.patch('seal',F,c-.332,c+.332,1.302,1.474,.028,.022,10,3);
   m.patch('obsidian',F,c-.322,c+.322,1.311,1.465,.034,.018,10,3);
   fogLamp(m,F,a*.675,1.388,.195,.130,.038,s.back);
   rectangularLight(m,F,a*.910,1.388,.205,.142,.038,s.back?'marker':'warm');
   lens(m,F,a*1.130,1.388,.046,.038,s.back?'tail':'unlit');
  }
  trunkDoor(m,F,{w:.380,b:1.165,t:3.12,d:.032,mat:'white',tint:'16213f',win:[.275,1.965,3.03],handle:0});
  if(m.mid){m.rod('gunmetal',F(-.25,1.845,.066),F(.25,1.845,.066),.013,6);m.part='front-mark';railMark(m,F,.96,2.16,.44,.066,.012)}
  for(const [b,t,c] of [[1.238,1.252,'f0eee8'],[1.252,1.292,'f08a34']])frontStripe(m,F,-.376,.376,b,t,c,.060);
  // Projecting lip under the face.
  flange(m,F,s.half-.03,.990,1.145,'tin',.075,.018);
  if(m.mid){m.part='lip-gap';m.patch('well',F,-.345,.345,.985,1.120,.080,.012,8,2)}
 },
 // 311: ivory face, separate wrap-round panes and a hooded door.
 f311(m,s,F){
  cornerWindows(m,s,F,.470,1.425,2.000,3.460,{wrap:9.16,rt:.10,rb:.09,head:3.10});
  for(const a of both)m.patch('panel',F,a*.95-.44,a*.95+.44,2.03,2.13,.058,[.06,.01],12,2);
  m.part='front-livery';
  beltAll(m,s,F,1.665,1.868,'ee7326',.012);
  for(const a of both){
   trunkLamps(m,s,F,a,{u:.960,z:1.767,w:.47,h:.150,out:false,d:.020,frame:'obsidian'});
   m.part='step-ledges';
   m.patch('porcelain',F,a*.84-.275,a*.84+.275,1.135,1.215,.055,.012,10,2);
   m.surface('frost',(u,d)=>F(u,1.215,d),samples(a*.84-.27,a*.84+.27,8),[0,.055]);
  }
  trunkDoor(m,F,{w:.385,b:1.19,t:3.10,d:.040,mat:'porcelain',win:[.235,2.02,2.94],round:.09,handle:0});
  if(m.mid){m.patch('steel',F,.262,.328,1.905,1.965,.060,.010,3,2);m.rod('polish',F(.316,1.935,.076),F(.190,1.935,.076),.011,6)}
  m.part='front-livery';frontStripe(m,F,-.378,.378,1.665,1.868,'ee7326',.055);
  hungBellows(m,F,{w:.486,b:1.105,t:3.125,r:.12,d:.165,rubber:true,metal:paintB3('8f9294'),cloth:paintB3('a9a69f'),lugs:false});
  m.part='bridge-plate';
  m.patch('satin',F,-.300,.300,1.205,1.375,.060,[.01,.08],8,3);
 },
 // 185: cream pressed end with a green collar and a lit headmark.
 f185(m,s,F){
  m.part='quarter-light';
  for(const a of both)for(const [mat,g,d] of [['seal',0,.008],['windscreen',.025,.012]])
   m.surface(mat,(x,z)=>[x,a*(radiusAt(s,z)+d),z],[8.54+g,8.82-g],[2.52+g,3.08-g],a>0);
  m.part='screen-frame';
  m.patch('gunmetal',F,-1.40,1.40,2.345,3.355,.016,.05,30,6);
  for(const a of both){
   m.patch('seal',F,a*.715-.68,a*.715+.68,2.365,3.335,.028,.04,16,6);
   m.patch('windscreen',F,a*.715-.655,a*.715+.655,2.39,3.31,.040,.03,16,6);
   wrapPane(m,s,F,a,1.26,2.38,3.32,9.06,.05,.012);
  }
  m.patch('rubber',F,-.050,.050,2.36,3.34,.046,0,3,6);
  m.part='front-livery';
  beltAll(m,s,F,2.07,2.32,'23643c',.012);
  beltAll(m,s,F,1.030,1.120,'23643c',.012);
  m.part='front-mark';
  for(const a of both){
   // Winged arrow: two wings narrowing outward, with a red keel.
   m.ribbon('bright',F,samples(0,.31,m.L(8,5,3)).map(v=>a*v),u=>[u,2.075+.62*abs(u)],u=>[u,Math.max(2.175+.31*abs(u),2.077+.62*abs(u))],.040,a<0);
   m.ribbon('white',F,samples(0,.15,m.L(6,4,3)).map(v=>a*v),u=>[u,2.100+.62*abs(u)],u=>[u,Math.max(2.160+.25*abs(u),2.101+.62*abs(u))],.046,a<0,paintB3('8f4a34'));
  }
  m.part='headmark';
  m.patch('polish',F,-.375,.375,1.455,1.990,.024,.045,9,5);
  m.patch('seal',F,-.350,.350,1.480,1.965,.034,.035,9,5);
  const lit=(l,r,b,t,c,d=.040)=>m.patch('white',F,l,r,b,t,d,.004,5,3,false,paintB3(c));
  lit(-.335,.335,1.785,1.950,'c02a2c');lit(-.335,.335,1.495,1.785,'22508c');
  if(!s.back){
   // Dancer in profile, chin on the hand, over the dark sea.
   const oval=(u,z,rx,rz,c,d)=>m.ribbon('white',F,samples(-1,1,m.L(12,8,5)).map(v=>u+rx*sin(v*pi/2)),x=>[x,z-rz*sqrt(Math.max(0,1-((x-u)/rx)**2))],x=>[x,z+rz*sqrt(Math.max(0,1-((x-u)/rx)**2))],d,false,paintB3(c));
   for(const [u,z] of [[-.25,1.72],[.24,1.73],[.29,1.55]])oval(u,z,.045,.012,'8fb6d8',.044);
   m.ribbon('white',F,samples(-.24,.20,m.L(10,6,4)),u=>[u,1.497],u=>[u,1.505+.085*Math.exp(-(((u+.02)/.13)**2))],.046,false,paintB3('c8463f'));
   oval(.035,1.690,.110,.082,'1b1d26',.047);oval(-.030,1.655,.072,.078,'f1dfc9',.050);
   m.ribbon('white',F,samples(-.20,-.02,m.L(6,4,3)),u=>[u,1.560-.10*(u+.11)],u=>[u,1.592-.10*(u+.11)],.052,false,paintB3('f1dfc9'));
   oval(.10,1.750,.038,.026,'d8b04a',.052);
   lettering(m,F,'踊り子',0,1.868,.52,.125,.048,'snow');
  }else lit(-.335,.335,1.495,1.950,'e8e6dc',.044);
  for(const a of both){
   m.part='lamps';
   m.patch('edge',F,a*.88-.315,a*.88+.315,1.600,1.905,.022,.03,9,3);
   m.patch('satin',F,a*.88-.290,a*.88+.290,1.622,1.883,.034,.024,9,3);
   m.patch('seal',F,a*.88-.270,a*.88+.270,1.640,1.865,.040,.02,9,3);
   for(const v of both)lens(m,F,a*.88+v*.135,1.752,.090,.045,s.back?'marker':'warm');
   m.rod('white',F(a*1.02,1.375,.0),F(a*1.02,1.375,.040),.098,m.L(20,12,7),.098,s.tone);
   lens(m,F,a*1.02,1.375,.066,.040,s.back?'tail':'redglass');
   m.part='step-ledges';
   m.patch('white',F,a*.80-.30,a*.80+.30,1.475,1.510,.045,.01,8,1,false,s.tone);
  }
  m.part='typhon';
  m.patch('edge',F,-.225,.225,1.245,1.415,.014,.02,5,3);
  if(m.mid)for(let k=0;k<5;k++)m.patch('white',F,-.21,.21,1.257+k*.031,1.273+k*.031,.026,.002,5,1,false,s.tone);
  if(m.mid){
   m.part='jumper-hoses';
   const p=F(.62,1.05,.03);
   m.path('tar',[[p[0],p[1],1.05],[p[0]+.09,p[1],.86],[p[0]+.08,p[1]-.03,.62],[p[0]+.05,p[1]-.10,.50],[p[0],p[1]-.17,.62],[p[0]-.05,p[1]-.17,.80]],.034,8);
   lettering(m,F,'B5',-1.16,3.03,.14,.06,.052,'frost');
  }
 },
 // E257-2000, scaled from straight-on photographs: a shallow windscreen high
 // on the nose, blue line under it, a deep shield and a broad LED panel.
 e257(m,s,F){
  m.part='upper-mask';
  const edge=s.id==='E257T'?
   [[1.124,.78],[1.45,.79],[1.54,.84],[1.69,.991],[1.89,1.203],[2.07,1.317],[2.29,1.365],[2.65,1.355],[3.13,1.322],[3.28,1.288],[3.38,1.217],[3.47,1.095],[3.535,.91]]:
   [[1.17,.795],[1.48,.795],[1.60,.89],[1.70,.985],[1.82,1.10],[1.943,1.225],[2.10,1.315],[2.30,1.385],[2.60,1.392],[3.18,1.335],[3.56,1.15]];
  const w=z=>{for(let i=1;i<edge.length;i++)if(z<=edge[i][0])return mix(edge[i-1][1],edge[i][1],map(z,edge[i-1][0],edge[i][0]));return edge[edge.length-1][1]};
  const Z=[1.175,1.30,1.48,1.54,1.60,1.70,1.82,1.8849,1.943,2.10,2.20,2.30,2.45,2.60,2.80,3.0,3.18,3.28,3.38,3.47,3.535];
  m.surface(s.id==='E257T'?'panel':'obsidian',(q,z)=>F(q*w(z),z,.018),samples(-1,1,m.L(34,20,10)),s.id==='E257T'?[1.124,...Z]:Z);
  m.patch('seal',F,z=>-w(z)+.03,z=>w(z)-.03,2.455,3.195,.028,[.03,.06],32,8);
  m.patch('windscreen',F,z=>-w(z)+.052,z=>w(z)-.052,2.478,3.172,.040,[.03,.05],32,8);
  if(m.mid){
   m.patch('seal',F,-1.215,1.215,1.940,1.948,.0235,0,24,1);
   m.patch('seal',F,-.93,.93,2.168,2.200,.034,.012,18,1);
  }
  if(m.near){
   // Crisp panel seam lines along the nose creases & shield perimeter (LOD0 only).
   panelSeam(m,F,-1.32,1.32,2.305,2.305,.024,.006);
   panelSeam(m,F,-1.22,1.22,1.944,1.944,.025,.006);
   panelSeam(m,F,-.79,.79,1.178,1.178,.021,.007);
   for(const a of both)
    m.surface('seam',(v,z)=>F(a*(w(z)+mix(-.004,.006,v)),z,.020),[0,1],[1.175,1.48,1.70,1.943,2.30,3.18,3.52],a<0);
  }
  m.part='front-livery';
  if(!s.azusa&&s.id!=='E257T')m.patch('white',F,z=>-w(z)+.004,z=>w(z)-.004,2.315,2.448,.030,0,32,2,false,paintB3('0e76a8'));
  if(s.id==='E257T'){
   m.patch('white',F,z=>-w(z)+.008,z=>w(z)-.008,2.319,2.446,.037,0,32,2,false,paintB3('008ac0'));
   m.patch('visor',F,-1.243,1.243,2.994,3.151,.047,.022,34,4);
   m.part='wipers';
   m.patch('rubber',F,-.012,.012,2.48,3.167,.067,0,2,8);
   m.part='front-livery';
   const chin=paintB3('105675');
   m.surface('white',(q,z)=>F(q*1.455,z,.035),samples(-1,1,m.L(44,26,16)),[.982,1.045,1.12],false,true,chin);
   for(const a of both)m.surface('white',(k,z)=>{
    const p=F(a*1.455,z,.035);
    return [mix(p[0],9.04,k),a*mix(1.455,radiusAt(s,z)+.005,k),z];
   },[0,.5,1],[.982,1.045,1.12],a<0,true,chin);
  }
  // Continuous peninsula-blue chin lip with only a narrow cutout right above the coupler head.
  for(const a of both)m.surface('white',(q,z)=>F(a*mix(.26,1.462,q),z,.012),samples(0,1,m.L(18,10,6)),[.985,1.05,1.105],a<0,true,paintB3(s.azusa?'eceeed':'0b5c8a'));
  m.patch('seal',F,-.26,.26,.985,1.105,.010,0,6,2);
  m.part='destination';
  m.patch('gunmetal',F,-.590,.590,1.488,1.938,.028,.012,12,4);
  m.patch('seal',F,-.572,.572,1.505,1.921,.034,.010,12,4);
  m.patch('screen',F,-.548,.548,1.628,1.900,.040,.008,12,4);
  if(m.near){
   // Fine framing around the central LED headmark glass.
   panelSeam(m,F,-.580,.580,1.930,1.930,.036,.005);
   panelSeam(m,F,-.580,.580,1.496,1.496,.036,.005);
   for(const a of both)for(const z of [1.525,1.902])washer(m,F,a*.558,z,.036,.006,'cast');
  }
  if(s.azusa){
   if(!s.back)lettering(m,F,'AZUSA',0,1.765,.70,.165,.048,'lime',false,m.near);
   m.part='front-mark';
   for(const [u,z,c] of [[-1.06,2.165,'e8b81c'],[-1.13,2.095,'c8447a'],[-.99,2.095,'2f9e8f'],[-1.06,2.025,'3a78c2']])m.patch('white',F,x=>u-.062+abs(x-z)*.9,x=>u+.062-abs(x-z)*.9,z-.062,z+.062,.034,0,2,4,false,paintB3(c));
   if(m.mid){lettering(m,F,'E257',-.76,2.045,.30,.085,.034,'snow');if(m.near)lettering(m,F,'SERIES',-.81,2.130,.19,.038,.034,'snow')}
  }else if(!s.back){
   lettering(m,F,'踊り子',.135,1.765,.64,.160,.048,'tail',false,m.near);
   // Slender diagonally leaning Odoriko dancer icon beside the lettering.
   m.patch('tail',F,-.465,-.405,1.812,1.838,.048,.010,3,2);
   m.patch('tail',F,-.430,-.375,1.775,1.812,.048,.008,3,2);
   m.patch('tail',F,-.485,-.420,1.770,1.792,.048,.006,2,1);
   m.patch('tail',F,-.405,-.335,1.736,1.776,.048,.010,3,2);
   m.patch('tail',F,-.380,-.295,1.702,1.738,.048,.012,3,2);
  }
  m.part='lamps';
  m.patch('gunmetal',F,-.190,.190,3.252,3.418,.022,.080,9,5);
  m.patch('seal',F,-.168,.168,3.268,3.402,.028,.064,9,5);
  for(const a of both){
   if(!s.back){
    rectangularLight(m,F,a*.070,3.335,.106,.070,.036,'led');
    if(m.near){
     m.patch('snow',F,a*.070-.034,a*.070+.034,3.314,3.356,.042,.016,4,2);
     m.patch('polish',F,a*.070-.048,a*.070+.048,3.362,3.370,.040,.004,3,1);
    }
   }else{
    m.patch('gunmetal',F,a*.070-.054,a*.070+.054,3.300,3.370,.033,.014,4,2);
    m.patch('visor',F,a*.070-.044,a*.070+.044,3.308,3.362,.038,.012,4,2);
   }
  }
  // Slanted wedge LED lamp units: flat top, tapered inner point, 4 upper head + 4 lower tail LEDs.
  const lens4=s.id==='E257T'?[[-1,1.60,1.820],[-.42,1.565,1.824],[-.05,1.532,1.795],[.55,1.497,1.645],[1,1.493,1.531]]:[[-1,1.625,1.795],[-.42,1.585,1.790],[-.05,1.555,1.760],[.55,1.522,1.655],[1,1.512,1.545]];
  for(const a of both){
   const at=(k,i)=>{for(let n=1;n<lens4.length;n++)if(k<=lens4[n][0])return mix(lens4[n-1][i],lens4[n][i],map(k,lens4[n-1][0],lens4[n][0]));return lens4[4][i]};
   const u=k=>a*mix(1.392,.925,(k+1)/2),K=samples(-1,1,m.L(16,10,6));
   for(const [mat,d,g] of [['satin',.016,.022],['obsidian',.026,0]])
    m.surface(mat,(k,v)=>F(u(k)-a*k*g*.8,mix(at(k,1)-g,at(k,2)+g,v),d),K,[0,.5,1],a>0);
   if(s.back&&m.near){
    // Subtle warm red reflector glow behind lit rear tail cluster.
    m.surface('redglass',(k,v)=>F(a*mix(1.31,1.03,k),mix(1.622,1.695,v),.030),samples(0,1,6),[0,1],a>0);
   }
   const cell=(p,z,mat,lit)=>{
    if(m.near){
     m.patch(lit?'edge':'gunmetal',F,a*p-.027,a*p+.027,z-.024,z+.024,.032,.010,2,2);
     m.patch('obsidian',F,a*p-.023,a*p+.023,z-.020,z+.020,.035,.008,2,2);
     const r=lit?.022:.018;
     m.patch(mat,F,a*p-r,a*p+r,z-r*.86,z+r*.86,.039,.007,2,2);
    }else m.patch(mat,F,a*p-.024,a*p+.024,z-.021,z+.021,.036,.008,2,2);
   };
   if(s.azusa){
    // The first sets carry one big reflector lamp and a small fog lamp.
    lens(m,F,a*1.265,1.690,.072,.040,s.back?'visor':'warm');
    lens(m,F,a*1.115,1.655,.045,.040,s.back?'visor':'beam');
    if(s.back)for(let k=0;k<3;k++)cell(1.065-k*.050,1.612-k*.016,'tail',true);
    continue;
   }
   for(let k=0;k<4;k++)cell(1.315-k*.062,1.735-k*.006,s.back?'visor':'led',!s.back);
   for(let k=0;k<4;k++)cell(1.270-k*.062,1.672-k*.008,s.back?'tail':'unlit',!!s.back);
   if(m.near){
    m.surface(s.back?'gunmetal':'edge',(k,v)=>F(u(k),mix(at(k,2)-.008,at(k,2)+.004,v),.030),samples(-.92,.45,6),[0,1],a>0);
    washer(m,F,a*1.372,1.775,.026,.005,'steel');
    washer(m,F,a*.985,1.555,.026,.005,'steel');
   }
  }
  if(s.azusa&&m.mid){m.part='front-mark';railMark(m,F,.84,2.045,.44,.034,.013)}
  if(m.near&&!s.azusa){
   m.part='front-lettering';
   lettering(m,F,'SERIES E257',.965,2.125,.47,.068,.032,'frost');
   lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.965,2.062,.47,.024,.032,'frost');
   for(let k=0;k<5;k++)m.patch('frost',F,.600,.705,2.058+k*.022,2.070+k*.022,.032,0,2,1);
  }
  if(m.mid){m.part='cab-placard';lettering(m,glazingPlane(F,s),'NA-10',-1.08,3.085,.25,.058,.052,'frost')}
  // The white cheeks swell out over the blue lip and roll under it.
  m.part='upper-mask';
  for(const a of both)m.surface('white',(q,z)=>{const k=map(z,1.105,1.19)*(1-map(z,1.21,1.44));return F(a*mix(.815,1.470,q),z,.004+.034*smooth(k)*map(q,0,.25))},
   samples(0,1,m.L(20,12,6)),samples(1.105,1.44,m.L(9,6,3)),a<0,true,s.tone);
  m.part='quarter-light';
  // Flush trapezoidal cab side window seated cleanly on the flat white cheek ahead of crew door.
  for(const a of both)for(const [mat,g,d] of [['seal',0,.004],['windscreen',.020,.007]])
   m.surface(mat,(k,v)=>{const x=mix(8.22+g,8.76-g,k),z=mix(mix(2.52,2.24,map(k,.22,1))+g,2.90-g,v);return [x,a*(radiusAt(s,z)+d),z]},[0,.22,.55,.80,1],samples(0,1,5),a>0);
  if(m.mid)for(const a of both)m.surface('seal',(k,v)=>{const x=mix(8.46,8.485,k),z=mix(2.41,2.88,v);return [x,a*(radiusAt(s,z)+.009),z]},[0,1],samples(0,1,4),a>0);
 },
 // 215: tall white end, black visor and the maroon door.
 f215(m,s,F){
  m.part='upper-mask';
  m.patch('obsidian',F,-1.40,1.40,2.395,3.555,.018,[.17,.26],34,10);
  cornerWindows(m,s,F,.405,1.385,2.420,3.525,{wrap:9.02,rt:.24,rb:.15,head:3.19});
  m.part='gangway-surround';
  m.patch('shade',F,-.400,.400,1.070,3.545,.026,.02,9,10);
  m.patch('white',F,-.380,.380,1.085,2.790,.040,[.05,.012],9,8,false,paintB3('76324f'));
  m.patch('panel',F,-.380,.380,2.765,3.535,.040,.02,9,4);
  m.patch('windscreen',F,-.345,.345,2.800,3.190,.052,.03,8,4);
  if(m.mid){
   for(const a of both){noseSeam(m,F,a*.372,1.11,3.50,.050,'seam',.006);for(const z of [1.3,1.9,2.5])washer(m,F,a*.34,z,.048,.011,'steel')}
   m.part='front-mark';
   for(let k=0;k<3;k++)m.tri('snow',F(.10+k*.075,2.60,.050),F(.165+k*.075,2.60,.050),F(.165+k*.075,2.695,.050));
   m.part='step-ledges';
   for(const a of both){m.rod('white',F(a*.78,2.16,.050),F(a*1.06,2.16,.050),.013,6);m.patch('white',F,a*.93-.17,a*.93+.17,1.225,1.250,.050,.008,6,1)}
  }
  m.part='lamps';
  m.patch('seal',F,-.330,.330,3.315,3.460,.050,.03,8,2);
  for(let k=-1;k<2;k++){m.patch('edge',F,k*.205-.094,k*.205+.094,3.328,3.448,.054,.022,5,3);rectangularLight(m,F,k*.205,3.388,.215,.135,.058,s.back?'marker':'warm')}
  for(const a of both){
   m.patch('seal',F,a*1.02-.17,a*1.02+.17,1.035,1.090,.020,.012,8,2);
   m.patch(s.back?'tail':'unlit',F,a*1.02-.155,a*1.02+.155,1.046,1.079,.028,.008,8,1);
  }
 },
 // E231-1000: metal frame round a recessed black pane; lamps at the foot.
 e231(m,s,F){
  m.part='upper-mask';
  const w=z=>1.255+.045*map(z,1.85,2.6)-.05*map(z,2.9,3.5);
  m.patch('edge',F,z=>-w(z)-.03,z=>w(z)+.03,1.815,3.535,.014,[.10,.16],32,12);
  m.patch('obsidian',F,z=>-w(z),w,1.842,3.508,.024,[.09,.15],32,12);
  m.patch('panel',F,z=>-w(z)+.03,z=>w(z)-.03,3.165,3.475,.040,[.02,.12],26,3);
  m.part='front-livery';
  if(s.canary)beltAll(m,s,F,1.462,1.782,s.canary===true?'f6cf1f':s.canary,.012);
  if(s.lime)beltAll(m,s,F,1.700,1.782,s.lime,.016);
  else if(!s.canary){
   beltAll(m,s,F,1.632,1.782,'ee7f2a',.012);
   beltAll(m,s,F,1.425,1.622,'1f9a5c',.012);
  }
  if(m.mid){m.part='front-mark';railMark(m,F,.86,1.468,.52,.026,.013)}
  m.part='lamps';
  m.patch('edge',F,-1.265,1.265,1.150,1.385,.020,.05,28,3);
  m.patch('obsidian',F,-1.240,1.240,1.172,1.365,.030,.04,28,3);
  for(const a of both){
   // The commuter version has all its lamps in the slot under the band.
   // B901: rounded warm headlight within the dark recess. Keep the
   // separate outer tail light and switch both with the existing end role.
   if(s.id==='S2319'){
    rectangularLight(m,F,a*1.06,1.268,.152,.107,.042,s.back?'tail':'obsidian');
    lens(m,F,a*.80,1.268,.084,.050,s.back?'obsidian':'warm',.82);
    continue;
   }
   if(s.id==='S231'||s.id==='J231'||s.id==='S2095'||s.id==='K2095'){
    rectangularLight(m,F,a*1.06,1.268,.152,.107,.042,s.back?'tail':'redglass');
    rectangularLight(m,F,a*.885,1.268,.17,.13,.042,s.back?'marker':'beam');
    continue;
   }
   if(s.canary){
    lens(m,F,a*1.06,1.268,.054,.042,s.back?'tail':'redglass');
    lens(m,F,a*.885,1.268,.062,.042,s.back?'marker':'beam');
    continue;
   }
   m.patch('shade',F,a*.95-.20,a*.95+.20,1.195,1.342,.038,.02,8,2);
   rectangularLight(m,F,a*.95,1.268,.300,.110,.042,s.back?'tail':'redglass');
   lens(m,F,a*1.02,3.352,.050,.050,s.back?'marker':'beam');
  }
  if(!s.beacons){
   m.part='roof';
   for(const [a,r,h] of [[-.50,.040,.24],[.62,.050,.20]]){const z=s.roof-.06;m.rod('gunmetal',[8.72,a,z],[8.72,a,z+h],r,m.L(12,8,6))}
  }
  m.part='chin';
  m.patch('satin',F,-1.30,1.30,1.02,1.045,.02,.006,24,1);
 },
 // E231-1000 suburban (Shonan): glossy silver FRP, sleek full-height black mask,
 // compact upper round headlamps aligned with LED sign, zero-gap Shonan belt, dark smoked tail slot.
 e231_1000(m,s,F){
  m.part='upper-mask';
  const w=z=>1.258+.018*map(z,1.85,2.60)-.042*map(z,3.05,3.50);
  m.patch('edge',F,z=>-w(z)-.018,z=>w(z)+.018,1.835,3.512,.014,[.09,.14],32,12);
  m.patch('obsidian',F,z=>-w(z),w,1.850,3.495,.024,[.08,.13],32,12);
  m.patch('panel',F,z=>-w(z)+.028,z=>w(z)-.028,3.135,3.470,.034,[.015,.10],26,3);
  m.patch('seal',F,-.425,.425,3.195,3.435,.040,.024,10,2);
  m.patch('screen',F,-.405,.405,3.210,3.420,.043,.016,10,2);
  m.part='lamps';
  for(const a of both){
   m.patch('shade',F,a*.92-.068,a*.92+.068,3.242,3.378,.036,.058,6,3);
   if(!s.back){
    lens(m,F,a*.92,3.310,.048,.040,'beam');
   }else{
    m.patch('seal',F,a*.92-.056,a*.92+.056,3.254,3.366,.040,.052,6,3);
    m.patch('visor',F,a*.92-.046,a*.92+.046,3.264,3.356,.043,.044,6,3);
    if(m.mid)m.patch('gunmetal',F,a*.92-.022,a*.92+.022,3.288,3.332,.045,.020,4,2);
   }
  }
  m.part='cab-placard';
  m.patch('seal',F,-1.075,-.765,2.032,2.128,.044,.012,5,2);
  m.patch('screen',F,-1.060,-.780,2.044,2.116,.048,.008,5,2);
  if(!s.back&&m.mid)lettering(m,F,'1842E',-.920,2.080,.240,.054,.053,'tail');
  if(m.mid){
   m.patch('frost',F,-1.085,-.855,2.202,2.298,.044,.008,4,2);
   m.patch('panel',F,-1.076,-.864,2.210,2.290,.048,.006,4,2);
   lettering(m,F,'S-13',-.970,2.250,.175,.056,.053,'snow');
  }
  m.part='front-livery';
  beltAll(m,s,F,1.65,1.78,'f58b1c',.0045);
  beltAll(m,s,F,1.47,1.65,'1a9d59',.0045);
  if(m.mid){m.part='front-mark';railMark(m,F,.86,1.495,.52,.014,.0125)}
  m.part='lamps';
  m.patch('edge',F,-1.320,1.320,1.200,1.440,.016,.036,28,3);
  m.patch('obsidian',F,-1.295,1.295,1.218,1.422,.024,.028,28,3);
  for(const a of both){
   const u=a*1.01;
   m.patch('edge',F,u-.220,u+.220,1.235,1.405,.029,.018,8,2);
   m.patch('seal',F,u-.210,u+.210,1.243,1.397,.033,.014,8,2);
   m.patch('obsidian',F,u-.196,u+.196,1.253,1.387,.036,.010,8,2);
   if(s.back){
    m.patch('seal',F,u-.098,u+.098,1.264,1.376,.039,.014,5,2);
    m.patch('tail',F,u-.088,u+.088,1.272,1.368,.042,.010,5,2);
   }else{
    m.patch('shade',F,u-.102,u+.102,1.264,1.376,.038,.014,5,2);
    m.patch('unlit',F,u-.088,u+.088,1.272,1.368,.040,.010,5,2);
   }
  }
  m.part='chin';
  m.patch('satin',F,-1.30,1.30,1.07,1.10,.014,.006,24,1);
  if(m.mid){
   m.part='step-ledges';
   for(const a of both){
    const p=F(a*1.08,1.07,.032);
    m.box('frost',p[0],p[1],p[2],.11,.16,.052);
    if(m.near)m.box('tar',p[0]+.012,p[1],p[2]+.028,.085,.14,.009);
   }
  }
 }
};
const trunkWipers={
 f221:[[1.05,1.915],[.66,2.24],[.54,2.64]],f223:[[.93,2.04],[.68,2.20],[.60,2.74]],f225:[[.76,2.06],[.62,2.24],[.58,2.78]],
 f207:[[.97,1.895],[1.15,2.16],[1.285,2.60]],f321:[[.98,1.845],[.70,2.20],[.56,2.66]],f311:[[.88,2.10],[.64,2.24],[.57,2.72]],
 f215:[[1.02,2.33],[.88,2.45],[.74,2.70]],e2575:[[.78,2.36],[.92,2.52],[1.12,3.02]],m50:[[.62,2.22],[.72,2.40],[.88,2.78]]};
function trunkFace(m,s,F){
 trunkFronts[s.front](m,s,F);
 m.part='wipers';
 const w=trunkWipers[s.front],hiW=!!(m.near&&hiCfg(s,'wipers'));
 if(s.wipers){
  if(Array.isArray(s.wipers)){
   for(const [base,mid,tip,d=.08,pair=true] of s.wipers)wiper(m,F,base,mid,tip,d,pair,hiW);
  }else{
   const {sym,extra,d=.08,pair=true}=s.wipers;
   if(sym)for(const a of both)wiper(m,F,...sym.map(([u,z])=>[a*u,z]),d,pair,hiW);
   if(extra)for(const [base,mid,tip,ed=d,ep=pair] of extra)wiper(m,F,base,mid,tip,ed,ep,hiW);
  }
 }else if(s.front==='e259'){/* wipers lie on the dome */}
 else if(['m05','m07','m15','kq'].includes(s.front)){
  // One long arm in front of the driver, parked aslant.
  const z={m05:2.12,m07:2.01,m15:1.99,kq:2.15}[s.front];
  if(s.front==='m15')wiper(m,F,[.60,1.905],[.735,2.07],[1.075,2.47],.085,true,hiW);
  else wiper(m,F,[.86,z],[.72,z+.16],[.34,z+.80],.085,true,hiW);
  if(s.front==='kq')wiper(m,F,[-.70,z],[-.80,z+.16],[-1.02,z+.72],.085,true,hiW);
 }else
 if(w)for(const a of both)wiper(m,F,...w.map(([u,z])=>[a*u,z]),.085,true,hiW);
 else if(s.front==='f185')for(const a of both){wiper(m,F,[a*1.02,2.32],[a*.86,2.40],[a*.50,2.46],.07,true,hiW);wiper(m,F,[a*.52,2.32],[a*.36,2.40],[a*.12,2.46],.07,true,hiW)}
 else{
  const z=({e257:2.475,x383:1.94,x7000:2.06,x285:2.35,e259:2.83})[s.front]||1.90;
  for(const u of z>2?[-.62,.02,.90]:[-.55,.10,.98])wiper(m,F,[u,z],[u-.16,z+.08],[u-.62,z+.11],.075,true,hiW);
 }
 if(s.front==='e217')return e217Skirt(m,s);
 if(s.front==='x251'){
  const P=frameSkirt(m,s,{t:.99,b:.245,W:1.397,low:1.196,knee:.93,x:9.844,gap:0,bar:.594,post:.41,slant:.012,tone:'23968f',rake:.14,lip:.26,noJumpers:true});
  if(m.mid){
   m.patch('seam',P,-.006,.006,.25,.59,.006,0,1,3);
   for(const a of both){
    m.patch('seam',P,a*.89-.20,a*.89+.20,.57,.834,.009,.022,8,3);
    m.patch('white',P,a*.89-.19,a*.89+.19,.58,.824,.013,.016,8,3,false,paintB3('23968f'));
   }
  }
  return;
 }
 if(s.front==='e257'||s.front==='e257u')return e257Skirt(m,s);
 if(s.front==='e259')return e259Skirt(m,s);
 if(s.front==='e353')return e353Skirt(m,s);
 if(s.front==='x7000'){
  m.part='pilot';
  // Blue tub over a separate grey plough, Commons Chizu-Express-HOT7000_(2022-01-19).jpg.
  const rows=[[.335,.50,9.50],[.43,.84,9.66],[.56,1.07,9.79],[.68,1.18,9.87],[.79,1.26,9.95],[.89,1.30,9.95],[.975,1.27,9.73]];
  const point=(q,i)=>{const [z,w,x]=rows[i];return [x-.32*q*q-.24*q**8,w*q,z]},Z=rows.map((_,i)=>i),blue=paintB3('2151b9');
  m.surface('white',point,samples(-1,1,m.L(28,14,8)),Z,false,true,blue);
  for(const a of both)m.surface('white',(k,i)=>{const [x,y,z]=point(a,i);return [mix(x,mix(9.02,8.68,map(z,.56,.89)),k),y,z]},[0,1],Z,a<0,true,blue);
  const plough=paintB3('666a6f');
  m.surface('white',(u,z)=>[9.50-.30*(u/1.07)**2+.10*(1-map(z,.17,.40)),u,z],samples(-1.07,1.07,m.L(16,8,5)),[.17,.27,.40],false,true,plough);
  if(m.near){
   const E=(q,i)=>{const p=point(q,i);return [p[0]+.004,p[1],p[2]]};
   for(const a of both)m.path('seam',[E(a*.50,6),E(a*.51,5),E(a*.50,4),E(a*.46,3),E(a*.42,2),E(a*.38,1),E(a*.34,0)],.005,5);
  }
  return;
 }
 if(s.front==='f185')return frameSkirt(m,s,{t:.99,b:.275,W:1.275,low:1.20,x:9.66,gap:0,bar:.53,post:1.06,tone:'2b2e32'});
 if(s.bareFoot){
  m.box('well',9.235,0,.721,.231,2.318,.656);m.box('under',9.29,0,.942,.46,2.34,.102);
  coupling(m,9.964,.843,false,s.back,false);
  if(m.mid){m.part='pilot';for(const a of both){m.panel('bogie',0,9.58,a*.54,.80,.14,.22,.10,.05);m.rod('tar',[9.60,a*.78,.92],[9.72,a*.80,.50],.030,8);m.box('steel',9.40,a*.72,.36,.05,.10,.30)}}
  return;
 }
 if(s.guard||guards[s.front])return guardOf(m,s,s.guard?Object.assign({},guards[s.front],s.guard):guards[s.front]);
 trunkSkirt(m,s,s.skirt);
 if(s.front==='f215'&&m.mid){m.part='pilot';for(let k=0;k<6;k++)m.box('gunmetal',9.735,-.92,.58+k*.045,.03,.22,.018)}
}
