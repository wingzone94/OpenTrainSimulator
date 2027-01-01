// The mask lives on a tapered loft but the cab openings are specified in
// rail-space Y/Z. Solve for the skin under each bead, rather than shifting a
// point sampled at a different height back onto the edge of the glass.
function glazingPlane(F,s){
 if(!s.localStock && !s.profile && s.design==='egg')
  return (u,z,d=0)=>[F(u,z,d)[0],u,z];
 return (u,z,d=0)=>{
  let y=u,h=z,p;
  for(let k=0;k<4;k++){
   p=F(y,h);
   y+=u-p[1];h+=z-p[2];
  }
  return [p[0]+d,u,z];
 };
}

// All rings share arc stations and straight-edge stations. The outer edge
// terminates below the painted cutout, the inner edge enters the reveal.
// The material changes at the lip of the rubber, not on the curved corner.
function paneReturn(m,F,l,r,b,t,rad,layers,flip=false,flat=false,jambSegments=1){
 const w=(r-l)/2,h=(t-b)/2,u=(r+l)/2,z=(b+t)/2;
 const slices=flat?m.L(3,1,1):m.L(4,2,1);
 const outline=(shift,d,R)=>{
  const x=w-shift,y=h-shift,q=Math.max(.0001,Math.min(R,x*.83,y*.83));
  const pts=[];
  for(let j=0;j<4;j++){
   const ix=j===1||j===2?-1:1,iy=j>=2?-1:1;
   const cx=u+ix*(x-q),cy=z+iy*(y-q);
   for(let k=0;k<=slices;k++){
    const a=(j+k/slices)*pi*.5;
    pts.push(F(cx+q*cos(a),cy+q*sin(a),d));
   }
   const count=flat?(j%2?jambSegments:1):j%2?m.L(7,4,2):m.L(11,5,3);
   for(let k=1;k<count;k++)
    pts.push(F(j%2?u+ix*x:mix(cx,2*u-cx,k/count),j%2?mix(cy,2*z-cy,k/count):z+iy*y,d));
  }
  pts.push(pts[0]);return pts;
 };
 let previous;
 for(const [mat,gap,depth,R,tint=null] of layers){
  const ring=outline(gap,depth,R??Math.max(.001,rad-gap));
  if(previous)m.grid(mat,[previous,ring],flip,true,tint);
  previous=ring;
 }
}
function setWindscreen(m,s,F,l,r,b,t){
 const G=glazingPlane(F,s),centre=l<0&&r>0&&r-l<.83;
 const radius=Math.min((t-b)*.24,(r-l)*.19,
  centre?.079:s.jnr?.061:kinOf(s)==='Y205'?.075:kinOf(s)==='G315'?.109:kinOf(s)==='U227'?.07:.062);
 const cap=centre?(kinOf(s)==='G313'?.114:kinOf(s)==='U227'?.105:.11):
  s.jnr?.056:kinOf(s)==='G313'?.075:kinOf(s)==='G315'?.077:kinOf(s)==='U227'?.063:.062;
 const flush=s.flushGlass,zglass=flush?.036:cap-.027;
 m.part='windscreen';
 // Real clear panes from both sides, never an opaque front-view impostor.
 // The front-glass vertex blue channel is zero. Red carries height
 // for a subtle sun band, sampled only by the exterior glass shader.
 const hiG=m.near?hiCfg(s,'glass'):null,gOpt=hiG&&typeof hiG==='object'?hiG:{};
 const gt=s.glassTint?glassColor(s.glassTint,'cabclear'):(hiG?glassColor('2a3d38','cabclear'):null);
 const sunDrop=hiG?.58:.32;
 m.patch('cabclear',G,l-.004,r+.004,b-.004,t+.004,zglass,0,m.L(14,9,6),m.L(8,5,3),false,
  gt?([,,z])=>{const k=1-sunDrop*smooth(map(z,mix(b,t,.74),t));return [gt[0]*k,gt[1]*k,Math.max(.004,gt[2]*k)]}:([,,z])=>[map(z,b,t),1,0]);
 // The 285's curved outer gasket, mullion and wipers are already
 // modelled on the loft. A second rectangular exterior frame would
 // protrude through the raked windscreen. Keep its inside lining.
 if(s.id==='W285')return;
 const bead=flush?(hiG?[
  ['',-.016,.024,.002],['rubber',-.008,.038],['rubber2',.001,.043],
  ['seal',.009,.040],['seal',.012,zglass-.004],['rubber2',0,-.106,.012]
 ]:[['',-.012,.026,.002],['seal',.003,.040],['seal',.009,zglass-.004],['rubber2',0,-.106,.012]]):m.mid?[
  ['',-.027,cap-.031,.003],
  ['seal',-.019,cap-.008,.026],['rubber',-.011,cap+.001],
  ['rubber2',-.004,cap+.002],['rubber',.003,cap-.002],
  ['seal',.009,cap-.008],['visor',.009,zglass-.007],
  ['seal',.004,-.022],['rubber2',-.003,-.106,.012]
 ]:[['',-.02,cap-.006,.002],['rubber',.01,cap],['seal',.011,zglass-.005]];
 m.part='windshield-seal';
 paneReturn(m,G,l,r,b,t,radius,bead);
 if(!m.mid)return;
 // Thin inner trim. Keep a clear aperture through the complete roof lining.
 paneReturn(m,G,l,r,b,t,radius,[['',-.026,-.099,.003],['liner',-.006,-.113],
  ['rubber',.011,-.107],['rubber',.009,zglass]],true);
 if(!centre && m.near){
  const w=Math.min(.083,radius);
  m.patch('rubber',G,l+w,r-w,t-.024,t-.011,zglass-.003,.004,9,1,true);
  // Optional interior cab sun visor strictly above the 5 sightline rays (z >= 2.90m).
  if(hiG&&gOpt.sunVisor!==false&&r-l>.52){
   const vb=Math.max(2.90,t-.15),vt=t-.028;
   if(vt-vb>.025){
    m.part='cab-visor';
    m.patch('visor',G,l+w+.03,r-w-.03,vb,vt,zglass-.095,.012,6,2,false);
    m.patch('visor',G,l+w+.03,r-w-.03,vb,vt,zglass-.102,.012,6,2,true);
    for(const u of [mix(l,r,.25),mix(l,r,.75)])m.rod('steel',G(u,vt,zglass-.098),G(u,t+.01,zglass-.098),.008,5);
   }
  }
 }
}

