function localInterior(m,s,lead){
 const left=-9.652,right=lead?7.249:9.647,L=right-left,C=(left+right)/2;
 const doors=lead?s.doors:s.midDoors;
 const W=s.half-.19,old=s.legacy;
 const colour=s.id==='N233'||s.id==='G315'?'navseat':s.id==='Y233'||s.id==='Y205'?'grassIR':
  s.id==='U227'||s.id==='U113'?'upholstery':s.id==='G313'?'factory':'seat';
 m.part='saloon-shell';
 m.box(old?'ivory':'frost',C,0,3.265,L,2*W,.064);
 if(lead){
  const z=7.266;
  m.panel('liner',0,z,0,1.514,s.half*2-.19,.881,.035,.062);
  m.box('liner',z,0,3.125,.069,s.half*2-.192,.35);
  for(const sign of both){
   m.box('liner',z,sign*.363,2.446,.075,.102,1.098);
   m.box('liner',z,sign*(W-.072),2.446,.075,.27,1.098);
   m.panel('cabclear',0,z,sign*.761,2.451,.771,1.077,.041,.023);
  }
  m.panel('clear',0,z,0,2.445,.649,1.042,.036,.021);
  if(m.mid){
   for(const v of both)m.box('edge',z-.042,v*.359,2.115,.047,.039,1.986);
   m.box('steel',z-.069,.256,1.708,.041,.077,.209);
  }
 }
 if(!m.mid)return;
 m.part='interior';
 for(const a of both){
  m.box('ivory',C,a*.677,3.199,L,.153,.07);
  for(let x=left+1.215;x<right-.31;x+=2.426){
   m.box('snow',x,a*.676,3.152,Math.min(2.342,2*(right-x)),.108,.023);
  }
  for(const x of doors){
   m.box('frost',x,a*(W-.034),3.115,1.481,.206,.141);
   for(const b of both)m.rod('satin',[x+.689*b,a*(W-.125),1.163],[x+.689*b,a*(W-.125),3.082],.019,6);
  }
  for(let i=0;i<=doors.length;i++){
   const x=i===0?left:doors[i-1]+.823,y=i===doors.length?right:doors[i]-.823;
   const l=y-x,o=(x+y)/2;
   if(l<.98 || (i===0&&s.back&&a>0&&['G313','U227','U223','A131'].includes(s.id)))continue;
   const cross=s.layout==='box'||s.layout==='cross'||s.layout==='semi'&&i===1;
   m.box('edge',o,a*(W-.106),2.918,l,.436,.044);
   m.rod('polish',[x,a*.807,2.863],[y,a*.807,2.863],.019,6);
   if(cross&&l>2.12){
    const n=Math.max(2,Math.floor(l/.92)),pitch=l/n;
    for(let j=0;j<n;j++){
     const u=x+(j+.5)*pitch,sign=s.layout==='cross'?(j===n-1?1:-1):j%2?-1:1;
     m.box('steel',u,a*.887,1.314,.323,.242,.386);
     m.panel(colour,2,u,a*.889,1.527,.598,.896,.068,.154,0,1);
     m.panel(colour,0,u+sign*.338,a*.889,1.818,.896,.721,.068,.146,0,1);
     if(m.near)for(const b of both){
      m.panel(colour,0,u+sign*.291,a*.889+b*.222,1.867,.416,.611,.061,.122,0,2);
      m.box(old?'sand':'ivory',u+sign*.291,a*.889+b*.222,2.116,.32,.138,.137);
      m.rod('satin',[u-.127,a*.447,1.656],[u+.254,a*.447,1.656],.025,6);
     }
    }
   }else{
    m.box('factory',o,a*(W-.191),1.301,l-.069,.446,.313);
    m.panel(colour,2,o,a*(W-.224),1.528,l-.033,.551,.061,.178,0,2);
    m.box(colour,o,a*(W-.01),1.795,l-.061,.142,.526);
    if(m.near){
     const n=Math.round(l/.478);
     for(let k=0;k<n;k++){
      const pos=mix(x,y,(k+.5)/n);
      m.panel(colour,1,pos,a*(W-.079),1.78,l/n-.026,.44,.048,.12,0,2);
      if(k>0&&k%3===0)m.rod('polish',[pos-.223,a*.832,1.53],[pos-.223,a*.825,2.888],.019,6);
      m.box('gunmetal',pos,a*.805,2.771,.029,.016,.183);
      for(const v of both)m.rod('ivory',[pos,a*.806,2.696],[pos+.067*v,a*.806,2.589],.013,5);
      m.rod('ivory',[pos-.066,a*.806,2.589],[pos+.066,a*.806,2.589],.014,5);
     }
    }
   }
   for(const p of [x,y]){
    m.box('ivory',p,a*(W-.214),1.579,.063,.551,.819);
    m.rod('polish',[p,a*(W-.526),1.315],[p,a*(W-.52),2.876],.019,6);
   }
  }
 }
 if(s.back&&['G313','U227','U223','A131'].includes(s.id)){
  m.panel('ivory',2,-8.944,.764,2.189,1.503,1.253,.162,2.125);
  m.panel('edge',1,-8.921,.132,2.043,.901,1.738,.062,.034);
  m.panel('frost',1,-8.921,.104,2.05,.85,1.677,.043,.039);
 }
}

