// Photo fits in metres. See docs/QUALITY_EXPRESS.md for the exact references.
// Keep collision, animation datums, clear openings and distant meshes intact.
function qualityExpress(s){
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
refineExpressFace('x285',(m,s,F)=>{
 m.part='lamps';
 for(const a of both){
  const u=a*1.06;
  // Dark optical recess around the two small lamps and the slit below.
  // Behind the original lens lofts, clear of the centre door.
  m.patch('gunmetal',F,u-.224,u+.224,1.126,1.362,.010,.099,12,4);
  m.patch('seal',F,u-.188,u+.188,1.102,1.134,.014,.012,8,1);
  m.patch(s.back?'tail':'redglass',F,u-.171,u+.171,1.109,1.128,.019,.007,8,1);
 }
});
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
const expressInteriorBase=localInterior;
localInterior=function(m,s,lead){
 const start=m.faces.length;
 expressInteriorBase(m,s,lead);
 if(s.id!=='C383'||!m.near)return;
 const touched=new Set();
 for(let i=start;i<m.faces.length;i++){
  const [mat,a,b,c,part]=m.faces[i];
  if(part!=='interior'||(mat!=='navseat'&&mat!=='seat'&&mat!=='ivory'))continue;
  for(const v of [a,b,c]){
   if(touched.has(v))continue;
   touched.add(v);
   if(mat==='ivory'){
    if(v[2]<2.05||v[2]>2.20)continue;
    const centre=Math.sign(v[1])*(abs(v[1])>.889?1.111:.667);
    v[1]=centre+1.30*(v[1]-centre);
    v[2]=2.1935+1.24*(v[2]-2.1935);
   }else{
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
