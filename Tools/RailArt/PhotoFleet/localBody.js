// Side sheeting ends at every actual opening. Each door leaf has its own
// pivot so both the windows and the interior finish move with it.
function localBands(m,s,F,l,r,d,reverse,door=false){
 m.part='livery';
 const uncovered=door && ['G313','G211','G315','N233','Y233','Y205','U223','A131'].includes(kinOf(s));
 if(uncovered||r<=l)return;
 for(const [b,t,tint] of s.scheme){
  m.patch('white',F,l,r,b,t,d,0,1,1,reverse,tint);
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
 edge(l,r,b,t,mat,quarter&&s.jnr?0:-.026);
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
  const radius=quarter?(s.legacy?.047:.104):crew?.044:leaf?.076:r-l<.59?(s.jnr?.083:.071):s.legacy?.026:.071;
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
 if(m.near&&!crew&&r-l>1.8){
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
 const eave=s.roof-crown(1),base=s.base,doors=lead?s.doors:s.midDoors;
 const high=kinOf(s)==='G315',airport=kinOf(s)==='U223',urara=kinOf(s)==='U227';
 const east=s.design==='east';
 const whiteCab=kinOf(s)==='G313',tokai=whiteCab||kinOf(s)==='G211';
 const bandEnd=lead?s.crew-.369:x1;
 const orange=high?paintB3('f4683a'):null;
 const steel=(l,r,b,t)=>{
  if(l>=r||b>=t)return;
  m.part='coachwork';
  const h=b<1.885&&t>1.885?[b,1.885,t]:[b,t];
  m.surface(s.body,(x,z)=>F(x,z,0),[l,r],h,reverse,true,([,,z])=>{
   const k=.67+.33*map(z,s.base,1.52)-.08*map(z,3.09,eave);
   return s.tone?s.tone.map(x=>x*k):[k,k,k];
  });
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
   m.patch('white',F,l,Math.min(r,bandEnd),Math.max(b,zone[0]),Math.min(t,zone[1]),.005,0,1,1,reverse,zone[2]);
   m.part='coachwork';
  }
  for(const zone of s.zones||[]){
   const [lo,hi,tint,where]=zone,p=Math.max(b,lo),q=Math.min(t,hi);
   if(q-p<.001)continue;
   const rows=p<1.885&&q>1.885?[p,1.885,q]:[p,q],put=(u,v,d)=>{if(v-u>.001)m.surface('white',(x,z)=>F(x,z,d),[u,v],rows,reverse,true,tint)};
   const at=.003+.0012*s.zones.indexOf(zone);
   m.part='livery';
   if(where==='end'){put(l,Math.min(r,x0+.62),at);put(Math.max(l,lead?s.crew+.36:x1-.62),r,at)}
   else put(l,r,at);
   m.part='coachwork';
  }
  if(s.face&&lead&&r>s.crew-1.2){
   // Red cab with the gold arc that falls across the crew door.
   const arc=z=>s.crew-.90+1.12*map(z,3.3,1.0)**2,cut=v=>clampTo(v,l,r);
   const Z=samples(b,t,Math.max(1,Math.ceil((t-b)/.12)));if(b<1.885&&t>1.885)Z.push(1.885);Z.sort((x,y)=>x-y);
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
 // The flank has a knee at 1.885. A single span across it would sink into
 // the bulge there, so tall strips are bent with the body.
 const stripe=(mat,l,r,b,t,d=.008)=>b<1.885&&t>1.885?m.surface(mat,(x,z)=>F(x,z,d),[l,r],[b,1.885,t],reverse):
  m.patch(mat,F,l,r,b,t,d,0,1,1,reverse);
 steel(x0,x1,base,1.117);
 steel(x0,x1,3.087,eave);
 const hi=s.scheme.filter(k=>k[0]>3.);
 localBands(m,{...s,scheme:hi},F,x0,lead&&!s.quarter?(whiteCab?8.045:s.crew-.391):x1,.007,reverse);
 for(let i=0;i<=doors.length;i++){
  const l=i?doors[i-1]+.656:x0,r=i===doors.length?x1:doors[i]-.656;
  const cab=lead&&i===doors.length;
  const end=i===0||i===doors.length;
  const small=s.jnr;
  const b=cab?(urara?2.074:small?2.071:2.022):high?1.978:s.legacy?1.924:1.942,t=cab?(urara?2.917:2.969):small?2.888:2.973;
  const eastWidth=end?.718:lead&&i===doors.length-1?.725:2.068;
  const margin=east?Math.max(.135,(r-l-eastWidth)*.5):end?(tokai?.148:.217):urara?.837:high?.783:whiteCab?.712:airport?.104:s.legacy?.183:s.windows===4?.293:.39;
  const cabGlass=urara?.18:small?.176:whiteCab?.194:high?.172:.214;
  const left=cab?s.crew-cabGlass:urara&&end?l+(i===0?.26:.835):l+margin+(i===0&&!east?.044:0);
  const right=cab?s.crew+cabGlass:urara&&end?r-(i===0?.835:.26):r-margin;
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
   steel(l,r,1.117,3.087);
   if(wc&&m.mid){
    stripe('grill',l+.37,r-.31,2.272,2.477);
    for(let k=0;k<5;k++)stripe('steel',l+.37,r-.31,2.28+k*.04,2.291+k*.04,.014);
   }
  }else{
   const oldBay=cab&&small;
   if(!oldBay){steel(l,r,1.117,b);steel(l,r,t,3.087);}
   const frontEnd=s.crew-.662,dx=frontEnd-l;
   const separate=small||high||kinOf(s)==='G211'||kinOf(s)==='U227'||airport;
   const row=(x,y,n)=>{
    if(east){
     // One continuous rounded opening. A narrow lite in the bay next
     // to the fourth entrance replaces the two equal saloon windows.
     localBay(m,s,F,a,x,y,b,t,1);
     if(y-x>1.6)for(const k of [.37,.65]){
      const u=mix(x,y,k);
      stripe('seal',u-.018,u+.018,b,t,.016);
      if(m.mid)stripe('satin',u-.009,u+.009,b,t,.024);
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
    if(high && n===3){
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
    const p=(y-x)/n,gap=high?.167:small?.161:kinOf(s)==='G211'?.103:.083;
    for(let j=0;j<n;j++){
     const l=x+p*j,r=x+p*(j+1);
     steel(l,l+gap*.5,b,t);steel(r-gap*.5,r,b,t);
     localBay(m,s,F,a,l+gap*.5,r-gap*.5,b,t,1);
    }
   };
   if(cab&&(urara||whiteCab||high||kinOf(s)==='Y205'||s.design==='east')){
    steel(l,left,b,t);
   }else if(cab && kinOf(s)==='G211'){
    const cut=l+.593;
    steel(l,l+.109,b,t);localBay(m,s,F,a,l+.109,cut-.047,b,t,1);
    steel(cut-.047,cut+.047,b,t);localBay(m,s,F,a,cut+.047,frontEnd,b,t,1);
    steel(frontEnd,left,b,t);
   }else if(cab&&small){
    // A narrow pocket light beside the doorway, plus a taller unit sash.
    const p=l+.555,last=Math.min(driverBay?s.crew-.464:frontEnd,p+.144+(s.splitSash?.747:.772));
    const lo=1.924,hi=2.888;
    steel(l,last,1.117,lo);steel(l,last,hi,3.087);
    steel(l,l+.143,lo,hi);localBay(m,s,F,a,l+.143,p,lo,hi,1);
    steel(p,p+.144,lo,hi);localBay(m,s,F,a,p+.144,last,lo,hi,1);
    steel(last,left,1.117,3.087);
    steel(left,r,1.117,b);steel(left,r,t,3.087);
   }else if(cab&&dx>.624){
    const u=l+.207;
    steel(l,u,b,t);steel(frontEnd,left,b,t);
    row(u,frontEnd,small&&dx>1.025?2:1);
   }else steel(l,left,b,t);
   if(cab && s.quarter){
    // Cut the quarter light through both the exterior and the lining.
    const [x,y,lo,hi]=s.quarter;
    if(!(right<x && x<y && y<r && b<=lo && lo<hi && hi<=t))throw Error('cab corner '+kinOf(s));
    steel(right,x,b,t);steel(y,r,b,t);steel(x,y,b,lo);steel(x,y,hi,t);
    localBay(m,s,F,a,x,y,lo,hi,1,true,false,true);
   }else steel(right,r,b,t);
   if(cab)localBay(m,s,F,a,left,right,b,t,1,true);
   else if(s.splitSash && end && right-left>1.38){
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
  if(cab&&urara)uraraPanel(m,s,a,F,l+.098,s.crew-.451);
  else localBands(m,{...s,scheme:s.scheme.filter(k=>k[0]<3.)},F,l,cab&&!whiteCab?s.crew-.376:r,.011,reverse);
  if(s.ridge){
   const rise=x=>myoko(x)+(lead?.27*smooth(map(x,7.3,9.1)):0);
   m.part='livery';
   m.ribbon('white',F,samples(l,r,Math.max(2,Math.round((r-l)*m.L(9,5,2)))),x=>[x,s.base+.02],x=>[x,rise(x)],.012,reverse,paintB3(s.ridge));
  }
  if(cab&&s.quarter){
   localBands(m,{...s,scheme:s.scheme.filter(v=>v[0]<3.)},F,s.crew+.379,r,.011,reverse);
   if(east)localBands(m,{...s,scheme:s.scheme.filter(v=>v[0]<3.)},F,s.crew-.274,s.crew+.274,.013,reverse);
  }
  if(cab){
   const x=s.crew,half=small?.274:urara?.279:high?.287:whiteCab?.311:.331;
   m.part='cab-access';
   for(const sign of both){
    const u=x+sign*half;
    stripe('satin',u-.02,u+.02,1.147,3.081,.016);
    stripe('seam',u-sign*.022-.006,u-sign*.022+.006,1.147,3.081,.019);
    if(m.mid){
     const v=x+sign*(half+.051);
     m.rod('polish',F(v,1.375,.069),F(v,2.306,.054),.016,5);
     for(const z of [1.375,2.306])m.rod('steel',F(v,z,.009),F(v,z,.077),.013,5);
    }
   }
   stripe('seam',x-half,x+half,1.132,1.155,.014);
   stripe('seam',x-half,x+half,3.068,3.091,.014);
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
   if(m.mid)m.box('cast',x,a*(s.half-.05),.79,.733,.168,.054);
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
   if(i===1 && (!small||s.splitSash&&!lead) && kinOf(s)!=='Y205'){
    const x=l+(r-l)*.5;
    stripe('seal',x-.469,x+.469,3.095,3.273,.024);
    stripe('screen',x-.447,x+.447,3.109,3.259,.026);
    if(m.near)for(let j=0;j<5;j++)stripe(j===0?'jade':'matrix',x-.406+j*.143,x-.31+j*.143,3.162,3.21,.032);
   }
  }
 }
 for(const d of doors){
  m.part='entrance';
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
  stripe('satin',d-.7,d+.7,3.066,3.112,.012);
  stripe('seam',d-.655,d+.655,3.058,3.07,.014);
  stripe('satin',d-.695,d+.695,1.092,1.127,.018);
  stripe('edge',d-.678,d+.678,1.058,1.092,.008);
  for(const b of both){
   const x=d+b*.658;
   stripe('satin',x+b*.021-.024,x+b*.021+.024,1.112,3.085,.012);
   stripe('seam',x-b*.004-.006,x-b*.004+.006,1.112,3.075,.014);
   if(m.mid){
    m.surface('satin',(v,z)=>F(x,z,v),[-.117,.011],[1.112,1.885,3.078],(b===1)!==reverse);
    if(m.near){
     if(urara){
      for(let j=0;j<=15;j++)m.rod('tin',F(x+b*.023,1.182+j*.121,.012),F(x+b*.023,1.182+j*.121,.021),.005,5);
      continue;
     }
     if(s.jnr)continue;
     stripe('steel',x+b*.074-.037,x+b*.074+.037,2.023,2.176,.018);
     stripe('gold',x+b*.074-.026,x+b*.074+.026,2.083,2.128,.023);
    }
   }
  }
  if(m.mid){
   m.box('edge',d,a*(s.half-.145),1.099,1.386,.202,.033);
   m.box('rubber',d,a*(s.half-.112),3.110,1.436,.184,.076);
  }
 }
}
function branchLeaf(m,s){
 m.part='door-leaf';
 const F=(x,z,d)=>[x,radiusAt(s,z)-s.half-.032+d,z];
 const b=s.legacy?1.932:kinOf(s)==='U227'?1.968:1.907,t=s.jnr?2.879:s.legacy?2.831:kinOf(s)==='U227'?2.943:2.926;
 const panel=(l,r,z,y,mat=kinOf(s)==='G315'?'inox':s.body,d=0,tint=s.tone)=>{
  const h=z<1.885&&y>1.885?[z,1.885,y]:[z,y];
  m.surface(mat,(x,u)=>F(x,u,d),[l,r],h,true,true,tint);
  if(d===0&&mat===s.body)(s.zones||[]).forEach(([lo,hi,c,where],i)=>{
   const p=Math.max(z,lo),q=Math.min(y,hi);
   if(!where&&q-p>.001)m.patch('white',F,l,r,p,q,.003+.0012*i,0,1,2,true,c);
  });
  if(m.mid&&d===0)m.surface('frost',(x,u)=>F(x,u,-.045),[l,r],h);
 };
 panel(-.325,.325,1.115,b);panel(-.325,.325,t,3.089);
 for(const dir of both){
  panel(.271*dir-.054,.271*dir+.054,b,t);
  const x=.316*dir;
  panel(x-.008,x+.008,1.122,3.083,'seal',.006,null);
  m.surface('edge',(d,z)=>F(dir*.324,z,d),[-.041,0],[1.115,1.885,3.081],dir>0);
 }
 localBay(m,s,F,1,-.217,.217,b,t,1,false,true);
 if(m.mid){
  m.part='door-lining';
  const trim=(l,r,z,t,mat,d=.05)=>m.patch(mat,F,l,r,z,t,-d,0,1,1,false);
  for(const a of both){
   trim(a*.315-.009,a*.315+.009,1.12,3.081,'gunmetal',.059);
   if(m.near)trim(a*.298-.007,a*.298+.007,1.143,3.076,'satin',.057);
  }
  trim(-.302,.302,1.123,1.259,'tin',.055);
  trim(-.302,.302,1.249,1.264,'edge',.061);
  if(m.near){
   trim(-.115,.115,2.13,2.2,'seal',.056);
   trim(-.11,.11,2.134,2.196,'frost',.06);
   trim(-.107,.107,2.172,2.194,'marker',.061);
   trim(-.078,.078,2.146,2.154,'sblue',.062);
  }
 }
 localBands(m,s,F,-.315,.315,.009,true,true);
 if(m.mid){
  panel(-.313,.313,1.128,1.145,'satin',.011,null);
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
