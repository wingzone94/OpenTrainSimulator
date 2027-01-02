// Sculpted front ends. The windscreen is cut through every fairing layer in
// throughGlass. Keep the centre bulkheads, wipers and exposed rubber seals.
function frontStripe(m,F,l,r,b,t,tint,d=.031,round=0){
 m.part='front-livery';
 m.patch('white',F,l,r,b,t,d,round,m.L(28,16,8),3,false,typeof tint==='string'?paintB3(tint):tint);
}
// Colour of the pressed front at a height. The rows are hard paint edges.
function faceTone(s,z){
 if(!s.faceRows)return s.tone;
 let c=s.faceRows[0][1];
 for(const [from,tint] of s.faceRows)if(z>=from)c=tint;
 return c;
}
// The yellow fittings belong to the Okayama cars only.
function plainTrim(m,s,first){
 for(let i=first;i<m.faces.length;i++){
  const f=m.faces[i];
  if(f[0]!=='ochre'&&f[0]!=='gold')continue;
  if(f[4]==='roof-equipment')m.faces[i]=['gunmetal',...f.slice(1)];
  else{
   const p=q=>[...q.slice(0,6),...faceTone(s,q[2])];
   m.faces[i]=['white',p(f[1]),p(f[2]),p(f[3]),f[4]];
  }
 }
}
function localWipers(m,s,F){
 if(jnr115(s.id))return jnr115Wipers(m,F);
 m.part='wipers';
 if(s.design==='east'){
  // Two long blades rest almost level; the third stands beside the pillar.
  wiper(m,F,[.115,2.035],[-.13,2.165],[-.80,2.232],.085,true);
  wiper(m,F,[.90,2.035],[.66,2.165],[-.02,2.232],.085,true);
  wiper(m,F,[1.015,2.035],[1.075,2.16],[1.215,2.63],.085,false);
  return;
 }
 for(const a of both){
  if(kinOf(s)==='Y205'){
   wiper(m,F,[.424+.421*a,2.252],[.413+.324*a,2.479],[.49+.11*a,2.78],.097,false);
  }else if(kinOf(s)==='G313'){
   wiper(m,F,[a*.800,2.075],[a*.620,2.400],[a*.575,2.740],.099,true);
  }else if(kinOf(s)==='G315'){
   wiper(m,F,[a*.870,2.050],[a*.665,2.430],[a*.620,2.720],.093,true);
  }else if(s.jnr){
   wiper(m,F,[a*.913,2.349],[a*.828,2.444],[a*.576,2.764],.084,true);
  }else if(kinOf(s)==='U227'){
   wiper(m,F,[a*.919,1.995],[a*.766,2.212],[a*.722,2.729],.123,true);
   if(a>0)wiper(m,F,[a*.679,1.99],[a*.629,2.269],[a*.571,2.798],.126,false);
  }else if(kinOf(s)==='G211'){
   wiper(m,F,[a*.930,2.015],[a*.715,2.300],[a*.645,2.720],.100,true);
  }else if(s.id==='KSR1'){
   wiper(m,F,[a*.960,1.855],[a*.680,2.180],[a*.560,2.560],.116,true);
  }else if(s.id==='U223'){
   wiper(m,F,[a*1.02,1.865],[a*.640,2.260],[a*.585,2.640],.116,true);
  }else if(isE131(s)){
   wiper(m,F,[a*.985,1.880],[a*.545,2.300],[a*.530,2.720],.088,true);
  }else if(s.passage){
   wiper(m,F,[a*.563,2.009],[a*.82,2.212],[a*.737,2.797],.116,true);
  }else wiper(m,F,[a*.864,2.033],[a*.774,2.211],[a*.217,2.395],.112,true);
 }
}
function localSign(m,s,board){
 const F=faceMap(s),T=kinOf(s);
 m.part='destination';
 const places={G211:['普通','LOCAL'],G313:['沼津','NUMAZU'],G315:['沼津','NUMAZU'],Y205:['八王子','HACHIOJI'],Y233:['八王子','HACHIOJI'],
  U113:['普通','LOCAL'],U115:['普通','LOCAL'],U223:['宇野','UNO'],U227:['宇野','UNO'],A131:['成田','NARITA'],
  N233:board==='Urawa'?['南浦和','MINAMI-URAWA']:['大宮','OMIYA']};
 if(s.signs&&s.signAt)return trunkSign(m,s,board);
 const reverse=board==='Return'||board==='Chiba';
 const back=board==='Chiba'?['千葉','CHIBA']:T.startsWith('G')?['国府津','KOZU']:
  T.startsWith('U')?['岡山','OKAYAMA']:T==='A131'?['我孫子','ABIKO']:['大船','OFUNA'];
 const own=s.signs&&(s.signs[board]||s.signs.Board);
 const [ja,en]=own?[own[1],own[2]]:(s.id==='E127'||s.like==='E127')?(reverse?['新井','ARAI']:['直江津','NAOETSU']):s.id==='KSR1'?(reverse?['軽井沢','KARUIZAWA']:['長野','NAGANO']):reverse?back:places[T];
 if(s.id==='S233'){
  // The Saikyo sets run through to Sotetsu, all stations on this side.
  const [place,roman]=board==='City'?['横浜','YOKOHAMA']:board==='Kawagoe'?['川越','KAWAGOE']:board==='Fujisawa'?['藤沢','FUJISAWA']:['海老名','EBINA'];
  display(m,F,0,3.315,1.44,.206,place,roman,'各停',.050,'snow');
  if(m.near){m.patch('screen',F,-1.115,-.815,2.052,2.142,.058,.012,4,2);lettering(m,F,'119K',-.965,2.097,.25,.058,.064,'matrix');}
 }else if(s.design==='east'){
  // One lit unit with the class beside the destination, set in the arch.
  display(m,F,0,3.315,1.44,.206,ja,en,own?own[0]:board==='Atami'||board==='Tokyo'?'普通':'各停',.050,'snow');
  if(m.near&&!reverse&&board!=='Tokyo'){
   const run=s.id==='KE5'?'501Y':s.id==='K233'?'2625M':T==='N233'?board==='Urawa'?'560A':'450B':'2131K';
   m.patch('screen',F,-1.115,-.815,2.052,2.142,.058,.012,4,2);
   lettering(m,F,run,-.965,2.097,.25,.058,.064,'matrix');
  }
 }else if(T==='Y205'){
  display(m,F,.095,3.235,.68,.189,ja,'','',.055,'amber');
  display(m,F,-.847,3.235,.473,.181,reverse?'32K':'31K','','',.055,'amber');
 }else if(T==='G211'){
  if(s.id==='N211'){
   // Nagano sets: white on a dark blind, and the train number behind the
   // top of the left-hand window.
   m.patch('rubber',F,-.325,.325,3.245,3.495,.060,.030,6,3);
   m.patch('white',F,-.312,.312,3.257,3.483,.066,.024,6,3,false,paintB3('1b3558'));
   if(m.mid){lettering(m,F,'普通',0,3.385,.42,.135,.072,'frost');lettering(m,F,'LOCAL',0,3.284,.18,.030,.072,'frost');}
   m.patch('screen',F,-1.13,-.69,3.225,3.355,.075,.012,5,2);
   if(m.mid)lettering(m,F,'544M',-.91,3.290,.33,.085,.081,'sorange');
  }else serviceBox(m,F,0,3.351,.601,.238,'普通','steel');
 }else if(T==='U227'||T==='A131'){
  const v=T==='A131';
  if((s.id==='E127'||s.like==='E127'))display(m,F,-.93,3.27,.6,.19,ja,en,'',.078,'snow');
  else if(s.face)display(m,F,0,3.375,.78,.2,ja,en,'普通',.13,'snow',.37);
  else display(m,F,0,v?3.38:3.366,s.id==='B131'?.72:v?.976:.748,s.id==='B131'?.206:v?.242:.253,ja,en,'普通',.103,'snow',.37);
 }else if(T==='U223'){
  display(m,F,0,3.348,.753,.208,'普通','LOCAL','',.086,'jade');
  display(m,F,.852,3.267,.558,.198,ja,en,'',.084,'amber');
  m.patch('panel',F,-1.149,-.531,3.133,3.424,.07,.048,7,3);
 }else{
  const u=T==='G315'?.768:.912,z=T==='G315'?3.345:3.292;
  display(m,F,u,z,s.id==='G313'?.65:.556,s.id==='G313'?.204:.183,ja,en,'',.091,'snow');
  display(m,F,-u,z,.545,.183,own?own[0]:'普通',own?kindRoman[own[0]]:'LOCAL','',.091,T==='G315'?'snow':own&&own[0]!=='普通'?'sorange':'jade');
 }
}
function localFace(m,s){
 const F=faceMap(s),W=s.half,T=kinOf(s),back=s.back;
 const high=T==='G315',flat=T==='G211',west=T==='U227'||T==='U223';
 const east=s.design==='east',y205=T==='Y205',old=s.jnr,boso=T==='A131';
 const shell=old?'white':east?'frost':west?'tin':y205?'aluminium':flat?'frost':high?'satin':'porcelain';
 // The SR1 carries its red round the lower corners of a silver cab.
 const first=m.faces.length;
 if(s.prow)return prowFace(m,s);
 if(s.id==='C160')return metro16117(m,s,F);
 if(s.id==='J233')return joban2000(m,s,F);
 if(s.oda)return odawaraCab(m,s.oda,back);
 if(s.front){
  if(s.front==='e235'){
   baseNose(m,{...s},F,'white','white',s.hoopTone);
   trunkFronts.e235(m,{...s,tone:s.hoopTone},F);
   m.part='wipers';
   wiper(m,F,[.10,2.105],[-.14,2.205],[-.86,2.262],.060,true);wiper(m,F,[.92,2.105],[.68,2.205],[-.04,2.262],.060,true);
   return e235Skirt(m,s);
  }
  const metal=['f223','f225','f207','f321'].includes(s.front),ivory=s.front==='f311',kin=s.front==='e231';
  const skin=s.skin||(metal?'satin':kin?'tin':ivory?'porcelain':'white');
  baseNose(m,s,F,skin,skin,skin==='white'?s.front==='e217'?paintB3('dfe0e3'):s.front==='f215'?paintB3('f0f1ef'):s.noseTint?paintB3(s.noseTint):s.tone:null);
  return trunkFace(m,s,F);
 }
 if((s.id==='E127'||s.like==='E127'))baseNose(m,s,F,'white','white',paintB3(s.id==='B127'?'b3b6bc':'c4c6c6'));
 else baseNose(m,s,F,s.face||s.rim?'white':shell,s.face||s.rim?'white':shell,s.rim?s.rim:s.face?paintB3(s.face):s.faceRows?([,,z])=>faceTone(s,z):s.tone);
 if(east){
  e233Face(m,s,F);
 }else if(y205){
  hamasenFront(m,s,F);
  m.part='front-lettering';
  if(m.mid)railMark(m,F,.63,2.018,.78,.046,.020);
 }else if(old||west)localOkayama(m,s,F);
 else if((s.id==='E127'||s.like==='E127'))localToki(m,s,F);
 else if(boso)localBoso(m,s,F);
 else{
  localTokai(m,s,F);
  m.part='front-lettering';
  if(flat&&m.mid)railMark(m,F,.80,3.215,.56,.062,.0125);
 }
 localWipers(m,s,F);
 if(s.plain)plainTrim(m,s,first);
 if(east){
  e233Skirt(m,s);
 }else if(y205)return hamasenPilot(m,s,F);
 else if(high||T==='G313')return tokaiSkirt(m,s);
 else return pilot3(m,s);
 m.box('well',9.235,0,.721,.231,2.318,.656);
 m.box('under',9.448,0,.942,.534,2.588,.102);
 coupling(m,9.964,.843,false,back);
}

