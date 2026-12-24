// Distinct door apertures and pilots for the new driving vehicles. The
// photographic envelope is shared by the travelling train and its return.
function serviceBox(m,F,u,z,w,h,text,tint){
 m.patch('rubber',F,u-w/2-.012,u+w/2+.012,z-h/2-.011,z+h/2+.011,.091,.036,6,3);
 m.patch('ivory',F,u-w/2,u+w/2,z-h/2,z+h/2,.097,.028,6,3);
 if(m.mid)lettering(m,F,text,u,z,w*.71,h*.67,.104,tint||'panel');
}
function localMoulding(m,F,s){
 const T=kinOf(s),old=s.jnr,flat=T==='G211',boso=T==='A131',peach=T==='U227';
 const w=old?.457:flat?.436:boso?.462:.434;
 const b=boso?.989:1.107,t=old?3.136:boso?3.236:flat?3.138:3.193;
 const mat=old?'white':boso?'rubber':'steel';
 const d=.069;
 m.part='gangway-surround';
 m.patch('shade',F,-w-.012,w+.012,b-.024,t+.017,d,.085,8,7);
 m.patch(s.face||s.id==='E127'?'satin':mat,F,-w,w,b,t,d+.012,.075,9,7,false,old?s.doorTint||s.tone:null);
 const inset=old?.046:boso?.044:.035;
 const l=w-inset;
 m.patch(flat||s.face||s.id==='E127'?'satin':old?'white':boso?'panel':peach?'bright':'edge',F,-l,l,b+.033,t-.039,d+.018,.057,9,7,false,s.doorTint||s.tone);
 const [L,,B,H]=s.frontWindows[1];
 const lb=old&&!s.splitSash?-.35:L-.045;
 m.patch('seal',F,lb-.027,-lb+.027,B-.062,H+.087,.096,.071,7,5);
 m.patch('windscreen',F,lb,-lb,B-.023,H+.047,.101,.061,7,5);
 if(peach){
  m.patch('panel',F,-l,l,2.149,3.183,.094,.045,8,6);
  m.patch('rubber2',F,-l+.036,l-.036,H+.071,H+.123,.109,.016,4,2);

 }
 if(old && !s.back){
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
}
// The lower valance on the original 0 series is open on both sides
// above the shallow sill. Leave the gear and the coupler cradle visible.
function hinenoSkirt(m,s){
 const F=(u,z,d=0)=>{
  const q=abs(u)/1.303,k=map(z,.267,.997);
  return [9.658-.094*q*q-.077*(1-k)**2-cornerOffset(1.311,.156,u)+d,
    u*(1-.098*(1-k)**2),z+.021*q*q];
 };
 m.part='valance';
 m.box('under',9.187,0,.767,.36,2.346,.673);
 m.box('well',9.322,0,.917,.182,2.662,.17);
 for(const a of both){
  const panel=(l,r,b,t,mat,depth=0)=>{
   const U=samples(l,r,m.L(12,7,4));
   m.surface(mat,(u,z)=>F(a*u,z,depth),U,[b,(b+t)*.5,t],a<0,true,
    ([,,z])=>.7+.27*map(z,b,t));
  };
  panel(.311,1.302,.268,.553,'satin');
  panel(.311,1.302,.548,.567,'steel',.003);
  panel(1.164,1.302,.552,.986,'satin');
  for(const [lo,hi] of [[.311,.369],[.822,.85]]){
   panel(lo,hi,.553,.966,'steel',-.069);
   m.surface('cast',(d,z)=>F(a*lo,z,d),[-.179,-.064],[.554,.961],a>0);
  }
  m.surface('steel',(d,u)=>F(a*u,.562,d),[-.237,0],samples(.313,1.281,9),a<0);
  m.surface('gunmetal',(d,z)=>F(a*1.167,z,d),[-.387,0],[.56,.975],a>0);
  m.surface('satin',(v,z)=>{const p=F(a*1.301,z);return [p[0]-v,p[1],p[2]+v*.158]},
    [0,.142,.407,.688],[.268,.53,.716,.983],a<0);
  if(m.mid){
   m.panel('cast',0,9.414,a*.529,.793,.16,.192,.015,.101);
   m.rod('tar',[9.466,a*.534,.792],[9.513,a*.534,.792],.056,9);
   m.path('tar',[[9.385,a*1.036,.944],[9.449,a*.987,.702],[9.475,a*.913,.612],[9.37,a*.767,.642]],.028,7);
   m.box('steel',9.429,a*.304,.746,.119,.362,.084);
  }
 }
 coupling(m,9.964,.843,false,s.back);
 m.panel('gunmetal',0,9.703,0,.557,.47,.223,.052,.402);
 m.panel('satin',0,9.916,0,.56,.387,.145,.03,.063);
}
function pilot3(m,s){
 if(kinOf(s)==='U223')return hinenoSkirt(m,s);
 const T=kinOf(s),old=s.jnr,flat=T==='G211',peach=T==='U227',boso=T==='A131';
 const x=old?9.652:peach?9.697:9.686;
 const W=old?1.232:flat?1.234:1.357;
 const cut=old?.594:flat?.493:.406;
 const B=old?.309:flat?.274:peach?.232:.255;
 const gap=peach?.464:old?.422:flat?.622:.527;
 const top=s.base+.016;
 const dye=s.skirtTint,mat=dye?'white':old||peach||flat?'satin':s.face||s.ridge?'gunmetal':'edge';
 const shade=z=>{const k=.74+.19*map(z,B,B+.124)-.16*map(z,.879,top);return dye?dye.map(c=>c*k):k};
 const F=(u,z,d=0)=>{
  const q=abs(u/W),k=map(z,B,top);
  const down=old||flat||peach?0:.057*q*q;
  return [x-(peach?.018:old?.027:.081)*(1-k)**2-.079*q*q-cornerOffset(W,.113,u)+d,
   u*(1-(old?.013:peach?.018:flat?.059:.068)*(1-k)**2),z+down*(1-k)];
 };
 m.part='pilot';
 const U=samples(-pi/2,pi/2,m.L(28,18,10)).map(u=>W*sin(u));
 const span=z=>peach?.419+.182*map(z,.628,.693):boso?mix(.413,.77,map(z,.282,.92)):gap+(flat?.091:.057)*map(z,.54,.677);
 // Dark tunnel and cheek returns behind the coupler. Deepen the top flange
 // to keep sky from cutting through when viewed from across a platform.
 m.box('well',x-.424,0,.713,.197,2*W-.363,.615);
 m.box('under',x-.358,0,top-.039,.277,W*2-.31,.112);
 if(!peach&&!boso){
  m.surface(mat,(u,z)=>F(u,z),U,[B,(B+cut)*.5,cut],false,true,dye?([,,z])=>shade(z):null);
  m.surface('under',(u,d)=>F(u,B,d),U,[-.178,.0]);
  m.surface('satin',(u,d)=>F(u,cut,d),U,[-.2,0],true);
 }
 const low=peach||boso?B:cut;
 const rows=Array.from(new Set([low,...[.32,.527,.542,.628,.652,.676,.693,.909].filter(v=>v>low),top])).sort((a,b)=>a-b);
 for(const a of both){
  m.surface(mat,(v,z)=>F(a*mix(span(z),W,v),z),cutline(0,1,m.L(19,10,5)).map(t=>sin(t*pi/2)),rows,a<0,true,
    dye?([,,z])=>shade(z):old||peach?([,u,z])=>.74+.19*map(z,B,B+.124)-.16*map(z,.879,top)-.09*map(abs(u),W-.104,W):null);
  m.surface('gunmetal',(v,z)=>F(a*span(z),z,-v),[0,.419],rows,a>0);
  if(old||peach)pilotReturn(m,s,F,a,W,B,top);
  else m.surface(mat,(v,z)=>{const p=F(a*W,z);return [p[0]-v,p[1],p[2]+v*.149]},[0,.476,.979],[B,.599,top],a<0);
  m.surface('under',(v,u)=>F(u*a,top,-v),[0,.426],samples(gap,W,9),a>0);
  if(peach){
   const c=a*.858;
   m.patch('cast',F,c-.134,c+.134,.588,.962,.008,.008,5,2);
   m.patch(mat,F,c-.129,c+.129,.595,.956,.013,.006,6,3);
   if(m.mid)for(const z of [.687,.873])washer(m,F,c+a*.101,z,.017,.012,'steel');
   m.surface('cast',(u,d)=>F(u,B,d),samples(a*.421,a*W,10),[-.35,0],a<0);
   m.path('tar',[[x+.01,a*.464,.938],[x+.012,a*.454,.664],[x+.032,a*.362,.605],[x+.046,a*.308,.652],[x+.125,a*.229,.808]],.033,5);
  }else if(old)jnrJumpers(m,s,F,a,x);
 }
 if(old||peach)unoSocket(m);
 else coupling(m,9.964,.843,false,s.back);
 if(!old){
  // Leave the rubber housing clear of the working contact plane.
  const shift=peach?-.044:0;
  m.part='socket';
  m.panel('gunmetal',0,9.692+shift,0,.549,.481,.254,.037,.527);
  m.panel('steel',0,9.953+shift,0,.568,.401,.181,.03,.046);
  if(m.mid)for(const z of [.486,.618])m.box('satin',9.977+shift,0,z,.041,.383,.013);
 }
}
function wingGlass(m,F,a,l,r,b,t,border='seal',rb=.092,rt=.076){
 const mid=(l+r)/2*a,w=(r-l)/2;
 m.part='screen-frame';
 m.patch(border,F,mid-w,mid+w,b,t,.034,[rb,rt],11,7);
 m.patch('windscreen',F,mid-w+.033,mid+w-.033,b+.036,t-.029,.05,[Math.max(.01,rb-.024),Math.max(.01,rt-.021)],11,7);
}
function localTokai(m,s,F){
 if(kinOf(s)==='G313')return face313(m,s,F);
 if(kinOf(s)==='G315')return face315(m,s,F);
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
  for(const [b,t,tint] of s.scheme.filter(d=>d[1]<2)){
   frontStripe(m,F,l,r,b,t,tint,.057);
   returnBelt(m,s,F,a,1.274,b,t,tint,.044);
  }
  if(m.mid){
   m.part='frame-trim';
   m.path('bright',samples(1.147,3.298,10).map(z=>F(a*1.411,z,.027)),.014,5);
   for(const z of [1.331,1.861])m.rod('polish',F(a*.614,z,.081),F(a*1.258,z,.063),.009,5);
  }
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
 if(s.face)return shinanoFront(m,s,F);
 const w=z=>1.304+.075*map(z,1.251,3.31);
 m.patch('obsidian',F,z=>-w(z),w,1.247,3.552,.031,[.039,.224],31,12);
 for(const a of both){
  wingGlass(m,F,a,.489,1.309,1.884,3.47,'shade',.055,.198);
  m.patch('panel',F,.906*a-.402,.906*a+.402,1.846,1.986,.057,.014,12,2);
  m.part='lamps';
  const head=.961*a;
  m.patch('panel',F,head-.166,head+.166,3.134,3.361,.058,.073,8,3);
  lens(m,F,a*.905,3.252,.054,.084,s.back?'tail':'beam');
  lens(m,F,a*1.029,3.252,.047,.081,s.back?'tail':'led');
  if(m.mid)m.patch('screen',F,a*.902-.378,a*.902+.378,1.829,1.846,.067,.007,9,1);
  m.part='dot-pattern';
  for(let j=0;j<4;j++){
   const n=5+(j%2);
   for(let i=0;i<n;i++){
    const u=.534+.137*i+(j%2?0:.069)+.016*j;
    const z=1.452+.103*j;
    const tint=j===3 && i>1&&i<5||j===1&&i===0?'ffde23':(i+j)%2?'46a5d3':'74caed';
    m.patch('white',F,u*a-.04,u*a+.04,z-.039,z+.039,.069,.038,2,1,false,paintB3(tint));
   }
  }
 }
 localMoulding(m,F,s);
}
// SR1-200. One black field reaches the outer corners and leaves a thin red rim.
// Its foot falls toward the silver door between two red cheeks.
function shinanoFront(m,s,F){
 const e=u=>map(abs(u),.44,1.36),low=u=>1.375+.455*(1-(1-e(u))**1.75);
 const high=u=>3.545-.055*map(abs(u),1.05,1.37)**2.2;
 m.part='front-livery';
 for(const [l,r] of [[-1.372,-.44],[-.44,.44],[.44,1.372]]){
  const n=8,mid=l<0&&r>0;
  for(let k=0;k<n;k++)m.ribbon('obsidian',F,samples(l,r,m.L(20,12,6)),
   u=>[u,mix(mid?3.05:low(u),high(u),k/n)],u=>[u,mix(mid?3.05:low(u),high(u),(k+1)/n)],.026);
 }
 for(const a of both){
  wingGlass(m,F,a,.487,1.352,1.90,3.485,'shade',.05,.13);
  m.part='screen-frame';
  m.patch('panel',F,a*.92-.42,a*.92+.42,3.035,3.45,.057,[.02,.11],12,4);
  m.part='lamps';
  m.patch('shade',F,a*1.13-.155,a*1.13+.155,3.155,3.275,.064,.03,6,3);
  for(const u of [1.065,1.195])rectangularLight(m,F,a*u,3.215,.105,.075,.068,s.back?'tail':'led');
  lens(m,F,a*.83,3.215,.042,.07,'unlit');
  m.part='front-livery';
  m.patch('gunmetal',F,a*.91-.45,a*.91+.45,1.03,1.052,.03,.004,12,1);
 }
 localMoulding(m,F,s);
 // Heavy grey hood round the gangway door.
 m.part='gangway-surround';
 cabRim(m,F,.476,1.06,3.225,.11,[['steel',0,.07,.018,.125],['tin',.018,.125,.06,.13],['steel',.06,.13,.075,.09]]);
 if(m.mid){
  // Company mark: two interlocked hooks.
  m.part='front-mark';
  for(const [sy,col,off] of [[1,'2d6fc4',.055],[-1,'f0a72c',-.05]]){
   const arc=(t,w)=>F(sy*(-.012+cos(t)*w),1.66+off+sy*sin(t)*w*.85,.128);
   m.surface('white',(t,w)=>arc(t,w),samples(-.35*pi,.98*pi,10),[.036,.088],true,true,paintB3(col));
  }
  m.part='front-lettering';
  lettering(m,F,'SHINANO RAILWAY',.93,1.44,.52,.045,.014,'gold');
  lettering(m,F,'SR111-204',1.02,1.36,.30,.04,.014,'gold');
  lettering(m,F,'S204',-1.12,2.94,.2,.05,.075,'frost');
 }
}
// ET127. Grey moulded end; each black window runs from the waist to the roof
// edge. The headlamps share one box over the steel door and the green Myoko
// skyline crosses the cheeks and the foot of the door.
function localToki(m,s,F){
 const green=paintB3(s.ridge);
 const ridge=u=>1.50+.10*Math.exp(-(((abs(u)-.60)/.17)**2))+.055*Math.exp(-(((abs(u)-1.02)/.12)**2))-.06*map(abs(u),1.15,1.45);
 m.part='front-livery';
 for(const [l,r] of [[-1.455,-.455],[.455,1.455]])
  for(let k=0;k<4;k++)m.ribbon('white',F,samples(l,r,m.L(26,14,7)),
   u=>[u,mix(1.0,ridge(u),k/4)],u=>[u,mix(1.0,ridge(u),(k+1)/4)],.012,false,green);
 for(const a of both){
  m.part='cab-windows';
  wingGlass(m,F,a,.47,1.395,1.935,3.535,'obsidian',.10,.20);
  m.patch('panel',F,a*.93-.43,a*.93+.43,3.10,3.50,.057,[.02,.17],12,5);
  m.part='lamps';
  m.patch('seal',F,a*1.10-.085,a*1.10+.085,1.665,1.835,.02,.085,8,5);
  lens(m,F,a*1.10,1.75,.062,.045,s.back?'tail':'unlit');
  m.part='step-ledges';
  for(const z of [1.10,1.19])m.patch('tin',F,a*.93-.27,a*.93+.27,z,z+.045,.045,.012,8,2);
 }
 m.part='lamps';
 m.patch('edge',F,-.30,.30,3.315,3.535,.03,.07,9,3);
 m.patch('seal',F,-.275,.275,3.335,3.515,.045,.055,9,3);
 for(const a of both)rectangularLight(m,F,a*.125,3.425,.2,.135,.055,s.back?'unlit':'warm');
 localMoulding(m,F,s);
 m.part='front-livery';
 const top=u=>1.605+.045*cos(u*7)-.03*sin(u*13);
 for(let k=0;k<6;k++)m.ribbon('white',F,samples(-.405,.405,m.L(16,9,5)),u=>[u,mix(1.17,top(u),k/6)],u=>[u,mix(1.17,top(u),(k+1)/6)],.099,false,green);
 if(m.mid)lettering(m,F,'V5',-1.12,2.96,.11,.06,.075,'frost');
}
function localOkayama(m,s,F){
 if(kinOf(s)==='U223')return face223(m,s,F);
 if(s.jnr)return okayamaSteel(m,s,F);
 if(kinOf(s)==='U227')return uraraFront(m,s,F);
 throw Error('unknown cab '+kinOf(s));
}
