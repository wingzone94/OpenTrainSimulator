// Inner edges, luggage racks, end panels and the narrow air outlets are
// only built where riders can be seen. Keep the outer LOD independent.
function saloonTrim(m,s,left,right,W,doors){
 const modern=kinOf(s)==='G315',W0=W-.106;
 const C=(left+right)*.5,L=right-left;
 const ceilZ=s.ceilingZ||(s.roof<3.50&&!s.decks?s.roof-.33:3.265);
 const dTop=s.doorTop??3.087;
 m.part='inside-trim';
 if(!m.near)return;
 // A soft contact strip below the seat plinths, interrupted at each door.
 const w=(s.gate||.656)-.656,xs=[left,...doors.flatMap(x=>[x-.845-w,x-.67-w,x+.67+w,x+.845+w]),right];
 const ys=[-W,-.94,-.66,-.51,-.314,.314,.51,.66,.94,W];
 m.surface('darkfloor',(x,y)=>[x,y,1.109],xs,ys,false,true,([x,y])=>{
  const entry=doors.some(d=>abs(x-d)<.789+w);
  const value=(entry?.91:1)-(entry?.18:.72)*map(abs(y),.384,1.052);
  return [value*.89,value*.94,value];
 });
 for(const a of both){
  m.box('satin',C,a*.272,ceilZ-.045,L,.073,.033);
  m.box('liner',C,a*.272,ceilZ-.064,L,.029,.008);
  m.box('edge',C,a*.59,ceilZ-.076,L,.012,.018);
  m.box('ridge',C,a*.767,ceilZ-.074,L,.016,.023);
  for(let x=left+.704;x<right-.24;x+=1.714)
   m.box('tin',x,a*.402,ceilZ-.058,.021,.328,.023);
  for(const x of doors){
   m.box('edge',x,a*.959,1.115,1.304+2*w,.351,.01);
   m.box('tin',x,a*.953,1.121,1.297+2*w,.303,.009);
   m.box('ochre',x,a*.773,1.116,1.316+2*w,.049,.011);
   m.box('liner',x,a*W0,dTop-.046,1.317+2*w,.095,.124);
   if(modern){
    m.box('seal',x,a*(W0-.062),dTop-.004,1.243,.087,.205);
    m.box('pale',x-.289,a*(W0-.109),dTop,.608,.01,.161);
    m.box('snow',x+.316,a*(W0-.109),dTop,.537,.01,.16);
    m.box('sorange',x+.316,a*(W0-.117),dTop-.021,.519,.011,.024);
   }else{
    m.box(s.jnr?'ivory':'panel',x,a*(W0-.062),dTop-.009,1.073+Math.min(0,2*w),.074,.123);
    if(!s.jnr)for(let v=0;v<7;v++)
      m.box(v<2?'jade':'matrix',x-.371+v*.122,a*(W0-.102),dTop-.008,.064,.01,.024);
   }
  }
 }
 // Front passenger saloon partition, facing rearwards.
 if(right<8){
  const z=right-.026;
  m.box('edge',z,0,1.935,.021,2*W,.035);
  m.box('steel',z,0,1.231,.021,2*W,.151);
  for(const a of both){
   m.panel('ivory',0,z-.019,a*.807,1.594,.754,.579,.047,.021,0,2);
   m.rod('polish',[z-.061,a*.532,1.746],[z-.061,a*1.107,1.746],.022,6);
  }
  m.panel('liner',0,z-.029,0,1.604,.616,.621,.022,.024,0,1);
  m.panel('edge',0,z-.048,0,1.442,.426,.181,.017,.026,0,2);
  for(let i=0;i<5;i++)m.box('well',z-.064,0,1.379+i*.031,.011,.368,.012);
 }
}

