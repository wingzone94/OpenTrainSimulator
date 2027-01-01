// Photo fits in metres. See docs/QUALITY_EXPRESS.md for the exact references.
// Keep collision, animation datums and driving sightlines intact.
function qualityExpress(s){
 if(s.id==='W285'){
  // Keep the short bank of four on one side. The other side has five
  // upper and seven lower openings in the leading car (JR West diagram).
  // Scale the extra openings into the space between existing crew and
  // passenger doors. Side orientation is provisional.
  s.solo={...s.solo,extra:{...s.solo.extra,lead:[
   [6.156,7.054,1.826,2.495,-1],[-3.29,-2.16,...s.sash,1],[-5.08,-4.07,...s.solo.low.z,1],
   [-3.23,-2.22,...s.solo.low.z,1],[6.02,7.03,...s.solo.low.z,1]
  ]}};
 }
 switch(s.id){
 case 'C383':
 case 'E215':
 case 'W285':
  s.hiDetail={...s.hiDetail,wipers:true};
  break;
 }
 // The parked blades on NL1 slope inward from the foot of the side panes.
 if(s.id==='E215')s.wipers={sym:[[.99,2.33],[.89,2.47],[.66,2.78]],d:.064};
}

// Preserve the original camera-facing opening cuts by building on the native
// face map. Use the original part groups for lamps and gangway fittings.
function refineExpressFace(key,detail){
 const original=trunkFronts[key];
 trunkFronts[key]=(m,s,F)=>{
  original(m,s,F);
  if(m.near)detail(m,s,F);
 };
}
refineExpressFace('f215',(m,s,F)=>{
 m.part='step-ledges';
 for(const a of both){
  // Under each windscreen and above the lower marker, NL1 has two
  // narrow dark lines under the projecting white ledges.
  for(const [u,z,w] of [[.92,2.138,.281],[.93,1.211,.34]])
   m.patch('shade',F,a*u-w/2,a*u+w/2,z-.008,z+.008,.022,.006,6,1);
 }
});
refineExpressFace('f185',(m,s,F)=>{
 m.part='step-ledges';
 for(const a of both){
  const x=a*.76;
  // Lower angled return below each tail light, either side of the horn.
  m.ribbon('gunmetal',F,[0,.35,.72,1],
   k=>[x+a*(k-.5)*.49,1.148-.036*k],
   k=>[x+a*(k-.5)*.49,1.170-.029*k],.027,a<0);
 }
});
refineExpressFace('x373',(m,s,F)=>{
 // Bellows on F10: distinguish the raised rubber lips from the door.
 m.part='gangway-surround';
 for(const a of both){
  const x=a*.401;
  m.patch('rubber',F,x-.013,x+.013,1.116,3.356,.062,.011,3,12);
  m.patch('seal',F,x-.004,x+.004,1.141,3.339,.067,.003,2,12);
 }
});

