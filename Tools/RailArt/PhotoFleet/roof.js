function airUnit(m,s,x,l,style){
 const h=s.roof,w=style==='hf'?1.774:style==='long'?1.944:1.871;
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
function raiseCollector(m,s,x,reverse=false,hf=false){
 m.part='collector';
 const dir=reverse?-1:1,H=s.roof;
 const p=(u,y,z)=>[x+u*dir,y,z];
 const h=H+(hf?.517:.324),apex=5.018;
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
 roofPower(m,s,x,dir,h,hf);
 if(s.jnr){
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
function roofPower(m,s,x,dir,h,hf){
 if(hf||!m.mid)return;
 // Use the free side of the collector when an air conditioner is close.
 if((s.ac||[]).some(([c,l])=>abs(c-(x+dir*1.6))<l/2+.42))dir=-dir;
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
 const end=dir*9.2;
 if(abs(end-v)>.6){
  const run=[[v+dir*.31,-.42,K+.07],[v+dir*.6,-.42,K+.045],[end,-.42,K+.045]];
  m.path('tar',run,.03,m.L(8,5,4));
  if(m.near)for(let i=v+dir*.7;abs(i)<9.1;i+=dir*.62)m.box('steel',i,-.42,K+.045,.045,.13,.075);
 }
 m.part=was;
}
// Welds across the skin, a gutter drip and lifting eyes, on the crowned roof.
function roofSkin(m,s,front){
 if(!m.mid||!s.half)return;
 const was=m.part;m.part='roof-skin';
 const n=m.L(10,5,2),w=s.half*.74;
 for(let x=-8.05;x<front-.5;x+=2.41){
  const row=samples(-w,w,n).map(y=>[x,y,s.roof-crown(y/s.half)+.002]);
  m.grid('ridge',[row.map(p=>[p[0]-.011,p[1],p[2]]),row.map(p=>[p[0],p[1],p[2]+.007]),row.map(p=>[p[0]+.011,p[1],p[2]])].reverse(),false,true);
  if(m.near)for(const a of both){
   const y=a*w*.93,z=s.roof-crown(y/s.half);
   m.path('steel',[[x+.2,y,z],[x+.215,y,z+.05],[x+.285,y,z+.05],[x+.3,y,z]],.009,5);
  }
 }
 m.part=was;
}
function overhead(m,s,lead,pan,back=false){
 const H=s.roof,hf=s.design==='hokuriku';
 const sets=lead?s.ac:s.design==='naval'?[[.411,9.817],[-7.82,2.573]]:[[0,4.206]];
 for(const [x,l] of sets)airUnit(m,s,x,l,hf?'hf':l>6?'long':'local');
 if(pan)raiseCollector(m,s,hf?-6.759:s.design==='naval'?6.947:-6.604,false,hf);
  roofSkin(m,s,lead?s.join:9.4);
 if(m.mid){
  for(const a of both){
   m.rod('steel',[-9.459,a*1.027,H-.053],[lead?s.join-.093:9.452,a*1.027,H-.053],.023,6);
   if(m.near){
    for(let i=0;i<13;i++)m.box('ridge',-9.297+i*1.431,a*1.022,H-.045,.074,.177,.057);
    for(const x of [-8.601,-8.278,-7.967])m.rod('steel',[x,a*1.035,H-.027],[x+.018,a*.817,H+.068],.024,6);
   }
  }
 }
 if(lead){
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
