// Distinct door apertures and pilots for the new driving vehicles. The
// photographic envelope is shared by the travelling train and its return.
function serviceBox(m,F,u,z,w,h,text,tint){
 m.patch('rubber',F,u-w/2-.012,u+w/2+.012,z-h/2-.011,z+h/2+.011,.091,.036,6,3);
 m.patch('ivory',F,u-w/2,u+w/2,z-h/2,z+h/2,.097,.028,6,3);
 if(m.mid)lettering(m,F,text,u,z,w*.71,h*.67,.104,tint||'panel');
}
// 211 and E127: a stainless plate with the door set flush in it. The Nagano
// and Myoko sets keep black bellows outside. Read on LL6, C4, N332, V1 and V7.
function frame211(m,F,s){
 const toki=s.id==='E127'||s.like==='E127',w=toki?.452:.457,e=toki?.310:.350,top=toki?3.105:3.130;
 m.part='gangway-surround';
 m.patch(toki?'inox':'tin',F,-w,w,s.base+.004,3.235,.030,.03,m.L(8,8,5),m.L(7,7,4));
 if(s.id==='T211')m.patch('frost',F,-w,w,3.145,3.235,.036,.03,8,2);
 m.patch('seal',F,-e-.012,e+.012,1.225,top+.012,.042,.072,m.L(8,8,5),m.L(7,7,4));
 m.patch(toki?'inox':'satin',F,-e,e,1.237,top,.050,.062,9,7);
 m.patch('well',F,-.360,.360,s.base+.004,1.112,.036,0,6,1);
 const [L,,B,H]=s.frontWindows[1],l=toki?L-.022:L-.045,hi=toki?H+.020:H+.047;
 m.patch('seal',F,l-.020,-l+.020,B-.045,hi+.021,.056,.066,7,5);
 m.patch('windscreen',F,l,-l,B-.023,hi,.061,.058,7,5);
 const f=toki?.285:.305;
 m.patch('aluminium',F,-f,f,1.160,toki?1.400:1.335,.062,[.015,.07],9,3);
 if(m.mid){
  if(!toki)for(const [z,w] of [[1.87,.295],[1.54,.17]])m.rod('polish',F(-w,z,.078),F(w,z,.078),.009,5);
  for(const u of [-.20,0,.20])m.patch('gunmetal',F,u-.035,u+.035,1.150,1.200,.070,.008,2,1);
  for(const a of both)for(const z of [1.25,2.05,2.95])m.patch('well',F,a*(toki?.382:.408)-.012,a*(toki?.382:.408)+.012,z-.036,z+.036,.033,.003,1,1);
  m.patch('steel',F,e-.088,e-.022,1.895,1.950,.060,.008,3,1);
  m.rod('polish',F(e-.050,1.925,.080),F(e-.160,1.925,.080),.011,6);
 }
 if(s.id==='N211'||s.id==='E127')hungBellows(m,F,{w:toki?.492:.486,b:1.085,t:3.170,r:.10,d:.165,rubber:true,metal:paintB3('8f9294'),cloth:paintB3(toki?'8d9194':'6f6a64'),lugs:false});
}
function localMoulding(m,F,s){
 if(kinOf(s)==='G211'||s.id==='E127'||s.like==='E127')return frame211(m,F,s);
 const T=kinOf(s),old=s.jnr,flat=T==='G211',boso=T==='A131',peach=T==='U227';
 const w=old?.457:flat?.436:boso?.462:.434;
 const b=boso?.989:1.107,t=old?3.136:boso?3.236:flat?3.138:3.193;
 const mat=old?'white':boso?'rubber':'steel';
 const d=.069;
 m.part='gangway-surround';
 m.patch('shade',F,-w-.012,w+.012,b-.024,t+.017,d,.085,8,7);
 const splitDoor=(width,bottom,top,offset,radius)=>{
  m.patch('white',F,-width,width,bottom,1.85,offset,[radius,0],9,3,false,faceTone(s,1.5));
  m.patch('white',F,-width,width,1.85,top,offset,[0,radius],9,4,false,faceTone(s,2.3));
 };
 if(s.id==='Y115')splitDoor(w,b,t,d+.012,.075);
 else m.patch(s.face||(s.id==='E127'||s.like==='E127')?'satin':mat,F,-w,w,b,t,d+.012,.075,9,7,false,old?s.doorTint||s.tone:null);
 const inset=old?.046:boso?.044:.035;
 const l=w-inset;
 if(s.id==='Y115')splitDoor(l,b+.033,t-.039,d+.018,.057);
 else m.patch(flat||s.face||(s.id==='E127'||s.like==='E127')?'satin':old?'white':boso?'panel':peach?'bright':'edge',F,-l,l,b+.033,t-.039,d+.018,.057,9,7,false,s.doorTint||s.tone);
 const [L,,B,H]=s.frontWindows[1];
 const lb=old&&!s.splitSash?-.35:L-.045;
 m.patch('seal',F,lb-.027,-lb+.027,B-.062,H+.087,.096,.071,7,5);
 m.patch('windscreen',F,lb,-lb,B-.023,H+.047,.101,.061,7,5);
 if(peach){
  m.patch('panel',F,-l,l,2.149,3.183,.094,.045,8,6);
  m.patch('rubber2',F,-l+.036,l-.036,H+.071,H+.123,.109,.016,4,2);

 }
 if(old && !s.back){
  // The Yokosuka and Shonan cars carry a bare metal bellows frame.
  cabRim(m,F,.475,1.136,3.159,.068,(s.kintaro||s.id==='Y115')?[
   ['steel',0,.073,.018,.108],['satin',.018,.108,.040,.130],
   ['satin',.040,.130,.052,.130],['seal',.052,.130,.060,.100]
  ]:[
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
// Thin guards with the gear showing above a low bar. gap: half width left open
// at the coupler (0 joins the bar), bar: top of the bar, post: inner edge of the posts.
function frameSkirt(m,s,o={}){
 const t=o.t||s.base+.012,b=o.b||.262,W=o.W||1.300,low=o.low||W-.075,x0=o.x||9.690,g=o.gap===undefined?.345:o.gap;
 const bar=o.bar||.455,post=o.post||1.030,slant=o.slant||0,knee=o.knee||.62;
 const mat=o.mat||'white',tone=mat==='white'?paintB3(o.tone||'a9adae'):toTint(o.tone||'a9adae',mat),dark=tone.map(v=>v*.6);
 const step=o.step,outer=z=>{const v=mix(low,W,map(z,b,knee));return step?mix(v,step[1],map(z,step[0],step[0]+.07)):v},inner=z=>post-slant*(1-map(z,bar,t));
 const F=(u,z,d=0)=>[x0-(o.rake||.050)*(1-map(z,b,t))-(o.lip||.085)*(u/W)**2-cornerOffset(W,.11,u)-foldBack(o.fold,u)+(o.bottomLip?o.bottomLip*(1-map(z,b,b+.14))**1.5:0)+d,u,z];
 const addZ=(arr,v)=>v>arr[0]+.005&&v<arr[arr.length-1]-.005?[...arr,v].sort((x,y)=>x-y):arr;
 const lowZ=addZ([b,mix(b,bar,.25),mix(b,bar,.7),bar],knee),postZ=[...(step?[step[0],step[0]+.07]:[]),knee].reduce(addZ,[bar,mix(bar,t,.35),mix(bar,t,.7),t]);
 const sideZ=addZ([b,.40,knee,step?step[0]:t],bar).filter((v,i,a)=>v>=b&&v<=(step?step[0]:t)&&(!i||v-a[i-1]>.005));
 const hiS=m.near?hiCfg(s,'skirt'):null,so=hiS&&typeof hiS==='object'?hiS:{};
 const hiC=m.near?hiCfg(s,'coupler'):null;
 const wearTone=hiS&&so.wear!==false?([,,z])=>{
  const w=1-.20*(1-smooth(map(z,b,b+.14)));
  return [tone[0]*w,tone[1]*w*.97,tone[2]*w*.93];
 }:tone;
 m.part='pilot';
 for(const a of both){
  m.surface(mat,(q,z)=>F(a*mix(g,outer(z),q),z),samples(0,1,m.L(16,9,5)),lowZ,a<0,true,wearTone);
  m.surface(mat,(q,z)=>F(a*mix(inner(z),outer(z),q),z),samples(0,1,m.L(7,5,3)),postZ,a<0,true,tone);
  m.surface(mat,(q,d)=>F(a*mix(g,inner(bar),q),bar,-d),samples(0,1,8),[0,.13],a<0,true,dark);
  m.surface(mat,(q,z)=>F(a*inner(z),z,-q),[0,.13],postZ,a>0,true,dark);
  if(g)m.surface(mat,(q,z)=>F(a*g,z,-q),[0,.13],[b,bar],a>0,true,dark);
  m.surface('under',(q,d)=>F(a*mix(g,low,q),b,d),samples(0,1,8),[-.10,0],a<0);
  m.surface(mat,(v,z)=>{const p=F(a*outer(z),z);return [p[0]-.46*v,p[1],p[2]]},[0,.4,1],sideZ,a<0,true,wearTone);
  if(hiS){
   // Plate edge chamfer along coupler cutout & top mounting bolts.
   m.surface('seam',(q,z)=>F(a*(inner(z)-.008*q),z,.006),[0,1],postZ,a<0);
   if(so.bolts!==false){
    const span=outer(t-.04)-inner(t-.04);
    if(span>.14)for(let k=0;k<3;k++)washer(m,F,a*mix(inner(t-.04)+.04,outer(t-.04)-.04,k/2),t-.042,.004,.010,'cast');
   }
   // Optional inspection hatches with hinges, latch and corner bolts.
   if(so.hatches!==false){
    const hs=Array.isArray(so.hatches)?so.hatches:(outer((b+bar)*.5)-g>.55?[[(g+outer((b+bar)*.5))*.52,(b+bar)*.5,.24,Math.min(.14,(bar-b)*.56)]]:[]);
    for(const [hu,hz,hw,hh] of hs){
     const cu=a*hu;
     m.patch('well',F,cu-hw*.5-.008,cu+hw*.5+.008,hz-hh*.5-.008,hz+hh*.5+.008,.004,.012,4,2);
     m.patch(mat,F,cu-hw*.5,cu+hw*.5,hz-hh*.5,hz+hh*.5,.009,.009,4,2,false,tone);
     for(const sg of both)m.rod('steel',F(cu-a*(hw*.5-.006),hz+sg*hh*.28,.010),F(cu-a*(hw*.5-.006),hz+sg*hh*.28+.024,.010),.007,5);
     m.patch('gunmetal',F,cu+a*(hw*.5-.026)-.010,cu+a*(hw*.5-.026)+.010,hz-.018,hz+.018,.012,.004,2,1);
     for(const sx of both)for(const sz of both)washer(m,F,cu+sx*(hw*.5-.022),hz+sz*(hh*.5-.020),.008,.006,'cast');
    }
   }
  }
 }
 // Stay inside the narrowest section of the skirt.
 const recess=s.id==='W285'?Math.min(W-.13,low-.038):Math.min(W-.13,outer(.37)-.025);
 m.box('well',9.235,0,.700,.231,2*recess,.66);
 m.box('under',9.29,0,.942,.46,2*W-.22,.102);
 if(!o.solid)coupling(m,9.964,.843,false,s.back,hiC);
 else if(m.mid)for(const a of both)for(const [l,r] of [[.10,.42],[.50,.78],[.92,1.12]])m.patch('well',F,a*(l+r)/2-(r-l)/2,a*(l+r)/2+(r-l)/2,.765,.832,.006,.01,3,1);
 if(!m.mid||o.solid)return F;
 const showJumpers=!o.noJumpers&&(!o.box||o.jumpers===true);
 for(const a of both){
  if(!o.noJumpers)m.box('bogie',9.50,a*.70,.80,.20,.42,.26);
  if(showJumpers&&inner(.72)>.90&&bar<.60)for(let k=0;k<3;k++){m.rod('cast',[9.60,a*(.56+.14*k),.82],[9.67,a*(.56+.14*k),.82],.044,8);
   m.path('rubber',[[9.66,a*(.56+.14*k),.82],[9.69,a*(.55+.14*k),.70],[9.62,a*(.53+.14*k),.60]],.020,6)}
 }
 return F;
}
// Electric coupler hung below the mechanical one.
function socketBox(m,o='steel'){
 if(typeof o==='object'&&o){
  const z=o.z??.560,w=o.w??.44,h=o.h??.24,d=o.d??.28,x=o.x??9.75;
  m.part='socket';
  m.panel(o.mat||'gunmetal',0,x,0,z,w,h,.035,d,.012);
  if(o.cover){
   const f0=m.faces.length;
   m.panel('white',0,x+d*.5+.015,0,z,w-.05,h-.04,.020,.035,.008);
   tintFaces(m,f0,paintB3(o.cover),'white');
  }
  if(m.mid&&!o.cover)for(const zz of [z-h*.22,z+h*.22])
   m.rod(o.pinMat||'steel',[x+d*.5+.02,-w*.36,zz],[x+d*.5+.02,w*.36,zz],.028,m.L(10,6,4));
  if(m.near&&o.label){
   const SF=(u,v,dd=0)=>[x+d*.5+.036+dd,u,v];
   lettering(m,SF,o.label,0,z,w*.72,h*.48,.004,o.labelMat||'obsidian');
  }
  return;
 }
 const mat=o||'steel';
 m.part='socket';
 m.panel('gunmetal',0,9.715,0,.560,.33,.460,.300,.03);
 if(!m.mid)return;
 for(const z of [.490,.615]){m.rod(mat,[9.900,-.190,z],[9.900,.190,z],.055,m.L(12,8,6));
  for(const a of both)m.rod('cast',[9.900,a*.190,z],[9.900,a*.206,z],.047,8)}
}
// Guard of each front, measured on the photographs: bar and posts of frameSkirt.
const guards={
 f221:{tone:'8b9095',gap:.36,bar:.505,post:.98,W:1.325,low:1.27,box:true},
 f223:{tone:'8e8f8d',gap:0,bar:.395,post:1.12,slant:.06,W:1.345,low:1.24,box:true},
 f225:{tone:'9a9b99',gap:.43,bar:.46,post:.50,W:1.345,low:1.24,box:true},
 f207:{tone:'a4abb1',gap:.45,bar:.62,post:.74,slant:.24,W:1.335,low:1.27,box:true},
 f321:{tone:'2a2d33',gap:0,bar:.47,post:1.00,slant:.18,W:1.355,low:1.22,lipTone:'c3c7ca'},
 f311:{tone:'a3a8ad',gap:0,bar:.40,post:.96,slant:.10,W:1.300,low:1.16,box:true},
 x373:{tone:'8d98a4',gap:0,bar:.38,post:.62,slant:.03,W:1.330,low:1.14,box:true},
 x383:{tone:'8f8d88',gap:0,bar:.850,post:1.24,W:1.300,low:1.10,knee:.80,t:.862,b:.205,x:9.640,rake:.18,solid:true},
 x85:{tone:'b0b4b6',gap:.40,bar:.60,post:.62,slant:.20,W:1.300,low:1.18,box:true},
 x7000:{tone:'1e4bb8',gap:0,bar:.66,post:1.27,W:1.300,low:1.10,t:.675,rake:.14},
 x285:{tone:'9f1f30',gap:.36,bar:.44,post:.44,W:1.335,low:1.23,box:true},
 m15:{tone:'dfe2e5',gap:0,bar:.510,post:.920,slant:.28,W:1.320,low:1.10,knee:.68,b:.250,x:9.690},
 e2575:{tone:'eeb01e',gap:0,bar:.500,post:.780,slant:.06,W:1.345,low:1.14,knee:.46,b:.240,t:.965,x:9.715,rake:.10,box:true},
 e231:{tone:'eceded',gap:0,bar:.350,post:.92,slant:.56,W:1.375,low:1.31,knee:.36,b:.235,t:.655,x:9.720}
};
guards.e231_800={...guards.e231};
guards.e231_500={tone:'f1f2f0',gap:0,bar:.520,post:.44,slant:.10,W:1.300,low:1.20,knee:.46,b:.235,t:.985,x:9.715};
guards.f205n={tone:'e3e6ea',gap:0,bar:.525,post:1.30,slant:0,W:1.345,low:1.10,knee:.350,b:.195,t:.540,x:9.735,noJumpers:true};
function guardOf(m,s,o){
 const F=frameSkirt(m,s,o);
 // Lower plate that closes the gap under the coupler.
 if(o.tie)m.surface('white',(q,z)=>F(q*o.gap,z),[-1,0,1],[o.b||.262,o.tie],false,true,paintB3(o.tone).map(c=>c*.9));
 // Jumper opening in one cheek, seen on the left from the front.
 if(o.hole)m.patch('well',F,o.hole[0],o.hole[1],o.hole[2],o.hole[3],.006,.02,3,3);
 if(o.box)socketBox(m,typeof o.box==='object'?o.box:'steel');
 if(o.lipZ){
  const [b,t]=o.lipZ,w=z=>mix(o.low,o.W,map(z,b,o.knee))-.004;
  m.surface('white',(q,z)=>F(q*w(z),z,.006),samples(-1,1,m.L(20,10,6)),[b,(b+t)/2,t],false,true,paintB3(o.lipTone));
 }else if(o.lipTone)m.surface('white',(q,z)=>F(q*mix(1.225,1.262,map(z,.262,.355)),z,.006),samples(-1,1,m.L(20,10,6)),[.264,.31,.355],false,true,paintB3(o.lipTone));
 if(o.number&&m.near){
  const n=typeof o.number==='string'?{text:o.number}:o.number;
  lettering(m,F,n.text,n.u??1.20,n.z??.66,n.w??.22,n.h??.075,.010,n.mat||'frost');
 }
}
// E257: black centre, white corners stepped in below the coupler gap and a
// white lip along the foot.
function e257Skirt(m,s){
 const izu=s.id==='E257T'||s.id==='E257U';
 const F=frameSkirt(m,s,{noJumpers:true,t:izu?.868:.790,b:.240,W:1.350,low:1.15,knee:.44,x:9.735,gap:0,bar:.440,post:.92,slant:.02,tone:'25282d',rake:.10});
 const outer=z=>mix(1.15,1.350,map(z,.240,.44));
 const cheek=(b,t,inner)=>{for(const a of both)m.surface('white',(q,z)=>F(a*mix(inner(z),outer(z)-.003,q),z,.010),samples(0,1,m.L(10,6,4)),[b,(b+t)/2,t],a<0,true,s.tone)};
 cheek(.560,izu?.864:.785,z=>.920);cheek(.410,.560,z=>mix(1.060,.920,map(z,.410,.560)));
 for(const a of both)m.surface('white',(v,z)=>{const p=F(a*outer(z),z);return [p[0]-.80*v,p[1]+a*.006,p[2]+(z<.5?.16*v**1.5:.03*v)]},samples(0,1,m.L(6,4,2)),[.410,.46,.62,.785],a<0,true,s.tone);
 m.surface('white',(q,z)=>F(q*mix(izu?.806:.890,izu?.585:.700,map(z,.245,.405)),z,.010),samples(-1,1,m.L(16,8,5)),[.245,.32,.405],false,true,s.tone);
 if(m.mid)for(let i=0;i<3;i++)for(let j=0;j<2;j++){const p=F(1.040+i*.095,.535+j*.115,.012);m.rod('well',[p[0]-.02,p[1],p[2]],[p[0]+.003,p[1],p[2]],.033,10)}
}
// E259: white cheeks sweep up from a toe beside the coupler; a separate slate
// lip with white ends stands in front of them, Commons JRE_Series-E259R-Ne003.jpg.
function e259Skirt(m,s){
 const W=1.39,white=paintB3('eff0f1'),slate=paintB3('3f464c');
 const F=(u,z,d=0)=>[9.745-.09*(1-map(z,.265,.985))-.085*(u/W)**2-cornerOffset(W,.11,u)+d,u,z];
 const line=(rows,u)=>{for(let i=1;i<rows.length;i++)if(u<=rows[i][0])return mix(rows[i-1][1],rows[i][1],map(u,rows[i-1][0],rows[i][0]));return rows[rows.length-1][1]};
 const foot=[[.66,.455],[.80,.480],[1.00,.590],[1.15,.700],[1.30,.850],[1.385,.940]];
 const crown=[[0,.455],[.70,.455],[.90,.500],[1.10,.590],[1.25,.655],[1.35,.700]],sole=[[0,.265],[.84,.265],[1.35,.697]],heel=[[.84,.265],[1.10,.265],[1.35,.697]];
 const toe=(u,z)=>u-.10*Math.max(0,1-(u-.66)/.12)*(1-smooth(map(z,.455,.60)));
 m.part='pilot';
 for(const a of both){
  const U=m.near?[.66,.72,.80,.90,1.00,1.15,1.30,1.385]:m.mid?[.66,.80,1.00,1.15,1.385]:[.66,1.00,1.385],V=m.mid?[0,.25,.5,1]:[0,1];
  m.surface('white',(u,v)=>{const z=mix(line(foot,u),.968,v);return F(a*toe(u,z),z)},U,V,a<0,true,white);
  m.surface('white',(d,v)=>{const z=mix(.455,.968,v);return F(a*toe(.66,z),z,-d)},[0,.13],V,a>0,true,white.map(v=>v*.6));
  m.surface('white',(u,k)=>{const z=line(foot,u),p=F(a*toe(u,z),z,-.16*k);return p},U,[0,1],a>0,true,white.map(v=>v*.6));
  const E=m.mid?[.84,1.00,1.10,1.22,1.35]:[.84,1.10,1.35];
  m.surface('white',(u,v)=>F(a*u,mix(line(heel,u),line(sole,u),v),.055),E,[0,1],a<0,true,white);
  if(m.near)m.patch('seam',(u,z,d)=>F(a*u,z,d),1.20,1.206,.765,.96,.003,0,1,1,a<0);
 }
 const L=m.near?[0,.40,.70,.84,.90,1.00,1.10,1.18,1.25,1.35]:m.mid?[0,.70,.84,1.10,1.35]:[0,.84,1.35],Q=[...L.slice(1).reverse().map(u=>-u),...L];
 m.surface('white',(u,v)=>F(u,mix(line(sole,abs(u)),line(crown,abs(u)),v),.055+.012*sin(pi*v)),Q,m.mid?[0,.5,1]:[0,1],false,true,slate);
 m.surface('white',(u,k)=>F(u,line(crown,abs(u)),.055-.17*k),Q,[0,1],false,true,slate);
 m.box('well',9.235,0,.700,.231,2*(W-.13),.62);
 m.box('under',9.29,0,.942,.46,2*W-.22,.102);
 const hi=m.near?hiCfg(s,'coupler'):null;
 coupling(m,9.964,.843,false,s.back,hi&&typeof hi==='object'?{...hi,pipes:false}:hi);
 socketBox(m,{x:9.79,z:.630,w:.48,h:.22,d:.24});
}
// E353: the white cheeks go on into the skirt with their violet edge, about a
// dark recess for the coupler closed by a grey bar.
function e353Skirt(m,s){
 const F=frameSkirt(m,s,{noJumpers:true,t:.972,b:.230,W:1.395,low:1.15,knee:.60,x:9.845,gap:0,bar:.425,post:.80,slant:.055,tone:'f1f1f4',rake:.10,box:true});
 for(const a of both)m.surface('white',(q,z)=>F(a*(mix(.735,.800,map(z,.23,.972))+q*.095),z,.010),[0,1],[.232,.40,.60,.80,.970],a<0,true,paintB3('4546bd'));
 m.surface('white',(q,z)=>F(q*mix(.735,.752,map(z,.23,.43)),z,.012),samples(-1,1,m.L(16,8,5)),[.232,.33,.428],false,true,paintB3('4d5870'));
}
function pilot3(m,s){
 if(jnr115(s.id))return jnr115Pilot(m,s);
 if(kinOf(s)==='U223')return hinenoSkirt(m,s);
 if(kinOf(s)==='G211')return s.guard?guardOf(m,s,s.guard):frameSkirt(m,s);
 // SR1: slate plough whose lower blade is joined below the coupler, Commons Series-SR1-200_S204.jpg.
 if(s.id==='KSR1')return guardOf(m,s,{tone:'41464d',gap:0,bar:.570,post:.650,slant:.02,b:.235,x:9.715,W:1.345,low:1.200,knee:.46,lip:.12,rake:.09,bottomLip:.07,noJumpers:true,box:true});
 // E131: one dark plough on the 500 and 1000, two halves on the 0, a deep split apron on the 200.
 if(isE131(s))return guardOf(m,s,{x:9.725,lip:.12,rake:.09,noJumpers:true,...({
  A131:{tone:'2b3038',gap:.50,bar:.215,post:.70,slant:.20,t:.665,b:.195,W:1.355,low:1.20,knee:.36,box:true},
  N131:{tone:'4a525f',gap:.46,bar:.525,post:.68,slant:0,t:.965,b:.195,W:1.385,low:1.15,knee:.42,box:true},
  M131:{tone:'2a2c30',gap:0,bar:.475,post:.70,slant:.175,t:.685,b:.195,W:1.355,low:1.16,knee:.40},
  B131:{tone:'1e242d',gap:0,bar:.475,post:.70,slant:.175,t:.685,b:.195,W:1.290,low:1.10,knee:.40}})[s.id]});
 // E131: one black plough, joined below the coupler.
 if(kinOf(s)==='A131'&&!s.face)return guardOf(m,s,{tone:s.skirtTone||s.ridge||'24272b',gap:0,bar:.485,post:1.10,slant:.42,t:.86,b:.235,x:9.725,lip:.12,rake:.09,W:1.345*Math.min(1,s.half/1.475),low:1.27*Math.min(1,s.half/1.475),...s.plough});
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
  m.panel(peach?'satin':'gunmetal',0,9.692+shift,0,.549,.481,.254,.037,.527);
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
  const pale=s.id==='T211';
  m.patch(pale?'white':'panel',F,a*.924-.441,a*.924+.441,3.086,3.465,.057,.064,10,4,false,pale?paintB3('8f978f'):null);
  if(m.mid){
   m.part='step-ledges';
   m.patch('frost',F,a*.85-.27,a*.85+.27,1.125,1.205,.060,.010,8,1);
   m.surface('frost',(u,d)=>F(u,1.205,d),samples(a*.85-.268,a*.85+.268,8),[0,.060]);
  }
  const l=a>0?.431:-1.29,r=a>0?1.29:-.431;
  // Paint, not a plate: it follows the cheek without a step at the corner.
  for(const [b,t,tint] of s.scheme.filter(d=>d[1]<2)){
   frontStripe(m,F,l,r,b,t,tint,.012);
   returnBelt(m,s,F,a,1.274,b,t,tint,.0115);
  }
  // One pale case inside the upper band, a square recess for each lamp.
  m.part='lamps';
  const shell=paintB3(s.id==='G211'?'a6aaac':'c4c1b6');
  m.patch('white',F,a*1.015-.308,a*1.015+.308,1.566,1.816,.052,.030,9,3,false,shell);
  for(const u of [.900,1.140])m.patch('white',F,a*u-.110,a*u+.110,1.588,1.794,.060,.022,4,2,false,shell.map(v=>v*.45));
  lens(m,F,a*.905,1.691,.085,.088,s.back?'marker':'warm');
  lens(m,F,a*1.145,1.691,.064,.089,s.back?'tail':s.id==='N211'?'redglass':'unlit');
 }
 localMoulding(m,F,s);
 localSign(m,s);
}
// E131 of JR East. Common parts from Commons Series-E131-R06.jpg and JRE_Series-E131-200_N18.jpg:
// tall panes with a slim bright edge, the lamps behind them, a boxed sill in the body colour.
const isE131=s=>['A131','M131','B131','N131'].includes(s.id);
function e131Face(m,s,F){
 const w=z=>1.325+.060*map(z,1.251,3.31),wide=s.half/1.475,lamp=1.10*Math.min(1,wide*1.03);
 m.patch('obsidian',F,z=>-w(z)*wide,z=>w(z)*wide,1.249,3.560,.031,[.030,.235],m.L(31,26,20),m.L(12,9,7));
 for(const a of both){
  const r=1.345*wide;
  wingGlass(m,F,a,.492,r,1.935,3.515,'shade',.030,.215);
  if(m.mid){
   m.part='screen-frame';
   m.path('edge',[[r-.235,3.462],[r-.110,3.395],[r-.052,3.270],[r-.045,3.10],[r-.040,2.02],[r-.060,2.002],[.545,2.002],[.528,2.02],[.528,3.455],[.80,3.470],[r-.235,3.462]].map(([u,z])=>F(a*u,z,.056)),.0065,4);
   const c=.902*wide,h=.378*wide;
   m.patch('screen',F,a*c-h,a*c+h,1.832,1.856,.062,.007,m.L(9,5),1);
   m.patch('shade',F,a*c-h,a*c+h,1.268,1.315,.040,.012,m.L(9,5),1);
  }
  m.part='lamps';
  lens(m,F,a*lamp,3.290,.046,.072,s.back?'marker':'beam');
  m.patch('panel',F,a*(lamp-.185)-.066,a*(lamp-.185)+.066,3.235,3.350,.062,.020,3,2);
  if(m.mid)for(const [x,z] of [[-.024,3.274],[.024,3.274],[0,3.314]])lens(m,F,a*(lamp-.185)+x,z,.016,.068,s.back?'tail':'marker');
  else if(s.back){const u=a*(lamp-.185);m.patch('tail',F,u-.045,u+.045,3.25,3.34,.070,0,1,1)} // one red mark in the distance
  m.part='dot-pattern';
  const [pitch,drop,top]=s.dotGrid,inks={y:'ffd92a',b:'3aa6ea',w:'eef4f8',c:'45b4f0',r:'93203c',...s.dotInks};
  s.dotRows.forEach(([o,row],j)=>[...row].forEach((k,i)=>{
   if(k==='-')return;
   const u=(o-pitch*i)*a,z=top-drop*j;
   m.patch('white',F,u-.040,u+.040,z-.040,z+.040,.036,.039,m.L(6,4,2),1,false,paintB3(inks[k]));
  }));
  // The sill stands proud of the black field and has a step beside the gangway.
  m.part='sill-box';
  const mat=s.rim?'white':'porcelain',R=1.315*wide,d=.042;
  m.surface(mat,(u,k)=>{const [z,e]=[[.976,.003],[.984,d],[1.240,d],[1.254,.003]][k];return F(a*u,z,e*(u>R-.01?.1:1))},[.482,.70,1.0,R-.05,R],[0,1,2,3],a<0,false,s.rim||null);
  m.surface(mat,(k,z)=>F(a*.482,z,d*k),[0,1],[.984,1.240],a<0,false,s.rim||null);
 }
 // Passage door: recessed black leaf with the folded step plate at its foot.
 const flush=s.flushDoor;
 m.part='gangway-surround';
 m.patch('panel',F,-.474,.474,.978,3.262,.046,.010,8,8);
 const l=flush?.400:.372;
 m.patch('edge',F,-l,l,1.205,3.165,.052,.040,8,7);
 m.patch('panel',F,-l+.010,l-.010,1.215,3.155,.056,.034,8,7);
 m.patch('seal',F,-.262,.262,1.950,3.100,.060,.070,7,5);
 m.patch('windscreen',F,-.245,.245,1.967,3.083,.063,.058,7,5);
 if(m.mid){
  m.patch('bright',F,-.335,-.300,1.800,1.930,.062,.006,1,2);
  m.rod('polish',F(-.318,1.880,.080),F(-.215,1.880,.080),.010,6);
  if(!flush){
   m.patch('gunmetal',F,-.285,.285,1.215,1.600,.062,[.01,.20],9,6);
   m.patch('cast',F,-.090,.090,1.565,1.600,.068,.005,3,1);
   if(m.near)for(const a of both)for(const k of both)m.box('cast',F(a*.205+k*.028,1.262,.075)[0],a*.205+k*.028,1.262,.030,.014,.095);
  }else for(const z of [1.33,1.62,2.35,3.02])m.box('cast',F(-.440,z,.056)[0],-.440,z,.020,.026,.085);
 }
 if(flush){
  for(const a of both)noseSeam(m,F,a*.446,1.12,3.20,.060,'rubber',.016);
  return;
 }
 if(s.id==='N131'){
  // Short black bellows laced with white tape round the opening.
  if(!m.near)cabRim(m,F,.486,1.152,3.256,.115,[['rubber',0,.004,0,.180],['rubber',0,.180,.070,.180]]);
  else gangwayFrame(m,F,{w:.470,b:1.168,t:3.240,r:.115,d:.175,face:[.04,.04,.04],metal:[.05,.05,.055],cloth:[.045,.045,.05],rubber:true,lugs:false,clamps:false,tieAt:null});
  cabRim(m,F,.398,1.240,3.168,.07,m.near?[['frost',0,.150,.006,.184],['frost',.006,.184,.018,.150]]:[['frost',0,.184,.016,.184]]);
  return;
 }
 // Bare steel frame, square outside and rounded inside, the door set back in it.
 const ring=(W,b,t,r,d)=>profile(2*W,t-b,r,m.L(5,3,2)).map(([u,v])=>F(u,v+(t+b)/2,d)),D=.122;
 for(const [mat,p,q] of [['gunmetal',[.480,1.152,3.256,.012,.045],[.480,1.152,3.256,.012,D]],['satin',[.480,1.152,3.256,.012,D],[.382,1.212,3.158,.105,D]],['shade',[.382,1.212,3.158,.105,D],[.376,1.206,3.164,.105,.052]]])m.loft(mat,[ring(...p),ring(...q)]  ,false);
 if(m.near)for(const a of both)for(const z of [1.70,2.86])washer(m,F,a*.431,z,D+.003,.013,'well');
}
function localBoso(m,s,F){
 if(s.face)return shinanoFront(m,s,F);
 if(isE131(s))return e131Face(m,s,F);
 const w=z=>1.304+.075*map(z,1.251,3.31);
 m.patch('obsidian',F,z=>-w(z),w,1.247,3.552,.031,[.039,.224],31,s.id==='B131'?m.L(12,10,8):12);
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
  // Four rows from the top, each a list of dots from the outer edge inward.
  // o: outermost offset of the row, then one colour letter per dot.
  const rows=s.dotRows||[[1.235,'yyyy'],[1.175,'bbbby'],[1.245,'bbbby'],[1.185,'bbbby']];
  const inks={y:'ffde23',b:'46a5d3',w:'eef7fa',c:'8fd0ea',r:'8c3b2c'};
  if(s.dotInks)Object.assign(inks,s.dotInks);
  rows.forEach(([o,row],j)=>[...row].forEach((k,i)=>{
   if(k==='-')return;
   const u=o-.140*i,z=1.768-.098*j;
   m.patch('white',F,u*a-.041,u*a+.041,z-.041,z+.041,.069,.040,m.L(6,4,2),1,false,paintB3(inks[k]));
  }));
 }
 if(!s.flushDoor){
  m.part='gangway-surround';
  cabRim(m,F,.452,1.09,3.185,.12,[['steel',0,.07,.018,.118],['tin',.018,.118,.048,.123],['steel',.048,.123,.06,.085]]);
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
  m.part='bridge-plate';
  m.patch('tin',F,-.250,.250,1.120,1.350,.126,[.02,.10],8,4);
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
 const green=paintB3(s.ridge||'118a70');
 const body=paintB3(s.id==='B127'?'b3b6bc':'c4c6c6');
 const hump=(u,c,w)=>Math.exp(-(((u-c)/w)**2));
 const ridge=u=>1.452+.050*hump(u,-.47,.09)+.035*hump(u,-1.02,.15)+.095*smooth(map(u,.88,1.10));
 m.part='front-livery';
 for(const [l,r] of [[-s.half+.004,-.455],[.455,s.half-.004]])
  if(s.bands){for(const [b,t,c,cut=0,skew=0] of s.bands){const e=z=>cut+skew*map(z,b,t),w=s.half-.19;m.patch('white',F,l<0?-w:z=>l+e(z),l<0?z=>r-e(z):w,b,t,.012,.002,m.L(20,12,6),2,false,paintB3(c));returnBelt(m,s,F,l<0?-1:1,w-.02,b,t,paintB3(c),.0115)}}
  else for(let k=0;k<4;k++)m.ribbon('white',F,samples(Math.asin(l/s.half),Math.asin(r/s.half),m.L(26,14,7)).map(v=>s.half*sin(v)),
   u=>[u,mix(1.0,ridge(u),k/4)],u=>[u,mix(1.0,ridge(u),(k+1)/4)],.012,false,green);
 for(const a of both){
  m.part='cab-windows';
  wingGlass(m,F,a,.47,1.395,1.935,3.535,'obsidian',.10,.20);
  m.patch('panel',F,a*.93-.43,a*.93+.43,3.10,3.50,.057,[.02,.17],12,5);
  m.part='lamps';
  // Dark red lens in a deep bright barrel under a short rail.
  const u=a*1.045,z=1.727,ring=(r,d)=>samples(0,tau,m.L(20,12,8)).slice(0,-1).map(t=>F(u+r*cos(t),z+r*sin(t),d));
  m.loft('bright',[ring(.106,.004),ring(.100,.070),ring(.076,.078)],false,false,true);
  lens(m,F,u,z,.070,.062,s.back?'tail':'unlit');
  if(m.mid)m.rod('polish',F(a*.89-.25,1.845,.045),F(a*.89+.25,1.845,.045),.009,5);
  m.part='step-ledges';
  const tone=s.bands?body:green,c=a*.78;
  m.patch('white',F,c-.27,c+.27,1.150,1.272,.016,.03,8,2,false,tone.map(v=>v*.62));
  m.patch('white',F,c-.27,c+.27,1.070,1.142,.050,.012,8,2,false,tone);
  if(m.mid)m.surface('white',(v,d)=>F(c+v,1.142,d),samples(-.265,.265,8),[0,.050],false,true,tone);
 }
 m.part='lamps';
 m.patch('seal',F,-.302,.302,3.285,3.555,.030,.07,9,3);
 m.patch('obsidian',F,-.285,.285,3.300,3.540,.040,.060,9,3);
 for(const a of both)rectangularLight(m,F,a*.125,3.425,.2,.135,.055,s.back?'marker':'warm');
 localMoulding(m,F,s);
 m.part='front-livery';
 const top=u=>1.52+.17*Math.exp(-(((u+.02)/.20)**2))+.012*cos(u*34);
 if(!s.bands)for(let k=0;k<6;k++)m.ribbon('white',F,samples(-.306,.306,m.L(16,9,5)),u=>[u,mix(1.245,top(u),k/6)],u=>[u,mix(1.245,top(u),(k+1)/6)],.070,false,green);
 if(m.mid&&s.bands)railMark(m,F,.82,3.22,.52,.066,.011);
 if(m.mid)lettering(m,F,s.bands?'V1':'V5',-1.12,2.96,.11,.06,.075,'frost');
}
function localOkayama(m,s,F){
 if(kinOf(s)==='U223')return face223(m,s,F);
 if(jnr115(s.id))return jnr115Front(m,s,F);
 if(s.jnr)return okayamaSteel(m,s,F);
 if(kinOf(s)==='U227')return uraraFront(m,s,F);
 throw Error('unknown cab '+kinOf(s));
}