// The 3000 subseries has a fixed box between short inward-facing benches.
// Dimensions of the cushions and clearances are visual estimates.
function tokaiCabinBay(m,x,y,a,W){
 const o=(x+y)*.5,cloth=paintB3('166668'),side=a*(W-.429);
 const padded=(axis,px,py,pz,w,h,r,d)=>{
  const from=m.faces.length;
  m.panel('ivory',axis,px,py,pz,w,h,r,d,0,m.near?2:1);
  for(let i=from;i<m.faces.length;i++)for(let k=1;k<=3;k++){
   const v=m.faces[i][k];
   m.faces[i][k]=[...v.slice(0,6),...cloth];
  }
 };
 for(const dir of both){
  m.part='tokai-box';
  const back=o+dir*.915,centre=back-dir*.303;
  m.panel('ivory',0,back,side,1.761,.895,1.013,.084,.097,0,2);
  m.box('cast',centre,side,1.294,.288,.473,.312);
  for(const v of both){
   const t=side+v*.213;
   padded(2,centre,t,1.521,.511,.426,.044,.147);
   padded(0,back-dir*.106,t,1.866,.416,.669,.052,.134);
   if(m.near){
    m.rod('steel',[back+dir*.062,t-.116,2.109],[back+dir*.062,t+.116,2.109],.017,6);
    m.box('satin',back+dir*.053,t,1.744,.022,.293,.107);
    m.box('frost',back+dir*.066,t,1.767,.013,.275,.038);
   }
  }
  const rail=side-a*.452;
  m.panel('edge',1,centre,rail,1.655,.489,.128,.047,.057,0,2);
  padded(1,centre,rail,1.719,.481,.061,.028,.061);
  if(m.near){
   m.rod('polish',[centre+.156,rail,1.389],[centre+.156,rail,1.642],.017,6);
   m.rod('satin',[back,rail,2.127],[back,rail,2.392],.014,6);
  }
  m.part='tokai-bench';
  const outer=dir<0?x:y;
  const b=back+dir*.119,len=abs(outer-b)-.065;
  const c=(b+outer)*.5;
  m.box('edge',c,a*(W-.193),1.319,len,.374,.24);
  for(const v of both){
   const p=c+v*len*.25;
   padded(2,p,a*(W-.223),1.52,len*.5-.012,.498,.043,.152);
   padded(1,p,a*(W-.079),1.799,len*.5-.015,.444,.047,.132);
   if(m.near){
    m.box('gunmetal',p,a*.806,2.758,.027,.018,.208);
    for(const u of both)m.rod('ivory',[p,a*.806,2.663],[p+.067*u,a*.806,2.547],.014,6);
    m.rod('ivory',[p-.067,a*.806,2.547],[p+.067,a*.806,2.547],.014,6);
   }
  }
 }
 m.part='interior';
}

