// Dimensions in the cab are relative to the front coupling plane. The same
// centres and angular ranges are used by FleetView. P/B are command ratios,
// deliberately not a pretend measurement of brake cylinder pressure.
function branchDesk(m,id){
 // A common instrument layout does not imply a common consist. Preserve
 // the actual catalogue count before resolving the donor console.
 const cars=localShapes[id].cars;
 const sunrise=id==='W285',slim=['H7000','V251','C353','C383'].includes(id),bow=id==='C353'; // the tapered nose leaves no room for the full console
 if(!sunrise)id=kinOf(localShapes[id]);
 const traditional=localShapes[id].jnr||id==='G211'||id==='Y205';
 const west=sunrise||id==='U223'||id==='U227',gauges=sunrise||traditional||id==='A131'||id==='G313'||id==='U223';
 const wide=id==='N233'||id==='Y233'||id==='Y205',legacy=localShapes[id].jnr;
 const tint=paintB3({W285:'555449',U115:'67927d',U113:'71978a',G211:'728b8c',Y205:'6e8491',G313:'55757b',G315:'434d51',U223:'555550',U227:'4e5359',A131:'58666d',N233:'4f6676',Y233:'4f6676'}[id]);
 const F=(u,z,d=0)=>[-1.018-d,-u,z],center=-.796,h=2.123;
 const key=traditional?'cast':'desk',face=legacy?'gunmetal':'liner',plate=traditional?'ivory':'rubber';
 m.part='desk';
 const cx=slim?-.616:sunrise?-.716:wide?-.724:-.799,w=slim?1.126:sunrise?1.39:wide?1.342:1.084;
 const l=cx-w/2,r=cx+w/2;
 m.panel(key,2,-.869,-cx,1.518,.724,w-.169,.047,.817,.025,3);
 if(sunrise){
  m.part='sunrise-console';
  const start=m.faces.length;
  m.panel('white',2,-.966,-cx,1.916,.9,w,.061,.116,.026,4);
  m.panel('white',0,-1.38,-cx,1.846,w-.035,.12,.038,.085,.02,4);
  tintFaces(m,start,paintB3('884f32'));
  if(m.mid)for(let i=0;i<6;i++){
   const x=-1.38+i*.057;
   const first=m.faces.length;
   m.box('white',x,-cx,1.9745,.002,w-.09,.001);
   tintFaces(m,first,paintB3('613a26'));
  }
  m.part='desk';
 }else m.panel(key,2,-.935,-cx,1.916,.823,w,.061,.116,.026,4);
 m.panel(key,0,-.89,-cx,2.109,w-.013,.362,.049,.244,.019);
 m.patch('white',F,l,r,1.921,2.302,.0,.037,4,2,false,tint);
 m.panel('rubber',2,-.927,-cx,2.311,.367,w+.009,.029,.031,.011,3);
 // Recessed gauge has one visible scale; the two pointers are separate
 // driven components on the lead car only.
 const dial=(u,z,r,limit,negative,caption)=>{
  const active=limit>=140,base=negative?'dial':legacy?'ivory':'frost';
  const ink=negative?'snow':'dial';
  m.part=active?'speedometer':'controller-indicator';
  const n=m.L(52,30,12);
  if(gauges){
   m.rod('rubber',F(u,z,.001),F(u,z,.008),r+.015,n);
   m.rod('satin',F(u,z,.009),F(u,z,.014),r+.008,n);
  }
  // Recess the face inside the analog bezel. Preserve the pointer plane
  // and the full arc of the outermost scale ticks.
  if(gauges&&m.near){
   m.rod('edge',F(u,z,.014),F(u,z,.022),r+.008,n,r+.004,false);
   m.rod('seal',F(u,z,.022),F(u,z,.0225),r+.004,n,r+.0005,false);
  }
  m.rod(base,F(u,z,.015),F(u,z,.021),r,n);
  if(!m.mid)return;
  const count=active?limit/5:16;
  for(let i=0;i<=count;i++){
   const mid=active?i%4===0:i%2===0;
   const a=-2.33+4.66*i/count;
   const pt=k=>F(u+r*Math.sin(a)*k,z+r*Math.cos(a)*k,.023);
   m.rod(mid&&active&&i>=24?'tky':ink,pt(mid?.817:.908),pt(.985),mid?.00195:.00105,4);
   if(m.near&&mid){
    const num=active?String(i*5):i===8?'0':String(abs(i-8)/2);
    lettering(m,F,num,u+r*sin(a)*.65,z+r*cos(a)*.65,.066*r*num.length,.12*r,.024,ink);
   }
  }
  if(m.near)lettering(m,F,caption,u,z-r*.32,.069*r*caption.length,.112*r,.025,ink);
  m.rod('edge',F(u,z,.021),F(u,z,.026),r*.086,10);
 };
 const screen=(a,b,c,d,main=false)=>{
  m.part='screen';
  m.patch('tar',F,a-.018,b+.018,c-.016,d+.016,.005,.014,3,2);
  if(m.near){
   // Return the monitor gasket into the display rather than leaving
   // two separated planes when seen obliquely.
   for(const sign of both){
    const x=sign<0?a:b;
    m.surface('rubber',(v,t)=>F(x+sign*.006*(1-t),v,.005+t*.006),[c+.008,d-.008],[0,1],sign<0,false);
   }
  }
  if(m.near){
   // Top and bottom returns complete the gasket on oblique cab views.
   for(const sign of both){
    const z=sign<0?c:d;
    m.surface('rubber',(u,t)=>F(u,z+sign*.006*(1-t),.005+t*.006),
     [a+.007,b-.007],[0,1],sign<0,false);
   }
  }
  m.patch('panel',F,a,b,c,d,.011,.007,3,2);
  if(!m.mid)return;
  if(!main){
   m.patch('seat',F,a+.005,b-.005,d-.031,d-.006,.015);
   if(m.near)lettering(m,F,a<-.6?'FORMATION':'MONITOR',(a+b)*.5,d-.018,.087,.011,.021,'snow');
   const slot=(b-a-.02)/cars;
   for(let k=0;k<cars;k++){
    const x=a+.01+k*slot;
    m.patch(k===0?'jade':a<-.6?'steel':'nightTrim',F,x,x+slot-.003,d-.084,d-.053,.016,.003);
    if(m.near)lettering(m,F,String(cars-k),x+slot*.5,d-.068,Math.min(slot-.005,k<cars-9?.013:.008),.011,.019,k?'snow':'dial');
   }
   for(let j=0;j<4;j++){
    m.patch('seat',F,a+.009,b-.009,c+.013+j*.024,c+.032+j*.024,.016);
    if(m.near){
     m.patch('steel',F,a+.033,b-.081,c+.018+j*.024,c+.026+j*.024,.019);
     m.patch('jade',F,b-.034,b-.016,c+.017+j*.024,c+.023+j*.024,.019);
    }
   }
  }else{
   m.patch('seat',F,a+.005,b-.005,d-.023,d-.005,.014);
   if(m.near)lettering(m,F,'SPEED',(a+b)*.5,d-.014,.064,.012,.016,'snow');
  }
 };
 if(sunrise){
  // 285: raised two-handle cab. The two moving pointers still use the
  // common pivots. The small auxiliary scale has no simulated reading.
  m.part='sunrise-instruments';
  m.patch('gunmetal',F,-1.301,-.441,1.992,2.257,.001,.016);
  for(const u of [-1.261,-1.227]){
   m.patch('tar',F,u-.016,u+.016,2.037,2.216,.006);
   m.patch('ivory',F,u-.012,u+.012,2.044,2.209,.009);
   if(m.near)for(let i=0;i<=12;i++)m.patch('dial',F,u-.011,u-(i%3?.005:0),2.05+i*.012,2.052+i*.012,.012);
  }
  const n=m.L(44,22,10);
  m.rod('rubber',F(-1.115,h,.003),F(-1.115,h,.015),.084,n);
  m.rod('frost',F(-1.115,h,.015),F(-1.115,h,.018),.074,n);
  if(m.mid)for(let i=0;i<=24;i++){
   const t=-2.2+4.4*i/24,P=r=>F(-1.115+sin(t)*r,h+cos(t)*r,.02);
   m.rod('dial',P(i%4?.064:.055),P(.071),.0013,4);
  }
  m.part='sunrise-watch';
  m.rod('tar',F(-.98,h,.006),F(-.98,h,.009),.047,n);
  m.rod('satin',F(-.98,h,.009),F(-.98,h,.027),.05,n,.046,false);
  m.rod('rubber',F(-.98,h,.027),F(-.98,h,.01),.046,n,.041,false);
  m.part='sunrise-monitor';
  const G=(u,z,d=0)=>F(u,z,.012+.30*(u+.419)+d);
  m.patch('rubber',G,-.419,-.15,1.995,2.258,0,.019,4,2);
  m.patch('edge',G,-.404,-.165,2.016,2.243,.004,.015);
  m.patch('panel',G,-.394,-.175,2.027,2.232,.007,.012);
  m.patch('gunmetal',G,-.145,-.038,1.995,2.258,0,.009);
  if(m.mid){
   m.patch('screen',G,-.135,-.048,2.174,2.237,.004);
   for(let i=0;i<3;i++)for(let j=0;j<5;j++){
    const u=-.13+.028*i,z=2.017+.03*j;
    m.patch(j===0&&i===2?'jade':'gray',G,u,u+.021,z,z+.022,.007,.003);
   }
  }
  for(const [l0,r0] of [[-.419,-.15],[-.145,-.038]])for(const z of [1.995,2.258])
   m.surface('rubber',(u,t)=>F(u,z,.001+t*(.011+.3*(u+.419))),[l0,r0],[0,1],z>2,true);
  for(const u of [-.419,-.15,-.145,-.038])
   m.surface('rubber',(z,t)=>F(u,z,.001+t*(.011+.3*(u+.419))),[1.995,2.258],[0,1],u===-.419||u===-.145,true);
 }else if(!gauges){
  if(wide){
   screen(-1.351,-.99,2.,2.249);
   screen(-.932,-.466,1.992,2.265,true);
   screen(-.417,-.128,1.994,2.252);
  }else{
   screen(-1.291,-.983,2.003,2.251);
   screen(-.931,-.334,1.994,2.267,true);
  }
 }else{
  m.patch(face,F,-1.093,-.46,1.991,2.254,.004,.018);
  if(!traditional)screen(-1.313,-1.123,2.003,2.262);
  else for(const z of [2.055,2.195]){
   m.rod('edge',F(-1.205,z,.001),F(-1.205,z,.012),.055,m.L(30,16,8));
   m.rod('ivory',F(-1.205,z,.012),F(-1.205,z,.018),.05,m.L(30,16,8));
   if(m.near){
    // Inset the two auxiliary dial faces inside the dark raised returns.
    m.rod('rubber',F(-1.205,z,.012),F(-1.205,z,.022),.055,32,.052,false);
    m.rod('satin',F(-1.205,z,.022),F(-1.205,z,.023),.052,32,.0495,false);
    m.rod('tar',F(-1.205,z,.023),F(-1.205,z,.018),.0495,32,.049,false);
    m.rod('cast',F(-1.205,z,.021),F(-1.205,z,.024),.0048,10);
   }
   if(m.mid)for(let k=0;k<12;k++){
    const a=-1.72+k*.31;
    const pt=f=>F(-1.205+sin(a)*f,z+cos(a)*f,.021);
    m.rod('tar',pt(.038),pt(.049),.0015,4);
   }
   m.rod('dial',F(-1.205,z,.021),F(-1.234,z+.026,.021),.002,5);
  }
  if(id==='G313'||id==='A131'||id==='U223'){
   const G=(u,z,d)=>[-.957-.433*u-d,.129-u,z];
   m.patch('rubber',G,-.141,.186,1.951,2.261,.02,.025,3,2);
   m.patch('screen',G,-.119,.166,1.996,2.238,.026,.011,3,2);
   if(m.mid)for(let j=0;j<5;j++){
    m.patch(j===4?'steel':'desk',G,-.108,.152,2.008+.045*j,2.044+.045*j,.03);
    m.rod(j===1?'jade':'ivory',G(-.098+j*.059,1.976,.021),G(-.098+j*.059,1.976,.033),.011,m.sides);
   }
  }
 }
 dial(center,h,.108,sunrise?160:140,!gauges||id==='G313'||id==='A131','KM/H');
 dial(-.561,h,.078,8,!gauges,'P  B');
 m.part='annunciators';
 const lamps=sunrise?15:legacy?8:traditional?12:wide?20:13;
 const sx=(w-.133)/lamps;
 for(let i=0;i<lamps;i++){
  const u=l+.064+(i+.5)*sx;
  m.patch('tar',F,u-sx*.496,u+sx*.496,1.937,1.98,.011,.003);
  m.patch(i===1?(traditional?'warm':'jade'):i===5?'halo':i===7?'gray':face,F,u-sx*.438,u+sx*.438,1.941,1.975,.016,.002);
  if(m.near&&i%3===0)m.patch('edge',F,u-sx*.294,u+sx*.294,1.954,1.961,.019);
 }
 m.part='control-binnacles';
 // Shared pivot coordinates are millimetre-aligned to the moving handles.
 for(const u of [-1.149,-.392]){
  if(traditional){
   m.rod('steel',[-1.248,-u,1.932],[-1.248,-u,2.061],.102,m.L(24,12,6));
   m.rod('tar',[-1.248,-u,2.061],[-1.248,-u,2.084],.089,m.L(24,12,6));
   if(m.mid)for(let j=0;j<8;j++){
    const a=-.541+j*.19,fx=-1.248+.104*sin(a),y=-u+(u<-.8?-1:1)*.105*cos(a);
    m.box('ivory',fx,y,2.051,.01,.012,.029);
   }
  }else if(u<-.8||west){
   m.panel('gunmetal',2,-1.248,-u,1.994,.328,.158,.027,.079,.015);
   m.panel('rubber',2,-1.248,-u,2.034,.268,.051,.022,.012);
   if(m.mid)for(let j=0;j<9;j++)m.box('ivory',-1.365+j*.029,-u+.043,2.038,.009,.022,.008);
  }else{
   m.rod('steel',[-1.21,-u,1.972],[-1.23,-u,2.131],.016);
   m.rod('tar',[-1.23,-u-.094,2.131],[-1.23,-u+.068,2.131],.027);
  }
 }
 if(m.mid){
  m.part='switches';
  for(let j=0;j<7;j++){
   const y=.562+j*.071,z=1.979;
   m.rod('tar',[-1.158,y,z-.011],[-1.158,y,z+.015],.028,10);
   m.rod(j===3?'tky':j===6?'bud':traditional?'wheel':'ivory',[-1.158,y,z+.014],[-1.158,y,z+.028],.019,10);
   if(m.near){
    // Sloped collar around the existing plunger, below the button face.
    m.rod('satin',[-1.158,y,z+.015],[-1.158,y,z+.019],.028,14,.021,false);
    m.box(plate,-1.212,y,1.979,.027,.047,.009);
    m.box('steel',-1.212,y,1.985,.008,.025,.004);
   }
  }
  for(let j=0;j<3;j++){
   const y=.602+j*.105;
   m.rod('satin',[-1.298,y,1.97],[-1.298,y,1.993],.029,m.sides);
   m.rod('rubber',[-1.298,y,1.993],[-1.279,y,2.037],.011,m.sides);
  }
  const radio=sunrise?1.355:wide?.048:1.305;
  m.panel('gunmetal',0,-1.046,radio,2.254,.081,.344,.016,.068,.009);
  m.panel(legacy?'ivory':'tar',0,-1.112,radio,2.275,.059,.257,.023,.051,.012);
  for(const z of [2.181,2.377]){
   m.panel(legacy?'ivory':'rubber',0,-1.139,radio,z,.074,.064,.013,.066,.012);
   if(m.near)for(let i=0;i<4;i++)m.box('grill',-1.174,radio,z-.014+.01*i,.005,.04,.003);
  }
  if(m.near){
   const cord=samples(0,1,72).map(t=>[-1.13+.012*sin(17*tau*t),radio+.012*cos(17*tau*t),2.143-t*.161]);
   m.path('tar',cord,.004,5);
   for(let k=0;k<14;k++)m.box('grill',-.907,.546+.037*k,2.328,.118,.009,.005);
  }
 }
 // Alarm confirmation unit and timetable stand on the hood, kept low so that
 // the line ahead stays visible. Placing is composed, not measured.
 if(m.mid&&!sunrise){
  m.part='ats-unit';
  const A=(u,z,d=0)=>[-1.062-d,-u,z],au=r-.115;
  m.panel('gunmetal',0,-1.02,-au,2.368,.158,.088,.012,.084,.009);
  m.patch(plate,A,au-.071,au+.071,2.331,2.405,.002,.006);
  m.rod('steel',A(au-.034,2.363,.002),A(au-.034,2.363,.012),.026,m.sides);
  m.rod('tky',A(au-.034,2.363,.012),A(au-.034,2.363,.026),.02,m.sides);
  for(const [j,c] of ['warm','jade'].entries())m.rod(c,A(au+.022+j*.032,2.374,.002),A(au+.022+j*.032,2.374,.009),.01,m.sides);
  if(m.near){
   lettering(m,A,'ATS',au+.038,2.35,.044,.014,.004,traditional?'dial':'snow');
   for(const e of both)for(const h of both)m.rod('steel',A(au+e*.064,2.368+h*.03,.002),A(au+e*.064,2.368+h*.03,.005),.0035,6);
  }
  m.part='timetable';
  const tu=l+.135,T=(u,z,d=0)=>[-1.03+(z-2.33)*.42-d,-u,z];
  m.patch('steel',T,tu-.088,tu+.088,2.33,2.452,.0,.006);
  m.patch('ivory',T,tu-.08,tu+.08,2.337,2.44,.003,.003);
  m.box('steel',-1.045,-tu,2.334,.03,.182,.012);
  if(m.near){
   for(let j=0;j<8;j++)m.patch('dial',T,tu-.073,tu+.073,2.343+j*.0112,2.3436+j*.0112,.004);
   for(const k of [-.026,.024])m.patch('dial',T,tu+k,tu+k+.0008,2.343,2.434,.004);
   for(let j=0;j<7;j++)for(const [k,w0] of [[-.05,.036],[-.001,.026],[.048,.03]])
    m.patch('gray',T,tu+k-w0*(j%3?.42:.5),tu+k+w0*.42,2.3465+j*.0112,2.3505+j*.0112,.0045);
   m.rod('satin',T(tu,2.444,.002),T(tu,2.444,.012),.012,10);
  }
  // Service door under the desk: seam, hinges, latch and a scuffed kick plate.
  m.part='desk-door';
  const D=(u,z,d=0)=>[-1.232-d,-u,z],db=1.235,dt=1.785;
  for(const [a,b] of [[l+.13,cx-.012],[cx+.012,r-.13]]){
   m.patch('tar',D,a-.005,b+.005,db-.005,dt+.005,.001,.014);
   m.patch(key,D,a,b,db,dt,.006,.012);
   m.patch('edge',D,a+.012,b-.012,db+.012,db+.108,.009,.004);
   if(m.near){
    const side=a<cx-.1?b-.05:a+.05;
    m.rod('steel',D(side,1.53,.006),D(side,1.53,.017),.019,12);
    m.box('tar',-1.25,-side,1.53,.003,.005,.024);
    for(const z of [1.36,1.68])m.box('steel',-1.243,-(a<cx-.1?a:b),z,.012,.018,.062);
   }
  }
 }
 m.part='footwell';
 for(const y of [.63,.94]){
  m.panel('under',2,-1.319,y,1.166,.344,.249,.018,.037);
  if(m.mid)for(let i=0;i<7;i++)m.box('edge',-1.45+.042*i,y,1.187,.008,.214,.01);
 }
 m.part='cab-seat';
 const chair=sunrise?'white':legacy?'upholstery':west?'factory':id==='A131'?'seat':'navseat';
 m.rod('cast',[-2.216,.81,1.111],[-2.216,.81,1.735],.116,m.sides);
 const fabric=m.faces.length;
 m.panel(chair,2,-2.193,.81,1.738,.585,.502,.069,.154,.032);
 m.panel(chair,0,-2.464,.81,2.084,.5,.691,.084,.136,.028);
 if(m.mid){
  m.panel(chair,0,-2.516,.81,2.537,.341,.19,.054,.156,.018);
  for(const a of both)m.panel('rubber',2,-2.284,.81+.276*a,1.979,.352,.063,.027,.051);
 }
 if(sunrise){
  for(const a of both){
   m.panel(chair,0,-2.406,.81+a*.211,2.099,.091,.59,.041,.157,.034);
   if(m.mid)m.panel(chair,2,-2.28,.81+a*.276,2.018,.348,.073,.028,.052,.011);
  }
  tintFaces(m,fabric,paintB3('9ea473'),'white');
  return;
 }
 m.part='assistant-desk';
 m.panel(key,2,-.807,slim?-.842:-.887,1.948,.545,slim?.754:.844,.061,.079,.016);
 bow?m.box(key,-.886,-.90,1.534,.20,.40,.767):m.box(key,-.787,-.986,1.534,.398,.559,.767);
 if(m.mid){
  for(let i=0;i<6;i++)m.rod(i===3?'tky':'rubber',[-.894,-.891+i*.062,1.98],[-.894,-.891+i*.062,2.011],.019,m.sides);
  m.rod('steel',[-1.052,-.61,2.096],[-1.052,-1.216,2.096],.016,m.sides);
  for(const y of [-.61,-1.216])m.rod('steel',[-1.052,y,2.096],[-.951,y,1.98],.016,m.sides);
 }
}