function mouldTone(s,p,base,edge=false){
 const [x,u,z]=p;
 const q=abs(u)/s.half,cap=map(z,s.roof-.21,s.roof);
 const lip=1-.19*(1-map(z,s.base,s.base+.099))-.052*(1-map(z,s.base,s.base+.45));
 const shadow=1-.064*q**6-.055*cap-(edge?.079*(1-map(x,s.join,s.join+.036)):0);
 const k=lip*shadow;
 const c=base||[1,1,1];
 return [c[0]*k,c[1]*k,c[2]*k];
}

// The side of a pressed, curved windscreen continues past the A pillar's
// tangent. Follow the cheek into the return, and keep the tinted band behind
// the visible portion of the front opening. Width is taken from side views.
function wrapPane(m,s,F,a,start,z0,z1,x0,round,depth=.012){
 const W=s.half;
 const K=m.L(13,8,5),N=6;
 const rows=roundedRows(z0,z1,.063,.113,m.round,7);
 const P=(k,z,d=0)=>{
  const end=F(a*W,z);
  const left=typeof x0==='function'?x0(z):x0;
  const insetX=inset(z,z0,z1,round,round);
  if(k<1){
   const theta=.5*pi*k;
   const y=mix(start,W,sin(theta));
   const p=F(a*y,z);
   return [p[0]+d*cos(theta),p[1]+a*d*sin(theta),p[2]];
  }
  const t=k-1;
  // Continue the downward curve of the roof edge. Interpolating to a
  // point at the original Z made the return spike upward at the rail joint.
  const tail=Math.min(end[0]-.019,left+insetX);
  const slope=kinOf(s)==='U227'?.082:s.jnr?.009:.029;
  const crownDrop=slope*t*t*smooth(map(z,z1-.27,z1));
  return [mix(end[0],tail,t),end[1]+a*d,end[2]-crownDrop];
 };
 const U=samples(0,1,K).concat(samples(1,2,N).slice(1));
 m.part='wrap-glass';
 m.surface('windscreen',(u,z)=>P(u,z,depth),U,rows,a<0,true,s.glassTint?glassColor(s.glassTint,'windscreen'):null);
 if(!m.mid)return;
 for(const z of [z0,z1]){
  const sign=z===z0?1:-1;
  m.surface('seal',(u,h)=>P(u,z+sign*h,depth+.003),U,[-.014,.016],(a<0)!==(z===z1));
 }
 m.path('rubber',rows.map(z=>P(2,z,depth+.004)),s.jnr?.011:.015,6);
 m.surface('seal',(v,z)=>P(2,z,v),[-.006,depth+.002],rows,a<0);
}
