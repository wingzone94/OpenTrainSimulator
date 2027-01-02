// Steel front of the 115-1000 and its 113 sisters, high cab with sealed beams.
// Read from Commons Series115-1000_T1040.jpg (3224 px wide) at 203 px per metre:
// body width 2.90 m and foot of the body at 1.00 m. Depths are estimates. The glass
// starts at 2.42 m, 9 cm lower than on the car, because the driver looks through it.
const jnr115=id=>['S115','T113','Y113','Y115','N115','K115'].includes(id);
function jnr115Front(m,s,F){
 const body=z=>faceTone(s,z),door=s.doorTint||body(2.2),lo=2.415,hi=3.095,bare=paintB3('8d8784');
 const n=m.L(22,12,7);
 const dyed=(fn,tint)=>{const k=m.faces.length;fn();tintFaces(m,k,tint,'white')};
 // A thin pressed step: section drawn from the skin outwards and back.
 const ledge=(u0,u1,z,depth,th,tint)=>{
  const S=[[.002,0],[depth,-.002],[depth,-th],[.002,-th-depth*.25]];
  m.surface('white',(u,k)=>F(u,z+S[k][1],S[k][0]),samples(u0,u1,m.L(10,5,2)),[0,1,2,3],true,false,tint);
  for(const u of [u0,u1])m.surface('white',(d,k)=>F(u,z-k*(th+.002),d),[.002,depth],[0,1],u===u0,false,tint);
 };
 // Turned housing of a lamp or a horn: [depth, radius] from the skin to the lens.
 const collar=(u,z,rows,tint)=>m.grid('white',rows.map(([d,r])=>samples(0,tau,n).map(t=>F(u+r*cos(t),z+r*sin(t),d))),false,true,tint);
 // Lower colour: its top edge rounds off towards the gangway, or sweeps down on the 113.
 const edge=s.faceRows.length>1?s.faceRows[1][0]:1.85;
 if(s.faceRows.length===3){
  m.part='front-livery';
  const r=.175,c=.635,low=s.kintaro?u=>bib(u)+edge-1.85:u=>edge-r*(1-sqrt(Math.max(0,1-Math.min(1,(c-abs(u))/r)**2)));
  for(const a of both)m.ribbon('white',F,samples(a*(s.kintaro?.44:c-r),a*(s.kintaro?1.06:c),m.L(18,10,6)),u=>[u,low(u)],u=>[u,edge+.012],.0035,a<0,()=>door);
 }
 for(const a of both){
  // One strip of glass from the gangway round the cheek, in a slim black rubber.
  m.part='screen-frame';
  const at=a*.9535,hw=.4985;
  m.patch('rubber',F,at-hw,at+hw,lo-.032,hi,.018,[.085,.085],m.L(16,10,6),8);
  m.patch('windscreen',F,at-hw+.030,at+hw-.006,lo-.004,hi-.030,.022,[.062,.062],m.L(16,10,6),8);
  wrapPane(m,s,F,a,1.273,lo-.030,hi-.002,9.336,.042,.012);
  // Bright pillar between the flat pane and the curved one.
  // The opening for the driver's view is not cut through it.
  m.part='cab-placard';
  m.rod('polish',F(a*1.262,lo-.010,.040),F(a*1.262,hi-.022,.040),.0135,m.L(8,6,4));
  m.part='lamps';
  const x=a*.985,zh=2.105,zt=1.590;
  collar(x,zh,[[.001,.120],[.040,.116],[.050,.108],[.046,.098]],body(zh));
  lens(m,F,x,zh,.083,.038,s.back?'marker':'warm');
  collar(x,zt,[[.001,.092],[.058,.088],[.066,.078],[.052,.066]],body(zt));
  lens(m,F,x,zt,.055,.040,s.back?'tail':'unlit');
  // Horn behind a round lid with a hinge bar, and the bracket above it.
  m.part='typhon';
  const y=a*.603,zy=s.lowTyphon?1.405:2.110,lid=s.lowTyphon?door:body(zy);
  collar(y,zy,[[.001,.112],[.022,.110],[.027,.101],[.014,.096]],lid);
  m.patch('seal',F,y-.096,y+.096,zy-.096,zy+.096,.012,.0955,8,8);
  m.patch('white',F,y-.088,y+.088,zy-.088,zy+.088,.016,.0875,8,8,false,lid);
  if(m.mid){
   dyed(()=>m.rod('white',F(y,zy-.100,.024),F(y,zy+.100,.024),.012,6),lid);
   for(const b of both)m.patch('well',F,y+b*.074-.010,y+b*.074+.010,zy-.022,zy+.022,.018,.002,1,2);
   if(!s.lowTyphon)m.patch('white',F,y-.060,y+.060,zy+.104,zy+.165,.022,.006,3,2,false,lid.map(v=>v*.9));
  }
  m.part='step-ledges';
  ledge(a>0?.510:-1.250,a>0?1.250:-.510,2.345,.026,.014,body(2.345));
  ledge(a>0?.510:-1.200,a>0?1.200:-.510,1.268,.105,.014,body(1.268));
  if(m.mid){
   for(const u of [.72,1.03])m.surface('white',(d,k)=>F(a*u,1.254-k*.055*(1-d/.085),.002+d),[0,.085],[0,1],false,false,body(1.25).map(v=>v*.6));
   const grip=(p,q,z0,z1)=>dyed(()=>{m.rod('white',F(a*p,z0,.040),F(a*q,z1,.040),.009,6);m.rod('white',F(a*p,z0,.0),F(a*p,z0,.040),.008,5);m.rod('white',F(a*q,z1,.0),F(a*q,z1,.040),.008,5)},body((z0+z1)/2));
   grip(.53,.68,1.665,1.665);grip(.625,.625,3.315,3.425);
  }
 }
 // Gangway: narrow door, deep bare frame for the bellows, clamps and two lifting eyes.
 m.part='gangway-surround';
 m.patch('shade',F,-.455,.455,1.090,3.165,.020,.09,8,8);
 m.patch('white',F,-.425,.425,1.120,3.140,.050,.075,9,8,false,()=>door);
 m.patch('rubber',F,-.372,.372,2.375,3.085,.056,.095,8,8);
 m.patch('windscreen',F,-.345,.345,2.402,3.058,.060,.075,8,8);
 const proud=(u0,u1,z)=>m.surface('white',(u,k)=>F(u,z+[0,0,-.012][k],[.050,.064,.050][k]),[u0,u1],[0,1,2],true,false,door);
 if(m.mid){
  proud(-.245,.245,2.300);proud(-.110,.110,1.985);
  m.surface('white',(u,k)=>F(u,1.235-.018*k,.052+.060*(k>0)),[-.30,.30],[0,1],true,false,door);
  m.rod('polish',F(-.385,2.185,.075),F(-.275,2.185,.082),.013,6);m.patch('steel',F,-.400,-.365,2.150,2.225,.060,.008,2,2);
 }
 if(!s.back||s.frameBothEnds){
  dyed(()=>cabRim(m,F,.490,1.105,3.185,.125,[
   ['white',0,.004,.002,.112],['white',.002,.112,.012,.126],['white',.012,.126,.070,.126],['white',.070,.126,.080,.114],['white',.080,.114,.082,.052]]),bare);
  if(m.mid){
   dyed(()=>{
    for(const a of both){const c=F(a*.232,3.225,.108);m.rod('white',[c[0]-.018,c[1],c[2]],[c[0]+.016,c[1],c[2]],.050,10)}
    for(const a of both)for(const [z,up] of [[2.93,-.07],[2.11,.012],[1.345,.012]])m.rod('white',F(a*.412,z,.132),F(a*.300,z+up,.138),.008,6);
   },bare.map(v=>v*1.08));
   for(const a of both)for(const [z,up] of [[2.93,-.07],[2.11,.012],[1.345,.012]])m.patch('satin',F,a*.420-.020,a*.420+.020,z-.028,z+.028,.130,.006,2,2);
   if(m.near)for(const u of [-.30,-.10,.10,.30])washer(m,F,u,3.148,.126,.006,'gunmetal');
  }
 }
 // Blind box standing upright against the curve of the roof.
 m.part='destination';
 const flat=F(0,3.24)[0],G=(u,z,d=0)=>[flat+d-.030*(u/.425)**2,u,z],top=body(3.4);
 dyed(()=>cabRim(m,G,.425,3.200,3.560,.075,[['white',0,-.42,0,.046],['white',0,.046,.012,.060],['white',.012,.060,.090,.060]]),top);
 m.patch('rubber',G,-.346,.346,3.238,3.494,.0605,.050,8,5);
 m.patch('white',G,-.324,.324,3.258,3.474,.064,.036,8,4,false,paintB3(s.blind?s.blind[0]:'d9d2bd'));
 if(m.mid&&!s.blind)lettering(m,G,'普通',0,3.366,.44,.150,.068,'gunmetal');
 m.part='cab-placard';
 if(s.number!==''){
  m.patch('ivory',F,-1.415,-1.290,2.945,3.030,.052,.006,2,1);
  if(m.near)lettering(m,F,s.number,-1.353,2.988,.105,.055,.055,'panel');
 }
 // Notch above the coupler.
 m.part='chin';
 m.patch('well',F,-.415,.415,s.base+.002,1.088,.006,[.001,.070],8,3);
 m.part='roof-equipment';
 const roof=(v,u,h)=>[v,u,s.roof-crown(u/s.half)+h];
 m.rod('satin',roof(8.86,.68,-.03),roof(8.86,.68,.050),.085,m.L(12,8,6));
 m.rod('gunmetal',roof(8.86,.68,.050),roof(8.86,.68,.240),.050,m.L(12,8,6));
 m.rod('gunmetal',roof(8.20,0,-.03),roof(8.20,0,.290),.052,m.L(12,8,6),.040);
}
function jnr115Wipers(m,F){
 m.part='wipers';
 // Both arms lean the same way; the blades stand upright.
 wiper(m,F,[-.875,2.365],[-1.045,2.690],[-1.085,2.900],.052,true,m.near);
 wiper(m,F,[.985,2.365],[.790,2.690],[.750,2.900],.052,true,m.near);
 for(const f of m.faces)if(f[4]==='wipers'&&['gunmetal','rubber','seam'].includes(f[0]))f[0]='polish';
}
// Door frames, rails and gutters are painted over with the body on these cars.
function paintTrim115(m,s){
 const tone=z=>{const c=s.zones.filter(c=>!c[3]).findLast(([lo,hi])=>z>=lo&&z<hi);return c?c[2]:s.tone};
 const out=[],limits=s.zones.flatMap(([lo,hi])=>[lo,hi]).filter(z=>z>1.1&&z<3.4);
 for(const f of m.faces){
  const [mat,a,b,c,part]=f,low=Math.min(a[2],b[2],c[2]);
  const trim=abs(a[1])>1.30&&a[0]<9.29&&(part==='rain-rail'&&mat==='satin'||part==='livery'&&mat==='satin'||part==='cab-access'&&['polish','satin','steel'].includes(mat)||part==='entrance'&&low>1.085&&['satin','polish'].includes(mat));
  if(!trim){out.push(f);continue}
  for(const g of limits.reduce((l,z)=>l.flatMap(t=>cutAt(t,z)),[f])){
   const z=(g[1][2]+g[2][2]+g[3][2])/3,v=p=>[...p.slice(0,6),...tone(z).map(t=>t*(mat==='steel'?.8:1))];
   out.push(['white',v(g[1]),v(g[2]),v(g[3]),part]);
  }
 }
 m.faces=out;
}
// Corner posts and a beam, open behind; a black rail guard hangs below.
function jnr115Pilot(m,s){
 m.part='pilot';
 const B=.345,T=s.base+.006,cut=.615,W=1.276,steel=s.skirtTint||paintB3('7d828a');
 const F=(u,z,d=0)=>[9.665-.055*(u/W)**2-cornerOffset(W,.150,u)+d,u,z];
 m.box('well',9.06,0,.700,.30,2.20,.62);m.box('under',9.25,0,.965,.50,2.36,.080);
 const beam=([,,z])=>steel.map(v=>v*(.84+.16*map(z,B,B+.10)));
 m.surface('white',(u,z)=>F(u,z),samples(-1.10,1.10,m.L(20,10,6)),[B,(B+cut)/2,cut],false,true,beam);
 m.surface('white',(u,d)=>F(u,cut,-d),samples(-1.10,1.10,m.L(20,10,6)),[0,.045],false,true,steel);
 for(const a of both){
  // The post is one rolled sheet that turns back under the cab.
  const U=samples(0,1,m.L(12,7,4)),q=v=>mix(1.065,W,sin(v*pi/2));
  const post=([,,z])=>steel.map(v=>v*(.90+.16*map(z,B,B+.10)));
  m.surface('white',(v,z)=>F(a*q(v),z),U,[B,cut,.82,T],a<0,true,post);
  m.surface('white',(k,z)=>{const p=F(a*W,z);return [p[0]-.46*k,p[1]-a*.03*k,z]},[0,.5,1],[B,cut,.82,T],a<0,true,post);
  m.surface('cast',(d,z)=>F(a*1.065,z,-d),[0,.10],[cut,.82,T],a>0);
  if(!m.mid)continue;
  // Hose cocks on plates beside the coupler.
  m.part='hoses';
  const c=a*.505;
  m.panel('gunmetal',0,9.585,c,.865,.135,.215,.010,.050);
  for(let i=0;i<4;i++)m.rod('cast',[9.620,c-.030,.815+.028*i],[9.620,c+.030,.815+.028*i],.010,6);
  m.part='pilot';
 }
 if(m.mid){
  m.box('gunmetal',9.56,0,.692,.04,1.16,.075);
  m.part='jumper-bay';
  for(const u of [-.935,-.705]){
   m.box('gunmetal',9.52,u,.90,.06,.20,.16);
   m.rod('cast',[9.50,u,.800],[9.650,u,.800],.092,m.L(14,10,6));m.rod('steel',[9.650,u,.800],[9.664,u,.800],.070,m.L(14,8,6));
   m.rod('gunmetal',[9.60,u,.70],[9.60,u,.60],.022,6);
  }
 }
 m.part='pilot';
 m.surface('gunmetal',(u,k)=>[9.60-.09*k-.05*(u/.93)**2,u*(1-.03*k),mix(.262,.115,k)],samples(-.93,.93,m.L(12,6,3)),[1,.5,0],false);
 m.box('under',9.42,0,.285,.34,1.86,.045);
 if(m.mid)for(const a of both)m.box('gunmetal',9.45,a*.62,.33,.08,.07,.12);
 if(m.mid&&!s.back){
  // Jumper cables hang from three heads under the driver's side.
  m.part='jumper-hoses';
  const N=faceMap(s),tone=faceTone(s,1.1);
  for(const y of [.727,.942,1.157]){
   const p=N(y,1.115,.055),x=p[0],k=m.faces.length;
   m.rod('white',[x-.06,y,1.185],[x-.06+.02,y,1.045],.058,m.L(12,8,6));
   m.rod('white',[x-.052,y,1.185],[x-.052,y,1.215],.030,8);
   tintFaces(m,k,tone,'white');
   m.rod('steel',[x-.040,y,1.045],[x-.036,y,1.022],.060,10);
   m.rod('cast',[x-.036,y,1.022],[x-.022,y,.925],.036,10);
   m.path('tar',[[x-.022,y,.94],[x-.004,y+.005,.78],[x+.008,y+.018,.60],[x+.008,y+.032,.45],[x-.020,y+.030,.365],[x-.070,y+.010,.385],[x-.115,y-.008,.52],[x-.150,y-.015,.72]],.0235,m.near?9:6);
   m.rod('tin',[x+.0075,y+.019,.585],[x+.0085,y+.022,.560],.0255,9);
  }
 }
 coupling(m,9.964,.843,false,s.back);
}
