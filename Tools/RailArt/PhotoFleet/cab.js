// Relative to the leading coupler. Primary dial and moving handle align with
// FOTFleet's existing speed / handle transforms. Face normal points to -X.
function cab521(m){
 m.part='console';
 const F=(y,z,d)=>[-1.021+.119*(z-2.094)-d,-y,z];
 m.panel('desk',2,-.922,.826,1.893,.802,1.174,.086,.205,.029);
 m.panel('gunmetal',2,-.881,.891,1.509,.566,.936,.065,.73,.027);
 m.panel('desk',0,-.898,.853,2.117,1.074,.344,.026,.211,.016);
 m.patch('liner',F,-1.337,-.331,1.952,2.297,.003,.022,3,3);
 m.panel('tar',2,-.951,.852,2.305,.304,1.101,.036,.023,.008);
 // Analog instruments. The active speed pointer is generated only by the game.
 for(const [y,r,speed] of [[-.796,.087,true],[-.591,.083,false]]){
  const z=2.094;
  m.rod('steel',F(y,z,.004),F(y,z,.01),r+.01,32);
  m.rod('rubber',F(y,z,.01),F(y,z,.013),r+.005,32);
  if(m.near){
   m.rod('edge',F(y,z,.013),F(y,z,.015),r+.005,40,r+.001,false);
  }
  m.rod('ivory',F(y,z,.013),F(y,z,.014),r,40);
  if(!m.mid)continue;
  for(let j=0;j<=32;j++){
   const a=-2.239+j*4.478/32;
   const q=t=>F(y+sin(a)*r*t,z+cos(a)*r*t,.016);
   m.rod('dial',q(j%4===0?.8:.883),q(.979),j%4===0?.0019:.00091,4);
   if(m.near&&j%4===0){
    const c=speed?String(j*5):String(j/4);
    lettering(m,F,c,y+sin(a)*r*.673,z+cos(a)*r*.673,.0072*c.length,.0123,.017,'dial');
   }
  }
  if(!speed){
   m.rod('tky',F(y,z,.019),F(y-.051,z+.039,.019),.002,5);
   m.rod('dial',F(y,z,.021),F(y+.041,z+.043,.021),.002,5);
  }
  m.rod('polish',F(y,z,.014),F(y,z,.019),.008,10);
 }
 m.part='selector';
 for(const y of [-1.107,-1.064]){
  m.patch('seal',F,y-.021,y+.021,2.048,2.209,.013,.004);
  m.patch('ivory',F,y-.017,y+.017,2.056,2.199,.016,.004);
  m.patch('tky',F,y-.013,y+.014,2.127,2.131,.018,.001);
 }
 for(const [y,z,r] of [[-.961,2.189,.022],[-.967,2.088,.043],[-1.267,2.195,.016],[-1.298,2.093,.035]]){
  m.rod('steel',F(y,z,.005),F(y,z,.022),r+.009,16);
  m.rod('ivory',F(y,z,.022),F(y,z,.04),r,16);
 }
 for(let j=0;j<19;j++){
  const u=-1.275+.0476*j;
  m.patch('edge',F,u-.022,u+.022,1.969,2.007,.022,.002);
  m.patch(j===3?'halo':j===10?'jade':'panel',F,u-.019,u+.019,1.973,2.003,.026,.001);
 }
 m.part='monitor';
 const G=(x,z,d)=>[-1.068-.405*x+.111*(z-2.09)-d,.188-x,z];
 m.patch('desk',G,-.231,.237,1.813,2.281,0,.055);
 m.patch('rubber',G,-.211,.217,1.943,2.25,.009,.023);
 m.patch('screen',G,-.182,.182,1.971,2.224,.016,.015);
 if(m.mid){
  for(let j=0;j<6;j++){
   const x=-.167+.061*j;
   m.rod(j===4?'amber':'ivory',G(x,1.916,.009),G(x,1.916,.029),.017,10);
   m.patch('desk',G,-.16,.16,2.191-.036*j,2.204-.036*j,.021,.004);
  }
 }
 m.part='switches';
 m.panel('rubber',2,-1.24,1.149,2.004,.167,.121,.013,.027);
 m.panel('rubber',2,-1.24,.575,2.004,.167,.116,.013,.027);
 m.rod('polish',[-1.266,.575,2.012],[-1.198,.574,2.154],.012);
 m.panel('tar',2,-1.197,.575,2.162,.068,.128,.027,.046,.011);
 for(let j=0;j<6;j++){
  const y=.666+j*.072;
  if(m.near){
   m.rod('satin',[-1.21,y,1.995],[-1.21,y,2.002],.022,16,.019,false);
   m.rod('tar',[-1.21,y,2.002],[-1.21,y,2.004],.019,16,.016,false);
  }
  m.rod(j===2?'sorange':j===1?'bud':'rubber',[-1.21,y,1.994],[-1.21,y,2.014],.016,9);
 }
 m.box('gunmetal',-1.082,1.321,2.187,.22,.107,.376);
 for(let i=0;i<4;i++)m.rod('steel',[-1.139,1.312,2.033+i*.089],[-1.207,1.312,2.033+i*.089],.034,9);
 m.panel('ivory',0,-1.19,1.215,2.301,.064,.257,.019,.059,.008);
 if(m.near){
  for(let j=0;j<6;j++)m.box('rubber',-1.218,1.214,2.266+j*.017,.007,.034,.008);
  const cord=samples(0,1,74).map(t=>[-1.204+.016*sin(t*21*tau),1.217+.016*cos(t*tau*21),2.186-t*.177]);
  m.path('tar',cord,.005,5);
 }
 m.part='seat';
 m.panel('seat',2,-2.132,.838,1.789,.531,.484,.069,.135,.032);
 m.panel('seat',0,-2.378,.838,2.017,.476,.672,.082,.097,.026);
 m.rod('gunmetal',[-2.117,.819,1.097],[-2.117,.819,1.756],.123,12);
 m.box('desk',-.651,-.93,1.726,.434,.863,.293);
}