// The 383 ordinary car has dark woven upholstery and broad, pale cloths.
// Reshape only the existing seat and cover vertices, keeping the original
// material slots, row positions and aisle clearances.
// Material, cloth cover tint relative to ivory, cover width and drop.
// The 500 and 2000 subseries have different fabrics. No 2500 interior
// inferred from the 2000. Cover dimensions are visual estimates.
const expressCloth={
 C383:['navseat',[1,1,1],1.30,1.24],
 C373:['upholstery',[1,1,1],1.24,1.10],
 C353:['navseat',[.52,.66,.90],.91,1.10],
 C85:['upholstery',[1,.98,.93],1.12,1.42],
 E257T:['seat',[1,1,1],1.12,1.34],
 C257:['navseat',[1,.94,.72],1.04,1.29],
 P257:['seat',[1,1,1],1.22,1.42],
 P259:['navseat',[1,.012,.049],1.10,1.42]
};
const expressInteriorBase=localInterior;
localInterior=function(m,s,lead){
 const start=m.faces.length;
 expressInteriorBase(m,s,lead);
 if(s.id==='W285'&&m.mid){
  // Keep the original driver's bulkhead and shell, suppress the commuter
  // seats, overhead racks and strip lights inside the sleeping car.
  const shell=m.faces.slice(start).filter(f=>f[4]==='saloon-shell');
  m.faces.length=start;
  m.faces.push(...shell);
  if(lead)sunriseRooms(m,s);else sunriseCoach(m,s);
  return;
 }
 if(!m.near)return;
 const fit=expressCloth[s.id];
 if(!fit)return;
 const [cloth,cover,width,height]=fit;
 const touched=new Set();
 for(let i=start;i<m.faces.length;i++){
  const face=m.faces[i],[mat,a,b,c,part]=face;
  if(part!=='interior'||(mat!=='navseat'&&mat!=='seat'&&mat!=='ivory'))continue;
  if(mat==='ivory'&&[a,b,c].some(v=>v[2]<2.05||v[2]>2.20))continue;
  if(mat!=='ivory')face[0]=cloth;
  for(const v of [a,b,c]){
   if(touched.has(v))continue;
   touched.add(v);
   if(mat==='ivory'){
    for(let j=0;j<3;j++)v[6+j]*=cover[j];
    const centre=Math.sign(v[1])*(abs(v[1])>.889?1.111:.667);
    v[1]=centre+width*(v[1]-centre);
    v[2]=2.1935+height*(v[2]-2.1935);
   }else if(s.id==='C85'){
    // HC85 orange-to-red backrest and deep red squab.
    const t=map(v[2],1.58,2.18);
    v[7]*=mix(.09,.76,t);v[8]*=mix(.09,.025,t);
   }else if(s.id==='E257T'){
    v[6]*=.08;v[7]*=.93;v[8]*=.85;
   }else if(s.id==='P259'){
    v[6]*=.44;v[7]*=.23;v[8]*=.13;
   }else if(s.id==='C383'){
    // Retain the rough cloth shader, reduce blue and green chroma.
    const rgb=materials[mat];
    for(let j=0;j<3;j++)v[6+j]*=(rgb[0]/rgb[j])**2.2;
   }
  }
 }
};

// Fit the lower face only. Below 2.75 m asamaNose has no roof blend.
const expressHighCabBase=asamaNose;
asamaNose=function(m,s,rear){
 expressHighCabBase(m,s,rear);
 if(!m.near)return;
 const X=forebody(asamaKnots);
 const F=(u,z,d=0)=>{
  const q=abs(u/s.half);
  return [X(z)-.20*q*q-.20*q**5-cornerOffset(s.half,.40,u)+d,
          u*(1-.030*(1-map(z,1,1.7))**2),z];
 };
 for(const a of both){
  m.part='front-livery';
  // The stripes on the 183 meet a continuous red block at the lamp stack.
  if(asamaPaint.jnr){
   const u=a*.934;
   m.patch('white',F,u-.18,u+.18,1.34,2.10,.014,.065,12,5,false,asamaPaint.green);
  }
  m.part='lamps';
  // A dark circular seat around the original lower lens on both liveries.
  const centre=a*1.0,r=asamaPaint.jnr?.092:.086;
  m.path('gunmetal',samples(0,tau,16).map(t=>F(centre+r*cos(t),1.47+r*sin(t),.027)),.009,5);
 }
};

