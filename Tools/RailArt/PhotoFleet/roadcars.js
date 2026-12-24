// Road vehicles seen beside the line. Metres, +X forward, +Y to the driver's
// left (the kerb side in Japan, where the bus doors are), Z above the road.
// Shapes and liveries are visual fits to photographs. No operator lettering,
// number plate or advertisement is copied.
const roadPaint=c=>paintB3(c);
const busLivery={
 // rows of [from height, colour], going up
 Kanachu:{name:'神奈川中央交通の塗装',rows:[[0,'b8302b'],[.56,'eadfb4'],[.80,'dd8f33'],[1.16,'e9d58c']],roof:'e9d58c',front:[[0,'b8302b'],[.50,'eadfb4'],[.86,'dd8f33'],[1.12,'e9d58c']]},
 Yokohama:{name:'横浜市営バスの塗装',rows:[[0,'2560a8'],[.60,'f2efe6'],[.65,'dfc08a'],[.92,'2560a8'],[1.06,'f2efe6'],[1.10,'dfc08a']],roof:'dfc08a',front:[[0,'2560a8'],[.46,'f2efe6'],[.50,'dfc08a']],wing:'2560a8'},
 Enoden:{name:'江ノ電バスの塗装',rows:[[0,'e06a34'],[1.02,'efe2b6'],[2.70,'e06a34']],roof:'efe2b6',front:[[0,'e06a34'],[.94,'efe2b6'],[2.72,'e06a34']]},
 Sotetsu:{name:'相鉄バスの塗装',rows:[[0,'efeee8'],[.60,'2b62b0'],[1.12,'efeee8']],roof:'efeee8',front:[[0,'efeee8'],[.44,'2b62b0'],[.52,'efeee8']],block:'e87a2a'}
};
const rowColour=(rows,z)=>{let c=rows[0][1];for(const [f,k] of rows)if(z>=f)c=k;return roadPaint(c)};
const rowCuts=(rows,extra)=>{const Z=[...extra];for(const [z] of rows)if(z>extra[0]&&z<extra.at(-1))Z.push(z-.002,z+.0005);return [...new Set(Z)].sort((a,b)=>a-b)};
function roadWheel(m,x,a,y,r,w){
 m.part='wheel';
 const n=m.L(22,12,8),A=v=>[x,a*(y+v),r];
 m.rod('rubber',A(-w),A(0),r,n);
 m.rod('steel',A(-.01),A(.012),r*.62,n);
 if(m.mid){
  m.rod('gunmetal',A(.004),A(.018),r*.40,n);
  m.rod('satin',A(.01),A(.05),r*.17,m.L(12,8,6));
  if(m.near)for(let k=0;k<8;k++){const t=k*tau/8;m.rod('polish',[x+r*.28*cos(t),a*(y+.01),r+r*.28*sin(t)],[x+r*.28*cos(t),a*(y+.035),r+r*.28*sin(t)],r*.035,5)}
 }
}
function bus(m,id){
 const v=busLivery[id],W=1.245,L=5.42,B=.30,E=2.82,T=3.0;
 const tuck=z=>.055*map(z,1.35,E)**2+.02*map(.7-z,0,.4);
 const S=a=>(x,z,d=0)=>[x,a*(W-tuck(z)+d),z];
 const end=e=>(u,z,d=0)=>{const q=abs(u)/W,h=map(z,1.15,E);
  return [e*(L-(e>0?.17:.05)*h**1.6-.07*q*q-cornerOffset(W,.15,u)+d),e*u*(W-tuck(z))/W,z]};
 // Wheel arches are cut from the lower side by leaving bays between them.
 const arches=[[2.68,.53],[-2.62,.53]],bays=[[-L+.17,-2.62-.53],[-2.62+.53,2.68-.53],[2.68+.53,L-.21]];
 const Z=rowCuts(v.rows,[B,.95,1.35,1.8,2.3,E]);
 for(const a of both){
  const F=S(a),rev=a>0;
  m.part='body';
  const low=Z.filter(z=>z<=.95),high=Z.filter(z=>z>=.95);
  for(const [l,r] of bays)m.surface('white',(x,z)=>F(x,z),[l,r],low,rev,true,(p,k)=>rowColour(v.rows,low[k]));
  m.surface('white',(x,z)=>F(x,z),[-L+.17,L-.21],high,rev,true,(p,k)=>rowColour(v.rows,high[k]));
  for(const [x,h] of arches){
   // Round arch: the sheet ends on the circle, row by row of its paint.
   const arc=t=>Math.min(.945,.48+sqrt(Math.max(0,h*h-(t-x)**2)));
   const T=samples(0,pi,m.L(18,10,6)).map(k=>x-h*cos(k)),cuts=[B,...v.rows.map(q=>q[0]).filter(z=>z>B&&z<.95),.95];
   for(let k=1;k<cuts.length;k++){
    const c=rowColour(v.rows,(cuts[k-1]+cuts[k])/2);
    m.surface('white',(t,q)=>{const lo=Math.max(cuts[k-1],Math.min(cuts[k],arc(t)<.485?B:arc(t)));return F(t,mix(lo,cuts[k],q))},T,[0,1],rev,true,c);
   }
   m.path('rubber',T.map(t=>F(t,arc(t),.004)),.018,4);
   m.box('well',x,a*(W-.45),.74,1.14,.8,.6);
   roadWheel(m,x,a,W-.05,.48,.27);
  }
  if(v.block){m.part='livery';m.patch('white',F,3.24,L-.24,.60,1.12,.006,0,1,1,rev,roadPaint(v.block));m.patch('white',F,1.9,2.14,.60,1.12,.006,0,1,1,rev,roadPaint('efeee8'))}
  // Dark glazing band with separate lights.
  m.part='windows';
  m.patch('obsidian',F,-L+.42,L-.30,1.30,2.46,.008,.07,1,3,rev);
  const lights=a>0?[[-4.85,-3.62],[-3.5,-2.3],[-2.18,-.98],[1.12,2.32],[2.44,3.62]]:[[-4.85,-3.62],[-3.5,-2.3],[-2.18,-.98],[-.86,.34],[.46,1.66],[1.78,2.98],[3.1,4.1],[4.22,4.98]];
  for(const [l,r] of lights){
   m.patch('window',F,l,r,1.37,2.39,.015,.05,2,2,rev);
   if(m.mid)m.patch('satin',F,l,r,2.05,2.075,.02,0,1,1,rev);
  }
  if(a>0){
   // Front door, folding; centre door, sliding.
   m.part='doors';
   for(const [l,r] of [[3.92,4.92],[-.78,.92]]){
    m.patch('obsidian',F,l,r,.36,2.46,.012,.05,1,4,rev);
    const n=l>0?2:2;
    for(let k=0;k<n;k++){const p=mix(l,r,k/n)+.05,q=mix(l,r,(k+1)/n)-.05;m.patch('window',F,p,q,.52,2.36,.02,.05,1,3,rev)}
    if(m.mid)for(const x of [l,r,(l+r)/2])m.patch('satin',F,x-.012,x+.012,.38,2.44,.022,0,1,2,rev);
   }
   m.patch('screen',F,1.1,2.0,2.18,2.36,.024,.02,1,1,rev);
   if(m.mid)m.patch('amber',F,1.2,1.85,2.23,2.31,.028,0,1,1,rev);
  }
  if(m.near)for(const [p,q] of [[-L+.6,-4.0],[-3.98,-3.3]])m.patch('gunmetal',F,p,q,.42,.80,.008,.02,1,1,rev);
  m.part='lamps';
  m.patch('amber',F,1.98,2.12,.98,1.06,.02,.02,1,1,rev);
 }
 for(const e of both){
  const F=end(e),fr=e>0?v.front:v.rows,ZZ=rowCuts(fr,[B,.95,1.35,1.8,2.3,E]);
  const U=samples(-pi/2,pi/2,m.L(24,14,8)).map(t=>W*sin(t));
  m.part=e>0?'front':'back';
  m.surface('white',(u,z)=>F(u,z),U,ZZ,false,true,(p,k)=>rowColour(fr,ZZ[k]));
  for(const a of both)m.surface('white',(k,z)=>{const p=F(a*W,z);return [mix(e*(L-.24),p[0],k),p[1],z]},[0,1],ZZ,a>0,true,(p,k)=>rowColour(fr,ZZ[k]));
  m.surface('white',(u,k)=>{const p=F(u,E);const t=k*pi/2;return [p[0]-e*.18*(1-cos(t)),p[1]*(1-.05*k),E+(T-E)*sin(t)*(1-.55*abs(u/W)**4)]},U,samples(0,1,m.L(6,4,2)),false,true,roadPaint(v.roof));
  if(e>0){
   m.patch('obsidian',F,-1.17,1.17,1.10,2.76,.012,[.06,.16],18,6);
   m.patch('windscreen',F,-1.10,1.10,1.17,2.34,.022,[.05,.05],18,5);
   m.patch('screen',F,-.98,.98,2.42,2.70,.024,.04,14,2);
   if(m.mid){m.patch('amber',F,-.86,-.55,2.48,2.64,.03,.01,3,1);m.patch('amber',F,-.42,.80,2.50,2.62,.03,.01,8,1);
    wiper(m,F,[-.42,1.12],[-.30,1.35],[.08,2.0],.05,false);wiper(m,F,[.52,1.12],[.62,1.35],[.92,1.95],.05,false)}
   if(v.wing){
    // Broad open wings under the windscreen.
    m.part='front-livery';
    for(const a of both)m.ribbon('white',F,samples(a>0?.06:-1.12,a>0?1.12:-.06,m.L(12,8,4)),u=>[u,.70+.24*abs(u)**1.4],u=>[u,.80+.27*abs(u)**.8],.012,false,roadPaint(v.wing));
    m.patch('white',F,-.085,.085,.62,.80,.012,.08,3,3,false,roadPaint(v.wing));
   }
   m.part='lamps';
   for(const a of both){
    m.patch('gunmetal',F,a*.90-.20,a*.90+.20,.56,.80,.014,.05,6,2);
    lens(m,F,a*.97,.68,.078,.02,'beam');lens(m,F,a*.80,.68,.066,.02,'beam');
    m.patch('amber',F,a*1.10-.035,a*1.10+.035,.60,.78,.03,.02,2,2);
    m.part='mirror';
    const p=F(a*1.16,2.45,.02),q=[p[0]+.26,p[1]+a*.14,2.32];
    m.path('gunmetal',[p,[p[0]+.2,p[1]+a*.08,2.5],q],.018,6);
    m.panel('gunmetal',0,q[0],q[1],2.08,.20,.42,.05,.09);m.part='lamps';
   }
   m.part='bumper';m.patch('gunmetal',F,-1.2,1.2,.30,.40,.02,.02,14,1);
   m.patch('white',F,-.17,.17,.40,.52,.026,.01,3,1,false,roadPaint('e9ece6'));
  }else{
   m.patch('obsidian',F,-.98,.98,1.42,2.34,.012,.09,12,4);m.patch('window',F,-.92,.92,1.48,2.28,.02,.07,12,4);
   m.patch('screen',F,-.62,.62,2.42,2.62,.014,.03,8,1);if(m.mid)m.patch('amber',F,-.48,.48,2.47,2.57,.02,.01,6,1);
   if(m.mid)for(let k=0;k<5;k++)m.patch('gunmetal',F,-.70,.70,.62+k*.09,.67+k*.09,.012,.01,6,1);
   for(const a of both){m.part='lamps';m.patch('tail',F,a*1.08-.06,a*1.08+.06,.74,.96,.02,.03,2,2);m.patch('amber',F,a*1.08-.06,a*1.08+.06,.98,1.12,.02,.03,2,2)}
   m.part='bumper';m.patch('gunmetal',F,-1.2,1.2,.32,.46,.02,.02,14,1);
  }
 }
 m.part='roof';
 m.surface('white',(x,q)=>{const z=E+(T-E)*(1-.55*abs(q)**4)*(1-abs(q)**14);return [x,q*(W-tuck(E)),z]},[-L+.24,L-.42],samples(-1,1,m.L(18,10,6)),false,true,roadPaint(v.roof));
 m.panel('porcelain',2,-1.1,0,T+.10,2.5,1.7,.25,.22,.05);
 m.panel('porcelain',2,2.3,0,T+.05,.8,.8,.1,.12,.03);
 m.box('under',0,0,.38,2*L-.7,2*W-.5,.2);
}
// Everyday cars. Each profile is the side view: lower body, then the cabin.
const carShapes={
 Kei:{l:3.39,w:1.475,colour:'e6dccb',wheel:.27,axles:[1.26,-1.20],body:[[-1.69,.75],[-1.64,.92],[1.05,.98],[1.52,.90],[1.69,.70]],cabin:[[-1.66,.92],[-1.56,1.74],[.42,1.76],[1.12,.98]]},
 Compact:{l:3.95,w:1.69,colour:'aab2b8',wheel:.29,axles:[1.28,-1.27],body:[[-1.97,.72],[-1.90,.96],[.92,.97],[1.62,.85],[1.97,.62]],cabin:[[-1.88,.96],[-1.42,1.50],[-.05,1.52],[.98,.97]]},
 Sedan:{l:4.6,w:1.76,colour:'f0f1ee',wheel:.31,axles:[1.36,-1.34],body:[[-2.3,.72],[-2.25,.98],[-1.55,1.01],[.95,.96],[1.85,.86],[2.3,.60]],cabin:[[-1.72,1.0],[-1.02,1.44],[-.02,1.46],[1.02,.96]]},
 Taxi:{l:4.4,w:1.695,colour:'1d2433',wheel:.31,axles:[1.36,-1.39],taxi:true,body:[[-2.2,.78],[-2.15,1.02],[1.05,1.0],[1.82,.92],[2.2,.66]],cabin:[[-2.10,1.02],[-1.72,1.73],[-.05,1.75],[1.02,1.0]]},
 Van:{l:4.7,w:1.73,colour:'2a2c30',wheel:.32,axles:[1.45,-1.40],body:[[-2.35,.78],[-2.32,1.08],[1.35,1.06],[2.02,.95],[2.35,.68]],cabin:[[-2.28,1.08],[-2.10,1.80],[.62,1.82],[1.55,1.05]]}
};
function motorcar(m,id){
 const v=carShapes[id],W=v.w/2,tint=roadPaint(v.colour),B=.24;
 const top=(pts,x)=>{for(let i=1;i<pts.length;i++)if(x<=pts[i][0])return mix(pts[i-1][1],pts[i][1],map(x,pts[i-1][0],pts[i][0]));return pts.at(-1)[1]};
 const x0=v.body[0][0],x1=v.body.at(-1)[0];
 const xs=[...new Set([...samples(x0,x1,m.L(34,18,10)),...v.body.map(p=>p[0])])].sort((a,b)=>a-b);
 const plan=x=>{const t=Math.max(map(x,x1-.75,x1),map(-x,-x0-.6,-x0));return W*(1-.13*t**3)};
 const side=a=>(x,z,d=0)=>[x,a*(plan(x)-.035*map(z,.62,1.1)-.05*map(.5-z,0,.3)+d),z];
 m.part='body';
 for(const a of both){
  const F=side(a),K=[0,.25,.55,.85,1];
  for(let i=1;i<xs.length;i++){
   const rows=x=>{let b=B;for(const c of v.axles){const h=v.wheel*1.17;if(abs(x-c)<h)b=Math.max(b,v.wheel+sqrt(h*h-(x-c)**2)*.98)}return b};
   m.surface('white',(k,t)=>{const x=mix(xs[i-1],xs[i],k),b=rows(x),z=top(v.body,x)-.03;return F(x,mix(Math.min(b,z-.02),z,t))},[0,1],K,a>0,true,tint);
  }
  for(const x of v.axles){m.box('well',x,a*(W-.36),v.wheel*1.35+.02,v.wheel*2.5,.50,v.wheel*1.5);roadWheel(m,x,a,W-.035,v.wheel,.19);m.part='body'}
  m.patch('gunmetal',F,-v.wheel*3.0,v.wheel*3.0,B,.31,.01,0,1,1,a>0);
  if(m.mid)for(const x of [-.86,.12,.98])if(x>x0+.6)m.patch('seam',F,x-.006,x+.006,.36,top(v.body,x)-.05,.004,0,1,2,a>0);
  if(m.near)for(const x of [-.55,.42])m.patch('polish',F,x-.08,x+.08,.80,.825,.02,.01,2,1,a>0);
 }
 // Bonnet, deck and the two ends.
 m.surface('white',(x,q)=>{const z=top(v.body,x);return [x,q*(plan(x)-.035*map(z,.62,1.1)),z-.03+.055*(1-abs(q)**3)]},xs,samples(-1,1,m.L(12,8,4)),false,true,tint);
 for(const e of both){
  const xe=e>0?x1:x0,h=top(v.body,xe)-.03;
  const w=plan(xe),wide=z=>(w-.035*map(z,.62,1.1)-.05*map(.5-z,0,.3))/w;
  const F=(u,z,d=0)=>[xe+e*((.10+.05*sin(pi*map(z,B,h)))*(1-abs(u/w)**2.6)+d),e*u*wide(z),z];
  m.surface('white',(u,z)=>F(u,z),samples(-w,w,m.L(14,8,5)),samples(B,h,m.L(6,4,2)),false,true,tint);
  // Rolled lip between the bonnet or boot and the end panel.
  m.surface('white',(u,k)=>{const p=F(u,h),q=[xe,e*u*wide(h),h+.055*(1-abs(u/w)**3)];return p.map((c,i)=>mix(c,q[i],i===2?sin(k*pi/2):1-cos(k*pi/2)))},samples(-w,w,m.L(14,8,5)),samples(0,1,m.L(5,3,1)),false,true,tint);
  m.part='lamps';
  for(const a of both){
   if(e>0){m.patch('steel',F,a*(w-.20)-.17,a*(w-.20)+.17,h-.17,h-.03,.012,.05,6,2);m.patch('beam',F,a*(w-.18)-.09,a*(w-.18)+.09,h-.145,h-.055,.022,.035,3,2)}
   else m.patch('tail',F,a*(w-.12)-.10,a*(w-.12)+.10,h-.24,h-.05,.02,.04,3,2);
  }
  m.part='trim';
  m.patch('gunmetal',F,-w*.72,w*.72,B+.05,B+.17,.012,.03,8,2);
  if(e>0)m.patch('obsidian',F,-w*.5,w*.5,h-.15,h-.06,.016,.02,6,1);
  m.patch('white',F,-.165,.165,B+.17,B+.33,.024,.01,2,1,false,roadPaint('e9ece6'));
  m.part='body';
 }
 // Cabin: dark glass all round with painted pillars and roof.
 const c=v.cabin,[rb,rt,ft,fb]=c;
 const half=z=>W-.06-.17*map(z,1.0,rt[1]);
 const xb=z=>mix(rb[0],rt[0],map(z,rb[1],rt[1])),xf=z=>mix(fb[0],ft[0],map(z,fb[1],ft[1]));
 const low=Math.min(rb[1],fb[1])-.04,hi=rt[1]-.05;
 m.part='cabin';
 for(const a of both){
  const F=(x,z,d=0)=>[x,a*(half(z)+d),z],zz=samples(low,hi,m.L(6,4,2));
  m.surface('obsidian',(k,z)=>F(mix(xb(z),xf(z),k),z),[0,.5,1],zz,a>0);
  const mids=[.03,mix(.03,.97,.44),.97];
  for(let i=1;i<3;i++)m.surface('window',(k,t)=>{const z=mix(low+.06,hi-.03,t);return F(mix(xb(z),xf(z),mix(mids[i-1]+.02,mids[i]-.02,k)),z,.006)},[0,1],[0,.5,1],a>0);
  m.part='mirror';m.panel('white',0,fb[0]-.32,a*(W+.06),1.0,.18,.13,.04,.10);m.part='cabin';
 }
 const cap=(e,mat,l,h,d)=>m.surface(mat,(u,z)=>[(e>0?xf(z):xb(z))+e*(.05*(1-u*u)+d),e*u*half(z)*(d?.93:1),z],samples(-1,1,m.L(10,6,4)),samples(l,h,m.L(5,3,2)));
 for(const e of both){cap(e,'obsidian',low,hi,0);cap(e,'windscreen',low+.07,hi-.03,.008)}
 m.surface('white',(x,q)=>[x,q*half(hi),hi+(rt[1]-hi+.03)*(1-q**4)*sin(pi*Math.min(1,.12+.76*map(x,xb(hi)-.06,xf(hi)+.06)))**.5],samples(xb(hi)-.02,xf(hi)+.02,m.L(10,6,4)),samples(-1,1,m.L(12,8,4)),false,true,tint);
 if(v.taxi){m.part='roof-lamp';m.panel('beam',2,-.2,0,rt[1]+.08,.18,.42,.06,.11);m.part='livery'}
 m.box('under',0,0,.27,x1-x0-.4,2*W-.4,.12);
}
function boxTruck(m){
 const W=.94,tint=roadPaint('f1f2ee');
 m.part='cargo';
 m.panel('aluminium',2,-.72,0,1.72,3.16,1.86,.04,1.86,.02);
 if(m.mid)for(const a of both)for(let k=0;k<9;k++)m.box('satin',-2.2+k*.37,a*.935,1.72,.02,.012,1.8);
 m.part='cab';
 const F=(u,z,d=0)=>{const q=abs(u)/W,h=map(z,1.05,2.02);return [2.36-.30*h**1.4-.05*q*q-cornerOffset(W,.12,u)+d,u*(1-.05*h),z]};
 const U=samples(-pi/2,pi/2,m.L(18,10,6)).map(t=>W*sin(t)),Z=[.42,.8,1.08,1.5,1.95,2.02];
 m.surface('white',(u,z)=>F(u,z),U,Z,false,true,tint);
 for(const a of both){
  const G=(x,z,d=0)=>[x,a*(W*(1-.05*map(z,1.05,2.02))+d),z];
  m.surface('white',(k,z)=>[mix(.92,F(a*W,z)[0],k),G(0,z)[1],z],[0,1],Z,a>0,true,tint);
  m.patch('obsidian',G,1.12,z=>F(W,z)[0]-.13,1.12,1.88,.008,.04,2,3,a>0);
  m.patch('seam',G,1.05,1.06,.55,1.95,.006,0,1,1,a>0);
  m.part='mirror';m.panel('gunmetal',0,2.12,a*(W+.16),1.45,.15,.30,.03,.06);m.part='cab';
  for(const x of [1.62,-1.32]){m.box('well',x,a*(W-.32),.60,.8,.3,.32);roadWheel(m,x,a,W-.05,.34,.2)}
  m.part='lamps';m.patch('beam',F,a*.68-.13,a*.68+.13,.66,.80,.02,.04,4,2);m.patch('amber',F,a*.86-.03,a*.86+.03,.66,.80,.02,.02,2,1);
  m.box('tail',-2.33,a*.76,.62,.03,.28,.10);m.part='cab';
 }
 m.surface('white',(u,k)=>{const p=F(u,2.02);return [mix(p[0],.92,k),p[1],2.02+.05*(1-(u/W)**2)]},U,[0,.5,1],false,true,tint);
 m.patch('obsidian',F,-.86,.86,1.12,1.92,.008,.06,12,4);m.patch('windscreen',F,-.82,.82,1.16,1.88,.016,.05,12,4);
 m.patch('gunmetal',F,-.88,.88,.42,.56,.02,.03,8,1);
 m.box('under',-.2,0,.55,4.2,.9,.2);m.box('gunmetal',-.7,0,.74,3.2,1.7,.08);
}
const roadVehicles={BusKanachu:m=>bus(m,'Kanachu'),BusYokohama:m=>bus(m,'Yokohama'),BusEnoden:m=>bus(m,'Enoden'),BusSotetsu:m=>bus(m,'Sotetsu'),
 Truck:boxTruck,...Object.fromEntries(Object.keys(carShapes).map(k=>[k,m=>motorcar(m,k)]))};
