// Shin'etsu Line stock. Shapes are visual fits to photographs of the trains
// kept at Yokokawa; nothing here is a measured drawing. +X is forward.
let asamaPaint={green:paintB3('4a6843'),grey:paintB3('8f9793'),white:paintB3('dcdfda')};
Object.assign(stock,{
 L189:{name:'189系',variant:'あさま色',cars:9,half:1.474,roof:3.482,base:1.015,design:'asama'},
 F63:{name:'EF63形',variant:'2両',cars:2,half:1.4,roof:3.35,base:1.02,design:'loco'}
});
// The full-width nose is nearly upright and rounds over at the eaves. The high
// cab stands behind that ledge on a narrower base and leans inward.
const asamaKnots=[1,10.06,1.10,10.16,1.32,10.225,1.7,10.25,2.2,10.235,2.6,10.20,2.86,10.13,3.0,10.05,3.09,9.95,3.145,9.84,3.17,9.72];
const asamaCab={base:3.12,eave:3.70,crown:3.915,front:9.78,back:7.35};
// Desk of the raised cab, boxed in below the panes. Without floor and
// bulkhead the driver looked straight through the bonnet at the ballast.
// Origin: coupling face, lifted .76 m like the desk itself.
function asamaDesk(m){
 branchDesk(m,'U115');
 m.part='cab-lining';
 const lo=1.27,hi=2.385,h=hi-lo,z=(hi+lo)/2;
 m.box('rubber',-1.50,0,lo-.03,2.36,2.52,.06);
 m.box('liner',-.385,0,z,.05,2.50,h);
 for(const a of both){
  m.box('liner',-1.50,a*1.245,z,2.36,.04,h);
  m.box('gunmetal',-1.50,a*1.215,hi-.03,2.30,.05,.05);
 }
}
function asamaNose(m,s,rear){
 const W=s.half,J=7.86,X=forebody(asamaKnots),top=3.17,C=asamaCab;
 const F=(u,z,d=0)=>{
  const q=abs(u/W),f=map(z,2.75,top);
  return [X(z)-(.20*q*q+.20*q**5)*(1-.35*f)-cornerOffset(W,.40,u)+d*(1-.6*f),
   u*(1-.030*(1-map(z,1,1.7))**2-.035*f*f),z-.05*q**6*f+d*.6*f];
 };
 const U=samples(-pi/2,pi/2,m.L(44,26,14)).map(v=>W*sin(v));
 const Z=[];for(let i=0;i<asamaKnots.length;i+=2){const z=asamaKnots[i];if(m.near&&i&&z-Z[Z.length-1]>.25)Z.push((z+Z[Z.length-1])/2);Z.push(z)}
 m.part='nose';
 m.surface('white',(u,z)=>F(u,z),U,Z,false,true,asamaPaint.white);
 const flank=(a,v,z,d=0)=>{const p=F(a*W,z);
  return [mix(J,p[0]+d,v),mix(a*(W-expCurve(Math.min(z,3.3),s.roof)),p[1],v)+a*d,mix(z,p[2],v)]};
 for(const a of both){
  m.surface('white',(v,z)=>flank(a,v,z),[0,.3,.7,1],Z,a>0,true,asamaPaint.white);
  // The olive field and its grey sill turn the corner without a break.
  m.part='front-livery';
  const bands=(from,to,tint,d)=>{
   const V=samples(from,to,m.L(5,3,2));
   m.surface('white',(u,z)=>{const p=F(a*u,z,d);return [p[0],p[1]+a*d*(u/W)**6,p[2]]},samples(.60,W,m.L(16,10,6)),V,a<0,true,tint);
   m.surface('white',(v,z)=>flank(a,v,z,d),[0,.3,.7,1],V,a>0,true,tint);
  };
  if(asamaPaint.jnr)for(const [lo,hi] of [[1.34,1.50],[1.55,1.70],[1.75,1.90],[1.95,2.10]])bands(lo,hi,asamaPaint.green,.012);
  else{bands(1.80,2.90,asamaPaint.green,.012);bands(1.55,1.80,asamaPaint.grey,.012);if(m.mid)bands(1.02,1.085,asamaPaint.green,.008)}
  m.part='nose';
 }
 // Ledge between the nose and the foot of the narrower cab. It stays clear
 // of the inside, where the driver looks out over it.
 const lean=z=>map(z,C.base,C.eave),hw=z=>1.285-.255*lean(z)**1.15;
 const xf=z=>C.front-.56*lean(z);
 const G=(u,z,d=0)=>{const q=abs(u)/1.285;return [xf(z)-.20*q*q-cornerOffset(1.285,.10,u)+d,u*hw(z)/1.285,z+d*.5]};
 const H=(a,x,z,d=0)=>[x,a*(hw(z)+d),z+d*.3];
 const foot=C.base+.02;
 m.surface('white',(u,v)=>{const p=F(u,top),q=G(u*1.285/W,foot);return p.map((k,n)=>mix(k,q[n],v))},U,[0,.4,1],false,true,asamaPaint.white);
 for(const a of both)m.surface('white',(v,k)=>{
   const p=flank(a,v,top),q=[mix(J,G(1.285,foot)[0],v),a*1.285,mix(s.roof-crown(1.285/W),foot,smooth(v))];
   return p.map((c,n)=>mix(c,q[n],k))},[0,.3,.7,1],[0,.5,1],a>0,true,asamaPaint.white);
 // The cab shell is cut for real panes, then lined from the inside.
 const shell=new Mesh(m.lod);
 const cz=samples(C.base-.03,C.eave,m.L(6,4,2)),cu=samples(-1.285,1.285,m.L(22,12,6));
 const skin=(k,mat,tint,d)=>{
  k.surface(mat,(u,z)=>G(u,z,d),cu,cz,d<0,true,tint);
  for(const a of both)k.surface(mat,(v,z)=>{const p=G(a*1.285,z,d);return [mix(C.back,p[0],v),a*(hw(z)+d),z]},samples(0,1,9),cz,(a>0)!==(d<0),true,tint);
 };
 shell.part='high-cab';skin(shell,'white',asamaPaint.white,0);
 shell.part='windscreen';
 shell.patch('seal',G,-1.215,1.215,3.165,3.665,.012,[.05,.07],22,5);
 const edge=z=>G(1.285,z)[0]-.10;
 for(const a of both){shell.part='quarter-light';shell.patch('seal',(x,z,d)=>H(a,x,z,d),7.98,edge,3.19,3.65,.012,.04,3,4,a>0)}
 if(m.mid){shell.part='cab-lining';skin(shell,'liner',null,-.05)}
 const panes=[[1,-1.0,-.035,3.20,3.625],[1,.035,1.0,3.20,3.625]],sides=[[0,8.03,8.44,3.225,3.615],[0,8.50,8.93,3.225,3.615]];
 asamaCut(m,shell,panes,sides);
 m.part='windscreen';
 const sun=([,,z])=>[map(z,3.2,3.625),1,0];
 for(const [,l,r,b,t] of panes){
  // Undo the taper so that the pane fills the straight cut.
  const P=(u,z,d)=>G(u*1.285/hw(z),z,d);
  m.patch('cabclear',P,l-.01,r+.01,b-.01,t+.01,.014,0,10,4,false,sun);
 }
 for(const a of both){
  m.part='wipers';
  wiper(m,G,[a*.52,3.17],[a*.62,3.26],[a*.98,3.31],.05);
  m.part='quarter-light';
  for(const [,l,r,b,t] of sides)m.patch('cabclear',(x,z,d)=>H(a,x,z,d),l-.01,r+.01,b-.01,t+.01,.014,0,2,4,a>0);
  m.part='windscreen';
 }
 m.part='high-cab';
 const cap=u=>.215*(1-abs(u)**2.6),cr=samples(-1,1,m.L(22,12,6));
 // Commons, JR_East_189_on_Myoko_service_at_Nagano_Station_20080105: the roof grey
 // starts at the head of the screen, and an olive line runs along the sill.
 const top3=paintB3('6d6f6b');
 for(const [mat,front,d,tint] of [['white','white',0,top3],...(m.mid?[['liner','liner',-.05,null]]:[])]){
  if(d)m.part='cab-lining';
  m.surface(front,(u,v)=>{const p=G(u*1.285,C.eave),k=sin(v*pi/2);
   return [mix(p[0],p[0]-.62,1-cos(v*pi/2)),p[1],C.eave+cap(u)*k+d]},cr,samples(0,1,m.L(6,4,2)),d<0,true,tint);
  m.surface(mat,(u,v)=>{const p=G(u*1.285,C.eave);return [mix(p[0]-.62,C.back,v),p[1],C.eave+cap(u)+d]},cr,[0,1],d<0,true,tint);
 }
 m.part='high-cab';
 m.surface('white',(u,v)=>[mix(C.back,C.back-.75,v),mix(u*hw(C.eave),u*1.1,v),mix(C.eave+cap(u),s.roof-crown(u*1.1/W)-.01,smooth(v))],samples(-1,1,m.L(14,8,4)),[0,.35,.7,1],false,true,top3);
 for(const a of both)m.surface('frost',(v,k)=>[mix(C.back,C.back-.75,v),a*mix(mix(hw(C.base),1.1,v),mix(hw(C.eave),1.1,v),k),mix(3.1,mix(C.eave,s.roof-crown(1.1/W)-.01,smooth(v)),k)],[0,.35,.7,1],[0,1],a>0);
 m.part='headmark';
 m.patch('steel',F,-.40,.40,1.70,2.35,.02,.1,10,6);
 m.patch('seal',F,-.375,.375,1.725,2.325,.03,.09,10,6);
 if(rear)m.patch('white',F,-.355,.355,1.745,2.305,.036,.08,10,6,false,paintB3('e9e6da'));
 else if(asamaPaint.jnr){
  m.patch('white',F,-.355,.355,1.745,2.305,.036,.08,10,6,false,paintB3('2f77b8'));
  m.surface('white',(u,k)=>F(u,1.80+.040*sin(u*15)+k*.075,.042),samples(-.32,.32,m.L(16,8,4)),[0,1],false,true,paintB3('e9eef0'));
  if(m.mid)lettering(m,F,'湘南ライナー',0,2.075,.60,.135,.046,'frost',false,m.near);
 }else{
  // Mount Asama in brown over an orange field and a green foot.
  m.patch('white',F,-.355,.355,1.745,2.305,.036,.08,10,6,false,paintB3('a9cfe0'));
  const hill=u=>2.13+.13*Math.exp(-((u/.17)**2));
  m.ribbon('white',F,samples(-.335,.335,m.L(16,8,4)),u=>[u,1.93],u=>[u,hill(u)],.040,false,paintB3('8a5a3a'));
  m.patch('white',F,-.345,.345,1.84,2.10,.044,.01,8,3,false,paintB3('c8672c'));
  m.patch('white',F,-.335,.335,1.765,1.85,.044,.03,8,2,false,paintB3('3f7d3c'));
  if(m.mid)asamaMark(m,F,1.965);
 }
 m.part='lamps';
 for(const a of both){
  // Blanked bonnet lamp seat above the working headlamp.
  const ring=samples(0,tau,m.L(24,12,6));
  m.path('edge',ring.map(t=>F(a*.98+.125*cos(t),2.20+.125*sin(t),.018)),.012,5);
  if(m.mid)for(const h of both)m.box('edge',F(a*.98,2.2+h*.125,.02)[0],a*.98,2.2+h*.125,.03,.035,.06);
  m.patch('satin',F,a*1.0-.135,a*1.0+.135,1.735,2.005,.016,.13,9,6);
  lens(m,F,a*1.0,1.87,.108,.03,rear?'marker':'warm');
  lens(m,F,a*1.0,1.47,.062,.03,rear?'tail':'unlit');
 }
 if(asamaPaint.jnr){
  // Winged emblem of the national railway expresses.
  m.part='front-mark';
  for(const a of both){
   m.surface('polish',(q,v)=>F(a*mix(.03,.36,q),mix(2.50,2.73,q)+v*mix(.17,.035,q),.030),samples(0,1,m.L(8,5,2)),[0,1],a<0);
   m.surface('white',(q,v)=>F(a*mix(.0,.15,q),mix(2.44,2.62,q)+v*mix(.15,.02,q),.036),samples(0,1,m.L(6,4,2)),[0,1],a<0,true,paintB3('a32633'));
  }
 }
 m.part='step-ledges';
 for(const a of both)m.patch('white',F,a*.93-.22,a*.93+.22,2.93,2.955,.04,.01,8,1,false,asamaPaint.white);
 plough(m,s,{mat:'gunmetal',x:9.98,b:.33,t:1.02,width:1.32,hole:.42,cut:.60,lip:.24,taper:.10});
 coupling(m,10.33,.86,false,rear);
}
// Cut rectangular lights through every layer of the cab: the front in Y-Z and
// its two sides in X-Z.
function asamaCut(m,source,panes,sides){
 const clip=(poly,axis,t,keep)=>{
  const out=[];
  for(let i=0;i<poly.length;i++){
   const a=poly[i],b=poly[(i+1)%poly.length],u=(a[axis]-t)*keep,v=(b[axis]-t)*keep;
   if(u>=0)out.push(a);
   if(u*v<0){const k=u/(u-v),p=a.map((x,n)=>mix(x,b[n],k));out.push([...p.slice(0,3),...unit(p.slice(3,6)),...p.slice(6)])}
  }
  return out;
 };
 for(const [mat,a,b,c,part] of source.faces){
  m.part=part;
  const n=cross(sub(b,a),sub(c,a)),flat=abs(n[1])>abs(n[0]);
  let pieces=[[a,b,c]];
  for(const [axis,l,r,lo,hi] of flat?sides:panes){
   const rest=[];
   for(let poly of pieces){
    for(const [k,t,out] of [[axis,l,-1],[axis,r,1],[2,lo,-1],[2,hi,1]]){
     const outside=clip(poly,k,t,out);
     if(outside.length>=3)rest.push(outside);
     poly=clip(poly,k,t,-out);
     if(poly.length<3)break;
    }
   }
   pieces=rest;
  }
  for(const p of pieces)for(let j=1;j+1<p.length;++j)m.tri(mat,p[0],p[j],p[j+1]);
 }
}
// "あさま" drawn as strokes: [x,y] pairs in a unit square per letter.
const asamaStrokes=[
 [[.12,.78,.86,.80],[.42,.98,.40,.45,.46,.10],[.68,.62,.52,.30,.28,.12,.14,.26,.24,.46,.52,.54,.78,.44,.86,.26,.72,.08,.56,.04]],
 [[.12,.72,.88,.80],[.40,.98,.58,.62,.74,.44],[.70,.44,.40,.42,.18,.32,.22,.12,.48,.04,.74,.08]],
 [[.14,.82,.86,.82],[.18,.60,.82,.60],[.52,.98,.52,.16,.40,.06,.22,.12,.24,.24,.46,.26,.84,.08]]];
