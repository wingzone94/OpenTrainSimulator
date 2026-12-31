// Measured on full side elevations: seven metre door pitch, five panes a bay.
const hfBays=[[-5.69,-1.56],[1.3,5.45]];
function hokuWall(m,s,a,x0,x1){
 const F=flank(s,a),rev=a>0,tc=!!s.trailer;
 const H=s.roof-crown(1);
 m.part='sidewall';
 const panel=(l,r,b,t,mat='inox',d=0)=>{
  // The moulded cab reaches back past the crew door.
  if(mat==='inox'&&r>s.seam){
   if(l<s.seam)panel(l,s.seam,b,t);
   panel(Math.max(l,s.seam),r,b,t,'satin',.0001);
   return;
  }
  if(r-l<.0001||t-b<.0001)return;
  const Z=b<1.885&&t>1.885?[b,1.885,t]:[b,t];
  m.surface(mat,(x,z)=>F(x,z,d),[l,r],Z,rev,true,mat==='satin'&&l>=s.seam?hfTone:null);
  if(m.mid&&mat==='inox'){
   m.surface('ivory',(x,z)=>F(x,z,-.098),[l,r],Z,!rev);
  }
 };
 panel(x0,x1,3.094,H);
 panel(x0,x1,s.base,1.112);
 for(let j=0;j<=3;j++){
  const l=j===0?x0:s.doors[j-1]+.659,r=j===3?x1:s.doors[j]-.659;
  const arr=j===0?(tc&&a>0?[]:[[-9.56,-8.58]]):j===3?[[8.4,8.86]]:[hfBays[j-1]];
  const z0=j===3?2.043:1.945,z1=j===3?2.999:2.925;
  panel(l,r,1.112,z0);
  panel(l,r,z1,3.094);
  let next=l;
  for(const [x,y] of arr){
   panel(next,x,z0,z1);
   next=y;
   m.part='window-bank';
   panel(x-.027,y+.027,z0-.036,z0+.017,'rubber',.004);
   panel(x-.027,y+.027,z1-.014,z1+.031,'seal',.004);
   for(const k of [x,y])panel(k-.022,k+.022,z0-.017,z1+.018,'seal',.009);
   const cuts=j===0||j===3?[x,y]:[x,...[.173,.4,.614,.827].map(k=>mix(x,y,k)),y];
   for(let i=1;i<cuts.length;i++){
    const x0=cuts[i-1],x1=cuts[i];
    panel(x0,x1,z0,z1,'clear',-.009);
    if(i>1){
     m.box('rubber',x0,a*(s.half-.011),(z0+z1)*.5,.074,.071,z1-z0);
     if(m.mid)m.box('gunmetal',x0,a*(s.half+.027),(z0+z1)*.5,.041,.009,z1-z0-.038);
    }
    if(m.near){
     panel(x0+.017,x1-.017,z0+.013,z0+.029,'satin',.003);
     panel(x0+.012,x1-.013,z1-.043,z1-.029,'grill',.003);
     if(i===2)panel(x0+.117,x0+.374,z1-.113,z1-.049,'frost',.014);
    }
   }
   m.part='sidewall';
  }
  panel(next,r,z0,z1);
 }
 // Door pockets have a real return and sill. They are not covered by
 // a continuous side quad. The sliding leaf is a separate, instanced asset.
 for(const x of s.doors){
  m.part='portal';
  panel(x-.7,x+.7,3.09,3.137,'satin',.012);
  panel(x-.655,x+.655,3.08,3.092,'seam',.014);
  m.box('polish',x,a*s.half,3.133,1.404,.083,.039);
  m.box('steel',x,a*1.402,1.103,1.37,.175,.079);
  m.box('ochre',x,a*1.463,1.129,1.307,.061,.039);
  for(const b of both){
   const k=x+b*.661;
   panel(k+b*.018-.022,k+b*.018+.022,1.111,3.103,'satin',.015);
   panel(k-b*.006-.006,k-b*.006+.006,1.111,3.09,'seam',.017);
   m.surface('satin',(d,z)=>F(k,z,d),[-.12,.009],[1.115,1.885,3.091],b===a);
  }
 }
 m.part='crew';
 const x=s.crew;
 panel(s.seam-.006,s.seam+.006,s.base,H,'seam',.003);
 for(const i of both){
  panel(x+i*.381-.01,x+i*.381+.01,1.16,3.107,'seam',.003);
  panel(x+i*.341-.017,x+i*.341+.01,1.185,3.065,'tin',.012);
 }
 panel(x-.371,x+.376,3.075,3.095,'seam',.006);
 panel(x-.365,x+.371,1.156,1.207,'seam',.023);
 m.box('steel',x,a*1.458,1.167,.738,.104,.04);
 
 if(m.mid){
  m.rod('polish',F(x-.435,1.492,.044),F(x-.435,2.331,.044),.019,8);
  m.rod('mirror',F(x-.31,1.88,.03),F(x-.2,1.88,.03),.015,7);
  m.rod('satin',F(x+.41,1.492,.044),F(x+.41,2.331,.044),.012,7);
  m.box('edge',x,a*1.177,.969,.74,.291,.065);
  m.patch('seal',F,-3.55,-2.85,3.049,3.239,.011,.033,2,1,rev);
  m.patch('screen',F,-3.53,-2.87,3.063,3.227,.016,.023,2,1,rev);
  m.patch('edge',F,5.6,5.86,2.6,2.86,.026,.012,1,1,rev);
  m.patch('rubber2',F,5.614,5.846,2.62,2.84,.03,.013,1,1,rev);
 }
}
function hokuInterior(m,s){
 m.part='saloon';
 const tc=!!s.trailer;
 m.box('ivory',-1.13,0,3.274,16.989,2.577,.025);
 m.box('edge',7.64,0,2.237,.063,2.813,2.277);
 if(!m.mid)return;
 for(const a of both){
  m.box('ivory',-1.127,a*.684,3.199,16.885,.139,.073);
  m.box('snow',-1.127,a*.684,3.156,16.876,.091,.021);
  for(const [l,r] of hfBays){
   const centre=(l+r)*.5;
   m.box('sand',centre,a*1.315,1.515,r-l+.472,.076,.731);
   m.box('edge',centre,a*1.254,1.886,r-l+.419,.131,.038);
   m.box('satin',centre,a*1.157,2.986,r-l+.416,.435,.038);
   m.rod('polish',[l-.34,a*.769,2.899],[r+.34,a*.769,2.899],.018,7);
   for(let j=0;j<5;j++){
    const x=centre+(j-2)*.899,sign=j===4?1:-1;
    m.box('gunmetal',x,a*.922,1.307,.273,.164,.397);
    m.panel('seat',2,x,a*.921,1.525,.561,.889,.076,.137,0,1);
    m.panel('navseat',0,x+sign*.291,a*.923,1.821,.912,.678,.071,.093,0,1);
    for(const side of both){
     const y=a*.924+side*.218;
     if(m.near)m.panel('seat',0,x+sign*.252,y,1.809,.405,.577,.054,.115,0,2);
     m.box(j===4&&l>0?'bud':'frost',x+sign*.266,y,2.103,.341,.115,.164);
    }
    if(m.near){
     m.rod('satin',[x-.009,a*.476,1.659],[x+.266,a*.476,1.663],.026,6);
     m.rod('polish',[x,a*.914,2.982],[x,a*1.219,3.238],.012,5);
    }
   }
   for(const end of [l-.398,r+.398]){
    m.rod('tin',[end,a*.467,1.133],[end,a*.467,2.867],.018,7);
    m.panel('ivory',0,end,a*.941,1.538,.903,.84,.065,.051,.018,1);
    if(m.near)m.box('seat',end+Math.sign(end-centre)*.065,a*.915,1.544,.076,.801,.379);
   }
  }
  if(!tc){
   m.box('seat',-9.014,a*1.134,1.491,1.426,.479,.167);
   m.box('navseat',-9.014,a*1.286,1.796,1.463,.154,.555);
  }
  for(const x of s.doors){
   m.box('ivory',x,a*1.263,3.144,1.525,.23,.145);
   for(const dir of both)m.rod('polish',[x+.698*dir,a*1.232,1.135],[x+.698*dir,a*1.232,3.106],.018,7);
  }
 }
 if(tc){
  m.panel('ivory',2,-8.947,.771,2.183,1.632,1.208,.154,2.144);
  m.panel('edge',1,-8.96,.163,2.032,.937,1.741,.048,.03);
  m.panel('frost',1,-8.96,.132,2.036,.899,1.711,.038,.038);
  m.box('steel',-8.978,-1.347,1.805,1.54,.077,.089);
 }
}
function leaf521(m){
 m.part='leaf';
 const F=(x,z,d)=>[x,radiusAt(stock.HF01,z)-1.44-.031+d,z];
 const p=(mat,l,r,b,t,d=0)=>{
  const zs=b<1.885&&t>1.885?[b,1.885,t]:[b,t];
  m.surface(mat,(x,z)=>F(x,z,d),[l,r],zs,true);
  if(m.mid&&['bright','clear','seal','rubber'].includes(mat))
   m.surface(mat==='bright'?'frost':mat,(x,z)=>F(x,z,-.039-d),[l,r],zs,false);
 };
 p('bright',-.321,.321,1.112,2.016);
 p('bright',-.321,.321,2.974,3.097);
 for(const a of both){
  const x=.273*a;
  p('bright',x-.048,x+.048,2.016,2.974);
  p('seal',.243*a-.016,.243*a+.016,2.02,2.981,.004);
  p('seam',.314*a-.007,.314*a+.007,1.122,3.093,.009);
  m.surface('satin',(d,z)=>F(a*.32,z,d),[-.034,0],[1.115,1.885,3.092],a>0);
 }
 p('seal',-.262,.262,2.011,2.064,.005);
 p('seal',-.262,.262,2.941,2.981,.005);
 p('clear',-.246,.246,2.043,2.951,-.009);
 p('edge',-.31,.31,1.128,1.154,.012);
 if(m.mid){
  p('edge',-.103,.103,2.202,2.274,.009);
  p('frost',-.085,.085,2.211,2.263,.013);
 }
}

