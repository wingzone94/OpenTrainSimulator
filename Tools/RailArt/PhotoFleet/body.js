// The flank and the upper return are independent of the playing coordinate frame.
// The 521 layout is built with actual apertures for opening leaves and the cab.
function radiusAt(s,z){
 return s.half-(s.flare||0)*clamp((1.885-z)/(1.885-s.base));
}
function flank(s,a){return (x,z,d=0)=>[x,a*(radiusAt(s,z)+d),z]}
function bands(m,s,a,left,right){
 const F=flank(s,a), rev=a>0;
 const paint=(mat,x0,x1,b,t,d=.005)=>{
  if(x1<=x0)return;
  m.patch(mat,F,x0,x1,b,t,d,0,1,1,rev);
 };
 if(s.design==='egg'){
  const end=Math.min(right,7.126);
  paint('meguro',left,end,3.142,3.224);
 }else if(s.design==='three'&&s.renewed){
  paint('renew',left,Math.min(right,7.716),3.123,3.229);
 }else if(s.design==='three'||s.design==='five'){
  const tri=s.design==='three',end=tri?right:Math.min(right,7.79);
  paint(s.top,left,end,tri?3.17:3.124,tri?3.232:3.249);
  if(tri){
   for(const x of s.doors)paint('tky',Math.max(x-.71,left),Math.min(x+.71,right),3.17,3.232,.008);
  }
  if(!tri&&left>6.9)right=Math.min(right,8.056);
  paint('tky',left,right,tri?1.416:1.467,tri?1.79:1.838);
  if(tri){
   paint('white',left,right,1.383,1.416);
   paint('indigo',left,right,1.27,1.383);
  }
 }else if(s.top==='sblue'){
  paint('sblue',left,right,3.107,3.29);
  paint('sorange',left,right,s.base+.104,s.base+.199);
 }
}
function frameBody(m,s,lead){
 const H=s.roof,W=s.half,HF=s.design==='hokuriku';
 const x0=HF?-9.819:-9.782,x1=lead?s.join:-x0;
 const door=lead?s.doors:[-7.2,-2.4,2.4,7.2];
 const eave=H-crown(1);
 m.part='underframe';
 m.box('under',(x0+x1)/2,0,s.base+.004,x1-x0,W*2-.296,.146);
 m.box('darkfloor',(x0+x1)/2,0,1.086,x1-x0,W*2-.147,.039);
 m.part='roof';
 const U=samples(-pi/2,pi/2,m.L(28,16,8)).map(sin);
 const top=(x,q)=>[x,W*q,H-crown(q)];
 const cabStart=lead?x1-.092:x1;
 m.surface(s.design==='naval'?'night':'roof',top,[x0,cabStart],U);
 if(lead)m.surface(s.design==='naval'?'night':HF?'gray':s.design==='east'?'tin':'white',top,[cabStart,x1],U,false,true,s.jnr?faceTone(s,9):null);
 if(m.mid){
  for(const a of both){
   const h=H-crown(.937);
   m.rod('ridge',[x0,W*.937*a,h],[x1,W*.937*a,h],.018,6);
   if(m.near){
    for(let i=0;i<6;i++){
     const q=.807+.021*i;
     m.rod(i===5?'satin':'ridge',[x0,W*q*a,H-crown(q)],[x1-.19,W*q*a,H-crown(q)],.008,5);
    }
   }
  }
 }
 for(const a of both){
  m.part='coachwork';
  const F=flank(s,a),rev=a>0;
  const panel=(l,r,b,t,k=s.body,off=0)=>{
   if(b>=t||l>=r)return;
   const Z=[b,1.885,t].filter(z=>z===b||z===t||z>b&&z<t);
   m.surface(k,(x,z)=>F(x,z,off),[l,r],[...new Set(Z)].sort((i,j)=>i-j),rev);
  };
  const trim=(x,b,h,mat,offset=.007)=>panel(x0,x,b,b+h,mat,offset);
  if(s.localStock){
   branchSide(m,s,a,x0,x1,lead);
  }else if(s.rider){
   navyWall(m,s,a,x0,x1,lead,door);
  }else if(HF){
   hokuWall(m,s,a,x0,x1);
  }else{
   panel(x0,x1,s.base,eave);
   if(m.mid){
    for(const z of [1.827,3.074])trim(x1,z,.009,s.body==='night'?'nightTrim':'satin',.0014);
    if(s.body!=='night')trim(x1,s.base+.024,.021,'tin',.003);
   }
   const paintTo=lead?Math.min(x1,s.crew-.32):x1;
   for(let j=0;j<=door.length;j++){
    const lo=j?door[j-1]+.671:x0,hi=j===door.length?paintTo:door[j]-.671;
    bands(m,s,a,lo,hi);
    if(j<door.length&&s.top){
     let b=3.107,t=3.29;
     if(s.design==='egg'){b=3.142;t=3.224}
     if(s.design==='three'){b=s.renewed?3.123:3.17;t=s.renewed?3.229:3.232}
     if(s.design==='five'){b=3.124;t=3.249}
     panel(door[j]-.671,lead&&j===3&&s.design==='egg'?7.122:door[j]+.671,b,t,s.design==='three'?(s.renewed?'renew':'tky'):s.top,.006);
    }
    if(!j||j===door.length)continue;
    const narrow=lead&&s.longCab&&j===3;
    const center=(door[j-1]+door[j])/2;
    coachGlass(m,s,a,center,narrow?.773:s.bay,narrow?0:s.split);
    if(m.mid){
     m.panel('edge',1,center,(W+.021)*a,eave-.091,.232,.116,.023,.036);
     m.panel('frost',1,center,(W+.044)*a,eave-.091,.201,.086,.019,.019);
    }
   }
   const endspan=door[0]-.671-x0;
   if(endspan>.708)coachGlass(m,s,a,x0+endspan*.493,Math.min(1.042,endspan-.418),0);
   if(!lead)coachGlass(m,s,a,x1-endspan*.493,Math.min(1.042,endspan-.418),0);
   for(const pos of door)passengerEntrance(m,s,a,pos);
   if(lead)crewBay(m,s,a);
   if(m.mid){
    const sig=door[2]-(s.longCab?.996:.688);
    m.patch('rubber',F,sig-.316,sig+.316,3.171,3.311,.013,.021,1,1,rev);
    m.patch('screen',F,sig-.29,sig+.29,3.184,3.296,.016,.015,1,1,rev);
   }
  }
  m.part='sills';
  const lip=(s.body==='night'?'nightTrim':'edge');
  m.box(lip,(x0+x1)/2,a*(radiusAt(s,s.base)-.067),s.base-.013,x1-x0,.134,.064);
  m.box(s.body==='night'?'nightTrim':'ridge',(x0+x1)/2,a*(W+.009),eave+.009,x1-x0,.037,.042);
  if(m.mid)m.box(s.body==='night'?'night':'polish',(x0+x1)/2,a*(W+.029),eave+.021,x1-x0,.011,.013);
 }
 const ends=lead?[-1]:both;
 for(const sign of ends){
  const x=sign<0?x0:x1;
  const wall=(u,z,d)=>[x+sign*d,u*radiusAt(s,z)/W,z-crown(abs(u)/W)*map(z,3.244,H)];
  m.part='end-wall';
  m.patch(s.body,wall,-W,W,s.base,H,0,0,m.L(24,12,6),7,sign<0);
  const ext=HF?.159:.139;
  m.panel('tar',0,x+sign*ext*.5,0,2.177,1.224,2.328,.141,ext);
  const top=x+sign*(ext+.018);
  m.panel('rubber',0,top,0,2.13,1.073,2.194,.112,.053);
  m.panel('well',0,top+sign*.029,0,2.109,.898,2.025,.061,.026);
  if(m.mid){
   for(let j=0;j<3;j++)m.panel('rubber2',0,x+sign*(.023+j*.049),0,2.177,1.248,2.352,.135,.018);
   for(const a of both){
    m.rod('steel',[x,a*.648,1.21],[x,a*.648,3.314],.021,7);
    m.rod('steel',[x,a*.632,2.73],[x+sign*ext,a*.615,2.73],.023,7);
    m.panel('rubber',0,x+sign*.088,a*1.204,2.071,.184,1.62,.035,.155);
   }
  }
  m.box('gunmetal',x+sign*.07,0,.846,.284,.418,.222);
 }
}
function coachGlass(m,s,a,x,w,split){
 m.part='side-windows';
 const F=flank(s,a),rev=a>0;
 const older=s.design==='three'||s.design==='wedge',nav=s.design==='naval';
 const r=older?.083:nav?.12:.154;
 const b=older?1.936:1.967,t=older?2.952:2.966;
 const layer=(mat,v,d)=>m.patch(mat,F,x-w/2+v,x+w/2-v,b+v,t-v,d,Math.max(.012,r-v),m.L(2,1,1),1,rev);
 layer(older?'edge':'tin',0,.011);
 layer(older?'polish':'seal',.014,.017);
 layer(older?'window':nav?'glass':'sea',.038,.023);
 if(split){
  const j=x+(split-.5)*w;
  m.patch(older?'edge':'rubber',F,j-.03,j+.03,b+.018,t-.018,.028,.012,1,1,rev);
  if(m.mid)m.patch(older?'polish':'edge',F,j-.016,j+.016,b+.016,t-.016,.031,.006,1,1,rev);
 }
 if(m.near){
  const l=x-w/2+.06,h=x+w/2-.06;
  m.patch(older?'polish':'edge',F,l,h,b+.049,b+.059,.025,.001,1,1,rev);
  if(split)m.patch('steel',F,x+w*.199,x+w*.307,t-.101,t-.068,.027,.004,1,1,rev);
 }
}
function passengerEntrance(m,s,a,x){
 m.part='door';
 const W=s.half,F=flank(s,a),rev=a>0,nav=s.body==='night';
 const M=nav?'night':s.design==='three'?'bright':'satin';
 const b=1.12,t=3.108;
 const skin=(mat,l,r,z0,z1,d,radius=0,n=2)=>m.patch(mat,F,x+l,x+r,z0,z1,d,radius,1,n,rev);
 skin('edge',-.697,.697,b-.035,t+.035,.009,[.009,.14]);
 skin('seal',-.669,.669,b-.004,t+.016,.014,[.004,.118]);
 for(const k of both){
  const cx=k*.336;
  skin(M,cx-.317,cx+.317,b+.011,t-.008,.02,[.002,.108],4);
  const w=s.design==='wedge'?.308:s.design==='east'?.37:.411;
  const h=s.design==='wedge'?.995:.946;
  const z=s.design==='wedge'?2.482:2.496;
  skin(nav?'nightTrim':'polish',cx-w/2-.019,cx+w/2+.019,z-h/2-.011,z+h/2+.011,.026,.112);
  skin('seal',cx-w/2,cx+w/2,z-h/2,z+h/2,.03,.095);
  skin('glaze',cx-w/2+.018,cx+w/2-.018,z-h/2+.018,z+h/2-.018,.035,.079);
  if(!m.mid)continue;
  skin('rubber',cx+.314*k-.009,cx+.314*k+.009,b+.019,t-.132,.027);
  if(m.near){
   skin(nav?'nightTrim':'tin',cx-.304,cx+.304,b+.038,b+.062,.028);
   const z1=z-.16;
   skin('grill',cx-.107,cx+.107,z1-.061,z1+.067,.038,.005);
   skin(s.design==='wedge'?'tky':'ivory',cx-.089,cx+.089,z1-.049,z1+.043,.041,.005);
   for(let i=0;i<2;i++)skin('edge',cx-.068,cx+.064,z1-.028+i*.033,z1-.018+i*.033,.044);
   skin('edge',cx-.096,cx+.096,z+.197,z+.211,.04);
  }
 }
 const p=radiusAt(s,b);
 m.box(nav?'gunmetal':'steel',x,a*(p-.025),1.096,1.392,.136,.046);
 m.box(nav?'edge':'tin',x,a*(p+.034),1.114,1.334,.055,.021);
 if(m.mid){
  m.box('seal',x,a*(W+.029),2.131,.019,.014,1.979);
  m.box('edge',x,a*(W+.023),3.137,1.414,.062,.029);
  m.box('tin',x,a*(W+.039),3.154,1.357,.033,.012);
  if(s.flare)m.box('edge',x,a*(radiusAt(s,1.087)-.044),1.061,1.365,.139,.034);
 }
}
