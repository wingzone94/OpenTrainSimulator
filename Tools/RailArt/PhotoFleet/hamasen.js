// H-series 205. Stainless front surround, recessed off-centre pillar,
// separate lamp cups and a shallow snowplough under an open equipment bay.
function hamasenFront(m,s,F){
 const plate='satin';
 m.part='window-mask';
 m.patch('shade',F,-1.325,1.325,1.993,3.551,.026,[.006,.179],35,12);
 // Upper portion behind the run number and destination annunciators.
 for(const [l,r] of [[-1.268,-.448],[-.374,1.269]]){
  m.patch('seal',F,l-.018,r+.018,2.217,3.465,.04,[.052,.117],14,8);
  m.patch('windscreen',F,l,r,2.243,3.448,.049,[.044,.104],14,8);
  if(m.mid){
   m.patch('visor',F,l+.013,r-.013,3.103,3.114,.054,.004,12,2);
   m.patch('rubber2',F,l+.032,r-.037,2.251,2.271,.058,.008,11,1);
  }
 }
 noseSeam(m,F,-.412,2.208,3.439,.056,'seal',.028);
 if(m.mid){
  m.part='cab-placard';
  m.patch('white',F,-1.090,-.842,2.832,2.952,.067,.011,4,2,false,paintB3('43bb45'));
  lettering(m,F,s.unit||'H28',-.966,2.892,.191,.078,.069,'frost');
 }
 for(const [b,t,tint] of s.scheme.filter(d=>d[1]<2))
  frontStripe(m,F,-1.325,1.325,b,t,tint,.046);
 m.part='front-flanging';
 flange(m,F,1.351,1.105,1.406,'satin',.04);
 m.patch('gunmetal',F,-.392,.392,.999,1.106,.04,.014,9,2);
 for(const a of both){
  const x=1.020*a; // lamp centres from Commons 205_H28.JPG
  if(m.mid){
   m.part='stainless-reveal';
   const edge=1.337*a;
   m.path('polish',[1.105,1.443,1.862,1.985,2.102,2.847,3.236,3.378].map(z=>F(edge,z,.056)),.019,7);
   m.path('edge',[1.107,1.907,2.651,3.298].map(z=>F(1.356*a,z,.029)),.011,6);
   m.patch('edge',F,a*.776-.359,a*.776+.359,1.064,1.127,.043,.018,9,2);
   m.patch('polish',F,a*.776-.333,a*.776+.333,1.104,1.126,.059,.006,9,1);
   m.rod('bright',F(a*.455,1.904,.033),F(a*.455,1.904,.064),.017,6);
   m.rod('steel',F(a*.425,1.905,.046),F(a*.425,1.905,.067),.013,5);
  }
  m.part='lamps';
  const rim=(h,R,d)=>{
   const band=(scale,depth)=>samples(0,tau,m.L(24,12,8)).map(t=>F(x+R*scale*cos(t),h+R*scale*sin(t),depth));
   m.grid('edge',[band(1.394,.038),band(1.292,d-.012)]);
   m.grid(plate,[band(1.292,d-.012),band(1.224,d+.008),band(.965,d+.006)]);
   if(m.near)m.grid('mirror',[band(1.218,d+.008),band(1.125,d+.012)]);
  };
  rim(1.645,.109,.096);rim(1.312,.073,.067);
  lens(m,F,x,1.645,.101,.102,s.back?'marker':'warm');
  lens(m,F,x,1.312,.068,.073,s.back?'tail':'unlit');
 }
 if(m.mid){
  m.part='handrail';
  m.rod('polish',F(-.466,1.905,.066),F(.467,1.905,.066),.014,7);
 }
}
function hamasenPilot(m,s,F){
 const W=1.305,B=.246;
 const P=(u,z,d=0)=>{
  const q=abs(u)/W;
  return [9.763-.045*q*q-cornerOffset(W,.103,u)+d,u,z+.012*q**8];
 };
 // Open central bay. The centre makes a small upward step under the
 // drawbar, then drops away on both sides until the vertical end folds.
 const h=u=>.512+.089*(1-map(abs(u),.367,.524));
 const U=[-1.172,-.964,-.738,-.532,-.517,-.455,-.378,-.363,-.263,0,.263,.363,.378,.455,.517,.532,.738,.964,1.172];
 m.part='skirt-folds';
 m.surface('tin',(u,t)=>P(u,mix(B,h(u),t),t===0?-.014:0),U,[0,.047,.782,.964,1]);
 m.surface('edge',(u,d)=>P(u,B,d),U,[-.206,-.014]);
 m.surface('steel',(u,d)=>P(u,h(u),d),U,[-.151,0],true);
 m.box('well',9.234,0,.748,.256,2.487,.618);
 m.box('under',9.442,0,.961,.552,2.641,.108);
 for(const a of both){
  const side=[1.172,1.204,1.253,1.284,1.302,1.305].map(u=>a*u);
  const rows=[B,.255,.312,.489,.512,.549,.914,.987];
  m.surface('tin',(u,z)=>P(u,z,z===B?-.014:0),side,rows,a<0);
  m.surface('satin',(u,d)=>P(u,B,d),side,[-.186,-.014],a<0);
  m.surface('steel',(d,z)=>P(a*1.172,z,d),[-.218,0],[.512,.921,.988],a<0);
  m.surface('tin',(d,z)=>P(a*W,z,-d),[0,.164,.412,.626],rows,a<0);
  m.part='air-fittings';
  m.box('bogie',9.541,a*.863,.651,.261,.446,.28);
  m.panel('cast',0,9.584,a*.723,.827,.232,.176,.019,.303);
  if(m.mid){
   const u=.944*a;
   m.rod('cast',[9.422,u,.702],[9.817,u,.702],.072,12);
   m.rod('steel',[9.805,u,.702],[9.848,u,.702],.058,12);
   for(const z of [.751,.895])m.rod('tar',[9.431,a*.476,z],[9.657,a*.763,z-.052],.045,6);
   m.patch('edge',P,1.086*a-.01,1.086*a+.01,.276,.495,.003,0,1,1);
   for(const z of [.327,.441])washer(m,P,1.124*a,z,.003,.013,'steel');
  }
  m.part='skirt-folds';
 }
 m.part='hose';
 const vertices=[F(1.002,1.101,.064),[9.899,1.014,.904],[9.933,1.013,.632],[9.947,.987,.479],
  [9.946,.94,.387],[9.944,.866,.352],[9.94,.796,.378],[9.932,.739,.477],
  [9.872,.718,.614],[9.813,.717,.753]];
 m.path('tar',vertices,.028,m.L(9,6,4));
 for(const p of [0,8])m.rod('gunmetal',vertices[p],vertices[p+1],.04,8);
 if(m.mid)m.rod('steel',vertices[7],vertices[8],.029,7);
 coupling(m,9.964,.843,false,s.back);
}