// A plain J and R in one weight, drawn as strokes from the lower left corner.
function railMark(m,F,u0,z0,k,d,r,mat='frost'){
 const mark=pts=>m.path(mat,pts.map(([u,z])=>F(u0+u*k,z0+z*k,d)),r,m.L(6,5,4));
 mark([[0,.05],[.02,.015],[.06,0],[.11,0],[.15,.02],[.165,.06],[.165,.24]]);
 mark([[.165,.24],[.36,.24],[.405,.215],[.42,.175],[.405,.135],[.36,.112],[.235,.112]]);
 mark([[.30,.112],[.43,0]]);
}
// E233 front, fitted to front elevations and photographs: a black sheet that
// widens to the roof corners, line colour under it, a ledged metal chin.
// The cheeks narrow to 1.18 m at the apron, Commons JRE_Series-E233-5000_F54.jpg.
const e233Half=z=>1.175+.165*map(z,1.45,3.36);
// Section of the white frame from the edge of the black sheet to the body side.
const e233Frame=u=>at(u,[0,.024,.05,.060,.2,.075,.5,.077,.78,.060,.92,.036,1,.012]);
function e233Face(m,s,F){
 const W=s.half,T=kinOf(s),back=s.back,w=e233Half,ns=z=>-w(z);
 m.patch('obsidian',F,ns,w,1.44,3.618,.026,[.012,.105],33,13);
 // The glass proper stops at a slim sill; the dark apron below carries text.
 m.patch('panel',F,z=>ns(z)+.012,z=>w(z)-.012,1.866,2.008,.040,.006,26,2);
 if(m.mid){
  m.surface('gunmetal',(u,v)=>F(u,2.016,.034+.03*v),samples(-1.216,1.216,m.L(24,12,6)),[0,1]);
  m.patch('steel',F,-1.214,1.214,2.012,2.027,.062,.004,24,1);
  // Hairline between the glass and the sign above it.
  m.patch('seal',F,-1.28,1.28,3.172,3.180,.034,0,24,1);
 }
 for(const a of both){
  m.part='frp-cheek';
  const U=[0,.05,.2,.5,.78,.92,1],Z=Array.from(new Set([1.446,1.50,1.62,1.9,2.2,2.55,2.9,3.2,3.36,3.47,3.545,...sectionKnees(s).filter(z=>z>1.47&&z<3.545)])).sort((x,y)=>x-y).filter(z=>!s.corner||z>1.9);if(s.corner)Z.unshift(1.858);
  // The frame stands proud of the glass and rolls over at its inner edge.
  m.surface('porcelain',(u,z)=>F(a*mix(w(z)-.004,W-.003,u),z,e233Frame(u)),U,Z,a<0);
  m.surface('frost',(v,z)=>{
   const p=F(a*W,z,.012),y=radiusAt(s,z);
   return [mix(p[0],s.join,v),a*(y+.006*sin(v*pi)),mix(p[2],z-crown(1)*map(z,2.57,s.roof)**2,v)];
  },[0,.19,.61,1],Z,a>0);
  if(m.mid)m.path('seal',Z.map(z=>F(a*(w(z)-.001),z,.034)),.0065,5);
  // Lamps behind the glass, level with the sign.
  m.part='lamps';
  m.patch('shade',F,a*.960-.090,a*.960+.090,3.262,3.440,.036,.06,5,3);
  // Round lamp outside, square red marker at each end of the sign.
  if(s.corner&&m.mid)for(let i=0;i<3;i++)for(let j=0;j<2;j++){const u=a*.960+(i-1)*.046,z=3.352+(j-.5)*.056;m.patch(back?'marker':'beam',F,u-.019,u+.019,z-.023,z+.023,.050,.007,2,1)}
  else lens(m,F,a*.960,3.352,.056,.050,back?'marker':'beam');
  m.patch('seal',F,a*.805-.058,a*.805+.058,3.258,3.372,.050,.012,2,2);
  m.patch(back?'tail':'unlit',F,a*.805-.047,a*.805+.047,3.269,3.361,.053,.009,2,2);
 }
 m.part='front-livery';
 const bands=s.scheme.filter(d=>d[1]<2),low=Math.min(...bands.map(d=>d[0])),high=Math.max(...bands.map(d=>d[1]));
 for(const [b,t,tint] of bands){
  const lo=b===low?1.448:b,hi=t===high?1.858:t;
  if(s.corner){
   // E233-0: a white apron, the orange only turns the corners.
   // and runs over the cheeks from the apron to the side band, Commons JRE_Series-E233-T4.jpg.
   const c=typeof tint==="string"?paintB3(tint):tint,Z=m.mid?[lo,1.50,1.62,1.74,hi]:[lo,1.62,hi];
   m.patch('porcelain',F,z=>ns(z)+.004,z=>w(z)-.004,lo,hi,.042,0,m.L(22,12,6),3);
   for(const a of both){
    m.surface('white',(u,z)=>{const p=F(a*mix(w(z)-.006,W,u),z,e233Frame(u)+.001*(1-u));return [p[0],p[1]+a*.005*map(u,.7,1),p[2]]},m.mid?[0,.05,.2,.5,.70,.82,.91,.96,1]:[0,.2,.5,.78,1],Z,a<0,true,c);
    m.surface('white',(v,z)=>{const p=F(a*W,z,.012),y=radiusAt(s,z);return [mix(p[0],s.join,v),a*(y+.005*(1-v)+.006*sin(v*pi)),mix(p[2],z-crown(1)*map(z,2.57,s.roof)**2,v)]},m.mid?[0,.19,.61,1]:[0,.5,1],Z,a>0,true,c);
   }
   continue;
  }
  m.patch('white',F,z=>ns(z)+.008,z=>w(z)-.008,lo,hi,.042,0,m.L(30,18,8),3,false,typeof tint==="string"?paintB3(tint):tint);
 }
 // Two aerials on the cab roof, one slim and one stout.
 m.part='roof';
 if(!s.beacons)for(const [a,r,h] of [[-.66,.026,.30],[.66,.052,.27]]){
  const Z0=s.roof-.075;
  m.rod('gunmetal',[8.93,a,Z0],[8.93,a,Z0+.07],r*2.1,m.L(12,8,6));
  m.rod('gunmetal',[8.93,a,Z0+.05],[8.93,a,Z0+h],r,m.L(12,8,6));
  if(m.mid)m.rod('tin',[8.93,a,Z0+h],[8.93,a,Z0+h+.02],r*.8,8);
 }
 // Metal chin: a sloping apron, the projecting ledge, then a recessed skirt
 // of the body with a wide notch for the coupler.
 m.part='chin';
 const V=samples(-pi/2,pi/2,m.L(44,21,12)).map(t=>(W-.004)*sin(t));
 const rows=[[1.452,.030],[1.440,.028],[1.33,.010],[1.262,.008],[1.212,.010],[1.188,.072],[1.165,.086],[1.128,.086],[1.06,.068],[1.03,.044],[.985,.036]];
 const place=(u,[z,d])=>F(u,z,d*(1-.45*abs(u/W)**6));
 m.grid('satin',rows.slice(0,5).map(r=>V.map(u=>place(u,r))),true,true,[.56,.56,.57]);
 m.grid('satin',rows.slice(4,8).map(r=>V.map(u=>place(u,r))),true,true,[.86,.86,.87]);
 m.grid('satin',rows.slice(7).map(r=>V.map(u=>place(u,r))),true,true,[.64,.64,.65]);
 // The metal goes on round the corner to the body side.
 if(m.mid)for(const a of both)m.surface('satin',(v,i)=>{const [z,d]=rows[i],p=place(a*(W-.004),rows[i]),y=radiusAt(s,z);return [mix(p[0],s.join,v),mix(p[1],a*(y+.004),Math.min(1,v*12)),mix(p[2],z-crown(1)*map(z,2.57,s.roof)**2,v)]},m.near?[0,.08,.5,1]:[0,.08,1],m.near?rows.map((r,i)=>i):[0,4,7,10],a<0,true,[.56,.56,.57]);
 if(m.mid){
  m.patch('well',F,-.075,.075,1.132,1.152,.096,.006,3,1);
  m.surface('well',(q,z)=>F(q*(.355+.045*map(1.115-z,0,.13)),z,.092),samples(-1,1,m.L(16,8,4)),[.985,1.03,1.115]);
 }
 // Lettering on the apron, right of centre.
 if(m.near){
  m.part='front-lettering';
  lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.44,1.908,.62,.028,.052,'frost');
  railMark(m,F,.79,1.892,.34,.053,.0092);
  if(T==='Y233')lettering(m,F,'YOKOHAMA LINE',-.80,1.92,.62,.042,.052,'frost');
 }
}
// Side plates and the dark bar between them, scaled on Commons JRE_Series-E233-5000_F54.jpg.
function e233Skirt(m,s){
 plough(m,s,{mat:'gunmetal',width:1.340,b:.205,t:.660,cut:.490,hole:.76,taper:.13,rad:.05,access:false,sweep:.018});
 m.part='pilot';
 const b=.190,t=.695;
 const G=(u,z,d=0)=>{
  const q=abs(u)/1.421,h=map(z,b,t);
  return [9.826-.045*(1-h)-.085*q*q-cornerOffset(1.412,.10,u)+d,u*(1-.02*(1-h)**2),z];
 };
 for(const a of both){
  const row=z=>.370+.330*map(z,.345,t),tip=z=>1.412-.250*map(.430-z,0,.240);
  m.patch('white',G,a>0?row:z=>-tip(z),a>0?tip:z=>-row(z),b,t,.012,.008,m.L(18,10,5),m.L(8,5,5));
  // Turned edges make the plate read as thick steel, not paint.
  m.surface('white',(v,z)=>G(a*row(z),z,v),[-.05,.012],[b,.345,.5,t],a<0);
  m.surface('white',(v,z)=>G(a*tip(z),z,v),[-.05,.012],[b,.430,.5,t],a>0);
  m.surface('satin',(u,v)=>G(a*u,t,v),samples(.70,1.405,m.L(12,6,3)),[-.05,.012],a<0);
  m.surface('edge',(u,v)=>G(a*u,b,v),samples(.370,1.160,m.L(12,6,3)),[-.05,.012],a>0);
  // The return along the side of the car.
  m.surface('white',(v,z)=>{const p=G(a*tip(z),z);return [p[0]-.40*v,p[1]+a*.004*v,z]},[0,.4,1],[b,.430,.5,t],a<0);
  if(a>0&&m.mid)for(const z of [.512,.570])m.patch('well',G,.760,1.000,z,z+.034,.020,.016,6,2);
  // Air hose cocks and brackets in the gap above the plates.
  if(m.mid){
   m.panel('bogie',0,9.70,a*.60,.80,.13,.24,.10,.03);
   m.rod('gunmetal',[9.72,a*1.17,.70],[9.72,a*1.17,1.0],.032,8);
   m.rod('cast',[9.74,a*1.05,.90],[9.80,a*1.05,.90],.028,8);
   m.path('rubber',[[9.80,a*1.05,.90],[9.84,a*1.05,.84],[9.80,a*1.03,.76]],.018,6);
  }
 }
}
