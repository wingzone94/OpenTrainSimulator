// Side sheeting ends at every actual opening. Each door leaf has its own
// pivot so both the windows and the interior finish move with it.
function localBands(m,s,F,l,r,d,reverse,door=false){
 m.part='livery';
 const uncovered=door && ['G313','G211','G315','N233','Y233','Y205','U223','U227','A131'].includes(s.id);
 if(uncovered||r<=l)return;
 for(const [b,t,tint] of s.scheme){
  m.patch('white',F,l,r,b,t,d,0,1,1,reverse,tint);
 }
 if(s.id==='U223' && s.scheme.length && s.scheme[0][0]<2){
  // Vertical blue-white fade of the original Kansai Airport cars. Sample
  // in linear colour so that even the last LOD retains the pale lower edge.
  m.part='airport-gradient';
  const tint=['f4f6f5','a1bbd4','6892bc','2b5991','233e68'].map(paintB3);
  m.surface('white',(x,z)=>F(x,z,d+.003),[l,r],[1.44,1.509,1.58,1.662,1.719],
    reverse,true,(_,j)=>tint[j]);
 }
}
function localBay(m,s,F,a,l,r,b,t,lights,crew=false,leaf=false){
 const reverse=a>0,depth=crew?.017:.003;
 const mat=crew?'cabclear':'clear',gasket=s.legacy?'gunmetal':'seal';
 m.part=crew?'crew-window':'saloon-window';
 const edge=(x0,x1,z0,z1,k,d)=>m.patch(k,F,x0,x1,z0,z1,d,0,1,1,reverse);
 edge(l,r,b,t,mat,-.026);
 for(const v of [l,r]){
  edge(v-.023,v+.023,b-.014,t+.014,gasket,depth);
  if(m.mid){
   m.surface('edge',(d,z)=>F(v,z,d),[-.092,depth],[b,t],(v===l)!==reverse);
   if(m.near)edge(v-.01,v+.01,b,t,'satin',depth+.008);
  }
 }
 for(const z of [b,t]){
  edge(l-.02,r+.02,z-.023,z+.023,gasket,depth);
  if(m.mid){
   m.surface('liner',(x,d)=>F(x,z,d),[l,r],[-.094,depth],(z===t)!==reverse);
   if(m.near)edge(l,r,z-.006,z+.006,'tin',depth+.009);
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
  if(!crew && (s.id==='Y205'||s.splitSash) && r-l>.62){
   const z=mix(b,t,s.splitSash?.52:.61);
   strip(l,r,z-.025,z+.021,'satin');
   strip(l,r,z-.026,z-.016,'gunmetal',.002);
  }
  m.part=crew?'crew-window':'saloon-window';
 }
 if((s.id==='Y205'||s.splitSash)&&m.mid&&!crew&&r-l>.62){
  const h=mix(b,t,s.splitSash?.52:.61);
  edge(l+.01,r-.01,h-.014,h+.014,'polish',depth+.008);
  edge(l+.01,r-.01,h-.032,h-.014,'edge',depth+.007);
 }
 if(!crew && m.mid && s.id==='U227'){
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
function branchSide(m,s,a,x0,x1,lead){
 const F=flank(s,a),reverse=a>0;
 const eave=s.roof-crown(1),base=s.base,doors=lead?s.doors:s.midDoors;
 const high=s.id==='G315',airport=s.id==='U223';
 const bandEnd=lead?s.crew-.41:x1;
 const orange=high?paintB3('fa7418'):null;
 const steel=(l,r,b,t)=>{
  if(l>=r||b>=t)return;
  m.part='coachwork';
  const h=b<1.885&&t>1.885?[b,1.885,t]:[b,t];
  m.surface(s.body,(x,z)=>F(x,z,0),[l,r],h,reverse,true,([,,z])=>{
   const k=.67+.33*map(z,s.base,1.52)-.08*map(z,3.09,eave);
   return s.tone?s.tone.map(x=>x*k):[k,k,k];
  });
  // Clip the orange window band to each piece of the 315 body. Applying
  // it across a complete bay would paint the windows and open doorways.
  if(high && l<bandEnd && t>1.941 && b<3.027){
   m.part='window-band';
   m.patch('white',F,l,Math.min(r,bandEnd),Math.max(b,1.941),Math.min(t,3.027),.005,0,1,1,reverse,orange);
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
 const stripe=(mat,l,r,b,t,d=.008)=>m.patch(mat,F,l,r,b,t,d,0,1,1,reverse);
 steel(x0,x1,base,1.117);
 steel(x0,x1,3.087,eave);
 const hi=s.scheme.filter(k=>k[0]>3.);
 localBands(m,{...s,scheme:hi},F,x0,lead?s.crew-.391:x1,.007,reverse);
 for(let i=0;i<=doors.length;i++){
  const l=i?doors[i-1]+.656:x0,r=i===doors.length?x1:doors[i]-.656;
  const cab=lead&&i===doors.length;
  const end=i===0||i===doors.length;
  const small=s.jnr;
  const b=cab?2.022:high?1.978:s.legacy?1.924:1.942,t=cab?2.984:small?2.888:2.973;
  const margin=end?.217:high?.589:airport?.104:s.legacy?.183:s.windows===4?.293:.39;
  const left=cab?s.crew-.253:l+margin+(i===0?.044:0);
  const right=cab?s.crew+.253:r-margin;
  const wc=i===0&&a>0&&(s.splitSash?lead&&!s.back:
    s.back&&['U227','U223','G313','G315','A131'].includes(s.id));
  if(wc||right-left<.47){
   steel(l,r,1.117,3.087);
   if(wc&&m.mid){
    stripe('grill',l+.37,r-.31,2.272,2.477);
    for(let k=0;k<5;k++)stripe('steel',l+.37,r-.31,2.28+k*.04,2.291+k*.04,.014);
   }
  }else{
   steel(l,r,1.117,b);steel(l,r,t,3.087);
   const frontEnd=s.crew-.662,dx=frontEnd-l;
   const separate=small||high||s.id==='G211'||s.id==='U227'||airport;
   const row=(x,y,n)=>{
    if(n>1 && (airport||s.splitSash)){
     // Pocket lights directly beside the sliding doors. The central
     // pair is much wider and has a horizontal sash only on the D set.
     const pocket=airport?.545:.412,post=s.splitSash?.137:.095;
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
    const p=(y-x)/n,gap=high?.167:small?.161:s.id==='G211'?.103:.083;
    for(let j=0;j<n;j++){
     const l=x+p*j,r=x+p*(j+1);
     steel(l,l+gap*.5,b,t);steel(r-gap*.5,r,b,t);
     localBay(m,s,F,a,l+gap*.5,r-gap*.5,b,t,1);
    }
   };
   if(cab&&dx>.624){
    const u=l+.207;
    steel(l,u,b,t);steel(frontEnd,left,b,t);
    row(u,frontEnd,small&&dx>1.025?2:1);
   }else steel(l,left,b,t);
   steel(right,r,b,t);
   if(cab)localBay(m,s,F,a,left,right,b,t,1,true);
   else row(left,right,end?1:s.windows);
  }
  if(high){
   m.part='window-band';
   const edge=Math.min(r,bandEnd);
   m.patch('white',F,l,edge,1.817,1.942,.009,0,1,1,reverse);
   stripe('bright',l,edge,1.797,1.819,.006);
   stripe('satin',l,edge,3.028,3.044,.008);
  }
  localBands(m,{...s,scheme:s.scheme.filter(k=>k[0]<3.)},F,l,cab?s.crew-.376:r,.011,reverse);
  if(cab){
   const x=s.crew;
   m.part='cab-access';
   for(const sign of both){
    const u=x+sign*.351;
    stripe('rubber',u-.013,u+.013,1.147,3.081,.019);
    if(m.mid){
     const v=x+sign*.409;
     m.rod('polish',F(v,1.375,.069),F(v,2.306,.054),.016,5);
     for(const z of [1.375,2.306])m.rod('steel',F(v,z,.009),F(v,z,.077),.013,5);
    }
   }
   stripe('seam',x-.348,x+.348,1.132,1.155,.014);
   stripe('seam',x-.348,x+.348,3.068,3.091,.014);
   if(s.id==='Y233'&&m.near){
    m.part='crew-door-mark';
    const G=(u,z,depth)=>F(x-.775-a*u,z,depth);
    lettering(m,G,'H006',0,3.017,.265,.058,.022,'frost');
   }
   stripe('gunmetal',x+.136,x+.267,1.716,1.821,.017);
   stripe('tin',x+.155,x+.259,1.759,1.785,.028);
   if(m.mid)m.box('cast',x,a*(s.half-.05),.79,.733,.168,.054);
  }
  if(m.mid){
   const old=s.id==='Y205'||s.id==='G211';
   if(old)for(const z of [1.151,1.204,1.256,1.311,1.366,1.882,3.015,3.057]){
    stripe('edge',l,r,z,z+.008,.003);
    stripe('satin',l,r,z+.008,z+.016,.005);
    if(s.id==='Y205'&&m.near){
     m.surface('aluminium',(x,v)=>F(x,z+.008+.01*v,.006+.011*sin(pi*v)),[l,r],[0,.5,1],reverse);
    }
   }
   stripe(s.paint?'ochre':'polish',l,r,base+.036,base+.057,.003);
   if(i===1 && (!small||s.splitSash&&!lead) && s.id!=='Y205'){
    const x=l+(r-l)*.5;
    stripe('seal',x-.469,x+.469,3.095,3.273,.024);
    stripe('screen',x-.447,x+.447,3.109,3.259,.026);
    if(m.near)for(let j=0;j<5;j++)stripe(j===0?'jade':'matrix',x-.406+j*.143,x-.31+j*.143,3.162,3.21,.032);
   }
  }
 }
 for(const d of doors){
  m.part='entrance';
  if(s.id==='U227'){
   m.patch('white',F,d-.817,d+.817,3.101,eave,.019,0,2,3,reverse,paintB3('ef897b'));
   for(const b of both){
    const c=d+b*.749;
    m.patch('white',F,c-.072,c+.072,1.186,3.114,.019,0,1,7,reverse,paintB3('f39489'));
    m.patch('white',F,c-.073,c+.073,1.662,1.714,.025,0,1,2,reverse,paintB3('f6c281'));
   }
  }else if(high && m.mid){
   const x=d+.761;
   stripe('indigo',x-.082,x+.082,2.818,3.021,.02);
   stripe('frost',x-.031,x+.031,2.859,2.987,.024);
  }else if(s.splitSash && m.mid){
   const x=d+.726;
   stripe('steel',x-.044,x+.044,2.152,2.304,.023);
   stripe('jade',x-.025,x+.025,2.191,2.249,.031);
  }
  stripe('rubber',d-.69,d+.69,3.062,3.105,.012);
  stripe('satin',d-.695,d+.695,1.092,1.127,.018);
  stripe('edge',d-.678,d+.678,1.058,1.092,.008);
  for(const b of both){
   const x=d+b*.658;
   stripe('seal',x-.021,x+.021,1.112,3.085,.012);
   if(m.mid){
    m.surface('satin',(v,z)=>F(x,z,v),[-.117,.011],[1.112,1.885,3.078],(b===1)!==reverse);
    if(m.near){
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
 const b=s.legacy?1.932:1.907,t=s.legacy?2.831:2.926;
 const panel=(l,r,z,y,mat=s.id==='G315'?'inox':s.body,d=0,tint=s.tone)=>{
  const h=z<1.885&&y>1.885?[z,1.885,y]:[z,y];
  m.surface(mat,(x,u)=>F(x,u,d),[l,r],h,true,true,tint);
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
  panel(-.108,.108,2.138,2.195,'frost',.014,null);
  panel(-.091,.091,2.163,2.177,'tky',.016,null);
  if(s.legacy)panel(-.152,.152,b-.197,b-.152,'steel',.016,null);
 }
}
