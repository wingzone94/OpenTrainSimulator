// Distinct door apertures and pilots for the new driving vehicles. The
// photographic envelope is shared by the travelling train and its return.
function serviceBox(m,F,u,z,w,h,text,tint){
 m.patch('rubber',F,u-w/2-.012,u+w/2+.012,z-h/2-.011,z+h/2+.011,.091,.036,6,3);
 m.patch('ivory',F,u-w/2,u+w/2,z-h/2,z+h/2,.097,.028,6,3);
 if(m.mid)lettering(m,F,text,u,z,w*.71,h*.67,.104,tint||'panel');
}
function localMoulding(m,F,s){
 const T=s.id,old=T==='U113',flat=T==='G211',west=T==='U223'||T==='U227',high=T==='G315',boso=T==='A131';
 const blue=west||high||boso,peach=T==='U227';
 const w=old?.457:flat?.436:boso?.462:peach?.434:.405;
 const b=boso?.989:1.107,t=old?3.136:high?3.19:boso?3.236:flat?3.138:3.193;
 const mat=old?'white':boso?'rubber':flat||blue?'steel':'satin';
 const d=.069;
 m.part='gangway-surround';
 m.patch('shade',F,-w-.012,w+.012,b-.024,t+.017,d,.085,8,7);
 m.patch(mat,F,-w,w,b,t,d+.012,.075,9,7,false,old?s.tone:null);
 const inset=old?.046:boso?.044:.035;
 const l=w-inset;
 m.patch(flat?'satin':old||high||!blue?'white':boso?'panel':'edge',F,-l,l,b+.033,t-.039,d+.018,.057,9,7,false,s.tone);
 const [L,R,B,H]=s.frontWindows[1];
 const lb=old?-.35:L-.045;
 m.patch('seal',F,lb-.027,-lb+.027,B-.062,H+.087,.096,.071,7,5);
 m.patch('windscreen',F,lb,-lb,B-.023,H+.047,.101,.061,7,5);
 if(!boso&&!flat&&!old){
  if(high){
   m.patch('shade',F,-l,l,1.891,2.141,.104,.016,6,2);
  }else if(west){
   m.patch('panel',F,-l,l,peach?2.149:1.989,3.183,.094,.045,8,6);
   m.patch('rubber2',F,-l+.036,l-.036,H+.071,H+.123,.109,.016,4,2);
  }
  const bands=high?[[1.573,1.605,'ed701c'],[1.647,1.681,'ed701c'],[1.728,1.87,'fb7422']]:
   peach?[[1.668,1.94,'e67879']]:west?[[1.689,1.73,'3564a3'],[1.73,1.852,'eee4cd']]:[[1.51,1.741,'f5791f']];
  for(const [b,t,tint] of bands)frontStripe(m,F,-l,l,b,t,tint,.115);
 }
 for(const a of both){
  const u=a*(w-.019);
  noseSeam(m,F,u,b+.069,t-.089,.113,old||boso?'rubber':west?'steel':'bright',.014);
  if(m.mid)for(const z of [1.267,1.804,2.343,3.031])washer(m,F,u,z,.129,.014,'steel');
 }
 if(m.mid){
  const h=old?2.083:peach?1.734:1.841;
  m.patch('steel',F,-l+.019,-l+.086,h-.024,h+.028,.126,.008,3,1);
  m.rod('polish',F(-l+.032,h,.137),F(-l+.142,h,.137),.011,6);
 }
 m.patch(old?'satin':'gunmetal',F,-w-.012,w+.012,b-.049,b+.028,.122,.008,6,2);
 if(west){
  m.patch('bright',F,-.307,.307,1.182,1.411,.129,.053,8,3);
  m.patch('steel',F,-.259,.259,1.275,1.363,.15,.032,6,2);
  if(m.mid)for(const a of both)washer(m,F,a*.246,1.217,.156,.022);
 }
 if(peach&&m.mid)lettering(m,F,'URARA',0,1.727,.331,.053,.129,'white');
}
function pilot3(m,s){
 const T=s.id,old=T==='U113',flat=T==='G211',peach=T==='U227',boso=T==='A131',high=T==='G315';
 const west=peach||T==='U223';
 const x=old?9.592:high?9.643:peach?9.744:9.686;
 const W=old?1.232:flat?1.234:1.357;
 const cut=old?.594:flat?.493:.406;
 const B=old?.309:flat?.274:peach?.232:.255;
 const gap=peach?.464:old?.422:flat?.622:high?.546:.527;
 const top=s.base+.016;
 const mat=old?'satin':peach||high?'satin':'edge';
 const F=(u,z,d=0)=>{
  const q=abs(u/W),k=map(z,B,top);
  const down=old||flat?0:high?.232*map(q,.61,1)**1.36:.057*q*q;
  return [x-.081*(1-k)**2-.079*q*q-cornerOffset(W,.113,u)+d,
   u*(1-(old?.013:flat?.059:.068)*(1-k)**2),z+down*(1-k)];
 };
 m.part='pilot';
 const U=samples(-pi/2,pi/2,m.L(28,18,10)).map(u=>W*sin(u));
 const span=z=>boso?mix(.413,.77,map(z,.282,.92)):gap+(high?.119:flat?.091:.057)*map(z,.54,.677);
 // Dark tunnel and cheek returns behind the coupler. Deepen the top flange
 // to keep sky from cutting through when viewed from across a platform.
 m.box('well',x-.424,0,.713,.197,2*W-.363,.615);
 m.box('under',x-.358,0,top-.039,.277,W*2-.31,.112);
 if(!peach&&!boso&&!high){
  m.surface(mat,(u,z)=>F(u,z),U,[B,(B+cut)*.5,cut]);
  m.surface('under',(u,d)=>F(u,B,d),U,[-.178,.0]);
  m.surface('satin',(u,d)=>F(u,cut,d),U,[-.2,0],true);
 }
 const low=peach||boso||high?B:cut;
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
  }else if(high){
   for(const v of [.995,1.151])m.patch('tar',F,a*v-.05,a*v+.05,.845,.904,.014,.023,4,2);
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
 const high=s.id==='G315',flat=s.id==='G211',back=s.back;
 if(high){
  m.patch('shade',F,-1.2,1.2,3.133,3.549,.033,.159,24,5);
  m.patch('nightTrim',F,-.526,.526,3.138,3.551,.041,.013,8,4);
 }else if(!flat){
  m.part='lamps';
  m.patch('edge',F,-.297,.297,3.254,3.439,.042,.071,8,3);
  m.patch('gunmetal',F,-.271,.271,3.272,3.422,.059,.063,7,3);
  for(const a of both)lens(m,F,.104*a,3.345,.058,.078,back?'marker':'warm');
 }
 for(const a of both){
  const c=flat?.45:high?.427:.433;
  const edge=s.half-(flat?.006:high?.122:.012);
  const left=a<0?-edge:c,right=a<0?-c:edge;
  wingGlass(m,F,a,c,flat?1.398:high?1.345:1.307,high?1.976:flat?1.954:1.938,flat?3.566:high?3.093:3.055,flat?'gunmetal':'seal',.101,.107);
  if(flat){
   m.patch('panel',F,a*.927-.441,a*.927+.441,3.105,3.531,.051,.064,10,6);
   if(a<0&&m.mid)m.patch('rubber2',F,-1.332,-.511,3.103,3.528,.057,.069,9,5);
   for(const [b,t,hue] of s.scheme.filter(p=>p[0]<3))frontStripe(m,F,left,right,b,t,hue,.052);
   m.patch('satin',F,a*.934-.251,a*.934+.251,1.183,1.24,.051,.023,7,2);
   m.part='lamps';
   m.patch('edge',F,a*.924-.277,a*.924+.277,1.561,1.817,.063,.041,8,3);
   m.patch('satin',F,a*.924-.252,a*.924+.252,1.583,1.796,.074,.031,7,2);
   lens(m,F,a*.799,1.695,.094,.102,back?'marker':'warm');
   lens(m,F,a*1.043,1.695,.067,.103,back?'tail':'redglass');
  }else if(high){
   for(const [b,t,d] of [[1.573,1.605,.096],[1.646,1.684,.052],[1.728,1.871,0]]){
    const reach=z=>edge-d+.211*(z-t);
    frontStripe(m,F,a<0?z=>-reach(z):left,a<0?right:reach,b,t,'fa6f15',.061);
   }
   m.part='lamps';
   m.patch('rubber',F,a*.937-.253,a*.937+.253,1.526,1.763,.091,.113,9,3);
   m.patch('shade',F,a*.937-.23,a*.937+.23,1.543,1.749,.105,.096,8,3);
   lens(m,F,a*1.048,1.644,.072,.129,back?'marker':'beam');
   lens(m,F,a*.835,1.644,.057,.129,back?'tail':'unlit');
  }else{
   frontStripe(m,F,left,right,1.51,1.742,'f57622',.054);
   m.part='lamps';
   m.patch('rubber2',F,.913*a-.269,.913*a+.269,1.52,1.734,.066,.036,9,3);
   m.patch('tar',F,.913*a-.255,.913*a+.255,1.535,1.716,.081,.03,9,3);
   lens(m,F,.766*a,1.626,.077,.1,back?'marker':'warm');
   lens(m,F,.922*a,1.626,.068,.103,back?'unlit':'beam');
   lens(m,F,1.081*a,1.626,.059,.103,back?'tail':'redglass');
   m.patch('bright',F,a*.952-.323,a*.952+.323,1.075,1.154,.048,.037,8,3);
   m.patch('white',F,a*.952-.31,a*.952+.31,1.089,1.158,.056,.031,9,2);
  }
 }
 localMoulding(m,F,s);
 if(flat)localSign(m,s);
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
 const old=s.id==='U113',peach=s.id==='U227',back=s.back;
 if(!old)m.patch('panel',F,peach?-1.374:-1.313,peach?1.374:1.313,peach?2.124:1.982,3.577,.029,[.109,.244],32,12);
 for(const a of both){
  if(old){
   wingGlass(m,F,a,.482,1.41,2.368,3.017,'rubber',.044,.071);
   m.part='lamps';
   lens(m,F,.966*a,2.004,.107,.082,back?'marker':'warm');
   lens(m,F,.966*a,1.533,.077,.069,back?'tail':'marker');
   m.patch('white',F,.629*a-.107,.629*a+.107,1.891,2.12,.074,.106,7,5,false,paintB3('e29b27'));
   m.patch('white',F,.629*a-.097,.629*a+.097,1.911,2.107,.091,.094,7,5,false,s.tone);
   for(const [z,c,l] of [[1.247,.958,.599],[1.594,.586,.204],[2.247,.885,.583]]){
    m.patch('edge',F,a*c-l/2,a*c+l/2,z-.021,z+.004,.052,.009,8,2);
    m.patch('white',F,a*c-l/2,a*c+l/2,z,z+.031,.071,.012,8,2,false,s.tone);
   }
   if(m.mid)m.rod('polish',F(a*.513,3.161,.047),F(a*.196,3.161,.103),.015,6);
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
  }else{
   const l=a>0?.403:-1.461,r=a>0?1.461:-.403;
   for(const [b,t,tint] of [[1.669,1.712,'426ca3'],[1.712,1.839,'f8e8ca'],[1.841,1.871,'826142']])frontStripe(m,F,l,r,b,t,tint,.042);
   m.part='lamps';
   m.patch('satin',F,a*.889-.328,a*.889+.328,1.257,1.615,.049,.05,8,3);
   m.patch('rubber2',F,a*.889-.28,a*.889+.28,1.346,1.567,.066,.049,10,3);
   for(let i=0;i<3;i++)lens(m,F,a*(.726+i*.158),1.462,.071,.091,back?(i===2?'tail':'marker'):i===0?'warm':i===1?'beam':'unlit');
   m.patch('edge',F,a*.919-.29,a*.919+.29,1.177,1.224,.081,.014,9,2);
   m.patch('polish',F,a*.919-.29,a*.919+.29,1.197,1.227,.096,.009,9,2);
  }
 }
 localMoulding(m,F,s);
 if(old)localSign(m,s);
 else if(peach)flange(m,F,s.half-.103,.994,1.076,'bright',.071,.015);
}
