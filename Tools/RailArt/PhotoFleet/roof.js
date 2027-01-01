function airUnit(m,s,x,l,style){
 if(s.id==='W285'){
  // Recessed low-profile cooler on the high double-deck roof.
  m.part='air-conditioning';
  m.panel('roof',2,x,0,s.roof+.022,l,1.65,.118,.196,.038,m.L(5,3,2));
  for(const side of both){
   m.box('grill',x,side*.82,s.roof+.057,l-.25,.025,.078);
   if(m.near)for(let i=-7;i<=7;i++)
    m.box('satin',x+i*.09,side*.838,s.roof+.057,.012,.012,.086);
  }
  return;
 }
 if(['W221','U223','W225','W207','W321'].includes(s.id)&&!m.near){
  m.part='air-conditioning';
  m.panel('satin',2,x,0,s.roof+.085,l,1.82,.25,.23,.06,m.L(4,2,1));
  if(m.mid)for(const a of both)m.box('grill',x,a*.915,s.roof+.12,l-.98,.02,.10);
  return;
 }
 const h=s.roof;
 if(s.id==='C373'&&!m.near){
  m.part='air-conditioning';
  m.box('satin',x,0,h+.115,l-1.14,1.80,.29);
  for(const a of both){
   m.surface('white',(t,u)=>[x+a*(l/2-.62+.62*t),.9*sin(u),h-.03+.32*cos(u)*(1-.72*t)],
    [0,1],samples(-pi/2,pi/2,m.L(12,6,3)),a<0,true,paintB3('e2e3df'));
   if(m.mid)m.box('grill',x,a*.905,h+.13,l-1.35,.018,.14);
  }
  return;
 }
 if(style==='wau705'){
  // JR West WAU705: prominent white FRP arched end domes (~3.89-3.91m total height)
  // flanking a brushed stainless louvered center section.
  const w=1.84,topZ=h+.272,baseZ=h-.022,midH=.255,midZ=h-.008+midH*.5,midTop=midZ+midH*.5;
  const endL=Math.min(.78,l*.24),midL=Math.max(1.2,l-endL*1.75);
  const domeTint=paintB3(s.acTint||'e2e3df');
  m.part='air-conditioning';
  m.panel('steel',2,x,0,h-.026,l-.04,w+.04,.16,.075,0,m.L(3,2,1));
  // Central stainless louvered casing.
  m.panel('satin',2,x,0,midZ,midL,w-.04,.14,midH,.045,m.L(4,2,1));
  m.panel('ridge',2,x,0,midTop,midL-.12,w-.16,.12,.022,.010,m.L(3,2,1));
  // Front & rear arched FRP domes rising cleanly to topZ so they show in front view.
  const A=samples(-pi/2,pi/2,m.L(16,10,6)),T=samples(0,1,m.L(6,4,2));
  for(const sg of both){
   const xIn=x+sg*(midL*.5-.06),xOut=x+sg*(l*.5);
   m.surface('white',(t,ang)=>{
    const drop=Math.pow(t,1.85),radY=(w*.5)*(1-.14*drop),arch=cos(ang);
    const domeZ=baseZ+(topZ-baseZ)*Math.pow(Math.max(0,arch),.48)*(1-.72*drop);
    return [mix(xIn,xOut,t),sin(ang)*radY,domeZ];
   },T,A,sg<0,true,domeTint);
   // Inner flat cap closing the dome against the center casing.
   m.surface('white',(k,ang)=>{
    const arch=cos(ang),domeZ=baseZ+(topZ-baseZ)*Math.pow(Math.max(0,arch),.48);
    return [xIn,sin(ang)*w*.5*k,mix(baseZ,domeZ,k)];
   },[0,1],A,sg>0,false,domeTint);
  }
  if(!m.mid)return;
  // Twin top fan grilles on the center section.
  for(let j=0;j<2;j++){
   const u=x-midL*.5+(j+.5)*midL*.5,gw=midL*.38,gd=w*.62;
   m.panel('cast',2,u,0,midTop+.018,gw,gd,.07,.022,.006,m.L(3,2,1));
   m.panel('grill',2,u,0,midTop+.028,gw-.06,gd-.06,.05,.012,.004,m.L(2,2,1));
   if(m.near)for(let k=-4;k<=4;k++)m.box('ridge',u+k*gw*.09,0,midTop+.036,.014,gd-.08,.007);
  }
  // Side mesh louver bands along the center section.
  for(const a of both){
   const L=(midL-.24)/2;
   for(let j=0;j<2;j++){
    const X=x-midL*.5+.12+L*(j+.5);
    m.box('edge',X,a*(w*.5-.022),midZ,L-.08,.020,midH*.52);
    if(m.near)for(let k=0;k<4;k++)
     m.box('ridge',X,a*(w*.5-.010),midZ+midH*(.14*k-.21),L-.10,.016,.012);
   }
  }
  return;
 }
 if(style==='cau714'){
  // JR Central C-AU714 (383 series): tall rounded white/off-white FRP dome
  // (total height ~3.725m on roof=3.37 -> +0.355m) with 2 groups x 3 side slit louvers.
  const w=1.92,topZ=h+.355,baseZ=h-.024,domeTint=paintB3(s.acTint||'dfe1df');
  const endL=Math.min(.52,l*.16),midL=Math.max(1.4,l-2*endL);
  m.part='air-conditioning';
  m.panel('steel',2,x,0,h-.026,l-.06,w+.02,.18,.070,0,m.L(3,2,1));
  // Smooth rounded monolithic FRP cover: flat-ish broad crown + soft shoulders + tapered rounded ends.
  const A=samples(-pi/2,pi/2,m.L(18,10,6));
  const xs=[x-l*.5,x-l*.5+endL*.35,x-l*.5+endL,x+l*.5-endL,x+l*.5-endL*.35,x+l*.5];
  const prof=(xi,ang)=>{
   const d=Math.max(0,abs(xi-x)-midL*.5)/Math.max(.01,endL);
   const drop=Math.pow(d,1.75),radY=(w*.5)*(1-.10*drop);
   const sgn=ang<0?-1:1,u=abs(ang)/(pi*.5);
   // Broad rounded-trapezoid cross-section: gently tapered sidewalls curving into a broad crown.
   const y=sgn*radY*Math.pow(u,.78);
   const hFrac=Math.pow(Math.max(0,cos(ang)),.38);
   const z=baseZ+(topZ-baseZ)*hFrac*(1-.68*drop);
   return [xi,y,z];
  };
  m.surface('white',prof,xs,A,false,true,domeTint);
  // End skirts closing front and rear to the roof.
  for(const sg of both){
   const xe=x+sg*l*.5;
   m.surface('white',(k,ang)=>{const p=prof(xe,ang);return [p[0],p[1]*k,mix(baseZ,p[2],k)]},[0,1],A,sg>0,false,domeTint);
  }
  if(!m.mid)return;
  // Twin recessed circular top fan grilles flush on the crown.
  const crownTop=topZ-.004;
  for(let j=0;j<2;j++){
   const u=x-midL*.5+(j+.5)*midL*.5,r=Math.min(.46,midL*.23),n=m.L(20,10,6);
   m.rod('cast',[u,0,crownTop-.008],[u,0,crownTop+.012],r,n);
   m.rod('grill',[u,0,crownTop+.012],[u,0,crownTop+.020],r*.92,n);
   if(m.near){
    for(let k=-5;k<=5;k++){
     const gap=k*r/6.2,q=sqrt(Math.max(0,r*r*.90-gap*gap));
     m.rod('roof',[u+gap,-q,crownTop+.024],[u+gap,q,crownTop+.024],.007,4);
    }
    m.rod('edge',[u,0,crownTop+.025],[u,0,crownTop+.034],r*.22,10);
   }
  }
  // 2 groups x 3 crisp horizontal side slit louvers per side (matching C-AU714 photos).
  const zMid=mix(baseZ,topZ,.46);
  for(const a of both){
   const L=(midL-.32)/2;
   for(let j=0;j<2;j++){
    const X=x-midL*.5+.16+L*(j+.5);
    for(let k=0;k<3;k++){
     const zk=zMid+(k-1)*.058,yk=w*.5*(.95-.08*(k-1));
     m.box('tar',X,a*yk,zk,L-.28,.024,.022);
    }
   }
  }
  return;
 }
 if(style==='au725'){
  const w=style==='wau705'?1.78:style==='cau714'?1.88:1.92;
  const height=style==='wau705'?.255:style==='cau714'?.34:.30;
  const z=h-.04+height*.5,top=z+height*.5;
  const rad=style==='wau705'?.22:style==='cau714'?.24:.18;
  const bev=style==='wau705'?.065:style==='cau714'?.068:.052;
  m.part='air-conditioning';
  m.panel('steel',2,x,0,h-.035,l+.06,w+.04,.12,.095,0,m.L(3,2,1));
  if(style==='cau714'){
   const f0=m.faces.length,tint=paintB3(s.acTint||'d8dad9'),capTint=paintB3(s.acCapTint||'c8cac9');
   m.panel('white',2,x,0,z,l,w,rad,height,bev,m.L(4,2,1));
   tintFaces(m,f0,tint,'white');
   const f1=m.faces.length;
   m.panel('white',2,x,0,top,l-.12,w-.14,rad*.85,.030,.014,m.L(3,2,1));
   tintFaces(m,f1,capTint,'white');
  }else{
   const bodyMat=style==='au725'?'satin':'roof';
   if(s.acTint){
    const f0=m.faces.length;
    m.panel('white',2,x,0,z,l,w,rad,height,bev,m.L(4,2,1));
    tintFaces(m,f0,paintB3(s.acTint),'white');
   }else m.panel(bodyMat,2,x,0,z,l,w,rad,height,bev,m.L(4,2,1));
   m.panel('ridge',2,x,0,top,l-.14,w-.14,rad*.82,.028,.014,m.L(3,2,1));
  }
  if(!m.mid)return;
  const fans=2;
  for(let j=0;j<fans;j++){
   const u=x-l*.5+(j+.5)*l/fans;
   const r=Math.min(style==='wau705'?.42:.48,l/fans*.29);
   if(style==='wau705'){
    const gw=l*.34,gd=w*.62;
    m.panel('cast',2,u,0,top+.022,gw,gd,.08,.026,.008,m.L(3,2,1));
    m.panel('grill',2,u,0,top+.034,gw-.06,gd-.06,.06,.014,.004,m.L(2,2,1));
    if(m.near)for(let k=-5;k<=5;k++)m.box('ridge',u+k*gw*.076,0,top+.043,.014,gd-.08,.008);
   }else{
    const n=m.L(20,10,6);
    m.rod('cast',[u,0,top+.014],[u,0,top+.048],r,n);
    m.rod('grill',[u,0,top+.048],[u,0,top+.058],r*.93,n);
    if(m.near){
     for(let k=-6;k<=6;k++){
      const gap=k*r/7.2,q=sqrt(Math.max(0,r*r*.91-gap*gap));
      m.rod('roof',[u+gap,-q,top+.064],[u+gap,q,top+.064],.007,4);
     }
     m.rod('edge',[u,0,top+.066],[u,0,top+.078],r*.22,12);
    }
   }
  }
  for(const a of both){
   if(style==='cau714'){
    // 2 groups x 3 horizontal side slit louvers on the FRP cover.
    const L=(l-.52)/2;
    for(let j=0;j<2;j++){
     const X=x-l*.5+.26+L*(j+.5);
     for(let k=0;k<3;k++)
      m.box('tar',X,a*(w*.5-.002),z+(k-1)*.062,L-.16,.018,.024);
     if(m.near)for(let k=-1;k<=1;k+=2)
      m.box('ridge',X+k*(L*.24),a*(w*.5+.004),z,.020,.014,.16);
    }
   }else if(style==='wau705'){
    // Continuous low horizontal mesh louver bands along the tapered sides.
    const L=(l-.48)/2;
    for(let j=0;j<2;j++){
     const X=x-l*.5+.24+L*(j+.5);
     m.box('edge',X,a*(w*.5-.004),z,L-.10,.020,height*.52);
     if(m.near)for(let k=0;k<4;k++)
      m.box('ridge',X,a*(w*.5+.008),z+height*(.14*k-.21),L-.12,.016,.012);
    }
   }else{
    // AU725: twin long recessed side grilles with horizontal slats.
    const L=(l-.42)/2;
    for(let j=0;j<2;j++){
     const X=x-l*.5+.21+L*(j+.5);
     m.box('edge',X,a*(w*.5+.002),z,L-.14,.020,height*.55);
     if(m.near){
      for(let k=0;k<3;k++)m.box('ridge',X,a*(w*.5+.016),z+height*(.17*k-.17),L-.16,.018,.014);
      m.box('edge',X,a*(w*.40),top+.022,L*.84,.18,.012);
     }
    }
   }
  }
  return;
 }
 const w=style==='hf'?1.774:style==='long'?1.944:1.871;
 const height=style==='long'?.297:style==='hf'?.342:.324;
 const z=h-.04+height*.5,top=z+height*.5;
 m.part='air-conditioning';
 m.panel('steel',2,x,0,h-.035,l+.081,w+.061,.133,.114,0,m.L(3,2,1));
 m.panel('roof',2,x,0,z,l,w,.151,height,.044,m.L(4,2,1));
 m.panel('ridge',2,x,0,top,l-.043,w-.078,.154,.035,.016,m.L(3,2,1));
 if(!m.mid)return;
 const fans=style==='long'?4:2;
 for(let j=0;j<fans;j++){
  const u=x-l/2+(j+.5)*l/fans;
  const r=Math.min(.53,l/fans*.314);
  const n=m.L(24,10,6);
  m.rod('cast',[u,0,top+.016],[u,0,top+.064],r,n);
  m.rod('grill',[u,0,top+.064],[u,0,top+.077],r*.946,n);
  if(!m.near)continue;
  for(let k=-8;k<=8;k++){
   const gap=k*r/9.25;
   const q=sqrt(r*r*.93-gap*gap);
   m.rod('roof',[u+gap,-q,top+.084],[u+gap,q,top+.084],.008,4);
  }
  m.rod('edge',[u,0,top+.085],[u,0,top+.099],r*.26,14);
  m.rod('cast',[u,0,top+.097],[u,0,top+.117],r*.156,10);
 }
 for(const a of both){
  const L=(l-.364)/fans;
  for(let j=0;j<fans;j++){
   const X=x-l*.5+.182+L*(j+.5);
   m.box('edge',X,a*(w*.5+.004),z,L-.122,.023,height*.584);
   if(!m.near)continue;
   for(let k=0;k<4;k++)
    m.box('ridge',X,a*(w*.5+.024),z+height*(.149*k-.213),L-.119,.025,.016);
   for(let k=-2;k<=2;k++)m.box('roof',X+k*L*.183,a*(w*.5+.036),z,.023,.018,height*.593);
   m.box('edge',X,a*(w*.408),top+.028,L*.891,.209,.013);
   for(let k=0;k<12;k++)m.box('ridge',X+(k/11-.5)*L*.846,a*(w*.408),top+.041,.033,.213,.013);
  }
 }
}
function raiseCollector(m,s,x,reverse=false,hf=false,lead=false){
 m.part='collector';
 const P=s.pantograph&&typeof s.pantograph==='object'?s.pantograph:{};
 const pStyle=P.style||(s.jnr?'diamond':'single');
 const dir=reverse?-1:1,H=s.roof;
 const p=(u,y,z)=>[x+u*dir,y,z];
 const h=H+(hf?.517:.324),apex=P.apex||5.018;
 for(const a of both){
  m.box('steel',x,a*.476,H+.112,1.963,.074,.017);
  if(m.mid){
   m.box('gunmetal',x,a*.476,H+.075,1.963,.014,.066);
   for(const u of [-.912,-.306,.306,.912])m.panel('steel',2,x+u,a*.476,H+.036,.128,.19,.012,.075,.008);
  }else m.box('gunmetal',x,a*.476,H+.055,1.963,.05,.11);
  for(const b of both){
   const sx=.672*b;
   m.rod('sand',p(sx,a*.481,H+.12),p(sx,a*.481,h-.018),.052,m.L(12,7,4));
   if(m.mid){
    const sheds=hf?7:4,rise=(h-H-.176)/sheds;
    m.rod('cast',p(sx,a*.481,H+.118),p(sx,a*.481,H+.138),.083,m.L(12,7,4));
    m.rod('cast',p(sx,a*.481,h-.052),p(sx,a*.481,h-.026),.075,m.L(12,7,4));
    for(let i=0;i<sheds;i++){
     const z=H+.139+i*rise;
     m.rod('ivory',p(sx,a*.481,z),p(sx,a*.481,z+rise*.62),i%2?.099:.117,m.L(14,8,4),.058);
    }
   }
  }
  m.box('gunmetal',x,a*.481,h,1.803,.075,.066);
  if(m.near)for(const b of both)m.rod('steel',p(b*.672,a*.481,h+.03),p(b*.672,a*.481,h+.052),.024,6);
 }
 for(const a of both)m.rod('steel',[x+a*.685,-.553,h+.036],[x+a*.685,.553,h+.036],.041,m.L(10,6,4));
 roofPower(m,s,x,dir,h,hf,lead?Math.min(9.2,(s.join||9.2)-.35):9.2);
 if(pStyle==='cross'){
  // Lower-frame crossed pantograph (e.g. WPS27D on JR West 223 series).
  m.part='cross-collector';
  const mid=h+.48;
  for(const sign of both){
   const elbow=sign*.52;
   m.rod('steel',p(elbow,-.31,mid),p(elbow,.31,mid),.032,m.sides);
   for(const a of both){
    // Crossed lower arms: foot at -sign*.48 rises to elbow at +sign*.52.
    m.rod('gunmetal',p(-sign*.48,a*(sign>0?.34:.25),h+.062),p(elbow,a*(sign>0?.25:.34),mid),.028,m.sides);
    // Slender upper arms converging to the collector head.
    m.rod('steel',p(elbow,a*.25,mid),p(sign*.09,a*.22,apex-.12),.021,m.sides);
   }
   if(m.mid)m.rod('wire',p(-sign*.42,-.27,h+.085),p(elbow,.24,mid),.013,5);
   m.box('steel',x+sign*.11,0,apex-.074,.068,1.28,.044);
   m.box('tar',x+sign*.11,0,apex-.028,.076,1.25,.052);
   m.box('wire',x,sign*.31,apex-.108,.30,.085,.060);
   for(const b of both)m.path('gunmetal',[p(b*.11,sign*.60,apex-.052),p(b*.11,sign*.77,apex-.078),p(b*.11,sign*.90,apex-.21)],.021);
  }
  return;
 }
 if(pStyle==='diamond'){
  // Scissor-frame collector with one end horn at each side of the shoe.
  m.part='diamond-collector';
  for(const sign of both){
   const elbow=sign*1.061,mid=h+.491;
   m.rod('steel',p(elbow,-.341,mid),p(elbow,.341,mid),.037,m.sides);
   for(const a of both){
    m.rod('gunmetal',p(sign*.187,a*.38,h+.064),p(elbow,a*.306,mid),.032,m.sides);
    m.rod('steel',p(elbow,a*.306,mid),p(sign*.089,a*.215,apex-.122),.023,m.sides);
   }
   if(m.mid)m.rod('wire',p(sign*.23,-.329,h+.092),p(elbow,.291,mid),.014,5);
   m.box('steel',x+sign*.112,0,apex-.076,.072,1.334,.046);
   m.box('tar',x+sign*.112,0,apex-.028,.081,1.324,.056);
   m.box('wire',x,sign*.331,apex-.109,.332,.089,.064);
   m.path('steel',[p(0,sign*.589,apex-.072),p(0,sign*.798,apex-.08),p(0,sign*.929,apex-.22)],.023);
  }
  return;
 }
 m.rod('steel',p(-.681,0,h+.073),p(.488,0,h+.504),.058);
 m.rod('gunmetal',p(.488,-.228,h+.504),p(.488,.228,h+.504),.058);
 for(const a of both){
  m.rod('gunmetal',p(.488,a*.181,h+.504),p(-.725,a*.282,apex-.13),.025);
  m.box('wire',x-dir*.725,a*.305,apex-.114,.331,.105,.071);
  if(m.mid){
   m.rod('steel',p(.576,a*.371,h+.079),p(-.556,a*.167,h+.162),.016);
   m.rod('wire',p(-.599,a*.232,h+.073),p(.381,a*.228,h+.443),.018);
   m.rod('wire',p(.33,a*.207,h+.45),p(-.72,a*.196,apex-.158),.014);
  }
 }
 for(const b of both){
  const X=-.735+b*.127;
  m.box('steel',x+X*dir,0,apex-.074,.073,1.362,.054);
  m.box('tar',x+X*dir,0,apex-.026,.081,1.273,.054);
  for(const a of both)m.path('gunmetal',[p(X,a*.658,apex-.048),p(X,a*.793,apex-.074),p(X,a*.929,apex-.216)],.024);
 }
 if(hf){
  for(const u of [-8.355,-5.014,-.751]){
   for(const a of both){
    const y=a*.574;
    m.rod('sand',[u,y,H+.039],[u,y,H+.463],.064,8);
    if(m.mid)for(let i=0;i<6;i++)
     m.rod('ivory',[u,y,H+.066+i*.062],[u,y,H+.096+i*.062],.125,9,.092);
    m.rod('wire',[u,y,H+.457],[u,y,H+.536],.087,7);
   }
  }
  for(const a of both)m.path('brass',[[-8.355,a*.574,H+.49],[-8.166,a*.574,H+.545],[-5.016,a*.574,H+.545],[-4.788,a*.622,H+.433],[-.754,a*.574,H+.489]],.023);
  m.box('steel',-.066,0,H+.132,.677,1.742,.25);
 }
}
// High-voltage side of a collector: arrester, fuse box and the lead that
// drops to the car end. Positions are composed, not taken from drawings.
function roofPower(m,s,x,dir,h,hf,maxX=9.2){
 if(hf||!m.mid)return;
 // Use the free side of the collector when an air conditioner or cab end is close.
 const blocked=d=>x+d*1.6>maxX-.15||x+d*1.6<-9.0||(s.ac||[]).some(([c,l])=>abs(c-(x+d*1.6))<l/2+.42);
 if(blocked(dir)&&!blocked(-dir))dir=-dir;
 const was=m.part;m.part='roof-power';
 const crownZ=y=>s.roof-crown(y/s.half);
 const u=x+dir*1.52,H=crownZ(.5);
 m.panel('steel',2,u,.5,H+.03,.26,.26,.02,.06,.008);
 m.rod('sand',[u,.5,H+.05],[u,.5,H+.43],.055,m.L(12,7,4));
 for(let i=0;i<5;i++)m.rod('ivory',[u,.5,H+.085+i*.064],[u,.5,H+.125+i*.064],.1,m.L(12,7,4),.06);
 m.rod('cast',[u,.5,H+.43],[u,.5,H+.47],.062,m.L(10,6,4));
 const v=x+dir*1.6,K=crownZ(.42);
 m.panel('roof',2,v,-.42,K+.115,.62,.44,.045,.23,.024);
 m.panel('ridge',2,v,-.42,K+.236,.56,.38,.035,.014,.005);
 const lead=(a,b,sag)=>samples(0,1,m.L(8,4,2)).map(t=>[mix(a[0],b[0],t),mix(a[1],b[1],t),mix(a[2],b[2],t)-sag*sin(pi*t)]);
 m.path('wire',lead([x+dir*.7,.36,h+.04],[u,.5,H+.47],.05),.013,5);
 m.path('wire',lead([u,.5,H+.47],[v,-.3,K+.26],.1),.013,5);
 const end=dir>0?Math.min(9.2,maxX):-9.2;
 if(dir*(end-v)>.6){
  const run=[[v+dir*.31,-.42,K+.07],[v+dir*.6,-.42,K+.045],[end,-.42,K+.045]];
  m.path('tar',run,.03,m.L(8,5,4));
  if(m.near)for(let i=v+dir*.7;dir>0?i<end-.1:i>end+.1;i+=dir*.62)m.box('steel',i,-.42,K+.045,.045,.13,.075);
 }
 m.part=was;
}
// Welds across the skin, a gutter drip and lifting eyes, on the crowned roof.
function roofSkin(m,s,front){
 if(!m.mid||!s.half||(s.smoothRoof&&!s.roofBeads))return;
 const was=m.part;m.part='roof-skin';
 if(!s.roofBeads){
  const n=m.L(10,5,2),w=s.half*.74;
  for(let x=-8.05;x<front-.5;x+=2.41){
   const row=samples(-w,w,n).map(y=>[x,y,s.roof-crown(y/s.half)+.002]);
   m.grid('ridge',[row.map(p=>[p[0]-.011,p[1],p[2]]),row.map(p=>[p[0],p[1],p[2]+.007]),row.map(p=>[p[0]+.011,p[1],p[2]])].reverse(),false,true);
   if(m.near)for(const a of both){
    const y=a*w*.93,z=s.roof-crown(y/s.half);
    m.path('steel',[[x+.2,y,z],[x+.215,y,z+.05],[x+.285,y,z+.05],[x+.3,y,z]],.009,5);
   }
  }
 }else{
  const x0=-9.2,x1=front-.35,lenX=x1-x0,cx=(x0+x1)/2,E=eaveRadius(s)||s.half;
  const ys=Array.isArray(s.roofBeads)?s.roofBeads:[.24,.48,.72,.94,1.12];
  for(const a of both)for(const ry of ys){
   const y=a*ry,z=s.roof-crown(clamp(abs(y)/E))+.008;
   m.box('ridge',cx,y,z,lenX,.015,.006);
  }
 }
 m.part=was;
}
function roofBeacon(m,s,b){
 const H=s.roof,y=b.y||0,bz=b.z??(H-crown(y/(s.half||1.475)));
 const st=b.style||'tube',mat=b.mat||'gunmetal';
 if(st==='fin'){topBeacon(m,b.x,bz-.007,y,1);return;}
 if(st==='cone'){topBeacon(m,b.x,bz,y,0);return;}
 if(st==='flare'){
  const r=b.r||.030,h=b.h||.20;
  m.rod('steel',[b.x,y,bz-.01],[b.x,y,bz+.025],r*1.55,m.L(12,8,5));
  m.rod(mat,[b.x,y,bz+.02],[b.x,y,bz+h],r,m.L(12,8,5));
  m.rod(b.capMat||'steel',[b.x,y,bz+h-.012],[b.x,y,bz+h+.012],r*1.65,m.L(12,8,5));
  return;
 }
 if(st==='whip'||st==='rod'){
  const r=b.r||.022,h=b.h||.26;
  m.rod('steel',[b.x,y,bz-.01],[b.x,y,bz+.03],r*2.0,m.L(10,6,4));
  m.rod(mat,[b.x,y,bz+.025],[b.x,y,bz+h],r,m.L(10,6,4),r*.75);
  return;
 }
 // Default 'tube': cylindrical JR train radio antenna.
 const r=b.r||.048,h=b.h||.24;
 m.rod('steel',[b.x,y,bz-.01],[b.x,y,bz+.032],r*1.45,m.L(12,8,s.east233Detail?4:5));
 m.rod(mat,[b.x,y,bz+.028],[b.x,y,bz+h],r,m.L(12,8,s.east233Detail?4:5));
 m.rod('steel',[b.x,y,bz+h-.008],[b.x,y,bz+h+.012],r*1.04,m.L(12,8,s.east233Detail?4:5));
}
// Folded spare single-arm collector at the opposite end of the car from
// the raised one (Keiyo E233-5000 cars 5 and 9). Shoe stays below the
// air-conditioner crown; exact folded height is a photo estimate.
function foldedCollector(m,s,x){
 const originalPart=m.part;
 m.part='spare-collector';
 const H=s.roof,h=H+.324;
 for(const a of both){
  m.box('steel',x,a*.476,H+.112,1.963,.074,.017);
  if(m.mid)m.box('gunmetal',x,a*.476,H+.075,1.963,.014,.066);
  for(const b of both){
   const sx=.672*b;
   m.rod('sand',[x+sx,a*.481,H+.12],[x+sx,a*.481,h-.018],.052,m.L(12,7,4));
   if(m.mid)for(let i=0;i<4;i++){
    const z=H+.139+i*(h-H-.176)/4;
    m.rod('ivory',[x+sx,a*.481,z],[x+sx,a*.481,z+(h-H-.176)/4*.62],i%2?.099:.117,m.L(14,8,4),.058);
   }
  }
  m.box('gunmetal',x,a*.481,h,1.803,.075,.066);
 }
 for(const a of both)m.rod('steel',[x+a*.685,-.553,h+.036],[x+a*.685,.553,h+.036],.041,m.L(10,6,4));
 // WPS27D auxiliary unit stowed on the Tokaido service. The two
 // crossed lower frames nest between, rather than through, the rails.
 if(s.pantograph?.style==='cross'){
  m.part='folded-cross';
  for(const sign of both){
   const elbow=x+sign*.62;
   m.rod('steel',[elbow,-.32,h+.133],[elbow,.32,h+.133],.032,m.sides);
   for(const a of both){
    const y=a*(sign>0?.32:.23);
    m.rod('gunmetal',[x-sign*.48,y,h+.062],[elbow,y,h+.133],.028,m.sides);
    m.rod('steel',[elbow,y,h+.133],[x+sign*.09,a*.20,h+.221],.021,m.sides);
   }
   const q=x+sign*.11;
   m.box('steel',q,0,h+.242,.068,1.28,.044);
   m.box('tar',q,0,h+.286,.076,1.25,.052);
   for(const a of both)m.path('gunmetal',[[q,a*.60,h+.262],[q,a*.77,h+.236],[q,a*.90,h+.105]],.021);
  }
  m.part=originalPart;
  return;
 }
 // Lower arm lying along the roof, upper frame folded back over it.
 m.rod('steel',[x-.681,0,h+.073],[x+.488,0,h+.150],.058);
 m.rod('gunmetal',[x+.488,-.228,h+.150],[x+.488,.228,h+.150],.058);
 for(const a of both){
  m.rod('gunmetal',[x+.488,a*.181,h+.150],[x-.725,a*.282,h+.205],.025);
  m.box('wire',x-.725,a*.305,h+.190,.331,.105,.071);
  if(m.mid)m.rod('steel',[x+.576,a*.371,h+.079],[x-.556,a*.167,h+.120],.016);
 }
 for(const b of both){
  const X=x-.735+b*.127;
  m.box('steel',X,0,h+.230,.073,1.362,.054);
  m.box('tar',X,0,h+.278,.081,1.273,.054);
  for(const a of both)m.path('gunmetal',[[X,a*.658,h+.256],[X,a*.793,h+.230],[X,a*.929,h+.088]],.024);
 }
 m.part=originalPart;
}
function overhead(m,s,lead,pan,back=false){
 if(s.id==='C85'){
  const x=lead?6.73:-6.68,y=lead?-6.60:6.60,H=s.roof;
  m.part='roof';
  m.box('satin',x,0,H+.115,1.30,1.36,.29);
  m.panel('steel',2,y,0,H+.08,2.14,1.54,.18,.23,.07,m.L(5,2,1));
  if(m.near)for(const a of both)for(let i=-8;i<=8;i++)m.box('grill',x+i*.065,a*.686,H+.12,.031,.015,.19);
 }
 const H=s.roof,hf=s.design==='hokuriku';
 const noAc=s.underfloorAc||(Array.isArray(s.ac)&&s.ac.length===0&&s.midAc===undefined);
 const sets=noAc?[]:lead?(s.ac||[]):(s.midAc!==undefined?s.midAc:(s.design==='naval'?[[.411,9.817],[-7.82,2.573]]:[[0,4.206]]));
 for(const [x,l,st] of sets)airUnit(m,s,x,l,st||s.acStyle||(hf?'hf':l>6?'long':'local'));
 if(pan){
  const P=s.pantograph&&typeof s.pantograph==='object'?s.pantograph:{};
  const px=P.x!==undefined?P.x:(hf?-6.759:s.design==='naval'?6.947:-6.604);
  const rev=P.reverse!==undefined?P.reverse:false;
  raiseCollector(m,s,px,rev,hf,lead);
  if(P.rearX!==undefined)raiseCollector(m,s,P.rearX,P.rearReverse??!rev,hf,lead);
  if(P.foldedX!==undefined){foldedCollector(m,s,P.foldedX);m.part='roof';}
  if(s.spareCollector)foldedCollector(m,s,-px);
  if(s.id==='W285'){
   // Low brake resistor racks between the two pantograph bases.
   // Leave both the live and folded arm envelopes clear.
   m.part='brake-resistors';
   for(const x of [-2.7,-.9,.9,2.7]){
    m.panel('gunmetal',2,x,0,H+.064,1.68,1.39,.133,.061,.022,2);
    for(const a of both){
     m.box('grill',x,a*.33,H+.136,1.51,.565,.022);
     if(m.mid)for(let k=-7;k<=7;k++)
      m.box('satin',x+.099*k,a*.33,H+.157,.025,.586,.032);
    }
   }
  }
 }
 const trimEnd=lead&&s.roofTrimEnd!==undefined?Math.min(s.join,s.roofTrimEnd):(lead?s.join:9.4);
 roofSkin(m,s,trimEnd);
 if(m.mid&&!s.smoothRoof){
  const E=eaveRadius(s)||s.half,ry=Math.min(1.027,E*.74);
  const rz=s.roofTrimEnd!==undefined?H-crown(clamp(ry/E))-.004:H-.053;
  const rEnd=lead?Math.min(s.join-.093,trimEnd):9.452;
  for(const a of both){
   m.rod('steel',[-9.459,a*ry,rz],[rEnd,a*ry,rz],.023,6);
   if(m.near&&!s.roofBeads){
    for(let i=0;i<13;i++){
     const rx=-9.297+i*1.431;
     if(lead&&rx>rEnd-.05)continue;
     m.box('ridge',rx,a*(ry-.005),rz+.008,.074,.177,.057);
    }
    for(const x of [-8.601,-8.278,-7.967])m.rod('steel',[x,a*(ry+.008),rz+.026],[x+.018,a*(ry-.21),rz+.121],.024,6);
   }
  }
 }
 if(s.beacons){
  m.part='roof';
  for(const b of s.beacons)if(lead||b.onMid)roofBeacon(m,s,b);
 }else if(lead){
  if(s.design==='three'||s.design==='five'){
   topBeacon(m,4.05,H+.003);topBeacon(m,.884,H,.9);
  }
  if(hf)topBeacon(m,8.372,H+.007);
  if(!hf&&s.design!=='egg')topBeacon(m,8.128,H-.007,0,1);
  if(s.design==='egg'){
   m.box('cast',3.71,0,H+.046,.132,.143,.094);
   m.rod('grill',[3.71,0,H+.078],[3.71,0,H+.177],.041,6);
  }
 }
}