// Photo-based trim only. Dynamic needles, commands and handle pivots belong
// to the engine. The existing display plane faces the driver along -X.
function metroDeskTrim(m,id){
 const F=(u,z,d)=>[-1.018-d,-u,z];
 m.part='metro-instrument-trim';
 if(id==='C160'){
  // Keep the three game screens readable. Trim the pair flanking the selector.
  for(const [a,b,c,d] of [[-1.351,-.99,2.,2.249],[-.932,-.466,1.992,2.265]]){
   for(const u of [a-.008,b+.008])
    m.panel('gunmetal',0,-1.027,-u,(c+d)/2,.013,d-c+.01,.003,.013,0,1);
   for(const z of [c-.008,d+.008])
    m.panel('gunmetal',0,-1.027,-(a+b)/2,z,b-a,.013,.003,.013,0,1);
  }
  m.rod('satin',F(-.961,2.142,.001),F(-.961,2.142,.009),.017,12);
  m.rod('rubber',F(-.961,2.142,.009),F(-.961,2.142,.023),.012,12);
  for(let j=0;j<10;j++){
   const z=2.065+j*.014;
   m.patch('well',F,-1.388,-1.377,z,z+.005,.007);
  }
 }else{
  // A spun-metal rim with a black inner return. No fixed speed indication.
  for(const [u,r] of [[-.796,.108],[-.561,.078]]){
   const center=d=>F(u,2.123,d);
   m.rod('gunmetal',center(.012),center(.023),r+.010,36,r+.009,false);
   m.rod(id==='P07'?'satin':'edge',center(.023),center(.026),r+.009,36,r+.004,false);
   m.rod('seal',center(.026),center(.022),r+.004,36,r+.001,false);
  }
 }
}
