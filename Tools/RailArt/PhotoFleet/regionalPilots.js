// Distinct door apertures and pilots for the new driving vehicles. The
// photographic envelope is shared by the travelling train and its return.
function serviceBox(m,F,u,z,w,h,text,tint){
 m.patch('rubber',F,u-w/2-.012,u+w/2+.012,z-h/2-.011,z+h/2+.011,.091,.036,6,3);
 m.patch('ivory',F,u-w/2,u+w/2,z-h/2,z+h/2,.097,.028,6,3);
 if(m.mid)lettering(m,F,text,u,z,w*.71,h*.67,.104,tint||'panel');
}
function localMoulding(m,F,s){
 const T=s.id,old=s.jnr,flat=T==='G211',boso=T==='A131',peach=T==='U227';
 const w=old?.457:flat?.436:boso?.462:.434;
 const b=boso?.989:1.107,t=old?3.136:boso?3.236:flat?3.138:3.193;
 const mat=old?'white':boso?'rubber':'steel';
 const d=.069;
 m.part='gangway-surround';
 m.patch('shade',F,-w-.012,w+.012,b-.024,t+.017,d,.085,8,7);
 m.patch(mat,F,-w,w,b,t,d+.012,.075,9,7,false,old?s.tone:null);
 const inset=old?.046:boso?.044:.035;
 const l=w-inset;
 m.patch(flat?'satin':old?'white':boso?'panel':'edge',F,-l,l,b+.033,t-.039,d+.018,.057,9,7,false,s.tone);
 const [L,,B,H]=s.frontWindows[1];
 const lb=old&&!s.splitSash?-.35:L-.045;
 m.patch('seal',F,lb-.027,-lb+.027,B-.062,H+.087,.096,.071,7,5);
 m.patch('windscreen',F,lb,-lb,B-.023,H+.047,.101,.061,7,5);
 if(peach){
  m.patch('panel',F,-l,l,2.149,3.183,.094,.045,8,6);
  m.patch('rubber2',F,-l+.036,l-.036,H+.071,H+.123,.109,.016,4,2);
  frontStripe(m,F,-l,l,1.668,1.94,'e67879',.115);
 }
 if(old && s.splitSash && !s.back){
  cabRim(m,F,.475,1.136,3.159,.068,[
   ['rubber2',0,.073,.024,.108],['seal',.024,.108,.046,.132],
   ['steel',.046,.132,.06,.144],['rubber',.06,.144,.083,.108]
  ]);
  m.part='bridge-plate';
  m.patch('steel',F,-.367,.367,1.166,1.378,.127,.026,9,3);
  m.patch('satin',F,-.352,.352,1.189,1.369,.133,.017,8,3);
  if(m.mid)for(const a of both)m.box('edge',F(a*.231,1.178,.153)[0],a*.231,1.178,.041,.119,.039);
 }
 for(const a of both){
  const u=a*(w-.019);
  noseSeam(m,F,u,b+.069,t-.089,.113,old||boso?'rubber':peach?'steel':'bright',.014);
  if(m.mid)for(const z of [1.267,1.804,2.343,3.031])washer(m,F,u,z,.129,.014,'steel');
 }
 if(m.mid){
  const h=old?2.083:peach?1.734:1.841;
  m.patch('steel',F,-l+.019,-l+.086,h-.024,h+.028,.126,.008,3,1);
  m.rod('polish',F(-l+.032,h,.137),F(-l+.142,h,.137),.011,6);
 }
 m.patch(old?'satin':'gunmetal',F,-w-.012,w+.012,b-.049,b+.028,.122,.008,6,2);
 if(peach){
  m.patch('bright',F,-.307,.307,1.182,1.411,.129,.053,8,3);
  m.patch('steel',F,-.259,.259,1.275,1.363,.15,.032,6,2);
  if(m.mid)for(const a of both)washer(m,F,a*.246,1.217,.156,.022);
 }
 if(peach&&m.mid)lettering(m,F,'URARA',0,1.727,.331,.053,.129,'white');
}
function pilot3(m,s){
 const T=s.id,old=s.jnr,flat=T==='G211',peach=T==='U227',boso=T==='A131';
 const x=old?9.592:peach?9.744:9.686;
 const W=old?1.232:flat?1.234:1.357;
 const cut=old?.594:flat?.493:.406;
 const B=old?.309:flat?.274:peach?.232:.255;
 const gap=peach?.464:old?.422:flat?.622:.527;
 const top=s.base+.016;
 const mat=old||peach?'satin':T==='U223'?'aluminium':'edge';
 const F=(u,z,d=0)=>{
  const q=abs(u/W),k=map(z,B,top);
  const down=old||flat?0:.057*q*q;
  return [x-.081*(1-k)**2-.079*q*q-cornerOffset(W,.113,u)+d,
   u*(1-(old?.013:flat?.059:.068)*(1-k)**2),z+down*(1-k)];
 };
 m.part='pilot';
 const U=samples(-pi/2,pi/2,m.L(28,18,10)).map(u=>W*sin(u));
 const span=z=>boso?mix(.413,.77,map(z,.282,.92)):gap+(flat?.091:.057)*map(z,.54,.677);
 // Dark tunnel and cheek returns behind the coupler. Deepen the top flange
 // to keep sky from cutting through when viewed from across a platform.
 m.box('well',x-.424,0,.713,.197,2*W-.363,.615);
 m.box('under',x-.358,0,top-.039,.277,W*2-.31,.112);
 if(!peach&&!boso){
  m.surface(mat,(u,z)=>F(u,z),U,[B,(B+cut)*.5,cut]);
  m.surface('under',(u,d)=>F(u,B,d),U,[-.178,.0]);
  m.surface('satin',(u,d)=>F(u,cut,d),U,[-.2,0],true);
 }
 const low=peach||boso?B:cut;
 const rows=Array.from(new Set([low,...[.527,.542,.664,.686,.909].filter(v=>v>low),top])).sort((a,b)=>a-b);
 for(const a of both){
  m.surface(mat,(v,z)=>F(a*mix(span(z),W,v),z),cutline(0,1,m.L(13,8,5)).map(t=>sin(t*pi/2)),rows,a<0);
  m.surface('gunmetal',(v,z)=>F(a*span(z),z,-v),[0,.419],rows,a>0);
  m.surface(mat,(v,z)=>{const p=F(a*W,z);return [p[0]-v,p[1],p[2]+v*.149]},[0,.476,.979],[B,.599,top],a>0);
  m.surface('under',(v,u)=>F(u*a,top,-v),[0,.426],samples(gap,W,9),a>0);
  if(peach){
   const c=a*.892;
   m.patch('cast',F,c-.149,c+.149,.422,.97,.013,.024,4,2);
   m.patch(mat,F,c-.134,c+.134,.44,.976,.023,.018,4,3);
   m.path('tar',[[x+.01,a*.464,.938],[x+.012,a*.454,.664],[x+.032,a*.362,.605],[x+.046,a*.308,.652],[x+.125,a*.229,.808]],.033,5);
  }else if(old){
   for(const v of [.697,.995]){
    m.patch('under',F,a*v-.128,a*v+.128,.531,.997,.017,.017,4,2);
    m.panel('cast',0,x+.018,a*v,.796,.189,.309,.018,.132);
    if(m.mid){
     m.rod('steel',[x+.014,a*v,.768],[x+.175,a*v,.768],.073,m.sides);
     m.rod('tin',[x+.165,a*v,.768],[x+.199,a*v,.768],.058,m.sides);
     m.path('tar',[[x+.074,a*v,.753],[x+.018,a*v,.595],[x-.054,a*v,.421]],.019,5);
    }
   }
  }
 }
 coupling(m,9.964,.843,false,s.back);
 if(!old){
  m.panel('gunmetal',0,9.692,0,.549,.481,.254,.037,.527);
  m.panel('steel',0,9.953,0,.568,.401,.181,.03,.046);
  if(m.mid)for(const z of [.486,.618])m.box('satin',9.977,0,z,.041,.383,.013);
 }
}
function wingGlass(m,F,a,l,r,b,t,border='seal',rb=.092,rt=.076){
 const mid=(l+r)/2*a,w=(r-l)/2;
 m.part='screen-frame';
 m.patch(border,F,mid-w,mid+w,b,t,.034,[rb,rt],11,7);
 m.patch('windscreen',F,mid-w+.033,mid+w-.033,b+.036,t-.029,.05,[Math.max(.01,rb-.024),Math.max(.01,rt-.021)],11,7);
}
function localTokai(m,s,F){
 if(s.id==='G313')return face313(m,s,F);
 if(s.id==='G315')return face315(m,s,F);
 // 211 has a flat white mask, two distinct rectangular black windshields
 // and a metal passage door. The belt wraps into the side of each cheek.
 for(const a of both){
  wingGlass(m,F,a,.462,1.405,1.927,3.521,'rubber',.059,.106);
  m.patch('panel',F,a*.924-.441,a*.924+.441,3.086,3.465,.057,.064,10,4);
  if(m.mid){
   const v=a*.949;
   m.patch('edge',F,v-.259,v+.259,1.178,1.254,.049,.015,7,2);
   m.patch('satin',F,v-.24,v+.24,1.204,1.249,.059,.012,7,2);
  }
  const l=a>0?.431:-1.462,r=a>0?1.462:-.431;
  for(const [b,t,tint] of s.scheme.filter(d=>d[1]<2))frontStripe(m,F,l,r,b,t,tint,.057);
  m.part='lamps';
  m.patch('shade',F,a*.92-.279,a*.92+.279,1.557,1.822,.064,.039,9,3);
  m.patch('satin',F,a*.92-.252,a*.92+.252,1.583,1.796,.074,.031,7,2);
  lens(m,F,a*.799,1.695,.094,.102,s.back?'marker':'warm');
  lens(m,F,a*1.043,1.695,.067,.103,s.back?'tail':'redglass');
 }
 localMoulding(m,F,s);
 localSign(m,s);
}
function localBoso(m,s,F){
 const w=z=>1.304+.075*map(z,1.251,3.31);
 m.patch('obsidian',F,z=>-w(z),w,1.247,3.552,.031,[.039,.224],31,12);
 for(const a of both){
  wingGlass(m,F,a,.489,1.309,1.884,3.47,'shade',.055,.198);
  m.patch('panel',F,.906*a-.402,.906*a+.402,1.846,1.986,.057,.014,12,2);
  m.part='lamps';
  lens(m,F,a*1.065,3.253,.065,.088,s.back?'tail':'beam');
  if(m.mid)m.patch('screen',F,a*.902-.378,a*.902+.378,1.829,1.846,.067,.007,9,1);
  m.part='dot-pattern';
  for(let j=0;j<4;j++){
   const n=4+(j%2);
   for(let i=0;i<n;i++){
    const u=.546+.148*i+(j%2?0:.074)+.032*j;
    const z=1.451+.095*j;
    const tint=j===3?'ffde23':j===2&&i===0?'fbe238':(i+j)%2?'46a5d3':'74caed';
    m.patch('white',F,u*a-.04,u*a+.04,z-.039,z+.039,.069,.038,2,1,false,paintB3(tint));
   }
  }
 }
 localMoulding(m,F,s);
}
function localOkayama(m,s,F){
 if(s.id==='U223')return face223(m,s,F);
 const old=s.jnr,peach=s.id==='U227',back=s.back;
 if(!old)m.patch('panel',F,peach?-1.374:-1.313,peach?1.374:1.313,peach?2.124:1.982,3.577,.029,[.109,.244],32,12);
 for(const a of both){
  if(old){
   wingGlass(m,F,a,.482,1.41,2.368,3.017,'rubber',.044,.071);
   m.part='lamps';
   const x=(s.splitSash?1.043:.988)*a;
   lens(m,F,x,2.021,.11,.089,back?'marker':'warm');
   lens(m,F,x,1.513,.077,.069,back?'tail':'redglass');
   m.patch('white',F,.629*a-.107,.629*a+.107,1.891,2.12,.074,.106,7,5,false,paintB3('e29b27'));
   m.patch('white',F,.629*a-.097,.629*a+.097,1.911,2.107,.091,.094,7,5,false,s.tone);
   for(const [z,c,l] of [[1.247,.958,.599],[1.594,.586,.204],[2.247,.885,.583]]){
    m.patch('edge',F,a*c-l/2,a*c+l/2,z-.021,z+.004,.052,.009,8,2);
    m.patch('white',F,a*c-l/2,a*c+l/2,z,z+.031,.071,.012,8,2,false,s.tone);
   }
   m.part='typhon';
   if(s.splitSash){
    for(let j=-2;j<=2;j++){
     const w=.078-Math.abs(j)*.011;
     m.patch('gunmetal',F,.629*a-w,.629*a+w,1.998+j*.027,2.008+j*.027,.099,.004,3,1);
    }
   }
   if(m.mid){
    m.rod('polish',F(a*.513,3.161,.047),F(a*.196,3.161,.103),.015,6);
    for(const z of [1.733,2.277])m.rod('satin',F(.499*a,z,.067),F(.626*a,z,.11),.009,5);
   }
   continue;
  }
  wingGlass(m,F,a,peach?.475:.426,peach?1.386:1.328,peach?2.143:1.997,peach?3.506:3.416,'shade',peach?.028:.149,.192);
  if(peach){
   const q=z=>.519+.794*Math.sqrt(map(z,1.672,2.122));
   frontStripe(m,F,a<0?z=>-q(z):.415,a<0?-.415:q,1.672,2.131,'ef8586',.059);
   m.part='deflector';
   const w=a*1.301;
   m.patch('gunmetal',F,w-.049,w+.049,1.267,2.34,.078,.034,3,5);
   // Soft anti-fall wings on either side of the leading saloon.
   const X=[1.219,1.301,1.646,1.913,2.283,2.374];
   const edge=z=>.086+.153*Math.sin(Math.PI*map(z,1.219,2.374));
   const face=(v,z)=>F(w+v*.038,z,edge(z));
   m.surface('rubber2',face,[-1,1],X);
   for(const h of both)m.surface('rubber',(v,z)=>F(w+h*.038,z,mix(.019,edge(z),v)),[0,1],X,h>0);
   for(const z of [1.476,1.886,2.19])m.panel('steel',0,F(w,z,.028)[0],w,z,.134,.105,.016,.124);
   m.part='lamps';
   const G=(u,z,d)=>F(u,z+.321*(abs(u)-.844),d);
   m.patch('rubber',G,a*.862-.276,a*.862+.276,1.398,1.581,.073,.09,9,4);
   m.patch('shade',G,a*.862-.26,a*.862+.26,1.409,1.569,.089,.079,9,4);
   lens(m,G,a*.702,1.489,.053,.103,back?'marker':'warm');
   lens(m,G,a*.822,1.489,.069,.113,back?'marker':'beam');
   lens(m,G,a*.993,1.489,.048,.102,back?'tail':'unlit');
  }
 }
 localMoulding(m,F,s);
 if(old)localSign(m,s);
 else if(peach)flange(m,F,s.half-.103,.994,1.076,'bright',.071,.015);
}