function asamaMark(m,F,z){
 const w=.185,h=.20;
 asamaStrokes.forEach((letter,n)=>{
  for(const p of letter)for(let i=2;i<p.length;i+=2){
   const at=(x,y)=>[-.29+n*.198+x*w,z-h/2+y*h],[a,b]=at(p[i-2],p[i-1]),[c,d]=at(p[i],p[i+1]);
   const k=.013/Math.max(.001,Math.hypot(c-a,d-b)),dx=-(d-b)*k,dy=(c-a)*k;
   m.quad('snow',F(a-dx,b-dy,.052),F(c-dx,d-dy,.052),F(c+dx,d+dy,.052),F(a+dx,b+dy,.052));
  }
 });
}
function asama(m,role){
 const s=stock.L189,lead=role==='End'||role==='Rear',rear=role==='Rear';
 const x0=-10.06,x1=lead?7.86:10.06,H=s.roof,W=s.half;
 const shell=(a,x,z,d)=>[x,a*(W-expCurve(z,H)+d),z],U=samples(-pi/2,pi/2,m.L(20,12,8)).map(sin);
 m.part='coachwork';
 m.surface('frost',(x,u)=>[x,(W-.051)*u,H-crown(u)],[x0,x1],U);
 m.box('gunmetal',(x1+x0)*.5,0,1.046,x1-x0,2.573,.154);
 for(const e of lead?[-1]:both){const x=e<0?x0:x1;m.panel('frost',0,x,0,2.2,2.785,2.39,.17,.051);m.panel('tar',0,x+e*.089,0,2.135,1.321,2.2,.116,.16)}
 const doors=lead?[x0+1.10,x1-1.62]:[x0+1.10,x1-1.10];
 for(const a of both){
  const F=(x,z,d=0)=>shell(a,x,z,d),rev=a>0;
  const Z=[.995,1.121,1.363,1.79,1.976,2.821,3.072,3.22,H-crown(1)];
  m.surface('white',(x,z)=>F(x,z),[x0,x1],Z,rev,true,asamaPaint.white);
  m.part='livery';
  m.patch('white',F,x0,lead&&asamaPaint.jnr?x1-1.0:x1,asamaPaint.jnr?1.88:1.80,2.90,.012,0,1,2,rev,asamaPaint.green);
  if(asamaPaint.jnr)m.patch('white',F,x0,x1,1.06,1.16,.012,0,1,1,rev,asamaPaint.green);
  else if(m.mid)m.patch('white',F,x0,x1,1.02,1.085,.008,0,1,1,rev,asamaPaint.green);
  m.patch('white',F,x0,x1,1.55,1.80,.012,0,1,1,rev,asamaPaint.grey);
  m.part='windows';
  const l=doors[0]+.62,r=doors[1]-.62,n=Math.round((r-l)/1.82);
  for(let i=0;i<n;i++){
   const p=mix(l,r,i/n)+.13,q=mix(l,r,(i+1)/n)-.13;
   m.patch('steel',F,p-.03,q+.03,1.985,2.84,.016,.075,3,3,rev);
   m.patch('window',F,p,q,2.015,2.81,.023,.055,3,3,rev);
   if(m.mid)m.patch('rubber',F,(p+q)/2-.012,(p+q)/2+.012,2.015,2.81,.027,0,1,1,rev);
  }
  if(m.near)fleetBlind(m,F,a,-7.88,2.94,3.21,.80,asamaPaint.jnr?['小田原','ODAWARA','','paper']:['長野','NAGANO','','paper']);
  m.part='doors';
  for(const x of doors){
   m.patch('edge',F,x-.39,x+.39,1.10,3.03,.014,.04,2,4,rev);
   m.patch('white',F,x-.37,x+.37,1.12,3.01,.022,.035,2,4,rev,asamaPaint.white);
   if(!asamaPaint.jnr)m.patch('white',F,x-.37,x+.37,1.80,2.90,.026,0,1,2,rev,asamaPaint.green);
   else m.patch('white',F,x-.37,x+.37,1.88,2.90,.026,0,1,2,rev,asamaPaint.green);
   m.patch('white',F,x-.37,x+.37,1.55,1.80,.026,0,1,1,rev,asamaPaint.grey);
   m.patch('seal',F,x-.21,x+.21,2.08,2.83,.032,.05,2,2,rev);
   m.patch('glaze',F,x-.18,x+.18,2.11,2.80,.038,.03,2,2,rev);
  }
  if(lead){
   const c=x1-.52;
   m.patch('edge',F,c-.33,c+.33,1.14,3.08,.012,.03,2,4,rev);
   m.patch('white',F,c-.31,c+.31,1.16,3.06,.02,.025,2,4,rev,asamaPaint.white);
   if(!asamaPaint.jnr)m.patch('white',F,c-.31,c+.31,1.80,2.90,.024,0,1,2,rev,asamaPaint.green);
   m.patch('white',F,c-.31,c+.31,1.55,1.80,.024,0,1,1,rev,asamaPaint.grey);
   m.patch('seal',F,c-.2,c+.2,2.12,2.76,.03,.05,2,2,rev);m.patch('glass',F,c-.175,c+.175,2.145,2.735,.036,.04,2,2,rev);
   m.rod('polish',F(c-.4,1.5,.05),F(c-.4,2.4,.05),.014,6);m.rod('polish',F(c+.4,1.5,.05),F(c+.4,2.4,.05),.014,6);
  }
 }
 if(lead)asamaNose(m,s,rear);
 const ls={...s,later:false};
 for(const x of lead?[-7.2,-3.4,.4,4.2]:[-7,-3.4,3.4,7])airUnit(m,ls,x,1.9,'local');
 if(role==='Pan')raiseCollector(m,ls,-6.9,false,true);
 for(const a of both){
  truck(m,ls,a*7.05,!lead);
  for(let j=0;j<6;j++){const x=-4.2+j*1.62;m.box('steel',x,a*.8,.64,1.46,.9,.56);if(m.mid)for(let i=0;i<4;i++)m.box('grill',x,a*1.255,.475+i*.086,1.1,.03,.026)}
 }
}
// EF63 bank engines, blue with a cream cab face. Bo-Bo-Bo, 18 m over couplers.
function ef63(m,back,o={}){
 const s=stock.F63,W=s.half,H=3.36,blue=paintB3('2c5379'),cream=paintB3('ecdcae'),grey=paintB3('b3b8bb');
 const L=o.L||8.35,name=o.name||'EF63 '+(back?'19':'18'),dx=L-8.35,tone=z=>z>=1.27&&z<2.25?cream:blue;
 for(const e of both){
  // Mirror by rotating the end about Z so that the winding is retained.
  const F=(u,z,d=0)=>{const q=abs(u)/W,rake=map(z,2.32,3.3);
   return [e*(L+.30-.13*rake-.07*q*q-cornerOffset(W,.10,u)+d),e*u,z-.07*q*q*map(z,3.0,H)]};
  const lit=(e>0)!==back;
  m.part='cab-end';
  const U=samples(-pi/2,pi/2,m.L(28,16,8)).map(v=>W*sin(v));
  const Z=[1.03,1.2675,1.2705,1.6,2.0,2.2475,2.2505,2.32,2.7,3.1,H];
  m.surface('white',(u,z)=>F(u,z),U,Z,false,true,(p,k)=>tone(Z[k]));
  m.surface('white',(u,v)=>{const p=F(u,H);return [mix(p[0],e*(L-1.2),v),p[1],mix(p[2],H+.05-.1*(u/W)**2,v)]},U,[0,.2,1],false,true,blue);
  for(const a of both){
   m.surface('white',(v,z)=>{const p=F(a*W,z);return [mix(e*(L-.5),p[0],v),p[1],mix(z,p[2],v)]},[0,1],Z,a>0,true,blue);
   // Broad windows in light metal frames.
   m.part='windscreen';
   const c=a*.80;
   m.patch('tin',F,c-.485,c+.485,2.47,3.03,.02,.05,8,4);
   m.patch('seal',F,c-.455,c+.455,2.50,3.00,.03,.04,8,4);
   m.patch('windscreen',F,c-.44,c+.44,2.515,2.985,.038,.035,8,4);
   wiper(m,F,[a*.62,2.98],[a*.72,2.88],[a*.98,2.68],.055,false);
   m.part='hand-rails';
   m.rod('polish',F(c-.45,2.40,.05),F(c+.45,2.40,.05),.012,6);
   m.rod('polish',F(c-.45,2.27,.02),F(c+.45,2.27,.02),.014,6);
   m.rod('polish',F(c-.50,1.255,.03),F(c+.50,1.255,.03),.018,6);
   m.rod('frost',F(a*1.33,1.5,.06),F(a*1.33,2.5,.06),.016,6);
   m.part='lamps';
   // Round headlamps in drums on the edge of the roof.
   const y=a*.80,p=F(y,3.30,.02),q=[p[0]-e*.24,p[1],3.345];
   m.rod('white',q,[p[0]+e*.03,p[1],3.345],.116,m.L(20,12,7),.122,blue);
   const lamp=(u,z,d=0)=>[p[0]+e*(.02+d),e*u,z];
   lens(m,lamp,y,3.345,.098,.03,lit?'warm':'marker');
   m.patch('white',F,a*1.02-.13,a*1.02+.13,1.41,1.67,.03,.12,8,5,false,cream);
   lens(m,F,a*1.02,1.54,.072,.05,lit?'unlit':'tail');
  }
  // Raised centre door with a tall rounded light.
  m.part='through-door';
  for(const [b,t,c] of [[1.27,2.25,cream],[2.25,3.34,blue]]){
   m.patch('edge',F,-.345,.345,b,t,.030,0,6,4);
   m.patch('white',F,-.33,.33,b,t,.042,0,6,4,false,c);
  }
  m.patch('tin',F,-.175,.175,2.48,3.05,.05,.10,5,5);
  m.patch('seal',F,-.155,.155,2.50,3.03,.056,.09,5,5);
  m.patch('windscreen',F,-.14,.14,2.515,3.015,.062,.08,5,5);
  if(m.mid){
   for(const z of [3.14,3.19,3.24])m.patch('edge',F,-.27,.27,z,z+.02,.05,0,4,1);
   m.patch('steel',F,-.075,.075,1.98,2.20,.05,.02,3,3);
   m.patch('gunmetal',F,-.055,.055,2.0,2.10,.06,.02,3,3);
   lettering(m,F,name,.80,2.07,.60,.125,.012,'panel');
  }
  // Deep grey guard with the coupler and brake hoses.
  m.part='pilot';
  const g=(u,z,d=0)=>{const q=abs(u)/1.33,k=map(z,.30,1.03);return [e*(L+.24-.10*(1-k)**2-.08*q*q-cornerOffset(1.33,.14,u)+d),e*u*(1-.10*(1-k)**1.5),z]};
  const shadeOf=([,,z])=>{const k=.72+.25*map(z,.30,.62)-.18*map(z,.93,1.03);return grey.map(c=>c*k)};
  for(const a of both){
   const l=a>0?.36:-1.33,r=a>0?1.33:-.36;
   m.surface('white',(u,z)=>g(u,z),samples(l,r,m.L(14,8,5)),[.30,.45,.62,.85,1.03],false,true,shadeOf);
   m.surface('white',(v,z)=>{const p=g(a*1.33,z);return [p[0]-e*v,p[1],p[2]+.22*v*map(1.03-z,0,.7)]},[0,.45,.9],[.30,.62,1.03],a>0,true,shadeOf);
   m.surface('gunmetal',(d,z)=>g(a*.36,z,-d),[0,.4],[.30,.62,1.03],a<0);
   if(m.near&&e<0)for(const y of [.91,1.10]){
    m.rod('cast',g(a*y,.88,0),g(a*y,.88,.14),.083,12);
    m.rod('tar',g(a*y,.88,.14),g(a*y,.88,.16),.059,12);
   }
   if(m.mid)for(const [y0,sag] of [[.50,.40],[.72,.46]]){
    m.rod('cast',g(a*y0,.92,-.02),g(a*y0,.92,.10),.035,8);
    m.path('tar',[g(a*y0,.92,.10),g(a*(y0-.01),.74,.16),g(a*(y0-.05),sag,.17),g(a*(y0-.12),sag-.04,.13)],.026,7);
   }
  }
  m.surface('white',(u,z)=>g(u,z),samples(-.36,.36,6),[.30,.45,.55],false,true,shadeOf);
  m.box('well',e*(L-.02),0,.80,.12,1.0,.46);
  m.box('gunmetal',e*(L+.30),0,.87,.5,.34,.30);
  m.box('cast',e*(L+.62),0,.88,.20,.28,.38);
 }
 m.part='body';
 for(const a of both){
  const F=(x,z,d=0)=>[x,a*(W+d),z],rev=a>0;
  m.surface('white',(x,z)=>F(x,z),[-L+.5,L-.5],[1.03,1.7,2.4,3.0,H],rev,true,blue);
  m.patch('white',F,-L+.5,L-.5,1.03,1.10,.02,0,1,1,rev,blue.map(c=>c*.7));
  for(const e of both){
   const x=e*(L-1.18);
   m.patch('edge',F,x-.33,x+.33,1.14,3.12,.010,.03,2,3,rev);m.patch('white',F,x-.315,x+.315,1.155,3.105,.016,.03,2,3,rev,blue);
   m.patch('tin',F,x-.21,x+.21,2.36,2.98,.024,.05,2,2,rev);m.patch('glass',F,x-.18,x+.18,2.39,2.95,.032,.04,2,2,rev);
   const c=e*(L-.42);
   m.patch('tin',F,c-.30,c+.30,2.40,2.98,.018,.05,2,2,rev);m.patch('glass',F,c-.27,c+.27,2.43,2.95,.026,.04,2,2,rev);
   for(const h of both)m.rod('polish',F(x+h*.40,1.3,.05),F(x+h*.40,2.55,.05),.015,6);
  }
  // Eight broad louvred intakes in two groups below the cant rail.
  for(let i=0;i<8;i++){
   const x=(i-3.5)*1.52+(i<4?-.07:.07);
   m.patch('edge',F,x-.72,x+.72,1.93,3.02,.010,.03,2,2,rev);
   m.patch('white',F,x-.70,x+.70,1.95,3.00,.016,.02,2,2,rev,blue.map(c=>c*.62));
   if(m.mid)for(let k=0;k<13;k++)m.surface('white',(p,v)=>F(p,1.985+k*.078+.052*v,.018+.022*(1-v)),[x-.67,x+.67],[0,1],rev,true,blue.map(c=>c*1.05));
   m.patch('white',F,x-.70,x+.70,2.455,2.495,.044,0,1,1,rev,blue);
  }
  if(m.mid)lettering(m,(u,z,d)=>F(-a*u,z,d),name,0,1.62,.62,.13,.012,'frost',false);
 }
 m.part='roof';
 m.surface('gunmetal',(x,u)=>[x,W*u,H+.05-.1*u*u],[-L+1.1,L-1.1],samples(-1,1,m.L(16,10,6)));
 for(const x of [-2.1,2.1]){m.panel('steel',2,x,0,H+.17,3.7,1.75,.10,.22);if(m.mid)for(let k=0;k<9;k++)m.box('gunmetal',x-1.6+k*.4,0,H+.285,.05,1.6,.02)}
 const rs={...s,roof:H+.05,later:false};
 for(const x of [-5.9-dx,5.9+dx])raiseCollector(m,rs,x,false,false);
 for(const x of [-5.6-dx,0,5.6+dx])truck(m,{...s,later:false},x,true);
 for(const a of both)for(const x of [-2.8,2.8])m.panel('gunmetal',1,x,a*1.1,.7,1.5,.55,.5,.04);
}
// Driving end of the leading engine on an up train. The body has no openings
// behind its panes, so this small room replaces it while the driver sits here.
// Origin: coupling face, as for every other desk.
function ef63Desk(m){
 branchDesk(m,'U115');
 m.part='cab-lining';
 // Matt lining: gloss body paint would mirror the sky inside the cab.
 const wall=hexRGB('8fa694').map((x,i)=>clamp((x/materials.ivory[i])**2.2)),dark=null,lo=1.27,top=3.37,W=1.37,X=-.62,B=-2.62;
 const both2=(F,a,b,c,d,t)=>{for(const rev of [false,true])m.patch(t?'ivory':'desk',F,a,b,c,d,rev?.004:0,0,1,1,rev,t)};
 const front=(u,z,d=0)=>[X-d,u,z],back=(u,z,d=0)=>[B+d,u,z];
 // Two broad panes with a stout centre post.
 both2(front,-W,W,lo,2.46,dark);both2(front,-W,W,3.02,top,wall);
 for(const [a,b] of [[-W,-1.27],[-.33,.33],[1.27,W]])both2(front,a,b,2.46,3.02,wall);
 for(const a of both){
  const l=a*.80-.47,r=a*.80+.47;
  for(const z of [2.455,3.025])m.box('rubber',X+.01,a*.80,z,.05,.98,.03);
  for(const u of [l,r])m.box('rubber',X+.01,u,2.74,.05,.03,.60);
  m.rod('cast',[X+.09,a*.62,3.0],[X+.09,a*.92,2.60],.009,6);
  m.rod('rubber',[X+.075,a*.80,2.88],[X+.075,a*1.02,2.50],.007,6);
  const side=(x,z,d=0)=>[x,a*(W-d),z];
  both2(side,B,X,lo,2.40,wall);both2(side,B,X,3.02,top,wall);
  both2(side,B,-2.18,2.40,3.02,wall);both2(side,-1.38,X,2.40,3.02,wall);
  for(const z of [2.40,3.02])m.box('gunmetal',-1.78,a*(W-.015),z,.84,.04,.035);
  for(const x of [-2.18,-1.38])m.box('gunmetal',x,a*(W-.015),2.71,.035,.04,.62);
  m.box('rubber',-1.02,a*.80,3.09,.42,.72,.025);
 }
 both2(back,-W,W,lo,top,wall);
 m.box('gunmetal',-1.62,0,lo-.02,2.05,2.76,.04);
 m.box('liner',-1.62,0,top+.01,2.05,2.76,.03);
 // Air gauges and the lamp over the centre post.
 for(const z of [2.62,2.86]){m.rod('rubber',[X-.01,0,z],[X-.06,0,z],.085,m.L(28,16,10));m.rod('ivory',[X-.06,0,z],[X-.064,0,z],.073,m.L(28,16,10));m.rod('tky',[X-.067,0,z],[X-.067,.03,z+.055],.004,4)}
}
// The coach door is a single inward-folding leaf, so the sliding instances
// used by the commuter stock only carry the thin step plate below the door.
// 183 series in the colours of the national railways, the same body and nose.
const jnrExpress={jnr:true,green:paintB3('a5303a'),grey:paintB3('ead4ab'),white:paintB3('ead4ab')};
function express183(m,role){const own=asamaPaint;asamaPaint=jnrExpress;try{asama(m,role)}finally{asamaPaint=own}}
function asamaLeaf(m){m.part='step';m.box('steel',0,.02,1.075,.3,.05,.018)}