function localInterior(m,s,lead){
 // Clear the full stepping area of the front pair of sliding doors.
 const wide=(s.gate||.656)-.656,left=-9.652,right=lead?Math.max(7.249,s.doors.at(-1)+(s.solo?.72:.925+wide)):9.647,L=right-left,C=(left+right)/2;
 const doors=lead?s.doors:s.midDoors;
 const W=s.half-.19,old=s.legacy;
 const ceilZ=s.ceilingZ||(s.roof<3.50&&!s.decks?s.roof-.33:3.265);
 const dTop=s.doorTop??3.087;
 const colour=s.seatMat||(kinOf(s)==='N233'||kinOf(s)==='G315'?'navseat':kinOf(s)==='Y233'||kinOf(s)==='Y205'?'grassIR':
  kinOf(s)==='U227'||s.jnr?'upholstery':kinOf(s)==='G313'?'factory':'seat');
 function seat(shape,back,...args){
  const from=m.faces.length;
  m[shape](s.seatTints?'ivory':colour,...args);
  if(s.seatTints)tintFaces(m,from,s.seatTints[back]||s.seatTints[0]);
 }
 m.part='saloon-shell';
 m.box(old?'ivory':'frost',C,0,s.decks?3.60:ceilZ,L,2*W,.064);
 if(lead){
  const z=right+.017;
  m.panel('liner',0,z,0,1.514,s.half*2-.19,.881,.035,.062);
  const headH=ceilZ<3.20?Math.max(.08,ceilZ-2.95):.35,headZ=ceilZ<3.20?(2.95+ceilZ)*.5:3.125;
  m.box('liner',z,0,headZ,.069,s.half*2-.192,headH);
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
 saloonTrim(m,s,left,right,W,doors);
 m.part='interior';
 for(const a of both){
  m.box('ivory',C,a*.677,ceilZ-.066,L,.153,.07);
  for(let x=left+1.215;x<right-.31;x+=2.426){
   m.box('snow',x,a*.676,ceilZ-.113,Math.min(2.342,2*(right-x)),.108,.023);
  }
  for(const x of doors){
   m.box('frost',x,a*(W-.034),dTop+.028,1.481+2*wide,.206,.141);
   for(const b of both)m.rod('satin',[x+(.689+wide)*b,a*(W-.125),1.163],[x+(.689+wide)*b,a*(W-.125),dTop-.005],.019,6);
  }
  for(let i=0;i<=doors.length;i++){
   const x=i===0?left:doors[i-1]+.823+wide,y=i===doors.length?right:doors[i]-.823-wide;
   const l=y-x,o=(x+y)/2;
   if(l<.98 || (i===0 && (s.jnr?a<0&&s.jnrWC:
       a>0&&s.back&&['G313','G315','U227','U223','A131'].includes(kinOf(s)))))continue;
   const bosoBox=s.id==='P2092'&&lead&&i>0&&i<doors.length;
   const cross=bosoBox||s.layout==='box'||s.layout==='cross'||s.layout==='semi'&&i===1;
   m.box('edge',o,a*(W-.106),Math.min(2.918,ceilZ-.22),l,.436,.044);
   m.rod('polish',[x,a*.807,Math.min(2.863,ceilZ-.27)],[y,a*.807,Math.min(2.863,ceilZ-.27)],.019,6);
   if(s.id==='G313' && i>0 && i<doors.length){
    tokaiCabinBay(m,x,y,a,W);
   }else if(cross&&l>2.12){
    // Keep complete facing pairs between the doors of the Boso cab car.
    const n=bosoBox?2*Math.max(1,Math.floor(l/1.64)):Math.max(2,Math.floor(l/.92)),pitch=l/n;
    for(let j=0;j<n;j++){
     const u=x+(j+.5)*pitch,sign=bosoBox?(j%2?1:-1):s.layout==='cross'?(j===n-1?1:-1):j%2?-1:1;
     // The original airport layout has a wide aisle and a single row
     // of seats on one side. Do not mirror the paired cushions there.
     const single=kinOf(s)==='U223' && !s.front && a>0;
     const count=single?1:2,pairWidth=single?.486:.896;
     const centre=a*(single?1.088:.889);
     m.box('steel',u,centre,1.314,.323,.242,.386);
     seat('panel',0,2,u,centre,1.527,.598,pairWidth,.068,.154,0,1);
     if(bosoBox)m.panel('ivory',0,u+sign*.338,centre,1.818,pairWidth,.721,.068,.088,0,1);
     else seat('panel',1,0,u+sign*.338,centre,1.818,pairWidth,.721,.068,.146,0,1);
     if(m.near){
      for(let k=0;k<count;k++){
       const v=centre+(k-(count-1)*.5)*.444;
       seat('panel',1,0,u+sign*.291,v,1.867,.416,.611,.061,.122,0,2);
       if((!s.jnr||s.id==='W113')&&!bosoBox)m.panel(old?'sand':'ivory',0,u+sign*.338,v,2.128,.266,.131,.032,.162,0,2);
      }
      const rail=centre-a*pairWidth*.495;
      m.rod('satin',[u-.127,rail,1.656],[u+.254,rail,1.656],.025,6);
     }
    }
   }else{
    m.box('factory',o,a*(W-.191),1.301,l-.069,.446,.313);
    seat('panel',0,2,o,a*(W-.224),1.528,l-.033,.551,.061,.178,0,2);
    // Preserve the original pitch, aisle and shoulder envelope. Soft edges
    // on the upholstered back distinguish it from the steel pedestal.
    if(m.near)seat('panel',1,1,o,a*(W-.01),1.795,l-.061,.526,.042,.142,.014,2);
    else seat('box',1,o,a*(W-.01),1.795,l-.061,.142,.526);
    if(m.near){
     const n=Math.round(l/.478);
     for(let k=0;k<n;k++){
      const pos=mix(x,y,(k+.5)/n);
      seat('panel',1,1,pos,a*(W-.079),1.78,l/n-.026,.44,.048,.12,0,2);
      if(k>0&&k%3===0)m.rod('polish',[pos-.223,a*.832,1.53],[pos-.223,a*.825,2.888],.019,6);
      m.box('gunmetal',pos,a*.805,2.771,.029,.016,.183);
      for(const v of both)m.rod('ivory',[pos,a*.806,2.696],[pos+.067*v,a*.806,2.589],.013,5);
      m.rod('ivory',[pos-.066,a*.806,2.589],[pos+.066,a*.806,2.589],.014,5);
     }
    }
   }
   for(const p of [x,y]){
    if(m.near&&!cross&&s.seatTints&&/^[A-Z](131|233|235)$/.test(s.id)){
     m.panel('ivory',0,p,a*(W-.214),1.73,.55,1.11,.095,.063,0,2);
     m.panel('frost',0,p+(p===x?-1:1)*.035,a*(W-.214),2.008,.45,.415,.071,.012,0,2);
    }else m.box('ivory',p,a*(W-.214),1.579,.063,.551,.819);
    m.rod('polish',[p,a*(W-.526),1.315],[p,a*(W-.52),2.876],.019,6);
   }
  }
 }
 if(s.jnrWC){
  m.part='lavatory-partition';
  m.panel('ivory',2,-8.994,-.827,2.151,1.264,1.031,.072,2.101);
  m.panel('sand',1,-8.991,-.29,2.073,.718,1.789,.027,.036);
  m.box('steel',-8.755,-.252,2.028,.092,.033,.037);
 }
 if(s.back&&['G313','G315','U227','U223','A131'].includes(kinOf(s))){
  m.panel('ivory',2,-8.944,.764,2.189,1.503,1.253,.162,2.125);
  m.panel('edge',1,-8.921,.132,2.043,.901,1.738,.062,.034);
  m.panel('frost',1,-8.921,.104,2.05,.85,1.677,.043,.039);
 }
}

// Return faces around the real openings. The exterior skins are one-sided,
// so the instrument desk needs a lined bulkhead even on a distant platform.
function innerCabShell(m,s){
 const F=faceMap(s),W=s.cabHalf||Math.max(s.half-.105,s.frontWindows[s.frontWindows.length-1][1]+.017);
 const roof=s.cabCeiling||(s.roof<3.50?Math.min(3.195,s.roof-.32):3.195),floor=1.085;
 const wall=s.jnr?'sand':s.legacy?'ivory':'desk';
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
  // Start the lining beyond the edge of the driver's fixed side light.
  const X=a>0&&s.driverLight?s.driverLight[1]:Math.min(s.join-.034,9.035);
  m.surface(wall,(v,z)=>{const p=G(W*a,z);return [mix(X,p[0],v),W*a,z]},
   [0,1],[floor,1.19,1.384,1.827,2.38,2.733,2.913,roof],a<0);
  if(m.near){
   const gz=Math.min(3.067,roof-.12);
   const p=G(a*(W-.103),gz,.074);
   m.rod('rubber2',[p[0],p[1],gz-.026],[p[0],p[1],gz+.07],.019,7);
  }
 }
 for(const z of [floor,roof]){
  m.surface(z===floor?'darkfloor':'ivory',(u,v)=>[mix(7.182,G(u,z)[0],v),u,z],samples(-W,W,21),[0,1],z===floor);
 }
 // Roller blind, narrow central lock bar and upper panel. Keep the projected
 // forward line of sight clear from the driving eye in all three camera modes.
 const w=s.frontWindows[s.frontWindows.length-1];
 const x=G(.795,w[3],.146)[0],z=w[3]+.069;
 const blind=!s.cabHalf; // no room for a roller under the canopy of the E353
 if(blind)m.rod('gunmetal',[x,w[0]+.025,z],[x,w[1]-.025,z],.043,m.sides);
 if(m.near&&blind){
  m.box('rubber2',x-.024,(w[0]+w[1])/2,z-.035,.021,w[1]-w[0]-.048,.058);
  if(s.passage){
   const p=G(-.211,1.853,.142);
   m.panel('shade',0,p[0],p[1],p[2],.186,.066,.013,.043);
   m.rod('satin',[p[0]-.027,p[1]-.038,p[2]],[p[0]-.027,p[1]+.071,p[2]],.01);
  }
  if(hiCfg(s,'glass')){
   // Cab console cowl, master-controller handle & driver seat silhouette visible through
   // transparent windscreen. Strictly clear of the 5 sightline rays (console z<=2.42, seat x<7.80).
   const bMin=Math.min(...s.frontWindows.map(q=>q[2])),deskZ=Math.min(2.36,bMin-.04);
   const cx=G(.72,bMin,.30)[0];
   m.part='cab-interior';
   m.box('desk',cx,.58,deskZ-.18,.46,1.10,.36);
   m.box('panel',cx+.12,.74,deskZ+.02,.28,.54,.08);
   m.box('jade',cx+.14,.74,deskZ+.035,.04,.22,.025);
   // Master-controller handle on the left of the driver console (below lowest sightline ray).
   m.rod('steel',[cx-.02,.46,deskZ+.01],[cx-.02,.46,deskZ+.11],.012,6);
   m.rod('rubber',[cx-.02,.40,deskZ+.11],[cx-.02,.52,deskZ+.11],.015,6);
   // Driver seat backrest & headrest behind eye origin (x = 7.50 < 7.85).
   m.box('navseat',7.48,.74,2.16,.14,.46,.52);
   m.box('navseat',7.46,.74,2.52,.11,.30,.18);
  }
 }
}