// Return faces around the real openings. The exterior skins are one-sided,
// so the instrument desk needs a lined bulkhead even on a distant platform.
function innerCabShell(m,s){
 const F=faceMap(s),W=Math.max(s.half-.105,s.frontWindows[s.frontWindows.length-1][1]+.017);
 const roof=3.195,floor=1.085;
 const wall=s.id==='U113'?'sand':s.legacy?'ivory':'desk';
 const G=(u,z,d=0)=>[F(u,z)[0]-.108-d,u,z];
 m.part='cab-lining';
 const sheet=(l,r,b,t)=>{
  if(l>=r||b>=t)return;
  const zz=[b,...[1.174,1.395,1.829,2.117,2.67,2.893,3.082].filter(z=>z>b&&z<t),t];
  const uu=samples(l,r,Math.max(2,Math.ceil((r-l)*6)));
  m.surface(wall,(u,z)=>G(u,z),uu,zz,true);
 };
 let left=-W;
 for(const [l,r,b,t] of s.frontWindows){
  sheet(left,l,floor,roof);
  sheet(l,r,floor,b);
  sheet(l,r,t,roof);
  m.patch('rubber',G,l-.041,r+.041,b-.038,b+.009,.011,.006,6,2,true);
  m.patch('rubber',G,l-.041,r+.041,t-.011,t+.039,.011,.008,6,2,true);
  for(const u of [l,r]){
   m.patch('rubber',G,u-.026,u+.026,b-.017,t+.016,.013,.01,1,6,true);
   m.surface('liner',(v,z)=>G(u,z,v),[-.083,.015],samples(b,t,7),u===r);
  }
  left=r;
 }
 sheet(left,W,floor,roof);
 for(const a of both){
  const X=Math.min(s.join-.034,9.035);
  m.surface(wall,(v,z)=>{const p=G(W*a,z);return [mix(X,p[0],v),W*a,z]},
   [0,1],[floor,1.19,1.384,1.827,2.38,2.733,2.913,roof],a<0);
  if(m.near){
   const p=G(a*(W-.103),3.067,.074);
   m.rod('rubber2',[p[0],p[1],3.041],[p[0],p[1],3.137],.019,7);
  }
 }
 for(const z of [floor,roof]){
  m.surface(z===floor?'darkfloor':'ivory',(u,v)=>[mix(7.182,G(u,z)[0],v),u,z],samples(-W,W,21),[0,1],z===floor);
 }
 // Roller blind, narrow central lock bar and upper panel. Keep the projected
 // forward line of sight clear from the driving eye in all three camera modes.
 const w=s.frontWindows[s.frontWindows.length-1];
 const x=G(.795,w[3],.146)[0],z=w[3]+.069;
 m.rod('gunmetal',[x,w[0]+.025,z],[x,w[1]-.025,z],.043,m.sides);
 if(m.near){
  m.box('rubber2',x-.024,(w[0]+w[1])/2,z-.035,.021,w[1]-w[0]-.048,.058);
  if(s.passage){
   const p=G(-.211,1.853,.142);
   m.panel('shade',0,p[0],p[1],p[2],.186,.066,.013,.043);
   m.rod('satin',[p[0]-.027,p[1]-.038,p[2]],[p[0]-.027,p[1]+.071,p[2]],.01);
  }
 }
}
