// Three visible generations. The frames are drawn from general arrangement
// photographs, not from drawings: spring counts and clearances are estimates.
const truckKind=s=>s.truckType||(s.jnr?'coil':s.legacy&&s.localStock?'cone':'beam');
// Closed plate between an upper and a lower edge, turned outwards whatever the
// side of the car. Safe for the cranked, concave outlines of a side frame.
function sidePlate(m,mat,top,low,y0,y1){
 const mid=[0,1,2].map(k=>k===1?(y0+y1)/2:0);
 const face=(p,q,r,t,out)=>{
  const n=cross(sub(q,p),sub(r,p));
  m.quad(mat,p,q,r,t,dot(n,out)<0);
 };
 for(let i=1;i<top.length;i++){
  const [a,b,c,d]=[top[i-1],top[i],low[i],low[i-1]];
  // The outer edges of the near model are ground off so that they catch the light.
  const e=m.near&&Math.min(abs(y1-y0),a[1]-d[1],b[1]-c[1])>.05?.011:0,ye=y1-Math.sign(y1-y0)*e;
  face([a[0],y0,a[1]],[b[0],y0,b[1]],[c[0],y0,c[1]],[d[0],y0,d[1]],[0,y0-mid[1],0]);
  face([a[0],y1,a[1]-e],[b[0],y1,b[1]-e],[c[0],y1,c[1]+e],[d[0],y1,d[1]+e],[0,y1-mid[1],0]);
  face([a[0],y0,a[1]],[b[0],y0,b[1]],[b[0],ye,b[1]],[a[0],ye,a[1]],[0,0,1]);
  face([d[0],y0,d[1]],[c[0],y0,c[1]],[c[0],ye,c[1]],[d[0],ye,d[1]],[0,0,-1]);
  if(e){
   face([a[0],ye,a[1]],[b[0],ye,b[1]],[b[0],y1,b[1]-e],[a[0],y1,a[1]-e],[0,y1-y0,abs(y1-y0)]);
   face([d[0],ye,d[1]],[c[0],ye,c[1]],[c[0],y1,c[1]+e],[d[0],y1,d[1]+e],[0,y1-y0,-abs(y1-y0)]);
  }
 }
 for(const i of [0,top.length-1]){
  const a=top[i],d=low[i];
  face([a[0],y0,a[1]],[a[0],y1,a[1]],[d[0],y1,d[1]],[d[0],y0,d[1]],[i?1:-1,0,0]);
 }
}
// Steel coil. The far model keeps the same silhouette as a plain cylinder.
function coil(m,x,y,z0,z1,r,turns=4,wire=.017){
 if(!m.near){m.rod('hub',[x,y,z0],[x,y,z1],r*.94,8);return;}
 m.rod('tar',[x,y,z0],[x,y,z1],r*.55,8);
 m.path('cast',samples(0,1,turns*9).map(t=>[x+r*cos(t*turns*tau),y+r*sin(t*turns*tau),mix(z0+wire,z1-wire,t)]),wire,5);
}
function coilTruck(m,x,a,pitch,base){
 // Pressed frame with pedestal jaws, a pair of springs on each axle box
 // and an exposed swing bolster between the wheels.
 const y0=a*.925,y1=a*1.095,yc=a*1.01;
 const P=pts=>pts.map(([u,z])=>[x+u,z]);
 sidePlate(m,base,P([[-1.5,.8],[-1.3,.85],[-.52,.85],[-.36,.79],[.36,.79],[.52,.85],[1.3,.85],[1.5,.8]]),
  P([[-1.5,.7],[-1.3,.66],[-.58,.66],[-.36,.61],[.36,.61],[.58,.66],[1.3,.66],[1.5,.7]]),y0,y1);
 for(const b of both){
  const ax=x+b*pitch;
  for(const c of both){
   m.box(base,ax+c*.166,yc,.505,.056,.15,.33);
   coil(m,ax+c*.283,yc,.372,.664,.083,4);
   m.rod('hub',[ax+c*.283,yc,.652],[ax+c*.283,yc,.676],.1,m.L(14,8,5));
  }
  m.box('hub',ax,yc,.355,.75,.17,.04);
  m.box('steel',ax,yc,.315,.43,.075,.035);
  if(m.near)for(const c of both)m.rod('steel',[ax+c*.34,a*1.1,.76],[ax+c*.34,a*1.118,.76],.023,6);
  m.rod('steel',[x+b*.53,a*1.05,.42],[x+b*.53,a*1.05,.7],.024,7);
  m.box('cast',x+b*.565,a*.76,.45,.09,.26,.27);
 }
 // Bolster, its suspension links and the pair of large springs beneath.
 m.box(base,x,yc,.885,.5,.3,.1);
 m.box('hub',x,yc,.3,.74,.25,.055);
 for(const b of both){
  coil(m,x+b*.152,yc+a*.045,.327,.606,.118,4,.021);
  m.rod('steel',[x+b*.335,a*1.12,.31],[x+b*.3,a*1.12,.73],.022,7);
  if(m.near)m.rod('steel',[x+b*.3,a*1.1,.73],[x+b*.3,a*1.155,.73],.036,8);
 }
 if(!m.near)return;
 m.rod('steel',[x+.06,a*1.15,.45],[x+.06,a*1.15,.63],.045,9);
 m.rod('cast',[x+.06,a*1.15,.63],[x+.06,a*1.15,.86],.031,8);
 m.path('wire',[[x-.9,a*1.112,.79],[x-.42,a*1.112,.78],[x-.35,a*1.13,.9],[x+.4,a*1.13,.9]],.012);
}
function plainTruck(m,x,a,pitch,base,cone,motor,yaw=!cone,yawTint=null){
 // Bolsterless frame. The air spring sits in the dip of the side beam.
 const y0=a*.93,y1=a*1.085,yc=a*1.007;
 const P=pts=>pts.map(([u,z])=>[x+u,z]);
 sidePlate(m,base,P([[-1.42,.8],[-1.24,.9],[-.72,.9],[-.42,.7],[.42,.7],[.72,.9],[1.24,.9],[1.42,.8]]),
  P([[-1.42,.68],[-1.24,.65],[-.86,.63],[-.54,.42],[.54,.42],[.86,.63],[1.24,.65],[1.42,.68]]),y0,y1);
 if(m.near){
  // Weld flange and access holes break up the plate.
  for(const b of both){
   sidePlate(m,base,P([[b*.46,.52],[b*.75,.715]]),P([[b*.5,.495],[b*.79,.69]]),y1,y1+a*.022);
   m.rod('tar',[x+b*.3,a*1.08,.58],[x+b*.3,a*1.089,.58],.044,12);
  }
  m.box('edge',x,a*1.087,.58,.21,.012,.09);
 }
 for(const b of both){
  const ax=x+b*pitch;
  if(cone){
   // Conical laminated rubber either side of the axle box.
   for(const c of both){
    m.rod('hub',[ax+c*.262,yc,.375],[ax+c*.262,yc,.41],.125,m.L(16,8,5));
    m.rod('rubber',[ax+c*.262,yc,.41],[ax+c*.262,yc,.6],.118,m.L(16,8,5),.07);
    m.rod('steel',[ax+c*.262,yc,.6],[ax+c*.262,yc,.71],.055,m.L(10,7,4));
    if(m.near)for(let j=0;j<3;j++)
     m.rod('edge',[ax+c*.262,yc,.442+.05*j],[ax+c*.262,yc,.452+.05*j],.118-.0125*j,16);
   }
   m.box('hub',ax,yc,.392,.62,.15,.05);
  }else{
   // Axle beam pivoted in a rubber bush under the frame, coil above the box.
   const px=x+b*.47;
   sidePlate(m,base,[[px-b*.06,.57],[ax-b*.12,.61]],[[px-b*.06,.4],[ax-b*.12,.29]],a*.955,a*1.115);
   m.panel(base,1,ax,a*1.05,.44,.46,.38,.13,.2,.03);
   m.rod(base,[ax,yc,.6],[ax,yc,.8],.15,m.L(18,9,5));
   m.rod('rubber',[px,a*.945,.49],[px,a*1.096,.49],.075,m.L(14,8,5));
   m.rod('steel',[px,a*1.09,.49],[px,a*1.108,.49],.036,m.L(9,6,4));
   coil(m,ax,yc,.585,.715,.112,2,.021);
   m.rod('hub',[ax,yc,.566],[ax,yc,.589],.136,m.L(16,8,5));
  }
  // Tread brake unit behind the frame and the lifting stop at its end.
  m.box('cast',x+b*.545,a*.77,.47,.1,.27,.25);
  if(m.near){
   m.rod('steel',[x+b*.545,a*.9,.53],[x+b*.545,a*.956,.53],.07,10);
   m.rod('steel',[ax+b*.24,a*1.1,.52],[ax+b*.17,a*1.1,.75],.03,8);
   m.rod('cast',[ax+b*.215,a*1.1,.6],[ax+b*.17,a*1.1,.75],.043,8);
  }
 }
 const p=a*.985;
 m.rod('hub',[x,p,.672],[x,p,.702],.25,m.L(24,12,6));
 m.rod('rubber',[x,p,.702],[x,p,.79],.262,m.L(24,12,6),.292);
 m.rod('rubber',[x,p,.79],[x,p,.876],.292,m.L(24,12,6),.25);
 m.rod('hub',[x,p,.876],[x,p,.93],.305,m.L(24,12,6));
 if(m.near){
  m.rod('rubber2',[x,p,.782],[x,p,.798],.2985,24);
  // Levelling rod, air pipe, earth lead.
  m.rod('steel',[x+.31,a*1.135,.69],[x+.31,a*1.135,.94],.015,6);
  for(const z of [.69,.93])m.rod('cast',[x+.31,a*1.09,z],[x+.31,a*1.155,z],.029,8);
  m.path('wire',[[x-1.15,a*1.1,.8],[x-.76,a*1.1,.8],[x-.47,a*1.1,.64],[x-.34,a*1.12,.63],[x-.34,a*1.13,.94]],.012);
 }
 if(yaw){
  // Yaw damper between the frame and the car body.
  if(yawTint){
   const yf=m.faces.length;
   m.rod('frost',[x-.42,a*1.175,.74],[x+.04,a*1.175,.74],.054,m.L(12,7,4));
   m.rod('polish',[x+.04,a*1.175,.74],[x+.36,a*1.175,.74],.025,m.L(9,6,4));
   m.box('frost',x-.44,a*1.13,.72,.080,.12,.14);
   // Inverted-trapezoid body-side mounting bracket (e.g. JR West 223 series).
   sidePlate(m,'frost',[[x+.25,.95],[x+.53,.95]],[[x+.33,.69],[x+.47,.69]],a*1.08,a*1.185);
   tintFaces(m,yf,yawTint,'frost');
  }else{
   m.rod('gunmetal',[x-.42,a*1.17,.74],[x+.02,a*1.17,.74],.05,m.L(12,7,4));
   m.rod('polish',[x+.02,a*1.17,.74],[x+.36,a*1.17,.74],.025,m.L(9,6,4));
   m.box(base,x-.44,a*1.13,.72,.075,.12,.13);
   m.box('hub',x+.39,a*1.13,.82,.09,.13,.25);
  }
 }
}
// Wheel treads straddle the rail heads. Keep heavy equipment inside the gauge,
// and group repetitive fasteners into the near model only.
function truck(m,s,x,motor,isFront=false){
 const hf=s.design==='hokuriku',nav=s.design==='naval';
 const pitch=s.truckPitch||(hf?1.05:s.design==='wedge'?1.1:1.05);
 const gen=truckKind(s);
 const R=s.wheelR||.43,bt=s.bogieTint?toTint(s.bogieTint,'ivory'):null;
 const base=bt?'ivory':(nav?'gunmetal':gen==='cone'?'factory':'bogie');
 const n=m.L(32,14,8),from=m.faces.length;
 m.part='truck';
 m.box('well',x,0,.736,2.94,1.861,.272);
 m.box('tar',x,0,.612,.447,2.236,.311);
 for(const sign of both){
  const ax=x+sign*pitch;
  m.rod('wheel',[ax,-1.125,R],[ax,1.125,R],.104,m.L(10,7,5));
  for(const a of both){
   m.part='wheels';
   const hub=(mat,start,end,r,segs=n,rb=r,cap=true)=>{
    const p=[ax,a*start,R],q=[ax,a*end,R];
    m.rod(mat,p,q,r,segs,rb,cap);
   };
   hub('wheel',.474,.61,R);
   if(m.mid){
    hub('tyre',.477,.605,R+.001,n,R-.005,false);
    hub('wheel',.467,.485,R+.017,n,R+.01);
    hub('hub',.611,.632,R*.804,n,R*.681);
    hub('under',.632,.664,R*.65,m.L(18,10,6),R*.608);
    hub('wheel',.664,.705,R*.344,m.L(16,9,6));
    if(m.near){
     hub('steel',.315,.35,.297,16);
     hub('hub',.197,.292,.25,16);
     for(let j=0;j<6;j++){
      const t=j*pi/3;
      m.rod('bogie',[ax+.189*cos(t),a*.662,R+.189*sin(t)],[ax+.189*cos(t),a*.674,R+.189*sin(t)],.027,6);
     }
    }
   }
   m.part='axlebox';
   if(m.mid){
    m.panel(base,1,ax,a*.987,R+.016,.378,.31,.109,.343,.017,m.L(6,2,1));
    // Turn the existing axle cover as a continuous stepped profile.
    // The broad cast lip and inset cap are conspicuous on DT71 and DT80.
    if(m.near){
     hub('hub',1.112,1.183,.146,28,.146,false);
     hub('cast',1.183,1.193,.146,28,.132,false);
     hub('hub',1.193,1.194,.132,28,.121,false);
     hub('gunmetal',1.194,1.217,.121,28,.121,false);
     hub('cast',1.217,1.220,.121,28,.116,false);
     hub('gunmetal',1.220,1.221,.116,28,.079,false);
     hub('steel',1.221,1.227,.079,28,.072);
    }else{
     hub('hub',1.112,1.19,.146,12);
     hub('gunmetal',1.194,1.221,.121,12);
     hub('steel',1.221,1.227,.079,9);
    }
    if(m.near){
     for(let j=0;j<5;j++){
      const t=j*tau/5;
      m.rod('cast',[ax+.096*cos(t),a*1.218,R+.097*sin(t)],[ax+.096*cos(t),a*1.24,R+.097*sin(t)],.015,6);
     }
     m.path('rubber',[[ax,a*1.24,R-.001],[ax+sign*.216,a*1.237,R-.056],[ax+sign*.316,a*1.21,R+.089],[ax+sign*.31,a*1.179,R+.338],[ax+sign*.121,a*1.09,R+.428]],.014,6);
    }
   }
  }
  if(motor)m.rod('gunmetal',[ax-sign*.34,-.461,.547],[ax-sign*.34,.461,.547],.222,10);
 }
 const yaw=s.id==='W285'?false:s.yawDamper!==undefined?s.yawDamper:gen!=='cone';
 const yawTint=s.yawDamperTint?toTint(s.yawDamperTint===true?'b0aea8':s.yawDamperTint,'frost'):null;
 for(const a of both){
  m.part='suspension';
  if(!m.mid){
   m.panel(base,1,x,a*1.021,.672,2.841,.181,.047,.212,0,1);
   m.box('tar',x,a*1.021,.798,2.038,.323,.204);
  }else if(gen==='coil')coilTruck(m,x,a,pitch,base);
  else plainTruck(m,x,a,pitch,base,gen==='cone',motor,yaw,yawTint);
  if(s.id==='W285'&&m.mid)sunriseSuspension(m,x,a,motor);
 }
 if(isFront&&s.railGuard&&m.mid){
  m.part='rail-guard';
  const lx=x+pitch,plow=s.railGuard==='plow';
  for(const a of both){
   m.box('tar',lx+.44,a*.58,.36,.24,.07,.11);
   m.box('tar',lx+.53,a*.54,plow?.22:.20,plow?.06:.045,plow?.28:.22,plow?.26:.20);
  }
 }
 if(bt)tintFaces(m,from,bt,'ivory');
}
function cabinet(m,a,x,length,height,width,tone,vent,lv=0,frontOff=0){
 const h=height,z=.928-h*.5-lv,fPos=1.164+frontOff,y=a*(fPos-width/2);
 const front=a*fPos;
 m.box(tone,x,y,z,length,width,h);
 if(!m.mid)return;
 m.box('under',x,a*(fPos-.024-width/2),z+h*.5,length-.026,width-.031,.032);
 const leaf=length>1.27?2:1,seg=length/leaf;
 for(let j=0;j<leaf;j++){
  const X=x-length/2+(j+.5)*seg;
  m.panel('gunmetal',1,X,front,z,seg-.041,h-.037,.018,.026,0,1);
  m.panel(tone,1,X,front+a*.018,z,seg-.067,h-.063,.013,.021,0,1);
  if(!m.near)continue;
  for(const b of both){
   const l=X+b*(seg*.5-.068);
   m.box('edge',l,front+a*.038,z+.084,.031,.043,.068);
   m.box('steel',l,front+a*.038,z-.106,.031,.045,.051);
  }
  if(vent){
   m.box('tar',X,front+a*.035,z+.015,seg*.65,.022,h*.55);
   const count=Math.floor(h*13);
   for(let i=0;i<count;i++)
    m.box('hub',X,front+a*.054,z-h*.18+h*.528*i/count,seg*.62,.019,.016);
  }else{
   const c=X-seg*.218;
   m.box('grill',c,front+a*.037,z+h*.143,.119,.018,.054);
   m.box('edge',c,front+a*.049,z+h*.158,.098,.013,.006);
  }
 }
}
// What hangs below the floor follows the traction system. Positions along
// each particular car are not surveyed.
function equipmentPlan(s,motor,a){
 if(truckKind(s)!=='beam')return motor?
  (a>0?['grid','valve','grid','fan','cam','box']:['cam','box','grid','fan','box','tank']):
  (a>0?['tank','comp','box','valve','tank','batt','box','box']:['batt','tank','box','valve','comp','box','tank','box']);
 return motor?
  (a>0?['box','valve','inverter','box','tank','reactor']:['reactor','box','inverter','valve','box','tank']):
  (a>0?['valve','tank','box','batt','aux','box','comp','box']:['box','batt','comp','box','aux','valve','tank','box']);
}
function equipment(m,a,x,l,kind,old,toneOverride=null,hiU=null,idx=0){
 const uo=hiU&&typeof hiU==='object'?hiU:{};
 const varied=m.near&&hiU&&uo.varied!==false;
 const frontOff=varied?[0,-.08,.02,-.12,-.04,.01,-.09,-.03][idx%8]:0;
 const hMul=varied?[1,.86,1.06,.82,.96,.90,1.02,.88][idx%8]:1;
 const wMul=varied?[1,.74,.96,.68,.88,.80,.94,.76][idx%8]:1;
 const boxL=varied?Math.max(.36,l-.09):l;
 const tone=toneOverride||(old?'factory':'gray'),y=a*.86,eFrom=m.faces.length;
 if(!m.mid){
  if(kind==='tank')m.rod('cast',[x-l/2,a*.9,.62],[x+l/2,a*.9,.62],.2,5);
  else m.box(tone,x,a*.7,.64,l,.93,.56);
  return;
 }
 switch(kind){
 case 'tank':{
  // Pair of reservoirs with domed ends in hanging straps.
  const r=l>1.2?.185:.2,yy=a*.93,z=.63;
  for(const [y1,k] of [[yy,1],[a*.5,0]]){
   if(!k&&!m.near)continue;
   m.rod('cast',[x-l*.5+.06,y1,z],[x+l*.5-.06,y1,z],r,m.L(18,10,5),r,false);
   for(const b of both){
    const e=x+b*(l*.5-.06);
    m.rod('cast',[e,y1,z],[e+b*.045,y1,z],r,m.L(18,10,5),r*.72,false);
    m.rod('cast',[e+b*.045,y1,z],[e+b*.062,y1,z],r*.72,m.L(18,10,5),r*.2);
   }
  }
  for(const b of both){
   m.rod('steel',[x+b*l*.27-.022,yy,z],[x+b*l*.27+.022,yy,z],r+.011,m.L(18,10,5));
   m.box('steel',x+b*l*.27,yy,.87,.045,.3,.12);
  }
  if(m.near)m.path('wire',[[x,yy,z-r],[x,yy+a*.03,z-r-.05],[x+.1,yy+a*.06,z-r-.05]],.012);
  break;}
 case 'grid':{
  // Starting resistors: open frames of stacked ribbon elements.
  const n=Math.max(1,Math.round(l/.62)),w=l/n;
  m.box('tar',x,a*.62,.66,l-.04,.86,.44);
  for(let j=0;j<n;j++){
   const X=x-l/2+(j+.5)*w;
   for(const b of both)m.box('hub',X+b*(w*.5-.025),a*1.09,.65,.045,.1,.54);
   for(const z of [.4,.9])m.box('hub',X,a*1.09,z,w-.01,.1,.04);
   if(m.near)for(let k=0;k<8;k++)m.box('rust',X,a*1.085,.445+k*.055,w-.1,.07,.022);
   else m.box('rust',X,a*1.075,.65,w-.1,.05,.42);
  }
  break;}
 case 'fan':case 'comp':{
  // A cylindrical machine on a cradle: blower motor or air compressor.
  const yy=a*.82,z=.6,r=.21;
  m.rod('gunmetal',[x-l*.42,yy,z],[x+l*.16,yy,z],r,m.L(20,10,5));
  m.rod('hub',[x+l*.16,yy,z],[x+l*.42,yy,z],r*.78,m.L(16,8,5));
  for(const b of both)m.box('steel',x+b*l*.25,yy,.86,.06,.42,.15);
  if(m.near){
   for(let k=0;k<6;k++){const X=x-l*.36+k*l*.085;m.rod('hub',[X,yy,z],[X+.012,yy,z],r+.018,20);}
   for(let k=0;k<3;k++)m.rod('cast',[x+l*(.21+.075*k),yy,z],[x+l*(.21+.075*k),yy+a*.24,z+.02],.05,9);
  }
  break;}
 case 'inverter':{
  // Sealed case with a finned heat sink across the lower half.
  cabinet(m,a,x,boxL,.62*hMul,.96*wMul,tone,false,0,frontOff);
  m.box('tar',x,a*(1.17+frontOff),.53,boxL*.62,.05,.25);
  const n=m.L(30,9,3);
  for(let k=0;k<n;k++)m.box('cast',x+(k/(n-1)-.5)*boxL*.6,a*(1.19+frontOff),.53,m.near?.012:.05,.07,.24);
  break;}
 case 'reactor':{
  m.box('hub',x,y,.86,l-.05,.6,.09);
  m.panel('gunmetal',1,x,a*.93,.59,l*.8,.42,.09,.5,.02);
  if(m.near)for(let k=0;k<5;k++)m.panel('hub',1,x,a*(.76+.09*k),.59,l*.83,.45,.1,.02,0);
  break;}
 case 'valve':{
  // Brake control unit: small valves and pipe unions on a back plate.
  m.box('steel',x,a*.95,.66,l-.04,.05,.46);
  m.box(tone,x,a*.7,.66,l-.09,.44,.42);
  if(m.near){
   for(let k=0;k<4;k++){
    const X=x+(k-1.5)*l*.21,z=k%2?.55:.72;
    m.rod(k===1?'brass':'cast',[X,a*.97,z],[X,a*1.09,z],.05,10);
    m.rod('steel',[X,a*1.09,z],[X,a*1.12,z],.028,6);
    m.rod('wire',[X,a*1.03,z],[X,a*1.03,.92],.011,5);
   }
   m.rod('ochre',[x-l*.3,a*1.05,.47],[x-l*.12,a*1.05,.47],.011,5);
  }
  break;}
 case 'batt':
  cabinet(m,a,x,boxL,.46*hMul,.9*wMul,old?'cast':tone,true,.02,frontOff);break;
 case 'cam':
  cabinet(m,a,x,boxL,.6*hMul,.95*wMul,'cast',false,0,frontOff);break;
 case 'aux':
  cabinet(m,a,x,boxL,.57*hMul,.95*wMul,tone,true,0,frontOff);break;
 default:
  cabinet(m,a,x,boxL,(l>1.2?.5:.55)*hMul,.93*wMul,tone,false,0,frontOff);
 }
 if(varied){
  // Hanging mounting brackets visible inside the open gaps between equipment boxes.
  for(const b of both)m.box('steel',x+b*(boxL*.42),a*(1.12+frontOff),.935,.045,.12,.06);
  // Subtle brown brake-dust & cool grey grime variation per box (LOD0 only).
  if(uo.wear!==false){
   const dust=[[0.94,0.88,0.80],[0.88,0.89,0.90],[0.92,0.85,0.77],[0.90,0.90,0.88]][idx%4];
   tintFaces(m,eFrom,dust);
  }
 }
}
// W-DT58 / W-TR242. The low damper is handed across the car. Dimensions
// and the run of the flexible lead are approximate fits to side photographs.
function sunriseSuspension(m,x,a,motor){
 m.part='sunrise-yaw';
 const X=u=>x-a*u,y=a*1.286,n=m.L(14,8,5);
 const start=m.faces.length;
 sidePlate(m,'frost',[[X(1.13),.97],[X(.76),.97]],[[X(1.018),.42],[X(.875),.42]],a*1.225,a*1.31);
 m.box('frost',X(.945),y,.953,.438,.137,.062);
 m.rod('frost',[X(.04),y,.432],[X(.61),y,.432],.057,n);
 m.rod('polish',[X(.61),y,.432],[X(.948),y,.432],.029,n);
 m.rod('frost',[X(-.11),y,.432],[X(.04),y,.432],.032,n);
 m.rod('cast',[X(-.11),a*1.07,.432],[X(-.11),y,.432],.074,n);
 for(const u of [-.11,.948]){
  m.rod('frost',[X(u),a*1.25,.432],[X(u),a*1.338,.432],.073,n);
  m.rod('hub',[X(u),a*1.338,.432],[X(u),a*1.362,.432],.039,6);
 }
 if(m.near){
  for(const u of [.06,.57])m.rod('frost',[X(u),y,.432],[X(u+.028),y,.432],.065,n);
  for(const u of [.81,1.08])m.rod('hub',[X(u),a*1.31,.92],[X(u),a*1.33,.92],.02,6);
  m.part=motor?'sunrise-drive':'sunrise-trailer';
  if(!motor)m.path('rubber',[[X(-1.05),a*1.24,.42],[X(-1.02),y,.267],[X(-.87),y,.207],
   [X(-.723),y,.24],[X(-.65),a*1.22,.43],[X(-.53),a*1.12,.63]],.014,6);
  else m.path('tar',[[X(-.53),a*1.1,.74],[X(-.71),a*1.14,.689],[X(-.72),a*.79,.518],[X(-.72),a*.44,.518]],.025,6);
 }
 tintFaces(m,start,toTint('bcb8a9','frost'),'frost');
}
function running(m,s,lead,motor,back){
 const hf=s.design==='hokuriku';
 m.part='underframe';
 m.box('well',0,0,.873,18.065,1.737,.165);
 for(const a of both){
  // The leading truck sits 2.85 m behind the JR fronts in side elevations.
  const pivot=hf||s.localStock&&!s.jnr?6.9:lead?(a>0?(s.pivot||(s.longCab?6.4:6.58)):7.088):6.9;
  if(s.id==='W285'){
   // FleetView stretches the 20 m source to the car pitch. Undo that
   // transform for the rigid truck, including the inverse transpose for
   // normals, so the wheels stay round at the 13.8 m simulation centres.
   const scale=(lead?21.67:21.30)/20;
   const rigid=v=>[v[0]/scale,v[1],v[2],...unit([scale*v[3],v[4],v[5]]),...v.slice(6)];
   const bogie=new Mesh(m.lod);
   truck(bogie,s,a*pivot,motor,lead&&a>0);
   for(const [mat,u,v,w,part] of bogie.faces)m.faces.push([mat,rigid(u),rigid(v),rigid(w),part]);
  }else truck(m,s,a*pivot,motor,lead&&a>0);
  m.part='floor-equipment';
  const shift=lead?-.27:0;
  const gt=s.gearTint?toTint(s.gearTint,'ivory'):null,gFrom=m.faces.length;
  const hiU=m.near?hiCfg(s,'under'):null;
  const custom=s.undergear&&(lead&&s.undergear.lead?s.undergear.lead:motor?s.undergear.motor:s.undergear.trailer);
  if(custom){
   custom.forEach(([cx,l,kind],j)=>equipment(m,a,cx,l,kind,truckKind(s)!=='beam',gt?'ivory':null,hiU,j));
  }else if(s.sparseTrailer&&!motor&&!lead){
   // Sparse trailer underframe (e.g. JR West SaHa 223).
   const items=a>0?[[-3.2,1.15,'tank'],[0.2,.95,'valve'],[3.0,1.25,'box']]:[[-2.8,1.20,'box'],[0.4,1.05,'tank'],[3.2,.90,'valve']];
   items.forEach(([cx,l,kind],j)=>equipment(m,a,cx,l,kind,truckKind(s)!=='beam',gt?'ivory':null,hiU,j));
  }else{
   const gear=hf?(back?[1.17,.83,1.693,1.18,.752,1.22,1.488,.792]:[1.76,.647,1.094,2.189,1.355,1.127,.879]):
    (motor?[1.68,.709,2.66,1.098,1.849,1.34]:[.911,1.29,1.103,.81,1.699,.855,1.528,.967]);
   const plan=equipmentPlan(s,motor,a);
   let pos=-4.94+shift;
   for(let j=0;j<gear.length;j++){
    const l=gear[j];
    equipment(m,a,pos+l/2,l,plan[j%plan.length],truckKind(s)!=='beam',gt?'ivory':null,hiU,j);
    pos+=l+.084;
   }
  }
  if(gt)tintFaces(m,gFrom,gt,'ivory');
  if(m.near){
   for(const z of [.83,.869,.908])m.rod('wheel',[-7.09,a*1.216,z],[6.71,a*1.216,z],.017,6);
   if(!(s.sparseTrailer&&!motor&&!lead))for(const X of [-5.42,-2.876,-.456,2.373,4.89]){
    m.path('tar',[[X,a*1.184,.909],[X+.027,a*1.199,.738],[X+.034,a*1.235,.585],[X+.097,a*1.217,.504],[X+.141,a*1.152,.507]],.019);
   }
  }
  for(const sign of both){
   if(lead&&sign>0)continue;
   m.box('hub',9.142*sign,a*.647,.736,.83,.686,.272);
   if(m.near){
    m.rod('steel',[9.104*sign,a*.832,.94],[9.095*sign,a*.856,.303],.019);
    m.box('under',9.103*sign,a*.876,.298,.214,.135,.042);
   }
  }
  if(lead&&!s.prow){ // the cheeks of the E353 close over this space
   const g=hf||s.localStock&&!s.jnr?.38:0;
   m.box('tar',8.331+g*.5,.686*a,.79,1.101-g*.6,.575,.243);
   if(m.mid)for(const q of [8.063,8.576]){
    m.rod('gunmetal',[q+g,a*1.041,.964],[q+g,a*1.056,.432],.021,6);
    m.rod('hub',[q+g,a*1.227,.96],[q+g,a*1.193,.44],.019,6);
   }
   if(m.mid)for(const z of [.414,.717])m.box('steel',8.329+g,a*1.121,z,.583,.247,.034);
  }
 }
}
