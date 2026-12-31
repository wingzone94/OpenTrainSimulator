// Static yard traffic only. The silhouettes and glazing are independent of
// the playable fleet. No logos, texture projection or photo-derived pixels.
function ebinaVehicle(m,express,cap){
 const s={design:'yard',body:'bright',half:express?1.446:1.461,roof:express?3.71:3.64,base:.93};
 const W=s.half,H=s.roof,a=-9.83,b=cap?(express?5.87:9.05):9.83;
 const paint=express?'tky':'bright',mid=(a+b)/2,L=b-a;
 m.part='suspension';
 for(const x of [-6.9,6.9])truck(m,s,x,false);
 m.box('under',0,0,.94,19.31,2.621,.18);
 for(let k=0;k<6;k++){
  m.box(k%3?'cast':'steel',-4.36+k*1.713,(k%2?.3:-.35),.615,1.48,1.799,.55);
  if(m.mid)for(let j=0;j<4;j++)m.box('bogie',-4.36+k*1.713,(k%2?1.21:-1.26),.49+.063*j,1.17,.034,.018);
 }
 m.part='shell';
 for(const side of both){
  const F=(x,z,d)=>[x,side*(W+d),z];
  const band=(mat,x,y,p,q,d)=>m.patch(mat,F,x,y,p,q,d,0,1,1,side>0);
  band(paint,a,b,1.,H-.18,0);
  if(express){
   band('redglass',a,b,1.651,1.775,.011);
   band('sorange',a,b,1.774,1.797,.014);
   band('obsidian',a+.39,b-.061,1.84,3.012,.018);
   const count=cap?7:9,span=(L-.634)/count;
   for(let i=0;i<count;i++)m.patch('glaze',F,a+.49+i*span,a+.41+(i+1)*span,1.902,2.95,.028,.057,1,1,side>0);
   for(const x of cap?[-8.46,4.245]:[-8.46,8.46]){
    m.patch('seal',F,x-.55,x+.55,1.132,3.19,.039,.064,1,1,side>0);
    m.patch('tky',F,x-.527,x+.527,1.146,3.166,.046,.053,1,1,side>0);
    m.patch('sea',F,x-.251,x+.251,1.955,2.922,.055,.093,1,1,side>0);
   }
  }else{
   band('sblue',a,b,1.382,1.779,.006);
   band('jblue',a,b,1.439,1.757,.012);
   band('ridge',a,b,3.08,3.123,.006);
   for(let i=0;i<4;i++){
    const x=(cap?-7.47:-7.2)+4.8*i;
    band('seal',x-.682,x+.682,1.123,3.088,.018);
    for(const k of both){
     const u=x+k*.338;
     band('tin',u-.313,u+.313,1.14,3.06,.023);
     m.patch('glaze',F,u-.204,u+.204,2.029,2.948,.027,.061,1,1,side>0);
    }
    if(i<3){
     m.patch('panel',F,x+1.276,x+3.524,1.876,2.978,.019,.13,1,1,side>0);
     m.patch('glaze',F,x+1.315,x+3.485,1.921,2.931,.026,.1,1,1,side>0);
     band('satin',x+2.366,x+2.434,1.9,2.951,.031);
    }
   }
   if(cap)m.patch('sea',F,8.027,8.846,1.992,2.971,.024,.08,1,1,side>0);
  }
 }
 const V=samples(-pi/2,pi/2,m.L(19,13,8));
 m.surface(express?'tky':'roof',(x,q)=>[x,W*sin(q),H-.187+.191*cos(q)],[a,b],V);
 m.box('steel',a,0,2.146,.12,2.74,2.342);
 m.box('rubber',a-.062,0,2.137,.078,1.049,1.957);
 if(!cap)m.box('steel',b,0,2.146,.11,2.74,2.342);
 for(const x of [-3.,1.35]){
  m.panel('satin',2,x,0,H+.079,3.7,1.7,.14,.214);
  if(m.mid)for(let k=0;k<10;k++)m.box('grill',x-1.234+.271*k,0,H+.196,.11,1.495,.024);
 }
 if(!cap)return;
 m.part='cab-face';
 if(!express){
  const X=forebody([.91,9.67,1.106,9.72,1.562,9.77,1.94,9.772,2.51,9.753,3.298,9.721,3.427,9.691,3.557,9.591,H,9.422]);
  const F=(u,z,d=0)=>[X(z)-.113*(u/W)**2-cornerOffset(W,.155,u)+d,u,z-.132*(u/W)**6*map(z,3.,H)];
  const U=V.map(q=>W*sin(q));
  m.surface('porcelain',(u,z)=>F(u,z),U,[.91,1.106,1.562,1.94,2.51,3.298,3.427,3.557,H]);
  for(const k of both)m.surface('white',(f,z)=>[mix(b,F(k*W,z)[0],f),k*W,z],[0,1],[.92,3.463],k>0);
  m.patch('panel',F,-1.379,1.379,1.492,3.541,.032,.122,14,4);
  m.patch('sblue',F,-1.381,1.381,1.394,1.771,.058,.051,14,1);
  m.patch('jblue',F,-1.38,1.38,1.44,1.751,.063,.033,14,1);
  for(const [l,r] of [[-1.298,-.875],[-.757,-.135],[-.042,1.292]]){
   m.patch('windscreen',F,l,r,1.972,3.081,.056,.033,6,3);
   m.patch('visor',F,l,r,2.718,3.092,.059,.027,6,2);
  }
  for(const u of [-1.096,1.096])m.patch('tin',F,u-.146,u+.146,1.811,1.902,.061,.04,4,2);
  m.box('edge',9.449,0,.624,.346,2.574,.482);
 }else{
  const Z=[.69,.99,1.229,1.553,1.8,2.12,2.92,3.016,3.215,3.617,3.771,4.014];
  const X=forebody([.69,9.473,1.229,9.88,1.6,9.97,1.83,9.88,2.96,8.816,3.061,8.586,3.235,8.04,3.82,6.772,4.014,6.315]);
  const G=(u,z,d=0)=>{
   const x=X(z);
   const w=W-.115*map(z,2.6,4.);
   return [x-Math.min(.655,.52*(x-b))*(u/W)**4+d,u*w/W,z-.116*(u/W)**4*map(z,3.,4.)];
  };
  const U=V.map(q=>W*sin(q));
  m.surface('tky',(u,z)=>G(u,z),U,Z);
  // The cap narrows above the front windows. Join its last ring to
  // the matching roof samples. Keep the two flanks facing outwards.
  const seam=[0,.67,1];
  m.part='yard-flanks';
  for(const k of both)m.surface('tky',(f,z)=>{
   const q=G(k*W,z);
   return [mix(b,q[0],f),mix(k*W,q[1],f),mix(z-(4.014-H+.187)*map(z,3.,4.014),q[2],f)];
  },seam,Z,k>0);
  m.part='yard-cap';
  m.surface('tky',(f,v)=>{
   const u=W*sin(v),q=G(u,Z[Z.length-1]);
   return [mix(b,q[0],f),mix(u,q[1],f),mix(H-.187+.191*cos(v),q[2],f)];
  },seam,V);
  m.part='cab-face';
  m.patch('panel',G,-1.418,1.418,1.735,3.045,.021,.141,22,5);
  m.patch('sea',G,-1.376,1.376,1.787,3.001,.039,.134,22,5);
  m.patch('panel',G,-1.306,1.306,3.269,3.894,.037,.107,16,4);
  for(const k of both){
   m.patch('edge',G,k*.977-.267,k*.977+.267,1.223,1.318,.049,.036,8,1);
   m.patch('redglass',G,k*.971-.318,k*.971+.317,1.312,1.441,.043,.023,8,1);
  }
 }
}
