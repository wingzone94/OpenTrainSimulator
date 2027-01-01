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
   const y=a*.875,side=a*(W-.084),readingLight=upper?side-a*.076:side;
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
    m.box('sand',x+.155,readingLight,top-.052,.231,.156,.084);
    m.box('matrix',x+.155,readingLight,top-.097,.192,.122,.012);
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

// JR West I1, post-refit. Layout counts are documented in QUALITY_EXPRESS.
// Coordinates are visual fits in the 20 m source space. The runtime scales
// the body to 21.30 m. Keep the sliding door datum outside all room bays.
function sunriseLayout(s,role){
 s.room=role;
 const mid=[],upper=[2.706,3.681],lower=[1.32,1.98],flat=[1.85,2.625];
 function bank(side,start,end,n,range,margin){
  const pitch=(end-start)/n;
  for(let i=0;i<n;i++)mid.push([start+i*pitch+margin,start+(i+1)*pitch-margin,...range,side]);
 }
 s.solo={extra:{mid},mull:false};
 if(role==='Mid'){
  for(const a of both){
   for(const level of [upper,lower])bank(a,a<0?-3.22:-5.12,4.38,a<0?4:5,level,.36);
   bank(a,4.44,8.29,2,flat,.39);
  }
  bank(1,-7.05,-5.17,1,flat,.42);
 }else if(role==='Deluxe'){
  bank(1,-5.75,5.75,6,upper,.27);
  bank(1,-5.75,5.75,4,lower,.46);
  for(const level of [upper,lower])bank(-1,-5.66,5.66,4,level,.61);
 }else{
  // The motor cars have a single floor. Their two rows of windows
  // correspond to stacked beds, not two full passenger decks.
  s.singleFloor=true;
  s.midAc=[];s.beacons=[];
  s.pantograph={x:-6.60,foldedX:6.60};
  if(role==='Nobi'){
   for(const level of [[1.48,2.02],[2.65,3.23]])bank(1,-5.62,5.62,7,level,.20);
   bank(-1,-5.62,5.62,5,flat,.51);
   for(const a of both)bank(a,5.80,7.93,1,flat,.47);
  }else{
   for(const a of both){
    bank(a,-6.55,3.65,5,[1.445,2.022],.42);
    bank(a,-6.28,3.92,5,[2.678,3.304],.42);
    bank(a,4.02,6.95,2,flat,.13);
   }
  }
 }
}
function sunriseCoach(m,s){
 const wall=(x,y,z,w,h)=>{
  m.part='berth-divider';
  m.box('sand',x,y,z+h*.5,.032,w,h);
 };
 const bed=(x,y,z,l,w,cross=false)=>{
  m.part='berth';
  m.box('sand',x,y,z+.042,l,w,.084);
  m.panel('ivory',2,x,y,z+.115,l-.035,w-.035,.057,.056,0,2);
  if(!m.near)return;
  m.part='berth-trim';
  m.panel('ivory',2,x+(cross?0:-.34*l),y+(cross?.34*w:0),z+.192,cross?.48:.33,cross?.31:.48,.07,.076,.012,2);
  m.panel('sand',2,x+(cross?0:.22*l),y-(cross?.22*w:0),z+.184,cross?l-.06:.45,cross?.45:w-.064,.062,.05,.005,1);
 };
 if(s.room==='Nobi'){
  // Two open rows of fourteen transverse spaces with short head screens.
  for(const z of [1.125,2.29]){
   for(let i=0;i<14;i++){
    const x=-5.62+(i+.5)*11.24/14;
    // Carpeted platform, no raised mattress or supplied pillow.
    m.part='nobi-carpet';
    m.box('sand',x,.295,z+.04,11.24/14-.001,1.918,.08);
    m.box('liner',x,.295,z+.088,.796,1.918,.016);
    if(m.mid){
     m.part='nobi-bedding';
     m.panel('ivory',2,x,-.294,z+.124,.68,.425,.029,.055,.006,1);
     if(m.near){
      m.box('sand',x,-.437,z+.154,.655,.056,.007);
      m.box('edge',x,1.254,z+.398,.179,.048,.051);
      m.box('ivory',x,1.23,z+.392,.15,.009,.023);
     }
    }
    if(i)wall(x-11.24/28,.963,z+.09,.57,.59);
    if(m.mid)m.box('steel',x,-.676,z+.044,.78,.025,.082);
   }
   for(const x of [-5.62,5.62])wall(x,.295,z,1.974,1.15);
  }
  for(const a of both)bed(6.862,a*.884,1.13,1.95,.832);
  return;
 }
 if(s.room==='Deluxe'){
  // Side corridor, four twin rooms below and six single rooms above.
  for(const upper of [false,true]){
   const n=upper?6:4,z=upper?2.28:1.12,p=11.5/n;
   m.part='berth-divider';
   if(upper)m.box('sand',0,.288,z-.024,11.5,1.982,.048);
   for(let i=0;i<=n;i++){
    const x=-5.75+i*p;
    wall(x,.288,z,1.978,upper?1.28:1.12);
    if(i===n)break;
    m.box('liner',x+p*.5,-.69,z+.55,p-.04,.033,1.10);
    if(upper){
     bed(x+p*.5,.814,z,p-.073,.87);
     m.part='room-desk';m.box('sand',x+.411,-.199,z+.547,.73,.67,.05);
     m.box('liner',x+.98,-.199,z+.28,.38,.42,.46);
     if(m.mid){
      m.part='room-basin';
      const pt=h=>[x+.289,-.21,z+h];
      m.rod('ivory',pt(.57),pt(.657),.136,m.L(24,12,6),.156,false);
      m.rod('ivory',pt(.657),pt(.579),.139,m.L(24,12,6),.114,false);
      m.rod('ivory',pt(.579),pt(.58),.114,m.L(24,12,6));
      m.rod('ivory',pt(.657),pt(.658),.156,m.L(24,12,6),.139,false);
      if(m.near){
       m.path('satin',[[x+.11,-.21,z+.57],[x+.11,-.21,z+.741],[x+.134,-.21,z+.767],[x+.221,-.21,z+.767],[x+.221,-.21,z+.741]],.015,8);
       m.rod('steel',pt(.58),pt(.584),.017,10);
      }
     }
    }else for(const offset of [.54,p-.54])bed(x+offset,.296,z,.856,1.88,true);
   }
  }
  return;
 }
 for(const a of both){
  const solo=s.room==='Pan',n=solo?5:a<0?4:5;
  for(const upper of [false,true]){
   const z=upper?2.28:1.12,x0=solo?(upper?-6.28:-6.55):a<0?-3.22:-5.12;
   const p=solo?2.04:1.90,y=a*.883;
   for(let i=0;i<=n;i++){
    const x=x0+p*i;
    wall(x,y,z,.91,upper?1.27:1.15);
    if(i<n)bed(x+p/2,y,z,p-.075,.836);
   }
  }
  if(solo){
   m.part='lounge';
   m.box('sand',5.48,a*1.063,1.901,2.867,.453,.065);
   for(const x of [4.71,5.46,6.21]){
    m.box('steel',x,a*.637,1.326,.072,.072,.418);
    m.panel('liner',2,x,a*.637,1.578,.437,.416,.107,.07,.01,2);
   }
  }else{
   for(const x of [5.402,7.327])bed(x,a*.883,1.126,1.82,.835);
   bed(5.402,a*.883,2.008,1.82,.835);
   if(a>0)for(const z of [1.126,2.008])bed(-6.11,a*.883,z,1.78,.835);
  }
 }
}
