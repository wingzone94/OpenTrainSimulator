// Separate detachable overlays on exactly the same flank/door datum.
// No part of a permanent band crosses a passenger aperture.
function hfPaint(m,paint,leaf){
 const IR=paint==='IR',hapi=paint==='HF';
 const s=stock.HF01;
 m.part=paint+'-colour';
 const bands=hapi?
  [['hapi',1.029,1.6],['lime',1.6,1.715]]:
  IR?[['irblue',1.026,1.534],['grassIR',1.534,1.586],['gray',1.586,1.71],['irblue',1.71,1.953]]:
  [['jblue',1.471,1.698],['jcream',1.698,1.757],['jblue',1.757,1.842]];
 if(leaf){
  const F=(x,z,d)=>[x,radiusAt(s,z)-1.44-.031+d,z];
  for(const [mat,b,t] of bands){
   m.patch(mat,F,-.309,.309,Math.max(b,1.149),t,.009,0,1,t>1.885?3:1,true);
  }
  if(IR)for(const a of both)m.patch('irblue',F,a*.287-.024,a*.287+.024,1.918,2.296,.008,0,1,2,true);
  return;
 }
 for(const a of both){
  const F=flank(s,a),rev=a>0;
  for(let i=0;i<=3;i++){
   const l=i?s.doors[i-1]+.672:-9.81,r=i===3?s.join:s.doors[i]-.672;
   if(!IR){
    for(const [mat,b,t] of bands)m.patch(mat,F,l,r,b,t,.009,0,1,2,rev);
   }else{
    // Blue leading half with a stepped diagonal into stainless. The narrow
    // lime-green accent continues through the last doorway.
    const start=z=>1.38+.58*(z-1.4);
    for(const [mat,b,t] of bands){
     if(i===2)m.patch(mat,F,start,r,b,t,.009,0,1,3,rev);
     else if(i===3)m.patch(mat,F,l,r,b,t,.009,0,1,4,rev);
     else if(i<=1){
      const mid=1.598;
      m.patch(mat==='irblue'?'irteal':mat,F,l,r,mid+(b-mid)*.49,mid+(t-mid)*.49,.009,0,1,1,rev);
     }
    }
    if(i===2){
     m.patch('irteal',F,l,start,1.043,1.899,.011,0,1,4,rev);
     m.patch('irblue',F,l,z=>start(z)-.24,1.513,1.689,.013,0,1,2,rev);
    }
   }
  }
  const C=(u,z,d)=>hfF(a*u,z,d);
  const frontBand=hapi?
    [['hapi',1.024,1.452],['lime',1.452,1.532]]:
    IR?[['irblue',1.022,1.857],['irblue',3.463,3.669]]:
     [['jblue',1.59,1.737],['jcream',1.737,1.796],['jblue',1.796,1.85]];
  for(const [mat,b,t] of frontBand){
   const Z=[b,...hfZ.filter(z=>z>b&&z<t),t];
   m.surface(mat,(u,z)=>C(u,z,.016),[.395,...hfU],Z,a<0);
   const sideBand=hapi?(mat==='hapi'?[1.03,1.6]:[1.6,1.715]):
       IR?(t<2?[1.03,1.959]:[3.236,3.351]):bands[frontBand.findIndex(e=>e[0]===mat&&e[1]===b)].slice(1);
   if(sideBand){
    m.surface(mat,(v,q)=>{
     const p=C(s.half,mix(b,t,q),.016),u=F(s.join,mix(...sideBand,q),.009);
     return lerp(u,p,v);
    },[0,.33,.63,1],[0,.381,.63,1],a>0);
   }
  }
  if(hapi||IR){
   if(m.mid)lettering(m,(x,z,d)=>F(-a*x,z,d),hapi?'HAPI-LINE FUKUI':'IR',-a*(hapi?5.06:3.9),hapi?1.42:1.788,hapi?1.82:.39,hapi?.1:.135,.025,hapi?'white':'frost');
  }
  // Moulded horn in the body colour, rising into the anti-fall hood.
  const col=hapi?'satin':IR?'irblue':'satin';
  // Grey foot of the hood on the Hapi-Line cars, leaning out from the chin.
  const horn=hapi?[[1.075,1.245,.125,.06],[1.2,1.300,.135,.085],[1.36,1.372,.14,.10],[1.50,1.434,.13,.10],[1.590,1.470,.10,.075]]:[[1.09,1.13,.15,.05],[1.2,1.17,.18,.09],[1.36,1.235,.19,.13],[1.5,1.29,.18,.145],[1.575,1.32,.15,.12]];
  m.loft(col,horn.map(([z,u,w,d])=>{
   const x=hapi?mix(9.735,9.700,map(z,1.075,1.59)):hfF(u,z)[0]+.02;
   return profile(w,d+.1,.045,m.round).map(([i,j])=>[x+j+d*.5-.05,a*(u+i),z]);
  }),true,a>0,true);
  if(IR)m.panel('grassIR',1,9.871,a*1.494,1.91,.126,1.013,.051,.029,.006);
  if(hapi)hapiMotifs(m,a,F);
  if(IR){
   m.patch('irblue',F,-9.767,-1.082,3.138,3.345,.013,0,1,1,rev);
   m.patch('irteal',F,-7.401,-.039,3.092,3.173,.017,0,1,1,rev);
   if(m.mid)lettering(m,(u,z,d)=>F(-a*u,z,d),'IR',-a*7.002,2.557,.646,.416,.017,'irblue');
  }
 }
 for(const [mat,b,t] of hapi?[['hapi',1.055,1.452],['lime',1.452,1.532]]:
       IR?[['irblue',1.055,1.82]]:[['jblue',1.587,1.737],['jcream',1.737,1.797],['jblue',1.797,1.846]]){
  m.patch(mat,hfDoor,-.471,.471,b,t,.022,0,6,2);
 }
 m.panel(hapi?'hapi':IR?'irblue':'gray',0,hfDoor(0,1.27)[0]+.048,0,1.27,.62,.14,.03,.014,.004);
}
function hapiMotifs(m,a,F){
 // Small overlapping petals and rotated lozenges alternate above the bays,
 // with deliberate clear space around the destination boxes and door seals.
 const rev=a>0;
 const leaf=(x,z,w,h,k,mat)=>{
  const u=cos(k)*w*.5,v=sin(k)*w*.5,p=-sin(k)*h*.5,q=cos(k)*h*.5;
  const pt=(i,j,d=.016)=>F(x+i*u+j*p,z+i*v+j*q,d);
  m.quad(mat,pt(0,-1),pt(1,0),pt(0,1),pt(-1,0),rev);
 };
 // Positions read off the side elevation of a sister car.
 const para=(x,z,c)=>leaf(x,z,.2,.3,-.62,c);
 const twin=(x,z,c)=>{leaf(x-.105,z-.02,.15,.36,.5,c);leaf(x+.09,z+.03,.2,.3,-.7,c)};
 const crown=(x,z,c)=>{leaf(x,z+.06,.23,.46,0,c);for(const b of both)leaf(x+b*.24,z-.03,.17,.42,-b*.95,c)};
 const star=(x,z,c)=>{for(let i=0;i<6;i++){const q=i*pi/3;leaf(x+.235*sin(q),z+.235*cos(q),.21,.4,-q,c)}};
 for(const [x,z,c] of [[6.17,3.17,'lime'],[5.68,2.32,'hapi'],[1.46,3.17,'lime'],[-1.13,2.26,'hapi'],
  [-3.95,3.17,'lime'],[-5.52,3.17,'hapi'],[-7.97,3.17,'lime'],[-9.48,1.86,'hapi']])para(x,z,c);
 for(const [x,z,c] of [[7.91,2.26,'lime'],[2.89,3.1,'hapi'],[-6.13,2.2,'hapi']])leaf(x,z,.2,.38,0,c);
 for(const [x,z,c] of [[7.91,3.09,'hapi'],[.91,2.64,'hapi'],[-1.65,3.13,'lime']])twin(x,z,c);
 crown(4.7,3.1,'lime');crown(-4.6,3.1,'hapi');star(-8.27,2.42,'lime');
}
