// Playable Sagami commuter cars. Coupling planes and platform openings respect
// the 20 m scenario datum. The two cab shells do not share a mask or windows.
Object.assign(stock,{
 S12000:{name:'相鉄12000系',variant:'JR直通仕様',head:'12101',tail:'12001',cars:10,half:1.475,roof:3.668,base:.958,join:8.56,
   doors:[-7.24,-2.82,1.60,6.02],crew:8.15,ac:[[-.8,4.19]],design:'crest',body:'night',flare:.092,rider:true},
 S20000:{name:'相鉄20000系',variant:'東急直通仕様',head:'20105',tail:'20005',cars:10,half:1.394,roof:3.705,base:.968,join:8.94,
   doors:[-7.61,-2.81,1.99,6.79],crew:8.58,pivot:6.45,ac:[[-.5,4.22]],design:'portal',body:'night',flare:.012,rider:true,passage:true}
});
Object.assign(kanji,{
 行:'100 23e 400 100 2ff 610 210 210 210 210 230',特:'110 110 77e 510 51f 120 7ff 122 322 521 126',急:'100 3f8 408 010 3fe 002 3fe 002 3fe 148 52b',
 通:'4fe 022 014 4ff 094 4ff 494 4ff 495 500 2ff',勤:'227 7f2 222 7ff 52a 7fa 22a 7ea 22a 7ca 039'
});
const inner0=.024;
// White front of the renewed 5050 with its line colour below, and the band that
// comes down from the eaves to the lower edge of the face, around the cab window.
function sweep(m,s,a,l,r,b,t){
 const F=flank(s,a),rev=a>0,J=s.join,low=1.0;
 const bend=[[7.70,3.176],[7.83,3.14],[7.94,3.08],[8.05,2.96],[8.17,2.78],[8.29,2.53],[8.45,2.1],[8.62,1.69],[8.82,1.28],[J,1.05]];
 const X=z=>at(z,bend.slice().reverse().flatMap(([x,y])=>[y,x]));
 const tone=p=>linColour(s.hue,'white',smooth((p[2]-1.31)/.62));
 const part=(lo,hi,z0,z1)=>m.surface('gleam',(p,z)=>F(mix(Math.min(Math.max(X(z),lo),hi),hi,p),z,.005),[0,.5,1],samples(z0,z1,m.L(12,7,4)),rev,true,tone);
 part(0,J,low,b-.024);part(0,J,t+.024,3.122);part(0,l,b-.024,t+.024);part(r,J,b-.024,t+.024);
 const L=[],R=[],Z=samples(1.05,3.17,m.L(40,24,12)),runs=[[]];
 for(const z of Z){
  const x=X(z),inside=x+.06>l&&x-.06<r&&z>b-.024&&z<t+.024;
  if(inside){if(runs[runs.length-1].length)runs.push([])}else runs[runs.length-1].push([x,z]);
 }
 for(const q of runs)if(q.length>1)m.grid(s.hue,[q.map(([x,z])=>F(x-.055,z,.009)),q.map(([x,z])=>F(x+.055,z,.009))],!rev,true);
}
function navyWall(m,s,a,x0,x1,lead,doors){
 const F=flank(s,a),rev=a>0,H=s.roof-crown(1),W=s.half;
 const metal=s.operable?s.body:'night';
 const skin=(mat,l,r,b,t,d=0,inside=false)=>{
  if(r<=l||t<=b)return;
  const Z=b<1.885&&t>1.885?[b,1.885,t]:[b,t];
  m.surface(mat,(x,z)=>F(x,z,d),[l,r],Z,rev);
  if(m.mid&&inside)m.surface(inside,(x,z)=>F(x,z,-.069),[l,r],Z,!rev);
 };
 m.part='coachwork';
 skin(metal,x0,x1,3.106,H,0,'ivory');
 skin(metal,x0,x1,s.base,1.112,0,'liner');
 skin(s.operable?'satin':'nightTrim',x0,x1,s.base+.06,s.base+.088,.004);
 for(let j=0;j<=4;j++){
  const l=j===0?x0:doors[j-1]+.659,r=j===4?x1:doors[j]-.659;
  const crew=lead&&j===4;
  const cx=crew?s.crew:(l+r)/2;
  const w=crew?.458:j===0||j===4?Math.min(1.087,r-l-.21):s.operable?s.bay:s.passage?1.955:2.026;
  const b=crew?2.036:1.887,t=crew?2.989:2.942;
  const left=cx-w/2,right=cx+w/2;
  skin(metal,l,r,1.112,b,0,'frost');skin(metal,l,r,t,3.106,0,'frost');
  skin(metal,l,left,b,t,0,'frost');skin(metal,right,r,b,t,0,'frost');
  if(s.operable)bands(m,s,a,l,crew?cx-.351:r);
  if(crew&&s.hue)sweep(m,s,a,left-inner0,right+inner0,b,t);
  if(crew){
   for(const k of both)skin('rubber',cx+k*.336-.008,cx+k*.336+.008,1.098,3.108,.011);
   skin('rubber',cx-.337,cx+.337,3.088,3.112,.012);
   skin('rubber',cx-.337,cx+.337,1.104,1.136,.012);
   m.panel('tin',1,cx-.261,a*(W+.012),1.937,.041,.159,.012,.022);
   if(m.mid&&!s.hue)number(m,(u,z,d)=>F(-a*u,z,d),s.head,-a*7.12,3.211,.47,.103,.023,'tin');
  }
  const inner=crew?.024:.036;
  const c=crew?'rubber':'edge';
  for(const x of [left,right]){
   skin(c,x-inner,x+inner,b-inner,t+inner,.011);
   skin('seal',x-.023,x+.023,b,t,.018);
  }
  for(const z of [b,t]){
   skin(c,left,right,z-inner,z+inner,.011);
   skin('seal',left,right,z-.024,z+.024,.018);
  }
  skin('clear',left,right,b,t,-.009);
  if(!crew&&j>0&&j<4){
   const split=cx+(s.passage?0:.286);
   m.box('rubber',split,a*W,(b+t)/2,.063,.061,t-b+.012);
   if(m.mid)m.box('satin',split,a*(W+.033),(b+t)/2,.023,.009,t-b);
  }
  if(!crew&&m.mid){
   for(const k of both){
    const x=k<0?l+.093:r-.093;
    m.rod('tin',[x,a*(W-.561),1.25],[x,a*(W-.561),2.951],.015,7);
    m.panel('liner',0,x,a*(W-.317),1.593,.444,.963,.094,.042);
   }
   const q=r-l-.254;
   m.panel(s.hue?'grassIR':'navseat',2,cx,a*(W-.34),1.515,q,.502,.076,.169,.019);
   m.panel(s.hue?'grassIR':'seat',1,cx,a*(W-.153),1.802,q,.49,.065,.116,.015);
   m.box('grill',cx,a*(W-.305),1.298,q,.445,.324);
   m.rod('polish',[l,a*(W-.665),2.899],[r,a*(W-.665),2.899],.019,7);
   if(m.near)for(let n=0;n<Math.floor(q/.426);n++){
    const x=l+.295+.426*n;
    m.box('liner',x,a*(W-.665),2.773,.034,.014,.241);
    m.path('ivory',[[x,a*(W-.665),2.681],[x-.077,a*(W-.665),2.573],[x+.077,a*(W-.665),2.573],[x,a*(W-.665),2.681]],.013,5);
   }
  }
 }
 for(const x of doors){
  m.box('edge',x,a*(W-.073),1.107,1.368,.143,.039);
  skin('rubber',x-.677,x+.677,3.076,3.123,.006);
  for(const k of both)skin('rubber',x+k*.653-.019,x+k*.653+.019,1.113,3.101,.007);
  if(s.operable){
   const l=x-.665,r=x+.665,col=s.design==='three'?(s.renewed?'renew':'tky'):s.top;
   const [bot,top]=s.design==='three'?(s.renewed?[3.123,3.229]:[3.17,3.232]):s.design==='egg'?[3.142,3.224]:s.renewed?[3.123,3.229]:[3.124,3.249];
   skin(col,l,r,bot,top,.006);
  }
  if(m.mid)m.panel('led',1,x,a*(W+.011),3.247,.137,.04,.008,.023);
 }
 if(m.mid){
  m.box('frost',(x0+x1)/2,a*.631,3.182,x1-x0,1.276,.071);
  m.box('snow',(x0+x1)/2,a*.702,3.131,x1-x0-.14,.135,.024);
 }
}
function navyLeaf(m,s){
 const F=(x,z,d)=>[x,radiusAt(s,z)-s.half-.029+d,z];
 const skin=(mat,l,r,b,t,d=0)=>{
  const Z=b<1.885&&t>1.885?[b,1.885,t]:[b,t];
  m.surface(s.operable&&mat==='night'?s.design==='three'?'bright':'satin':mat,(x,z)=>F(x,z,d),[l,r],Z,true);
  if(m.mid && mat!=='clear')m.surface(mat==='night'?'frost':'rubber',(x,z)=>F(x,z,-.037-d),[l,r],Z,false);
 };
 m.part='door-leaf';
 skin('night',-.326,.326,1.11,1.962);skin('night',-.326,.326,2.952,3.102);
 for(const a of both){
  skin('night',a*.272-.054,a*.272+.054,1.962,2.952);
  skin('rubber',a*.22-.017,a*.22+.017,1.938,2.972,.006);
  skin('rubber',a*.318-.008,a*.318+.008,1.111,3.093,.009);
  m.surface('edge',(d,z)=>F(a*.322,z,d),[-.036,0],[1.112,1.885,3.099],a>0);
 }
 for(const z of [1.962,2.952])skin('rubber',-.22,.22,z-.022,z+.022,.007);
 skin('clear',-.223,.223,1.956,2.954,-.012);
 if(m.near){
  skin('edge',-.096,.096,2.219,2.304,.006);
  skin('frost',-.082,.082,2.23,2.296,.011);
 }
}
function navyF(s){
 const w=s.half;
 const p=s.passage;
 const knots=p?[.968,9.64,1.216,9.73,1.586,9.795,1.917,9.815,2.104,9.80,2.4,9.735,2.747,9.63,3.0,9.535,3.283,9.39,3.5,9.24,3.62,9.13,3.705,9.03]:
 [.958,9.70,1.181,9.775,1.431,9.822,1.721,9.839,1.90,9.835,2.02,9.80,2.20,9.66,2.60,9.48,3.20,9.215,3.50,9.08,3.62,8.96,3.668,8.74];
 const edge=forebody(knots);
 return (u,z,d=0)=>{
  const q=abs(u/w);
  return [Math.max(s.join+.004,edge(z)-(p?.10:.12)*q*q-cornerOffset(w,p?.159:.16,u))+d,
   u*radiusAt(s,z)/w,z-(.147*q*q+.075*q**7)*map(z,2.81,s.roof)**2+.084*q**4*map(z,1.765,2.289)*clamp((3.128-z)/.857)];
 };
}
// Piecewise linear outline, [height, half width] from the bottom up.
function navyEdge(rows,z){
 for(let i=1;i<rows.length;i++)if(z<=rows[i][0]||i===rows.length-1)
  return mix(rows[i-1][1],rows[i][1],clamp(map(z,rows[i-1][0],rows[i][0])));
}
function navyFace(m,s,back){
 const F=navyF(s),W=s.half,H=s.roof,P=s.passage;
 const l=P?-.734:-.701,r=P?-.065:-.233;
 const U=samples(-pi/2,pi/2,m.L(46,26,14)).map(v=>W*sin(v));
 const b=P?2.077:2.14,t=P?3.14:3.108;
 const Z=[s.base,1.146,1.296,1.548,1.752,1.912,b,t,3.385,3.521,H-.05,H];
 // The flank shares the rows of the corner pillar, so no light shows between them.
 const pillar=m.near?[b,2.341,2.786,t]:[b,2.6,t],wall=[...Z,...pillar.slice(1,-1)].sort((p,q)=>p-q);
 m.part='cab-shell';
 m.surface('night',(u,z)=>F(u,z),U,Z.slice(0,7));
 m.surface('night',(u,z)=>F(u,z),U,Z.slice(7));
 m.patch('panel',F,-W+.051,W-.051,t-.009,H-.092,.026,[.008,.097],22,5);
 m.patch('nightTrim',F,-W+.069,W-.069,b-.124,b+.035,.024,[.132,.008],23,3);
 for(const a of both){
  const span=W-(P?.087:.146);
  m.surface('night',(u,z)=>F(a*u,z),samples(span,W,6),pillar,a<0);
  m.surface('night',(k,z)=>{const v=F(a*W,z);return [mix(s.join,v[0],k),v[1],mix(z-crown(1)*map(z,2.57,H)**2,v[2],k)]},[0,.25,.75,1],wall,a>0);
  m.patch('seal',F,a*span-.028,a*span+.028,b-.008,t+.05,.032,.008,2,4);
  if(m.mid)m.path('seam',Z.map(z=>[s.join,a*radiusAt(s,z),z-crown(1)*map(z,2.57,H)**2]),.007,5);
 }
 m.surface('night',(u,v)=>{const p=F(u,H);return [mix(p[0],s.join,v),u,mix(p[2],H-crown(u/W),v)]},U,[0,.5,1]);
 m.surface('liner',(u,z)=>F(u,z,-.071),U,[s.base,1.867,b],true);
 m.surface('liner',(u,z)=>F(u,z,-.071),U,[t,H-.08],true);
 m.part='windscreen';
 const edge=W-(P?.088:.144);
 m.patch('cabclear',F,-edge,edge,b-.008,t+.02,.016,.021,m.L(34,22,15),6,false,
    ([,,z])=>[map(z,b,t),1,0]);
 if(m.mid)paneReturn(m,F,-edge,edge,b-.008,t+.02,.046,[
  ['',-.018,.003,.008],['nightTrim',-.007,.026],['rubber',.007,.031],['seal',.009,.014]
 ]);
 m.patch('seal',F,-edge,edge,b-.015,b+.014,.035,.009,20,2);
 if(P){
  for(const u of [l,r]){
   noseSeam(m,F,u,1.80,H-.06,.047,'seal',.014);
   m.patch('rubber',F,u-.041,u+.041,b-.064,H-.092,.041,.009,3,9);
   m.patch('panel',F,u-.030,u+.030,b-.037,H-.097,.049,.009,3,9);
   if(m.mid)for(const k of both)m.patch('steel',F,u+k*.036-.0045,u+k*.036+.0045,b-.02,H-.105,.052,.002,1,9);
   m.patch('liner',F,u-.055,u+.055,b-.083,t+.026,-.033,.009,2,5,true);
  }
  m.patch('nightTrim',F,l+.021,r-.021,1.93,b-.015,.053,.015,5,2);
  wiper(m,F,[.718,2.075],[.338,2.342],[.027,2.587],.089);
  wiper(m,F,[-.792,2.093],[-.959,2.212],[-1.117,2.384],.078);
  wiper(m,F,[-.263,2.092],[-.443,2.151],[-.659,2.167],.093);
 }else{
  for(const a of both)wiper(m,F,[.154*a,b+.003],[.623*a,b+.021],[1.109*a,b+.043],.076);
 }
 // Painted body returns across the lower corners of the glass.
 const R=P?.33:.24,rise=P?0:.085;
 const curve=z=>edge+.012-R+R*sqrt(Math.max(0,1-(1-clamp((z-b)/R))**2))-(P?0:.30*clamp(1-(z-b)/rise)**2);
 const corner=samples(0,pi*.5,m.L(12,7,4)).map(q=>b+R*(1-cos(q)));
 for(const a of both){
  m.surface('night',(k,z)=>F(a*mix(curve(z),edge+.03,k),z,.0365),[0,.5,1],[b-.014,...corner],a<0);
  if(m.mid)m.path('steel',corner.map(z=>F(a*curve(z),z,.040)),.0055,5);
 }
 m.part='headlights';
 for(const a of both){
  if(P){
   const y0=.835,y1=1.352;
   m.patch('gunmetal',F,a>0?y0-.014:-y1-.012,a>0?y1+.012:-y0+.014,1.688,2.052,.042,[.13,.075],10,5);
   m.patch('seal',F,a>0?y0:-y1,a>0?y1:-y0,1.702,2.038,.053,[.12,.065],10,5);
   lens(m,F,a*1.195,1.875,.094,.082,back?'unlit':'beam');
   lens(m,F,a*.975,1.865,.083,.080,back?'tail':'led');
   if(m.mid)m.patch('rubber',F,a*1.086-.012,a*1.086+.012,1.77,1.96,.066,.008,2,2);
  }else{
   // A swept eye: pointed towards the name plate, blunt at the corner.
   // Sotetsu-12101F_at_Ebisu.jpg (Commons): rounded inside, drawn out at the corner.
   const inner=[[1.695,.87],[1.735,.56],[1.87,.466],[1.94,.50],[1.985,.78],[2.04,1.06]];
   const outer=[[1.695,.92],[1.75,1.075],[1.90,1.215],[1.97,1.265],[2.015,1.20],[2.04,1.09]];
   for(const [mat,g,d] of [['night',.018,.044],['seal',0,.055]]){
    const lo=z=>navyEdge(inner,z)-g,hi=z=>navyEdge(outer,z)+g;
    m.patch(mat,F,a>0?lo:z=>-hi(z),a>0?hi:z=>-lo(z),1.695-g*.6,2.04+g*.6,d,.004,9,m.L(16,9,5));
   }
   lens(m,F,a*.950,1.893,.092,.084,back?'unlit':'warm');
   lens(m,F,a*.710,1.845,.074,.082,back?'tail':'warm');
   lens(m,F,a*1.140,1.930,.043,.078,'unlit');
  }
 }
 m.part='grille';
 const bottom=P?1.17:1.18,top=P?1.725:1.765;
 const shield=[[1.05,.70],[1.18,.738],[1.50,.765],[1.56,.69],[1.64,.53],[1.765,.395]];
 const wide=z=>P?.915-.045*map(z,1.60,1.19):navyEdge(shield,z);
 m.patch('seal',F,z=>-wide(z)-.030,z=>wide(z)+.030,s.base-.02,top+.026,.045,[.012,P?.23:.05],24,m.L(16,9,5));
 m.patch('grill',F,z=>-wide(z),wide,bottom,top,.054,[.007,P?.205:.03],18,m.L(16,9,5));
 const count=m.L(P?15:14,9,4);
 for(let i=0;i<count;i++){
  const z=mix(bottom+.012,top-.017,i/(count-1)),w=wide(z)-inset(z,bottom,top,0,P?.205:.03)-.012;
  const X=samples(-w,w,m.L(10,6,4));
  m.surface('steel',(u,k)=>F(u,z+k,.066),X,[-.004,.009]);
  m.surface('gunmetal',(u,k)=>F(u,z+k,.061),X,[-.013,-.004]);
  m.surface('edge',(u,k)=>F(u,z+.009-k,.071-k),X,[0,.012],true);
 }
 if(m.near&&P)for(const v of [l,r]){ // the door seams of Sagami-Railway-20000-20103F.jpg (Commons)
  noseSeam(m,F,v,bottom,abs(v)<.35?top-.012:top-.060,.068,'seal',.005);
 }
 sotetsuName(m,F,P?.220:0,P?1.975:1.832,true,P?.030:.022,.883);
 if(m.mid){
  number(m,F,back?s.tail:s.head,P?1.09:.885,3.337,P?.216:.331,.084,.059,'snow');
  number(m,F,P?'51':'67',P?-1.018:-.895,3.332,.156,.083,.059,'matrix');
 }
 if(!P&&m.mid){
  // Dark slots beside the grille, carried on in the skirt below the joint.
  m.part='intakes';
  const side=(lo,hi,b,t,G,d)=>{for(const a of both)m.surface('well',(q,z)=>G(a*mix(lo(z),hi(z),q),z,d),[0,.5,1],samples(b,t,m.L(6,4,3)),a<0)};
  side(z=>mix(1.030,1.050,map(z,1.03,1.42)),z=>mix(1.090,1.195,map(z,1.03,1.42)),1.030,1.420,F,.010);
  const w=W-.105,lo=s.base-.072,G=(u,z,d)=>{const v=map(z,.275,lo),q=abs(u/w);
   return [9.746-.043*(1-v)-.148*q*q-cornerOffset(w,.154,u)+d,u*(1-.17*(1-v)**2),z+.041*q*q*(1-v)]};
  side(z=>mix(.930,1.010,map(z,.46,.88)),z=>mix(.985,1.125,map(z,.46,.88)),.460,.880,G,.008);
 }
 plough(m,s,P?{mat:'night',x:9.74,width:W-.012,b:.285,t:s.base+.012,hole:.885,cut:.535,taper:.20,rad:.28,lip:.148,access:false}:
  {mat:'night',x:9.746,width:W-.105,b:.275,t:s.base-.072,hole:.695,cut:.515,taper:.17,rad:.17,lip:.148,access:false});
 // The recess behind the coupler is unlit; no daylight shows below the body.
 m.part='pilot';
 m.box('well',9.30,0,.72,.05,W*1.55,.70);
 m.box('well',9.47,0,.555,.34,P?1.70:1.22,.02);
 if(!P)m.box('well',9.19,0,s.base-.05,.52,W*1.84,.2);
 coupling(m,9.973,.833,false,back);
}
function navyBoard(m,s,what){
 m.part='destination';
 const F=navyF(s),P=s.passage;
 const far={City:['横浜','YOKOHAMA'],Inland:['海老名','EBINA'],Ogawa:['小川町','OGAWAMACHI'],Kawagoe:['川越','KAWAGOE']}[what];
 if(far){
  display(m,F,P?.487:.203,3.336,P?.84:.731,.241,...far,'',.062);
 }else{
  const k=Number(what),u=P?-.407:-.419;
  const type=['特急','急行','通勤急行','各停'][k];
  m.patch(['tky','tky','sorange','indigo'][k],F,u-.208,u+.208,3.219,3.449,.064,.013,5,3);
  lettering(m,F,type,u,3.332,.369,.137,.077,'snow',false,m.near);
 }
}
function navyBody(m,s,role){
 if(role==='Leaf')return navyLeaf(m,s);
 const lead=role==='End'||role==='Rear';
 if(!lead&&role!=='Mid'&&role!=='Pan')return navyBoard(m,s,role);
 const spec=role==='Rear'?{...s,head:s.tail}:s;
 frameBody(m,spec,lead);running(m,spec,lead,!lead,role==='Rear');overhead(m,spec,lead,role==='Pan');
 if(lead){
  navyFace(m,s,role==='Rear');
  m.panel('liner',0,7.128,0,2.098,s.half*2-.16,2.042,.036,.084);
  m.panel('cabclear',0,7.069,0,2.457,.588,.772,.076,.018);
 }
}
function navyPreview(m,o){
 const s=stock[o.id],lead=!o.middle,side=o.side||-1;
 navyBody(m,s,lead?(o.back?'Rear':'End'):o.pan?'Pan':'Mid');
 if(lead){
  navyBoard(m,s,o.city?'City':'Inland');
  navyBoard(m,s,String(o.kind??0));
 }
 const leaf=new Mesh(m.lod);navyLeaf(leaf,s);
 for(const x of lead?s.doors:[-7.2,-2.4,2.4,7.2])for(const a of both)for(const h of both)
  m.add(leaf,x+.65*h*(.5+(a===side?(o.open||0):0)),s.half*a,0,a);
}
