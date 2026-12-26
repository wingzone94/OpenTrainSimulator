// Side sheeting ends at every actual opening. Each door leaf has its own
// pivot so both the windows and the interior finish move with it.
function localBands(m,s,F,l,r,d,reverse,door=false){
 m.part='livery';
 const uncovered=door && ['G313','G211','G315','N233','Y233','Y205','U223','A131'].includes(kinOf(s));
 if(uncovered||r<=l)return;
 for(const [b,t,tint] of s.scheme){
  sidePatch(m,s,'white',F,l,r,b,t,d,reverse,toTint(tint));
 }
 if(kinOf(s)==='U223' && s.scheme.length && s.scheme[0][0]<2){
  // Vertical blue-white fade of the original Kansai Airport cars. Sample
  // in linear colour so that even the last LOD retains the pale lower edge.
  m.part='airport-gradient';
  const tint=['f4f6f5','a1bbd4','6892bc','2b5991','233e68'].map(paintB3);
  m.surface('white',(x,z)=>F(x,z,d+.003),[l,r],[1.44,1.509,1.58,1.662,1.719],
    reverse,true,(_,j)=>tint[j]);
 }
}
function localBay(m,s,F,a,l,r,b,t,lights,crew=false,leaf=false,quarter=false){
 const reverse=a>0,depth=crew?.017:.003,returned=s.localStock && (m.mid||crew||leaf);
 const b11=kinOf(s)==='U113'&&!crew&&!leaf;
 const slider=!crew&&!leaf&&(((kinOf(s)==='Y205'||s.splitSash)&&r-l>.62) || (b11&&r-l>1.025));
 const mat=crew?'cabclear':'clear',gasket=s.legacy?'gunmetal':'seal';
 m.part=quarter?'corner-window':crew?'crew-window':'saloon-window';
 const edge=(x0,x1,z0,z1,k,d)=>m.patch(k,F,x0,x1,z0,z1,d,0,1,1,reverse);
 // The driving side light sits flush. The deeper drop glass in the
 // sliding leaves and the other passenger windows keeps its own datum.
 m.patch(mat,F,l,r,b,t,quarter&&s.jnr?0:-.026,0,1,1,reverse,s.glassTint?glassColor(s.glassTint,mat):null);
 for(const v of [l,r]){
  if(!returned)edge(v-.023,v+.023,b-.014,t+.014,gasket,depth);
  if(m.mid){
   m.surface('edge',(d,z)=>F(v,z,d),[-.092,depth],[b,t],(v===l)!==reverse);
   if(m.near&&!returned)edge(v-.01,v+.01,b,t,'satin',depth+.008);
  }
 }
 for(const z of [b,t]){
  if(!returned)edge(l-.02,r+.02,z-.023,z+.023,gasket,depth);
  if(m.mid){
   m.surface('liner',(x,d)=>F(x,z,d),[l,r],[-.094,depth],(z===t)!==reverse);
   if(m.near&&!returned)edge(l,r,z-.006,z+.006,'tin',depth+.009);
  }
 }
 // The outside seals are one-sided. Line the same aperture from the saloon.
 // No strip spans a door pocket or a separate moving leaf.
 if(m.mid){
  const inside=leaf?-.051:-.102;
  const strip=(x0,x1,z0,z1,k,d=0)=>m.patch(k,F,x0,x1,z0,z1,inside-d,0,1,1,!reverse);
  m.part=leaf?'door-reveal':'inner-window';
  for(const x of [l,r]){
   strip(x-.025,x+.025,b-.018,t+.021,gasket);
   if(m.near)strip(x-.012,x+.012,b-.004,t+.005,s.legacy?'polish':'edge',.003);
  }
  strip(l-.025,r+.025,b-.024,b+.018,gasket);
  strip(l-.025,r+.025,t-.021,t+.028,gasket);
  if(!leaf){
   m.part='inside-sill';
   strip(l-.016,r+.016,b-.083,b-.024,s.legacy?'ivory':'liner');
   strip(l-.016,r+.016,b-.093,b-.083,'satin');
   if(m.near){
    strip(l-.016,r+.016,t+.028,t+.069,'edge');
    strip(l-.016,r+.016,t+.032,t+.048,'satin',.009);
    m.surface('tin',(x,d)=>F(x,b-.013,d),[l-.012,r+.012],[-.133,-.092],reverse);
    strip(l-.012,r+.012,b-.038,b-.012,'satin',.031);
    strip(l-.012,r+.012,b-.048,b-.037,'edge',.027);
    if(!crew && r-l>.86){
     const x=(l+r)/2;
     strip(x-.085,x+.085,t-.031,t+.009,'steel',.013);
     strip(x-.065,x+.065,t-.023,t-.011,'rubber',.015);
    }
   }
  }
  if(slider){
   const z=mix(b,t,s.splitSash?.52:b11?.497:.61);
   strip(l,r,z-.025,z+.021,'satin');
   strip(l,r,z-.026,z-.016,'gunmetal',.002);
  }
  m.part=quarter?'corner-window':crew?'crew-window':'saloon-window';
 }
 // Raised rubber just inside the opening covers the square corners of
 // the underlying clear polygon. Preserve the separate moving leaf pivot.
 if(returned){
  const radius=quarter?(s.legacy?.047:.104):crew?.044:leaf?.076:s.windowCorner??(r-l<.59?(s.jnr?.083:.071):s.legacy?.026:.071);
  // Sloped corner infill in the surrounding body colour. A separate
  // rectangular frame would leave a square shadow on the round gasket.
  const band=kinOf(s)==='G315'&&!crew&&!leaf,white=kinOf(s)==='G313'&&crew;
  const skin=band?'white':white?'porcelain':kinOf(s)==='U227'?'satin':s.body;
  const tint=band?paintB3('f4683a'):s.tone;
  paneReturn(m,F,l,r,b,t,radius,m.near?[
   ['',-.018,depth+.004,.001],[skin,-.014,depth+.005,radius+.014,tint],
   [s.jnr&&!crew&&r-l>.61?'polish':gasket,-.006,depth+.011],
   [gasket,.009,depth+.013],['rubber',.015,depth+.007],['seal',.015,-.031]
  ]:[['',-.012,depth+.008,.001],[gasket,.01,depth+.014],['seal',.01,-.03]],reverse,true);
 }
 if(slider&&m.mid){
  const h=mix(b,t,s.splitSash?.52:b11?.497:.61);
  edge(l+.01,r-.01,h-.014,h+.014,'polish',depth+.008);
  edge(l+.01,r-.01,h-.032,h-.014,'edge',depth+.007);
 }
 // Light rounded metal frames on the B cars, dark rubber on pocket lights.
 if(b11&&r-l>.51&&m.mid){
  m.part='40N-frame';
  paneReturn(m,F,l,r,b,t,.048,[
   ['',-.026,.009],['satin',-.021,.019],['tin',.004,.024],
   ['gunmetal',.012,.018],['rubber',.018,.009]],reverse,true);
  if(slider){
   const h=mix(b,t,.497);
   edge(l+.013,r-.013,h-.025,h+.021,'satin',.025);
   edge(l+.014,r-.014,h+.012,h+.021,'tin',.03);
  }
 }
 if(!crew && m.mid && kinOf(s)==='U227'){
  edge(l,r,t-.095,t-.015,'shade',depth-.009);
 }
 for(let j=1;j<lights;++j){
  const k=lights===3?(j===1?.243:.757):j/lights;
  const u=mix(l,r,k),v=s.legacy?.029:lights===4&&j===2?.054:.025;
  edge(u-v,u+v,b,t,s.legacy?'satin':'seal',depth+.009);
  if(m.mid){
   edge(u-v*.54,u+v*.54,b,t,s.legacy?'polish':'edge',depth+.013);
   m.patch(s.legacy?'tin':'edge',F,u-v,u+v,b,t,-.103,0,1,1,!reverse);
   if(m.near)m.patch(s.legacy?'polish':'satin',F,u-v*.53,u+v*.53,b,t,-.109,0,1,1,!reverse);
  }
 }
 if(m.near&&!crew&&!s.noWindowStickers&&r-l>1.8){
  edge(l+.125,l+.304,t-.158,t-.057,'frost',depth+.008);
  edge(l+.128,l+.301,t-.096,t-.063,'sblue',depth+.011);
 }
}
// In the photos of the D-22 set facing Uno, KuHa 115-348 has one
// large opaque lavatory light and a narrow two-part sash, with the pocket
// nearest the doorway plated over. JS +Y is mirrored at UE import.
function d22TrailingBay(m,s,F,a,l,r,steel){
 const reverse=a>0;
 const frost0=l+.388,frost1=l+1.053,sash0=r-.899,sash1=r-.364;
 const b=2.153,t=2.821;
 steel(l,frost0,1.117,3.087);
 steel(frost0,frost1,1.117,b);
 steel(frost0,frost1,t,3.087);
 steel(frost1,sash0,1.117,3.087);
 steel(sash0,sash1,1.117,1.917);
 steel(sash0,sash1,2.895,3.087);
 steel(sash1,r,1.117,3.087);
 localBay(m,s,F,a,sash0,sash1,1.917,2.895,1);
 m.part='lavatory-window';
 paneReturn(m,F,frost0,frost1,b,t,.093,[
   ['',-.019,.003,.005],['seal',-.012,.014],['rubber',.013,.024],
   ['rubber2',.021,.013],['edge',.021,-.043]],reverse,true);
 m.patch('frost',F,frost0,frost1,b,t,-.031,.004,2,4,reverse,([,,z])=>{
  const k=.728+.225*map(z,b,t);return [k*.89,k*.949,k];
 });
 if(!m.mid)return;
 m.patch('liner',F,frost0-.036,frost1+.036,b-.033,t+.031,-.092,.066,3,3,!reverse);
 m.patch('satin',F,frost0+.014,frost1-.014,2.587,2.609,-.017,0,1,1,reverse);
 m.part='lavatory-fittings';
 m.patch('satin',F,sash0+.006,sash1-.006,2.389,2.425,.016,0,1,1,reverse);
 for(const [x,y,u,v] of [[frost0-.026,frost1+.018,3.119,3.329],[l+.979,l+1.438,1.267,1.639]]){
  m.patch('ochre',F,x,y,u,v,.009,.029,3,3,reverse);
  m.patch('white',F,x+.01,y-.01,u+.01,v-.01,.014,.024,3,3,reverse,s.tone);
 }
}
// B-11 after the 40N work. Both cars retain a narrow glass pocket at
// the end door. Only KuHa 111-2071 has a small horizontal opaque light,
// a destination blind immediately above it and a narrow fixed sash.
function b11EndBay(m,s,F,a,l,r,steel,blind){
 const rev=a>0,wc=s.jnrWC&&a<0,b=1.926,t=2.897;
 const x0=r-.525,x1=r-.179;
 const fixed0=wc?l+1.291:l+.322,fixed1=x0-.148;
 steel(l,r,1.117,b);
 steel(l,r,t,3.087);
 steel(fixed1,x0,b,t);
 steel(x1,r,b,t);
 localBay(m,s,F,a,x0,x1,b,t,1);
 localBay(m,s,F,a,fixed0,fixed1,b,t,1);
 if(wc){
  const L=l+.231,R=l+.914,B=2.516,T=2.831;
  steel(l,L,b,t);steel(L,R,b,B);steel(L,R,T,t);
  steel(R,fixed0,b,t);
  m.part='lavatory-window';
  paneReturn(m,F,L,R,B,T,.078,[
   ['',-.019,.004,.002],['satin',-.012,.018],['seal',.009,.026],
   ['edge',.015,.012],['liner',.015,-.045]],rev,true);
  m.patch('frost',F,L,R,B,T,-.028,.003,2,2,rev);
  if(m.mid)m.patch('ivory',F,L-.024,R+.024,B-.02,T+.02,-.096,.029,2,2,!rev);
 }else steel(l,fixed0,b,t);
 if(!blind)return;
 m.part='end-blind';
 const cx=wc?l+.569:(fixed0+fixed1)*.5;
 m.patch('seal',F,cx-.414,cx+.414,3.013,3.315,.017,.037,3,2,rev);
 m.patch(wc?'frost':'screen',F,cx-.39,cx+.39,3.04,3.29,.021,.028,3,2,rev);
 if(!wc&&m.near){
  // Read left to right from outside on either flank. The fixed blind is
  // also used on the reciprocal working and in the joining exercise.
  const sign=(u,z,d)=>F(cx-a*u,z,d);
  lettering(m,sign,'普通',0,3.192,.318,.134,.026,'frost');
  lettering(m,sign,'LOCAL',0,3.09,.271,.043,.026,'frost');
 }
}