// Close the open ends of the existing grab irons against the raked cab.
// The two freight families have different rail heights and body tapers.
const qualityFreightBase=ef210;
ef210=function(m,red=false){
 qualityFreightBase(m,red);
 if(!m.near)return;
 m.part='hand-rails';
 for(const e of both)for(const a of both){
  const z=2.125,u=a*1.1;
  const x=8.74+(red?.80:0)-.07*map(2.25-z,0,1.2)-.44*map(z,2.12,3.15)-.15*(u/stock.F210.half)**2;
  m.rod('tar',[e*(x-.006),e*u,z],[e*(x+.05),e*u,z],.018,6);
 }
};
const qualityBankerBase=ef63;
ef63=function(m,back,o={}){
 qualityBankerBase(m,back,o);
 if(!m.near)return;
 m.part='hand-rails';
 for(const e of both)for(const a of both){
  for(const [z,d] of [[1.50,.06],[2.50,.06]]){
   const u=a*1.33,x=(o.L||8.35)+.30-.13*map(z,2.32,3.3)-.07*(u/stock.F63.half)**2-cornerOffset(stock.F63.half,.10,u);
   m.rod('frost',[e*(x-.008),e*u,z],[e*(x+d),e*u,z],.016,6);
  }
 }
};

// 251: the three central inserts sit in one dark housing. Give the two
// separators depth without extending the luminous surfaces.
refineExpressFace('x251',(m,s,F)=>{
 m.part='lamps';
 for(const a of both){
  const u=a*.137;
  m.rod('gunmetal',F(u,1.569,.074),F(u,1.799,.074),.009,6);
 }
});

// 681: follow the bowed fairing, rather than drawing a straight line across
// the curved coupler cover. The 683 has an exposed coupler and no such cover.
const qualityHokurikuBase=expressNose;
expressNose=function(m,s,rear){
 qualityHokurikuBase(m,s,rear);
 if(!m.near||rear||s!==stock.J681)return;
 const P=(u,z)=>[10.273-.32*(1-map(z,.305,1.054))**2-.726*(u/s.half)**2+.045,
  u*(.747+.233*map(z,.311,1.012)),z+.093*(u/s.half)**2];
 m.part='coupler-cover';
 for(const a of both){
  m.path('satin',samples(.607,1.049,8).map(z=>P(a*.624,z)),.006,5);
  m.path('satin',samples(0,.536,8).map(u=>P(a*u,.514)),.006,5);
 }
};

// Sunrise cab car. The 20 openings follow the two original 1.85 m window
// pitches. These are visual fits inside the shortened RC3 car, not measured
// berth lengths. The common Mid/Pan meshes also carry non-single layouts.
function sunriseRooms(m,s){
 const W=s.half-.15;
 for(const a of both){
  for(const upper of [false,true]){
   const start=a<0?0:upper?-1:-2,end=a>0&&!upper?5:4;
   const floor=upper?2.28:1.115,top=upper?3.565:2.25;
   const y=a*.875,side=a*(W-.084);
   m.part='berth-divider';
   if(upper)m.box('sand',-1.80+.925*(start+end),y,2.264,1.85*(end-start),.92,.032);
   for(let i=start;i<=end;i++){
    const x=-1.80+1.85*i;
    // Leave the driver's partition clear at the far end.
    m.box('sand',Math.min(x,7.20),y,(floor+top)/2,.034,.92,top-floor);
    if(i===end)break;
    const tail=i===4?7.18:x+1.83,mid=(x+tail)/2,length=tail-x-.06;
    const twin=i===-2;
    m.part='berth';
    m.box('sand',mid,y,floor+.044,length,.87,.087);
    for(const z of twin?[floor+.125,floor+.779]:[floor+.125]){
     m.panel('ivory',2,mid,y,z,length,.80,.045,.084,0,2);
     if(!m.near)continue;
     m.panel('ivory',2,mid-.34*length,y,z+.082,.33,.56,.061,.094,.018,2);
     m.panel('sand',2,mid+.24*length,y,z+.067,.46,.66,.031,.055,0,1);
    }
    if(!m.near)continue;
    m.part='berth-trim';
    const sill=upper?s.sash[0]:s.solo.low.z[0];
    m.box('sand',mid,side,sill-.029,length,.151,.039);
    m.box('liner',mid,side,sill-.054,length,.149,.010);
    m.box('sand',x+.155,side,top-.052,.231,.156,.084);
    m.box('matrix',x+.155,side,top-.097,.192,.122,.012);
   }
  }
 }
}

