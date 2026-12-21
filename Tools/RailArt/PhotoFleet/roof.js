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
  m.box('steel',x,a*.476,H+.066,1.963,.171,.152);
  for(const b of both){
   const sx=.672*b;
   m.rod('sand',p(sx,a*.481,H+.1),p(sx,a*.481,h-.018),.076,m.L(12,7,4));
   if(m.mid)for(let i=0;i<(hf?6:3);i++){
    const z=H+.136+i*.056;
    m.rod('ivory',p(sx,a*.481,z),p(sx,a*.481,z+.029),.126,m.L(11,7,4),.092);
   }
  }
  m.box('gunmetal',x,a*.481,h,1.803,.118,.113);
 }
 for(const a of both)m.box('steel',x+a*.685,0,h+.036,.121,1.106,.106);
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
function overhead(m,s,lead,pan,back=false){
 const H=s.roof,hf=s.design==='hokuriku';
 const sets=lead?s.ac:s.design==='naval'?[[.411,9.817],[-7.82,2.573]]:[[0,4.206]];
 for(const [x,l] of sets)airUnit(m,s,x,l,hf?'hf':l>6?'long':'local');
 if(pan)raiseCollector(m,s,hf?-6.759:s.design==='naval'?6.947:-6.604,false,hf);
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