const clampTo=(v,l,r)=>Math.max(l,Math.min(r,v));
// Green skyline of the Myoko range along the foot of the ET127 body.
function myoko(x){return 1.20+.055*sin(x*1.9+.4)+.045*sin(x*4.3)+.03*sin(x*9.1+1.3)}
// Details that belong to one class only, laid over the finished side.
function classSide(m,s,a,F,x0,x1,lead,rev){
 const doors=lead?s.doors:s.midDoors;
 const at=(mat,l,r,b,t,d,tint=null,q=0)=>sidePatch(m,s,mat,F,l,r,b,t,d,rev,toTint(tint),q);
 if(s.id==='P15'){
  const sky=paintB3('4aa6d8'),navy=paintB3('22306f'),W=s.wideDoor,b=1.700,t=1.862;
  const stop=lead?s.crew-.36:x1;
  m.part='livery';
  // Navy across the doors, sky between them, a comb where the two meet.
  let l=x0;
  for(const d of [...doors,99]){
   const r=Math.min(d-W-.02,stop);
   if(r-l>.05){
    const c0=l>x0?.30:0,c1=d<99?.30:0;
    at('white',l+c0,r-c1,b,t,.010,sky);
    if(m.mid)for(let k=0;k<5;k++){const u=k*.060,w=.050-.008*k;
     if(c0){at('white',l+u,l+.30,b,t,.0095,sky);at('white',l+u,l+u+w,b,t,.012,navy)}
     if(c1){at('white',r-.30,r-u,b,t,.0095,sky);at('white',r-u-w,r-u,b,t,.012,navy)}}
   }
   l=d+W+.02;
  }
  // The arch of the front runs back along the whole edge of the roof.
  m.part='livery';
  at('white',x0,lead?x1:x1,3.215,3.262,.010,navy);
  at('white',x0,x1,3.262,s.roof-crown(1),.010,sky);
  const E=eaveRadius(s),Q=samples(1,.865,m.L(8,5,3));
  m.surface('white',(x,q)=>[x,a*(E*q+.012),s.roof-crown(q)+.012],[x0,x1],Q,rev,true,sky);
  if(lead&&m.mid){
   const u=7.770;
   at('white',u-.150,u,2.60,2.80,.012,paintB3('3c9fd4'));at('white',u,u+.150,2.60,2.80,.012,navy);
   for(const [p,q] of [[-.050,-.018],[.018,.050]])at('porcelain',u-.075+p,u-.075+q,2.655,2.745,.014);
   at('porcelain',u+.025,u+.125,2.685,2.715,.014);
  }
 }
 if((s.id==='E257T'||s.id==='P257')&&m.mid){
  const dir=a>0?-1:1,at0=x=>(u,z,d)=>F(x+dir*u*(a>0?1:1),z,d);
  const plate=lead?5.71:-7.0,T=paintB3('3b3e44');
  const say=(txt,x,z,w,h,mat)=>lettering(m,at0(x),txt,0,z,w,h,.018,mat);
  m.part='livery';
  if(s.id==='E257T'){
   // Dark plate with six bars that thin out downwards.
   const bars=(c,w,b,k)=>{at('white',c-w,c+w,b,b+1.10*k,.0125,paintB3('24272d'));
    let z=b+1.10*k-.075*k;for(const h of [.128,.115,.100,.086,.072,.058]){at('porcelain',c-w+.09*k,c+w-.09*k,z-h*k,z,.0145);z-=(h+.034)*k}
    if(m.near){say('SERIES E257',c,b+.135*k,2*w-.2*k,.085*k,'snow');say('EAST JAPAN RAILWAY COMPANY',c,b+.062*k,2*w-.2*k,.030*k,'snow')}};
   if(lead){bars(5.71,.40,1.845,1);bars(-7.62,.16,1.92,.8)}else bars(-7.60,.17,1.92,.8);
  }else{
   for(const c of lead?[5.86,-7.60]:[-7.60]){const w=c>0?.38:.17;
    at('white',c-w,c+w,1.98,2.86,.0125,paintB3('eda51c'));
    at('porcelain',c-w*.10,c+w*.12,2.40,2.72,.0145);at('porcelain',c+w*.12-(a>0?0:0),c+w*.40,2.40,2.54,.0145);
    if(m.near&&c>0){say('BOSO EXPRESS',c,2.19,.56,.070,'snow');say('SERIES E257',c,2.09,.36,.045,'snow')}}
  }
  // Destination panel over the first light, door lamps beside it.
  const x=lead?4.55:-6.6;
  at('gunmetal',x-.39,x+.39,3.095,3.275,.014);at('screen',x-.365,x+.365,3.113,3.257,.018);
  if(m.near){say(s.id==='E257T'?'踊り子':'わかしお',x,3.187,.44,.095,'sorange');
   for(const z of [3.15,3.23]){const p=F(x+.56,z,.0);m.rod('gunmetal',p,F(x+.56,z,.022),.032,8)}}
  if(lead&&m.near)railMark(m,at0(8.36-dir*.10),0,1.70,.50,.020,.0125,'panel');
 }
 if(m.mid&&!s.sideSign&&['C383','C85','H7000','P259','E185'].includes(s.id)){
  // Destination panel over the light nearest the cab.
  const soloBand=lead?s.solo.lead:s.solo.mid;
  if(soloBand){
   m.part='livery';const c=soloBand[0]-.80,z=s.id==='P259'?2.99:Math.min(3.12,s.sash[1]+.27);
   at('gunmetal',c-.40,c+.40,z-.085,z+.085,.018);at('screen',c-.375,c+.375,z-.068,z+.068,.022);
   if(m.near)for(let j=0;j<5;j++)at(j?'matrix':'jade',c-.33+j*.135,c-.23+j*.135,z-.022,z+.022,.025);
  }
 }
 if(m.mid&&(s.sideBeads||(s.id==='C383'&&s.sideBeads!==false))){
  // Fine pale horizontal beads along the body; doors and windows stay clear.
  m.part='livery';
  const sb=s.sideBeads||{};
  const pale=toTint(sb.tint||'c9c5c0');
  const side=lead?'lead':'mid';
  const rects=s.solo&&s.solo[side+'Rects'];
  const soloBand=s.solo&&s.solo[side];
  const f=sb.to??(rects?Math.max(...rects.map(q=>q[1])):soloBand?soloBand[0]:x1);
  const g=sb.from??(rects?Math.min(...rects.map(q=>q[0])):soloBand?soloBand[1]:x0);
  const stop=lead?(s.noseFrom?s.noseFrom-.02:x1):x1;
  const lowZ=sb.low||[1.10,1.22,1.34,1.46],midZ=sb.mid||[2.06,2.20,2.34,2.48,2.62,2.76];
  const th=sb.thickness||.013,dd=sb.depth||.0125;
  const gate=s.gate||.656,dBase=s.doorBase??1.117,dTop=s.doorTop??3.087;
  const cHalf=s.crewHalf||.331,cBase=s.crewBase??1.147,cTop=s.crewTop??3.081;
  const extras=(s.solo&&s.solo.extra&&s.solo.extra[side])||[];
  const beadSpan=(l,r,z)=>{
   const cuts=[];
   if(z+th>dBase-.01&&z<dTop+.01)for(const d of doors)cuts.push([d-gate-.03,d+gate+.03]);
   if(lead&&s.crew&&z+th>cBase-.01&&z<cTop+.01)cuts.push([s.crew-cHalf-.03,s.crew+cHalf+.03]);
   for(const [u,v,lo,hi,sf] of extras)if((!sf||sf===a)&&z+th>lo-.04&&z<hi+.04)cuts.push([u-.04,v+.04]);
   cuts.sort((p,q)=>p[0]-q[0]);
   let q=l;
   for(const [c0,c1] of cuts){
    if(c1<=q)continue;
    if(c0>=r)break;
    const e=Math.min(r,c0);
    if(e-q>.03)at('white',q,e,z,z+th,dd,pale);
    q=Math.max(q,c1);
   }
   if(r-q>.03)at('white',q,r,z,z+th,dd,pale);
  };
  for(const z of lowZ)beadSpan(x0,stop,z);
  for(const z of midZ)for(const [l,r] of [[x0,g-.05],[f+.05,stop]])beadSpan(l,r,z);
 }
 if(m.mid&&s.sideMarks){
  m.part='livery';
  const dir=a>0?-1:1;
  for(const mk of s.sideMarks){
   if(mk.leadOnly&&!lead)continue;
   if(mk.midOnly&&lead)continue;
   if(mk.side&&mk.side!==a)continue;
   const G=(u,z,d)=>F(mk.x+dir*u,z,d);
   if(mk.jr)railMark(m,G,-(mk.size||.5)*.215,mk.z,mk.size||.5,mk.d||.016,mk.r||.012,mk.mat||'frost');
   else if(mk.text)lettering(m,G,mk.text,0,mk.z,mk.w||.3,mk.h||.08,mk.d||.016,mk.mat||'frost');
  }
 }
 if(s.id==='W285'){
  // The sleeping cars hang low between the bogies.
  m.part='low-body';const y=radiusAt(s,.99),deep=z=>y-.02-.10*map(z,.98,.46)**2;
  m.surface('white',(x,z)=>[x,a*deep(z),z],[-5.05,5.05],[.46,.60,.80,1.0],rev,true,s.tone);
  for(const h of both)m.surface('white',(q,z)=>[h*(5.05+.32*map(z,.46,1.0)*0+.0),a*(deep(z)-q),z],[0,.45],[.46,.70,1.0],(h>0)!==rev,true,s.tone);
  m.surface('under',(x,q)=>[x,a*(deep(.46)-q),.46],[-5.05,5.05],[0,.60],!rev);
  if(m.mid){const c=lead?-8.35:9.0;at('gunmetal',c-.36,c+.36,2.74,3.10,.012);at('screen',c-.34,c+.34,2.76,3.08,.016)}
 }
}
function branchSide(m,s,a,x0,x1,lead){
 // The fixed window ahead of the driver is absent on the guard's side.
 // Keep the longitudinal datum for each passenger door and the cab desk.
 const driverBay=s.jnr&&lead&&a>0;
 if(driverBay)s={...s,crew:s.driverDoor,quarter:s.driverLight};
 // Splay the rear edge of the inner opening toward the driver's eye.
 // Keep the upright outside contour, the adjoining door and the forward
 // post stationary. Use one map for the lining, the reveal and its seal.
 const skin=flank(s,a),reverse=a>0;
 const F=!driverBay?skin:(x,z,d=0)=>{
  const [l,r]=s.quarter;
  const fraction=map(x,s.crew+.21,l-.034)*(1-map(x,l+.041,r-.047));
  return skin(x-.169*fraction*clamp(-d/.096),z,d);
 };
 const gate=s.gate||.656,wider=gate-.656;
 const eave=s.roof-crown(1),base=s.base,doors=lead?s.doors:s.midDoors;
 const doorBase=s.doorBase??1.117,doorTop=s.doorTop??3.087;
 const high=kinOf(s)==='G315',airport=kinOf(s)==='U223',urara=kinOf(s)==='U227';
 const east=s.design==='east',bw=s.bayWindows;
 const whiteCab=kinOf(s)==='G313',tokai=whiteCab||kinOf(s)==='G211';
 const cHalf=s.crewHalf||(s.jnr?.274:urara?.279:high?.287:whiteCab?.311:.331);
 const bandEnd=lead?(s.bandStopX??s.crew-.369):x1;
 const orange=high?paintB3('f4683a'):null;
 const steel=(l,r,b,t)=>{
  if(l>=r||b>=t)return;
  m.part='coachwork';
  const h=profileRows(s,b,t,false);
  // Two rows close to each sharp bend keep each flat section flat.
  const skinRows=profileRows(s,b,t,true);
  m.surface(s.body,(x,z)=>F(x,z,0),[l,r],skinRows,reverse,true,([,,z])=>{
   const k=.67+.33*map(z,s.base,1.52)-.08*map(z,3.09,eave);
   return s.tone?s.tone.map(x=>x*k):[k,k,k];
  });
  // Optional painted steel cab block distinct from the stainless saloon body.
  if(lead&&s.cabSkin&&r>s.cabSkin.from){
   const cs=s.cabSkin,cMat=cs.mat||'tin',cTint=cs.tint?toTint(cs.tint,cMat):null;
   m.part='cab-side-moulding';
   m.surface(cMat,(x,z)=>F(x,z,cs.d??.002),[Math.max(l,cs.from),r],skinRows,reverse,true,([,,z])=>{
    const k=.76+.24*map(z,base,1.55);return cTint?cTint.map(v=>v*k):[k,k,k];
   });
   m.part='coachwork';
  }
  // On a 313 the colour joint lies behind the white guard's door.
  // Stop at each aperture, including the small opening in that door.
  if(lead && whiteCab && r>8.052){
   m.part='cab-side-moulding';
   m.surface('porcelain',(x,z)=>F(x,z,.004),[Math.max(l,8.052),r],h,reverse,true,
     ([,,z])=>{const k=.816+.184*map(z,base,1.576);return [k,k,k]});
   m.part='coachwork';
  }
  // Clip the orange window band to each piece of the 315 body. Applying
  // it across a complete bay would paint the windows and open doorways.
  const zone=high?[1.941,3.027,orange]:s.windowBand;
  if(zone && l<bandEnd && t>zone[0] && b<zone[1]){
   m.part='window-band';
   sidePatch(m,s,'white',F,l,Math.min(r,bandEnd),Math.max(b,zone[0]),Math.min(t,zone[1]),.005,reverse,toTint(zone[2]));
   m.part='coachwork';
  }
  for(const zone of s.zones||[]){
   const [lo,hi,tint,where]=zone,p=Math.max(b,lo),q=Math.min(t,hi);
   if(q-p<.001)continue;
   const rows=profileRows(s,p,q,false),put=(u,v,d)=>{if(v-u>.001)m.surface('white',(x,z)=>F(x,z,d),[u,v],rows,reverse,true,toTint(tint))};
   const at=.003+.0012*s.zones.indexOf(zone);
   const mergeKnees=Z=>{for(const k of sectionKnees(s))if(p<k&&q>k)Z.push(k);Z.sort((x,y)=>x-y);return Z};
   m.part='livery';
   if(where==='sweep'){
    // The coloured field sweeps up from the sill ahead of the first seats.
    const lim=y=>lead?4.9-7.2*(1-map(y,1.0,3.45))**1.7:99;
    const Z=mergeKnees(samples(p,q,Math.max(1,Math.ceil((q-p)/.12))));
    m.surface('white',(k,z)=>F(mix(l,clampTo(lim(z),l,r),k),z,at),[0,1],Z,reverse,true,toTint(tint));
   }else if(where==='odoriko'){
    // White below, blue above, crossing on a long slant behind the lead door.
    const ahead=z=>lead?5.30-3.87*(z-.98):99;
    const behind=z=>z>1.50?-99:lead?-2.04-5.6*map(z,.98,1.50)**1.8-(z>1.499?99:0):99;
    const Z=samples(p,q,Math.max(1,Math.ceil((q-p)/.07)));for(const k of [1.499,1.501,...sectionKnees(s)])if(p<k&&q>k)Z.push(k);Z.sort((x,y)=>x-y);
    m.surface('white',(k,z)=>F(mix(clampTo(behind(z),l,r),clampTo(ahead(z),l,r),k),z,at),[0,1],Z,reverse,true,toTint(tint));
   }else if(where==='strip'){put(l,lead?Math.min(r,s.solo?6.12:5.30):r,at);
   }else if(where==='panes'){
    const rects=s.solo&&(lead?s.solo.leadRects:s.solo.midRects);
    const [f,g]=rects?[Math.max(...rects.map(q=>q[1])),Math.min(...rects.map(q=>q[0]))]:(lead?s.solo.lead:s.solo.mid);
    put(Math.max(l,g-.02),Math.min(r,f+.02),at);
   }else if(where==='arc'||where==='arcline'){
    // HC85: silver below an orange line that falls forward past the doors.
    const path=[[1.00,9.2],[1.15,8.95],[1.25,8.50],[1.55,7.86],[1.95,7.25],[2.55,6.42],[2.95,5.55],[3.05,4.60],[3.07,3.9]];
    const lim=z=>{if(!lead)return 99;for(let k=1;k<path.length;k++)if(z<=path[k][0])return mix(path[k-1][1],path[k][1],map(z,path[k-1][0],path[k][0]));return -99};
    const Z=mergeKnees(samples(p,q,Math.max(1,Math.ceil((q-p)/.05))));
    if(where==='arc')m.surface('white',(k,z)=>F(mix(l,clampTo(lim(z),l,r),k),z,at),[0,1],Z,reverse,true,toTint(tint));
    else if(lead)m.surface('white',(k,z)=>F(clampTo(lim(z)+k*(.10+.32*map(z,2.6,3.05)),l,r),z,at),[0,1],Z,reverse,true,toTint(tint));
   }else if(where==='bay'){put(Math.max(l,-7.25),Math.min(r,lead?5.12:7.25),at);
   }else if(where==='strip85'){put(l,lead?Math.min(r,4.35):r,at);
   }else if(where==='nose'){if(lead)put(Math.max(l,s.noseFrom),r,at);
   }else if(where==='tail'){put(l,lead?Math.min(r,s.noseFrom):r,at);
   }else if(where==='end'){put(l,Math.min(r,x0+.62),at);put(Math.max(l,lead?s.noseFrom?s.noseFrom-.42:s.crew+.36:x1-.62),lead&&s.noseFrom?Math.min(r,s.noseFrom):r,at)}
   else put(l,r,at);
   m.part='coachwork';
  }
  if(s.slant){
   // Three slanted bars of falling width behind the rear vestibule.
   const Z=samples(b,t,Math.max(1,Math.ceil((t-b)/.12)));for(const k of sectionKnees(s))if(b<k&&t>k)Z.push(k);Z.sort((x,y)=>x-y);
   m.part='livery';
   for(const [o,w] of [[0,.27],[.47,.50],[1.20,.95]]){
    const at=z=>s.slant[0]+o+.36*(z-1.0);
    m.surface('white',(k,z)=>F(mix(clampTo(at(z),l,r),clampTo(at(z)+w,l,r),k),z,.009),[0,1],Z,reverse,true,paintB3(s.slant[1]));
   }
   m.part='coachwork';
  }
  if(s.face&&lead&&r>s.crew-1.2){
   // Red cab with the gold arc that falls across the crew door.
   const arc=z=>s.crew-.90+1.12*map(z,3.3,1.0)**2,cut=v=>clampTo(v,l,r);
   const Z=samples(b,t,Math.max(1,Math.ceil((t-b)/.12)));for(const k of sectionKnees(s))if(b<k&&t>k)Z.push(k);Z.sort((x,y)=>x-y);
   m.part='livery';
   m.surface('white',(k,z)=>F(mix(cut(arc(z)),r,k),z,.013),[0,1],Z,reverse,true,paintB3(s.face));
   m.surface('white',(k,z)=>F(mix(cut(arc(z)-.03-.19*map(z,3.3,2.4)),cut(arc(z)),k),z,.0145),[0,1],Z,reverse,true,paintB3('c9a266'));
   m.part='coachwork';
  }
  if(m.mid){
   m.part='inside-wall';
   m.surface(s.legacy?'ivory':'frost',(x,z)=>F(x,z,-.096),[l,r],h,!reverse,true,([,,z])=>{
    const k=.51+.48*map(z,1.103,1.88)-.22*map(z,2.92,eave);
    return [k,k*.99,k*.966];
   });
   if(m.near && b<1.223 && t>1.43){
    m.patch('edge',F,l,r,1.113,1.213,-.099,0,1,1,!reverse);
    m.patch('satin',F,l,r,1.212,1.226,-.102,0,1,1,!reverse);
   }
   m.part='coachwork';
  }
 };
 // Bend tall strips along any cross-section knees so they never sink into the wall.
 const stripe=(mat,l,r,b,t,d=.008)=>sidePatch(m,s,mat,F,l,r,b,t,d,reverse);
 const drawSideSign=(cx,cfg)=>{
  const sb=cfg.b??3.095,st=cfg.t??3.273;
  m.part='coachwork';
  if(cfg.split){
   const {kindW=.50,ledW=.70,gap=.25,kindColor='2a78c4',ledMat='amber',ledTint=null}=cfg.split;
   const total=kindW+gap+ledW,k0=cx-total*.5,k1=k0+kindW,l0=k1+gap,l1=l0+ledW;
   stripe('seal',k0-.02,k1+.02,sb-.015,st+.015,.020);
   sidePatch(m,s,'white',F,k0,k1,sb,st,.024,reverse,toTint(kindColor));
   if(m.near){stripe('snow',k0+.05,k0+.13,sb+.03,st-.03,.028);stripe('snow',k0+.18,k1-.06,sb+.04,st-.04,.028);}
   stripe('seal',l0-.02,l1+.02,sb-.015,st+.015,.020);
   stripe('screen',l0,l1,sb,st,.024);
   if(m.near&&!s.idle){
    const lTint=ledTint?paintB3(ledTint):null,lM=lTint?'white':ledMat;
    const pad=ledW*.14,span=ledW-2*pad,cnt=3;
    for(let j=0;j<cnt;j++){
     const u0=l0+pad+j*(span/cnt)+.012,u1=l0+pad+(j+.74)*(span/cnt);
     sidePatch(m,s,lM,F,u0,u1,mix(sb,st,.28),mix(sb,st,.72),.029,reverse,lTint);
    }
   }
   return;
  }
  const hw=(cfg.w??.938)*.5;
  stripe('seal',cx-hw,cx+hw,sb,st,.024);
  stripe('screen',cx-hw+.022,cx+hw-.022,sb+.014,st-.014,.026);
  if(m.near&&!s.idle&&!cfg.quiet){
   if(cfg.style==='express'){
    // Understated express LED: two compact warm-amber character blocks on dark glass.
    const u=hw*.55;
    stripe('amber',cx-u,cx-.03,mix(sb,st,.38),mix(sb,st,.62),.030);
    stripe('amber',cx+.03,cx+u,mix(sb,st,.38),mix(sb,st,.62),.030);
   }else for(let j=0;j<5;j++){
    const seg=(hw*2-.12)/5;
    stripe(j===0?'jade':'matrix',cx-hw+.06+j*seg,cx-hw+.06+(j+.65)*seg,mix(sb,st,.38),mix(sb,st,.65),.032);
   }
  }
  if(cfg.lamps&&m.near){
   const zm=(sb+st)*.5;
   for(const sd of both)m.rod('gunmetal',F(cx+sd*(hw+.09),zm,0),F(cx+sd*(hw+.09),zm,.022),.024,8);
  }
 };
 steel(x0,x1,base,doorBase);
 steel(x0,x1,s.decks?3.50:doorTop,eave);
 if(s.decks)for(const d of doors)steel(d-gate,d+gate,doorTop,3.50);
 const hi=s.scheme.filter(k=>k[0]>3.);
 const hiEnd=lead&&(!s.quarter||s.bandStop||s.hiBandStop!==undefined)?(s.hiBandStop??(whiteCab?8.045:s.crew-.391)):x1;
 localBands(m,{...s,scheme:hi},F,x0,hiEnd,.007,reverse);
 if(m.mid&&s.sideSign&&(s.sideSign.x!==undefined||s.sideSign.midX!==undefined)){
  const sx=lead?s.sideSign.x:s.sideSign.midX;
  if(sx!==undefined)drawSideSign(sx,s.sideSign);
 }
 for(let i=0;i<=doors.length;i++){
  let l=i?doors[i-1]+gate:x0;const r=i===doors.length?x1:doors[i]-gate;
  const cab=lead&&i===doors.length;
  const end=i===0||i===doors.length;
  const small=s.jnr;
  const cw=s.crewWin;
  const b=cab&&cw?cw[1]:!cab&&s.sash?s.sash[0]:cab?(urara?2.074:small?2.071:2.022):high?1.978:s.legacy?1.924:1.942;
  const t=cab&&cw?cw[2]:!cab&&s.sash?s.sash[1]:cab?(urara?2.917:2.969):small?2.888:2.973;
  const ew=s.eastWidth||[.718,.725,2.068];
  const eastWidth=end?ew[0]:lead&&i===doors.length-1?ew[1]:ew[2];
  const margin=east?Math.max(.135,(r-l-eastWidth)*.5):end?(tokai?.148:.217):urara?.837:high?.783:whiteCab?.712:airport?.104:s.legacy?.183:s.windows===4?.293:s.wideDoor?(s.wideDoor-.656)+.16:.39;
  const cabGlass=cw?cw[0]:urara?.18:small?.176:whiteCab?.194:high?.172:.214;
  let left=cab?s.crew-cabGlass:urara&&end?l+(i===0?.26:.835):l+margin+(i===0&&!east?.044:0);
  let right=cab?s.crew+cabGlass:urara&&end?r-(i===0?.835:.26):r-margin;
  if(bw&&!cab){
   const bm=bw.margin??.77,em=bw.endMargin??bm,ee=bw.endEdge??.32;
   if(end){left=i===0?l+ee:l+em;right=i===0?r-em:r-ee;}
   else{left=l+bm;right=r-bm;}
  }
  if(s.decks&&!cab&&!s.solo){
   // Two rows of lights between the vestibules, a high single row over them.
   if(end){steel(l,r,doorBase,3.50);continue}
   const n=lead?6:s.windows,gap=s.split,p=l+.30,q=r-.30,rows=lead?[[2.66,3.36]]:[[1.24,1.80],[2.66,3.36]];
   steel(l,p,doorBase,3.50);steel(q,r,doorBase,3.50);
   let z=doorBase;
   for(const [lo,hi] of rows){
    steel(p,q,z,lo);z=hi;
    for(let k=0;k<n;k++){
     const u=mix(p,q,k/n),v=mix(p,q,(k+1)/n);
     steel(u,u+gap/2,lo,hi);steel(v-gap/2,v,lo,hi);
     localBay(m,s,F,a,u+gap/2,v-gap/2,lo,hi,1);
    }
   }
   steel(p,q,z,3.50);
   if(lead&&m.mid)for(let k=0;k<5;k++)for(let j=0;j<9;j++)stripe('gunmetal',p+.4+k*2.05,p+1.7+k*2.05,1.30+j*.052,1.322+j*.052,.008);
   continue;
  }
  if(s.decks&&!(s.solo&&!cab))steel(s.solo&&r-l>4?s.crew-.60:l,r,doorTop,3.50);
  if(s.solo&&(!cab||r-l>4)){
   // Expresses: one long row of lights set out from the photographs, with
   // single doors. Cut every opening out of the wall between the doorways.
   const end=cab?s.crew-(s.crewHalf?cHalf+.18:.60):r,side=lead?'lead':'mid',holes=[],top=s.decks?3.50:doorTop;
   const {post=.115,mull=true,extra={},low}=s.solo;
   const line=([from,to,n],lo,hi,g)=>{const pitch=(from-to)/n;for(let k=0;k<n;k++)holes.push([to+pitch*k+g,to+pitch*(k+1)-g,lo,hi,mull&&pitch>1.4])};
   const rects=s.solo[side+'Rects'];
   if(rects){for(const rc of rects)holes.push([rc[0],rc[1],rc[2]??s.sash[0],rc[3]??s.sash[1],rc[4]??false])}
   else if(s.solo[side])line(s.solo[side],s.sash[0],s.sash[1],post);
   if(low)line(low[side],low.z[0],low.z[1],low.post||post);
   for(const [u,v,lo,hi,sf] of extra[side]||[]){if(!sf||sf===a)holes.push([u,v,lo,hi,false])}
   const here=holes.filter(h=>h[0]>l&&h[1]<end),X=[l,end,...here.flatMap(h=>[h[0],h[1]])].sort((p,q)=>p-q);
   for(let k=0;k+1<X.length;k++){
    const u=X[k],v=X[k+1];if(v-u<.0005)continue;
    let z=doorBase;
    for(const h of here.filter(h=>h[0]<=u+.0001&&h[1]>=v-.0001).sort((p,q)=>p[2]-q[2])){steel(u,v,z,h[2]);z=h[3]}
    steel(u,v,z,top);
   }
   for(const [u,v,lo,hi,two] of here){
    localBay(m,s,F,a,u,v,lo,hi,1);
    m.part='saloon-window';
    if(two)stripe('seal',(u+v)/2-.017,(u+v)/2+.017,lo,hi,.004);
   }
   localBands(m,{...s,scheme:s.scheme.filter(k=>k[0]<3.)},F,l,end,.011,reverse);
   if(!cab)continue;
   l=end;
  }
  const wc=i===0&&a>0&&s.back&&['U227','U223','G313','G315','A131'].includes(kinOf(s));
  if(!cab && end && kinOf(s)==='U113'){
   if(i===0)b11EndBay(m,s,F,a,l,r,steel,true);
   else {
    // At the other end reverse both the glazing and its cutouts.
    const reflected=(x,y,b,t)=>steel(l+r-y,l+r-x,b,t);
    b11EndBay(m,s,(x,z,d)=>F(l+r-x,z,d),-a,l,r,reflected,false);
   }
  }else if(i===0 && a<0 && s.jnrWC && s.splitSash){
   d22TrailingBay(m,s,F,a,l,r,steel);
  }else if(wc||(!cab&&right-left<.47)){
   steel(l,r,doorBase,doorTop);
   if(wc&&m.mid&&!s.noWcLouver){
    stripe('grill',l+.37,r-.31,2.272,2.477);
    for(let k=0;k<5;k++)stripe('steel',l+.37,r-.31,2.28+k*.04,2.291+k*.04,.014);
   }
  }else{
   const oldBay=cab&&small;
   const useQ=cab&&s.quarter&&(!s.quarterSide||s.quarterSide===a);
   const cb=useQ?Math.min(b,s.quarter[2]):b,ct=useQ?Math.max(t,s.quarter[3]):t;
   if(!oldBay){steel(l,r,doorBase,cb);steel(l,r,ct,doorTop);}
   const frontEnd=s.crew-.662,dx=frontEnd-l;
   const separate=s.split||small||high||kinOf(s)==='G211'||kinOf(s)==='U227'||airport;
   const row=(x,y,n)=>{
    if(east){
     // One continuous rounded opening. A narrow lite in the bay next
     // to the fourth entrance replaces the two equal saloon windows.
     localBay(m,s,F,a,x,y,b,t,1);
     if(y-x>1.6)for(const k of (s.mullions||[.37,.65])){
      const u=mix(x,y,k);
      stripe('seal',u-.018,u+.018,b,t,.016);
      if(m.mid)stripe('satin',u-.009,u+.009,b,t,.024);
     }
     return;
    }
    if(bw){
     localBay(m,s,F,a,x,y,b,t,1);
     if(!end&&(bw.panes||1)>1){
      const ks=bw.mullions||Array.from({length:bw.panes-1},(_,j)=>(j+1)/bw.panes);
      const mw=bw.mullionW||.052;
      for(const k of ks){
       const u=mix(x,y,k);
       stripe('seal',u-mw,u+mw,b,t,.016);
       if(m.mid)stripe('edge',u-mw*.48,u+mw*.48,b,t,.022);
      }
     }
     return;
    }
    if(urara && n===4){
     // The two outer lights are noticeably narrower than the centre pair.
     const outer=.212*(y-x),c=(x+y)*.5;
     for(const [l,r] of [[x,x+outer],[x+outer+.104,c-.019],[c+.019,y-outer-.104],[y-outer,y]])
      localBay(m,s,F,a,l,r,b,t,1);
     steel(x+outer,x+outer+.104,b,t);steel(c-.019,c+.019,b,t);steel(y-outer-.104,y-outer,b,t);
     return;
    }
    if((high||s.triple) && n===3){
     // Three independently framed lights, two small ones flanking
     // the wide centre. No mullion or orange skin across the glazing.
     const span=y-x,unit=(span-.6)/4;
     for(const [l,r] of [[x,x+unit],[x+unit+.3,y-unit-.3],[y-unit,y]])
      localBay(m,s,F,a,l,r,b,t,1);
     steel(x+unit,x+unit+.3,b,t);steel(y-unit-.3,y-unit,b,t);
     return;
    }
    if(n>2 && (airport||small||tokai)){
     // Pocket lights directly beside the sliding doors. The central
     // pair is much wider and has a horizontal sash only on the D set.
     const pocket=airport?.545:tokai?(y-x)*.134:.512,post=s.splitSash?.177:whiteCab?.083:small?.13:.102;
     const middle=(x+y)*.5;
     const gaps=[x+pocket,middle,y-pocket];
     let start=x;
     for(const at of gaps){
      localBay(m,s,F,a,start,at-post*.5,b,t,1);
      steel(at-post*.5,at+post*.5,b,t);
      start=at+post*.5;
     }
     localBay(m,s,F,a,start,y,b,t,1);
     return;
    }
    if(!separate||n===1){
     localBay(m,s,F,a,x,y,b,t,n);
     return;
    }
    const p=(y-x)/n,gap=s.split?s.split:high?.167:small?.161:kinOf(s)==='G211'?.103:.083;
    for(let j=0;j<n;j++){
     const l=x+p*j,r=x+p*(j+1);
     steel(l,l+gap*.5,b,t);steel(r-gap*.5,r,b,t);
     localBay(m,s,F,a,l+gap*.5,r-gap*.5,b,t,1);
    }
   };
   if(cab&&(urara||whiteCab||high||kinOf(s)==='Y205'||s.design==='east'||(bw&&bw.noCabBay)||s.noCabBay)){
    steel(l,left,cb,ct);
   }else if(cab && kinOf(s)==='G211'){
    const cut=l+.593;
    steel(l,l+.109,cb,ct);localBay(m,s,F,a,l+.109,cut-.047,b,t,1);
    steel(cut-.047,cut+.047,cb,ct);localBay(m,s,F,a,cut+.047,frontEnd,b,t,1);
    steel(frontEnd,left,cb,ct);
   }else if(cab&&small){
    // A narrow pocket light beside the doorway, plus a taller unit sash.
    const p=l+.555,last=Math.min(driverBay?s.crew-.464:frontEnd,p+.144+(s.splitSash?.747:.772));
    const lo=1.924,hi=2.888;
    steel(l,last,doorBase,lo);steel(l,last,hi,doorTop);
    steel(l,l+.143,lo,hi);localBay(m,s,F,a,l+.143,p,lo,hi,1);
    steel(p,p+.144,lo,hi);localBay(m,s,F,a,p+.144,last,lo,hi,1);
    steel(last,left,doorBase,doorTop);
    steel(left,r,doorBase,cb);steel(left,r,ct,doorTop);
   }else if(cab&&dx>.624){
    const u=l+.207;
    steel(l,u,cb,ct);steel(frontEnd,left,cb,ct);
    row(u,frontEnd,small&&dx>1.025?2:1);
   }else steel(l,left,cb,ct);
   if(useQ){
    // Cut the quarter light through both the exterior and the lining.
    const [x,y,lo,hi]=s.quarter;
    if(!(right<x && x<y && y<r && cb<=lo && lo<hi && hi<=ct))throw Error('cab corner '+kinOf(s));
    steel(right,x,cb,ct);steel(y,r,cb,ct);steel(x,y,cb,lo);steel(x,y,hi,ct);
    localBay(m,s,F,a,x,y,lo,hi,1,true,false,true);
    if(s.quarterSplit){
     const qk=typeof s.quarterSplit==='number'?s.quarterSplit:.5,qx=mix(x,y,qk);
     stripe('seal',qx-.018,qx+.018,lo,hi,.019);
     if(m.mid)stripe('satin',qx-.009,qx+.009,lo,hi,.025);
    }
   }else steel(right,r,cb,ct);
   if(cab){
    if(cb<b)steel(left,right,cb,b);
    if(t<ct)steel(left,right,t,ct);
    localBay(m,s,F,a,left,right,b,t,1,true);
   }else if(s.splitSash && end && right-left>1.38){
    const cuts=i===0?[left,right-.963,right-.397,right]:[left,left+.397,left+.963,right];
    for(let j=0;j<3;j++){
     const x=cuts[j]+(j?.052:0),y=cuts[j+1]-(j===2?0:.052);
     if(j)steel(x-.104,x,b,t);
     localBay(m,s,F,a,x,y,b,t,1);
    }
   }else row(left,right,end?1:s.windows);
  }
  if(high){
   m.part='window-band';
   const edge=Math.min(r,bandEnd);
   m.patch('white',F,l,edge,1.817,1.942,.009,0,1,1,reverse);
   for(const z of [1.831,1.879])
    m.patch('white',F,l,edge,z,z+.021,.013,0,1,1,reverse,orange);
   stripe('bright',l,edge,1.797,1.819,.006);
   stripe('satin',l,edge,3.028,3.044,.008);
  }
  const crewGapL=s.crewHalf?cHalf+.045:.376,crewGapR=s.crewHalf?cHalf+.048:.379;
  if(cab&&urara)uraraPanel(m,s,a,F,l+.098,s.crew-.451);
  else localBands(m,{...s,scheme:s.scheme.filter(k=>k[0]<3.)},F,l,cab&&!whiteCab?s.crew-crewGapL:r,.011,reverse);
  if(s.ridge){
   const rise=x=>myoko(x)+(lead?.27*smooth(map(x,7.3,9.1)):0);
   m.part='livery';
   m.ribbon('white',F,samples(l,r,Math.max(2,Math.round((r-l)*m.L(9,5,2)))),x=>[x,s.base+.02],x=>[x,rise(x)],.012,reverse,paintB3(s.ridge));
  }
  if(cab&&s.bandStop&&m.mid){
   m.part='livery';
   railMark(m,(u,z,d)=>F(9.12-u*(a>0?1:-1)-(a>0?0:.27),z,d),0,3.17,.62,.007,.013,'edge');
  }
  if(cab&&s.id==='Y217'&&m.mid){
   m.part='livery';
   railMark(m,(u,z,d)=>F(7.15+(a>0?-1:1)*(u-.18),z,d),0,2.80,.85,.007,.017,'edge');
  }
  if(cab&&s.dome&&m.mid&&!s.solo){
   // The N'EX name with its aeroplane, between the doors.
   m.part='livery';
   const G=(u,z,d)=>F(7.03+(a>0?-1:1)*u,z,d);
   lettering(m,G,'N',-.155,1.98,.105,.150,.016,'shade');lettering(m,G,'EX',.055,1.98,.215,.150,.016,'shade');
   m.surface('shade',(k,u)=>G(u,2.30+(k-.5)*mix(.24,.012,smooth(map(u,-.20,-.02))),.014),[0,1],samples(-.20,.20,m.L(10,6,3)),a<0,true);
  }
  if(cab&&s.quarter&&!s.bandStop){
   localBands(m,{...s,scheme:s.scheme.filter(v=>v[0]<3.)},F,s.crew+crewGapR,r,.011,reverse);
   if(east&&!s.crewBandSkip&&!s.crewPaint)localBands(m,{...s,scheme:s.scheme.filter(v=>v[0]<3.)},F,s.crew-.274,s.crew+.274,.013,reverse);
  }
  if(cab){
   const x=s.crew,half=cHalf,cBase=s.crewBase??1.147,cTop=s.crewTop??3.081;
   m.part='cab-access';
   if(s.crewPaint){
    const paintDoor=(z0,z1,col,d=.012)=>{
     const dl=x-half+.012,dr=x+half-.012,tint=toTint(col);
     const put=(u0,u1,v0,v1)=>{if(u1>u0+.002&&v1>v0+.002)sidePatch(m,s,'white',F,u0,u1,v0,v1,d,reverse,tint)};
     if(z1<=b||z0>=t)put(dl,dr,z0,z1);
     else{
      put(dl,dr,z0,Math.min(z1,b));
      put(dl,dr,Math.max(z0,t),z1);
      const y0=Math.max(z0,b),y1=Math.min(z1,t);
      put(dl,Math.min(dr,left),y0,y1);
      put(Math.max(dl,right),dr,y0,y1);
     }
    };
    if(typeof s.crewPaint==='string'||(Array.isArray(s.crewPaint)&&typeof s.crewPaint[0]==='number')){
     const kickZ=typeof s.crewKick==='number'?s.crewKick:s.crewKick?(s.crewKick.z??(cBase+(s.crewKick.h??.18))):(cBase+.18);
     const kickMat=(s.crewKick&&typeof s.crewKick==='object'&&s.crewKick.mat)||'satin';
     paintDoor(kickZ,cTop-.01,s.crewPaint,.012);
     if(kickZ>cBase+.01)stripe(kickMat,x-half+.012,x+half-.012,cBase+.006,kickZ,.013);
    }else if(Array.isArray(s.crewPaint)){
     s.crewPaint.forEach(([z0,z1,col],idx)=>paintDoor(Math.max(cBase+.006,z0),Math.min(cTop-.01,z1),col,.012+.0012*idx));
    }
   }
   for(const sign of both){
    const u=x+sign*half;
    stripe('satin',u-.02,u+.02,cBase,cTop,.016);
    stripe('seam',u-sign*.022-.006,u-sign*.022+.006,cBase,cTop,.019);
    if(m.mid&&!s.crewNoRails){
     const v=x+sign*(half+.051);
     m.rod('polish',F(v,Math.max(cBase+.2,1.375),.069),F(v,Math.min(cTop-.35,2.306),.054),.016,5);
     for(const z of [Math.max(cBase+.2,1.375),Math.min(cTop-.35,2.306)])m.rod('steel',F(v,z,.009),F(v,z,.077),.013,5);
    }
   }
   stripe('seam',x-half,x+half,cBase-.015,cBase+.008,.014);
   stripe('seam',x-half,x+half,cTop-.013,cTop+.010,.014);
   if(whiteCab || high){
    stripe('satin',x-half-.05,x+half+.05,3.104,3.131,.026);
    for(const h of both){
     const v=x+h*(half+.017);
     stripe(whiteCab?'porcelain':'bright',v-.005,v+.005,1.237,3.011,.019);
    }
    if(m.mid){
     stripe('satin',x-half,x+half,1.095,1.126,.026);
     stripe('bright',x-half+.044,x-half+.128,1.766,1.856,.023);
    }
   }
   if(urara){
    stripe('satin',x-half,x+half,1.166,1.445,.018);
    // The cab door light is a single pane in a thin stainless surround.
    stripe('tin',x-.179,x+.179,2.842,2.896,.029);
    if(m.mid){
     stripe('satin',x-.329,x+.329,3.081,3.116,.028);
     const plate=(u,z,d)=>F(x+u-.165*z,3.191+z+.376*u,d);
     m.patch('steel',plate,-.107,.107,-.052,.052,.011,.048,6,2,reverse);
     m.patch('satin',plate,-.098,.098,-.047,.047,.019,.041,6,2,reverse);
    }
   }
   if(kinOf(s)==='Y233'&&m.near){
    m.part='crew-door-mark';
    const G=(u,z,depth)=>F(x-.775-a*u,z,depth);
    lettering(m,G,'H006',0,3.017,.265,.058,.022,'frost');
   }
   stripe('gunmetal',x-half+.019,x-half+.074,1.717,1.811,.017);
   m.rod('tin',F(x-half+.026,1.79,.026),F(x-half+.152,1.79,.043),.016,7);
   if(urara)m.rod('polish',F(x-half+.045,1.563,.021),F(x-half+.172,1.563,.046),.012,6);
   if(m.mid)m.box('cast',x,a*(radiusAt(s,base)-.05),.79,.733,.168,.054);
  }
  if(m.mid){
   const old=kinOf(s)==='Y205'||kinOf(s)==='G211';
   if(old)for(const z of [1.151,1.204,1.256,1.311,1.366,1.882,3.015,3.057]){
    stripe('edge',l,r,z,z+.008,.003);
    stripe('satin',l,r,z+.008,z+.016,.005);
    if(kinOf(s)==='Y205'&&m.near){
     m.surface('aluminium',(x,v)=>F(x,z+.008+.01*v,.006+.011*sin(pi*v)),[l,r],[0,.5,1],reverse);
    }
   }
   stripe(s.plain?'satin':s.paint?'ochre':'polish',l,r,base+.036,base+.057,.003);
   if(s.sideSign&&s.sideSign.x===undefined&&s.sideSign.midX===undefined){
    const targetBay=lead?(s.sideSign.bay??1):(s.sideSign.midBay??s.sideSign.bay??1);
    if(i===targetBay)drawSideSign(l+(r-l)*.5+(s.sideSign.dx||0),s.sideSign);
   }else if(!s.sideSign&&!s.solo && i===(s.idle&&lead&&!small?2:1) && (!small||s.idle||s.splitSash&&!lead) && kinOf(s)!=='Y205'){
    const x=l+(r-l)*.5;
    stripe('seal',x-.469,x+.469,3.095,3.273,.024);
    stripe('screen',x-.447,x+.447,3.109,3.259,.026);
    if(m.near&&!s.idle)for(let j=0;j<5;j++)stripe(j===0?'jade':'matrix',x-.406+j*.143,x-.31+j*.143,3.162,3.21,.032);
   }
  }
 }
 const jambRows=profileRows(s,doorBase-.005,doorTop-.009,false);
 for(const d of doors){
  m.part='entrance';
  if(s.solo){
   // Flush plug door: a dark joint all round and a bright sill.
   for(const h of both){const x=d+h*gate;stripe('seam',x-.012,x+.012,doorBase-.017,doorTop+.008,.012);
    if(m.mid)m.surface('satin',(v,z)=>F(x,z,v),[-.110,.006],jambRows,(h===1)!==reverse)}
   stripe('seam',d-gate,d+gate,doorTop-.005,doorTop+.013,.012);stripe('satin',d-gate,d+gate,doorBase-.042,doorBase-.009,.026);
   if(m.mid){m.box('edge',d,a*(radiusAt(s,doorBase)-.145),doorBase-.018,2*gate+.07,.202,.033);m.box('rubber',d,a*(radiusAt(s,doorTop+.023)-.112),doorTop+.023,2*gate+.12,.184,.076)}
   continue;
  }
  if(urara){
   stripe('gold',d-.645,d+.645,1.122,1.15,.021);
   m.part='pocket-inset';
   for(const k of both){
    if(lead && d===doors.at(-1) && k>0)continue;
    const s0=d+k*1.075;
    // A low-gloss grey insert stays distinct from brushed metal even
    // in the sky reflection. Do not cover the outermost saloon light.
    m.patch('liner',F,s0-.388,s0+.388,1.977,2.965,.016,.016,3,2,reverse);
    if(m.mid && k<0){
     const pos=d+k*.836;
     m.patch('frost',F,pos-.067,pos+.067,2.324,2.383,.021,.028,3,2,reverse);
     m.patch('edge',F,pos-.058,pos-.019,2.334,2.372,.024,.018,3,2,reverse);
    }
   }
  }else if(high){
   m.part='entrance';
   m.patch('white',F,d-.65,d+.65,3.113,3.188,.012,0,1,1,reverse,orange);
   if(m.mid){
   const x=d+.761;
   stripe('indigo',x-.082,x+.082,2.818,3.021,.02);
   stripe('frost',x-.031,x+.031,2.859,2.987,.024);
   }
  }else if(s.splitSash && m.mid){
   const x=d+.726;
   stripe('steel',x-.044,x+.044,2.152,2.304,.023);
   stripe('jade',x-.025,x+.025,2.191,2.249,.031);
  }
  if(s.jnr&&m.mid){
   m.part='rain-rail';
   m.patch('white',F,d-.704,d+.704,3.109,3.137,.028,0,1,1,reverse,s.tone);
   stripe(s.plain?'satin':'ochre',d-.704,d+.704,3.098,3.109,.024);
   for(const x of [d-.689,d+.689])stripe('satin',x-.006,x+.006,1.128,3.082,.014);
   m.part='entrance';
  }
  stripe('satin',d-.7-wider,d+.7+wider,doorTop-.021,doorTop+.025,.012);
  stripe('seam',d-.655-wider,d+.655+wider,doorTop-.029,doorTop-.017,.014);
  stripe('satin',d-.695-wider,d+.695+wider,doorBase-.025,doorBase+.010,.018);
  stripe('edge',d-.678-wider,d+.678+wider,doorBase-.059,doorBase-.025,.008);
  for(const b of both){
   const x=d+b*(.658+wider);
   stripe('satin',x+b*.021-.024,x+b*.021+.024,doorBase-.005,doorTop-.002,.012);
   stripe('seam',x-b*.004-.006,x-b*.004+.006,doorBase-.005,doorTop-.012,.014);
   if(m.mid){
    m.surface('satin',(v,z)=>F(x,z,v),[-.117,.011],jambRows,(b===1)!==reverse);
    if(s.doorButton){
     const db=typeof s.doorButton==='object'?s.doorButton:{};
     const wantSide=db.side!==undefined?db.side:(db.both===false?-1:0);
     const skip=db.skipFront&&lead&&d===doors[doors.length-1]&&b>0;
     if((!wantSide||wantSide===b)&&!skip){
      const bz=db.z??2.18,bx=x+b*(db.dx??db.offset??.095);
      const bw=(db.w??.084)*.5,bh=(db.h??.210)*.5;
      stripe('edge',bx-bw,bx+bw,bz-bh,bz+bh,.016);
      stripe(db.mat||'satin',bx-bw+.006,bx+bw-.006,bz-bh+.007,bz+bh-.007,.021);
      if(m.near){
       stripe('seal',bx-bw*.52,bx+bw*.52,bz-bh*.62,bz+bh*.62,.025);
       stripe('jade',bx-bw*.38,bx+bw*.38,bz+bh*.11,bz+bh*.46,.029);
       stripe('sorange',bx-bw*.38,bx+bw*.38,bz-bh*.46,bz-bh*.11,.029);
      }
     }
    }else if(m.near){
     if(urara){
      for(let j=0;j<=15;j++)m.rod('tin',F(x+b*.023,1.182+j*.121,.012),F(x+b*.023,1.182+j*.121,.021),.005,5);
      continue;
     }
     if(s.jnr||s.gate)continue;
     stripe('steel',x+b*.074-.037,x+b*.074+.037,2.023,2.176,.018);
     stripe('gold',x+b*.074-.026,x+b*.074+.026,2.083,2.128,.023);
    }
   }
  }
  if(m.mid){
   m.box('edge',d,a*(radiusAt(s,doorBase)-.145),doorBase-.018,1.386+2*wider,.202,.033);
   m.box('rubber',d,a*(radiusAt(s,doorTop+.023)-.112),doorTop+.023,1.436+2*wider,.184,.076);
  }
 }
 classSide(m,s,a,F,x0,x1,lead,reverse);
}
function branchLeaf(m,s){
 m.part='door-leaf';
 const H=s.leafHalf||.325,e=H-.325,pane=s.leafPane||.217;
 const F=(x,z,d)=>[x,radiusAt(s,z)-s.half-.032+d,z];
 const lBase=s.leafBase??(s.doorBase?s.doorBase-.002:1.115);
 const lTop=s.leafTop??(s.doorTop?s.doorTop+.002:3.089);
 const b=s.leafSill||(s.legacy?1.932:kinOf(s)==='U227'?1.968:1.907);
 const t=s.leafHead??(s.jnr?2.879:s.legacy?2.831:kinOf(s)==='U227'?2.943:2.926);
 const panel=(l,r,z,y,mat=kinOf(s)==='G315'?'inox':s.body,d=0,tint=s.leafTint||s.tone)=>{
  const h=profileRows(s,z,y,false);
  const skinRows=d===0?profileRows(s,z,y,true):h;
  m.surface(mat,(x,u)=>F(x,u,d),[l,r],skinRows,true,true,toTint(tint,mat));
  if(d===0&&mat===s.body&&!s.leafTint)(s.leafZones||s.zones||[]).forEach(([lo,hi,c,where],i)=>{
   const p=Math.max(z,lo),q=Math.min(y,hi);
   if((!where||where==='sweep'||where==='tail')&&q-p>.001)sidePatch(m,s,'white',F,l,r,p,q,.003+.0012*i,true,toTint(c));
  });
  if(m.mid&&d===0)m.surface('frost',(x,u)=>F(x,u,-.045),[l,r],h);
 };
 panel(-H,H,lBase,b);panel(-H,H,t,lTop);
 const edgeRows=profileRows(s,lBase,lTop-.008,false);
 for(const dir of both){
  panel(dir>0?pane:-H,dir>0?H:-pane,b,t);
  const x=(.316+e)*dir;
  panel(x-.008,x+.008,lBase+.007,lTop-.006,'seal',.006,null);
  m.surface('edge',(d,z)=>F(dir*(.324+e),z,d),[-.041,0],edgeRows,dir>0);
 }
 localBay(m,s,F,1,-pane,pane,b,t,1,false,true);
 if(m.mid){
  m.part='door-lining';
  const trim=(l,r,z,t,mat,d=.05)=>sidePatch(m,s,mat,F,l,r,z,t,-d,false);
  for(const a of both){
   trim(a*(.315+e)-.009,a*(.315+e)+.009,lBase+.005,lTop-.008,'gunmetal',.059);
   if(m.near)trim(a*(.298+e)-.007,a*(.298+e)+.007,lBase+.028,lTop-.013,'satin',.057);
  }
  trim(-.302-e,.302+e,lBase+.008,lBase+.144,'tin',.055);
  trim(-.302-e,.302+e,lBase+.134,lBase+.149,'edge',.061);
  if(m.near){
   trim(-.115,.115,2.13,2.2,'seal',.056);
   trim(-.11,.11,2.134,2.196,'frost',.06);
   trim(-.107,.107,2.172,2.194,'marker',.061);
   trim(-.078,.078,2.146,2.154,'sblue',.062);
  }
 }
 localBands(m,s,F,-.315-e,.315+e,.009,true,true);
 if(s.leafBelt)for(const [lo,hi,c] of s.leafBelt)sidePatch(m,s,'white',F,-H+.004,H-.004,lo,hi,.006,true,toTint(c));
 if(s.leafSill)return;
 if(m.mid){
  panel(-.313-e,.313+e,lBase+.013,lBase+.030,'satin',.011,null);
  if(kinOf(s)==='U227'){
   panel(-.116,-.041,2.466,2.584,'frost',.011,null);
   panel(-.104,-.055,2.492,2.557,'panel',.014,null);
   m.patch('redglass',F,-.184,-.109,1.978,2.053,.007,.036,4,2,true);
   m.patch('frost',F,-.17,-.123,1.992,2.039,.009,.023,4,2,true);
  }else{
   panel(-.108,.108,2.138,2.195,'frost',.014,null);
   panel(-.091,.091,2.163,2.177,'tky',.016,null);
  }
  if(s.legacy&&kinOf(s)!=='U113')panel(-.152,.152,b-.197,b-.152,'steel',.016,null);
 }
}