// Door-side bench dividers in the Tokyo Metro photo set. These are inserts
// on top of the existing low panels. Stop short of the passenger aperture.
function metroDividers(m,s,lead){
 const wide=s.id==='P15',W=s.half-.19;
 const doors=lead?s.doors:s.midDoors;
 const offset=.823+(s.gate||.656)-.656;
 m.part='metro-dividers';
 for(let i=1;i<doors.length;i++)for(const a of both){
  for(const x of [doors[i-1]+offset,doors[i]-offset]){
   const v=W-.487;
   const edge=wide?[[v,2.027],[v+.035,2.101],[v+.19,2.246],[v+.42,2.378],[v+.54,2.404]]:
                   [[v,2.124],[v+.14,2.155],[v+.33,2.23],[v+.54,2.35]];
   // Use a curved upper contour, leaving the sight line over each divider.
   const lip=edge.map(([y,z])=>[x,a*y,z]);
   const foot=edge.map(([y])=>[x,a*y,1.984]);
   for(const sign of both){
    const side=p=>p.map(([u,y,z])=>[u+sign*.026,y,z]);
    m.grid(wide?'frost':'navseat',[side(foot),side(lip)],sign!==a);
   }
   m.grid('tin',[lip.map(([u,y,z])=>[u-.026,y,z]),lip.map(([u,y,z])=>[u+.026,y,z])],a>0);
   for(const k of [0,lip.length-1]){
    const [u,y,z]=lip[k];
    m.box('satin',u,y,(z+1.984)/2,.052,.009,z-1.984);
   }
   if(!wide){
    // Bright sleeve follows the fixed handrail, away from the sliding leaf.
    m.rod('ochre',[x,a*(W-.522),1.94],[x,a*(W-.52),2.73],.021,7);
    m.rod('polish',[x,a*(W-.52),2.115],[x,a*v,2.115],.014,6);
   }
  }
 }
}