// E257-500 and -2500 share a doorway but the Shonan face has a dark
// gangway and a narrow polished sill. Stay below the sightline cut.
refineExpressFace('e2575',(m,s,F)=>{
 m.part='gangway-surround';
 if(s.izu){
  for(const a of both){
   m.patch('gunmetal',F,a*.352-.053,a*.352+.053,1.132,3.194,.075,.024,3,11);
   m.patch('rubber',F,a*.246-.028,a*.246+.028,1.18,3.13,.089,.015,3,11);
  }
  m.patch('liner',F,-.204,.204,1.176,1.474,.087,.018,6,3);
 }else{
  // NB18: bright rim around the lower destination panel.
  for(const a of both)
   m.patch('polish',F,a*.213-.009,a*.213+.009,1.465,2.075,.097,.005,2,4);
 }
 m.patch('seal',F,-.312,.312,1.145,1.207,.094,.016,8,2);
 m.patch('satin',F,-.292,.292,1.176,1.200,.109,.010,8,2);
});

// The 2023 E259 centre door has a cross-joint near the sill, below the
// small lettering. The elongated light housings sit outside the joint.
refineExpressFace('e259',(m,s,F)=>{
 m.part='gangway-surround';
 m.patch('seam',F,-.605,.605,1.235,1.244,.019,.003,12,1);
 for(const a of both)m.patch('edge',F,a*.591-.008,a*.591+.008,1.137,1.231,.018,.004,2,2);
});

// EH200-8 side view shows the yellow cab door and blue grab irons. Return
// the existing floating poles to the body on both halves of the locomotive.
const qualityEhBase=eh200;
eh200=function(m){
 qualityEhBase(m);
 if(!m.near)return;
 m.part='hand-rails';
 for(const e of both)for(const a of both){
  const S=(x,z,d)=>[e*x,e*a*(1.404+d),z];
  for(const x of [9.47,10.33])for(const z of [1.2,2.6])
   m.rod('indigo',S(x,z,-.003),S(x,z,.05),.016,6);
  m.rod('gunmetal',S(10.15,1.96,.017),S(10.15,1.96,.048),.025,8);
  m.rod('satin',S(10.15,1.96,.048),S(10.04,1.96,.048),.011,6);
 }
};

// Shared intermediate car. Match each bed bay to the two window banks.
// A common shell cannot yet distinguish the lounge or all room categories.
function sunriseCoach(m,s){
 for(const a of both)for(const upper of [false,true]){
  const [right,left,n]=(upper?s.solo:s.solo.low).mid;
  const pitch=(right-left)/n,floor=upper?2.26:1.115,roof=upper?3.56:2.23;
  const y=a*.88;
  m.part='berth-divider';
  if(upper)m.box('sand',(left+right)/2,y,floor-.022,right-left,.934,.044);
  for(let i=0;i<=n;i++){
   const edge=left+pitch*i,x=edge+pitch/2;
   m.part='berth-divider';
   m.box('sand',edge,y,(roof+floor)/2,.035,.923,roof-floor);
   if(i===n)break;
   m.part='berth';
   m.box('sand',x,y,floor+.069,pitch-.052,.846,.137);
   m.panel('ivory',2,x,y,floor+.174,pitch-.089,.801,.064,.077,0,2);
   if(!m.near)continue;
   m.panel('ivory',2,x-.34*pitch,y,floor+.251,.364,.525,.062,.091,.009,2);
   m.panel('sand',2,x+.212*pitch,y,floor+.248,.468,.688,.054,.069,.005,2);
   m.part='berth-trim';
   m.box('liner',x,a*1.263,(upper?s.sash:s.solo.low.z)[0]-.06,pitch-.062,.117,.025);
   m.box('matrix',edge+.195,y,roof-.052,.296,.115,.018);
  }
 }
}
