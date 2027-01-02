// Ebina: ten-car local trains passing on the adjacent private line.
// Local axes m: X nose, U right seen head-on, Z above rail.
// All trim is drawn here and uses the existing 16x16 regional finish atlas.
const odawaraFamilies={
 Joban:{half:1.395,roof:3.635,base:.969,join:8.935,crew:8.377,head:'2001',tail:'2001',body:'bright',design:'east',bay:1.99,split:.34,ac:[[0,4.31]],doors:[-7.61,-2.81,1.99,6.79]},
 Odakyu:{half:1.395,roof:3.645,base:.985,join:9.12,crew:8.70,head:'4051',tail:'4551',body:'inox',design:'oda',bay:2.042,split:.5,ac:[[0,4.24]],doors:[-7.55,-2.75,2.05,6.85]},
 Chiyoda:{half:1.4,roof:3.651,base:1.012,join:8.934,crew:8.381,head:'16117',tail:'16017',body:'aluminium',design:'metro',bay:1.971,split:.5,ac:[[-1.7,3.456],[3.464,3.456]],doors:[-7.565,-2.765,2.035,6.835]}
};
function odawaraForm(id){
 const {base,roof:H,half:W}=odawaraFamilies[id];
 const jr=id==='Joban',ch=id==='Chiyoda';
 const X=forebody(jr?
  [base,9.651,1.156,9.713,1.463,9.754,1.897,9.761,2.083,9.756,3.208,9.713,3.436,9.692,3.54,9.654,3.605,9.584,H,9.469]:
  ch?[base,9.634,1.277,9.72,1.641,9.753,1.871,9.762,2.184,9.751,3.188,9.689,3.408,9.672,3.543,9.631,3.626,9.544,H,9.468]:
  [base,9.655,1.176,9.723,1.506,9.764,1.795,9.748,1.848,9.636,2.10,9.597,3.21,9.490,3.391,9.475,3.502,9.446,3.60,9.370,H,9.280]);
 return (u,z,d=0)=>{
  const k=abs(u)/W,curve=jr?.118:ch?.248:.157;
  return [X(z)-curve*k**(ch?3:4)-cornerOffset(W,ch?.133:.121,u)+d,
    u*(1-(ch?.031:.017)*map(z,2.67,H)),z-crown(k)*map(z,3.18,H)];
 };
}
function odawaraVehicle(m,id,role,parked=false){
 const lead=role==='End'||role==='Rear',back=role==='Rear',s=odawaraFamilies[id];
 const jr=id==='Joban',ch=id==='Chiyoda',od=id==='Odakyu';
 const W=s.half,H=s.roof,j=s.join,main=jr?[.014,.245,.104]:ch?[.018,.36,.259]:[.012,.174,.475];
 const secondary=ch?[.485,.74,.051]:jr?[.03,.394,.202]:[.069,.405,.852];
 frameBody(m,s,lead);
 running(m,s,lead,!lead,back);
 overhead(m,s,lead,role==='Pan',back);
 m.part='sash';
 const doors=lead?s.doors:[-7.2,-2.4,2.4,7.2];
 for(const sign of both){
  const F=flank(s,sign),right=lead?j:9.782;
  const line=(l,r,a,b,tint,d=.009)=>{
   if(l<r)m.patch('white',F,l,r,a,b,d,0,1,1,sign>0,tint);
  };
  if(!od)line(-9.782,right,3.161,3.303,main,.008);
  if(ch)line(-9.782,right,3.115,3.157,secondary,.01);
  for(let i=0;i<=doors.length;i++){
   const l=i?doors[i-1]+.676:-9.782,r=i<4?doors[i]-.676:right;
   line(l,r,jr?1.398:1.437,1.809,main,i===4&&lead?.032:.009);
   if(ch)line(l,r,1.384,1.453,secondary,i===4&&lead?.034:.013);
   if(od)line(l,r,1.763,1.806,secondary,i===4&&lead?.034:.013);
  }
  if(ch)for(const pos of doors){
   for(const k of both){
    const x=pos+k*.333;
    line(x-.303,x+.303,1.435,1.809,main,.031);
    line(x-.303,x+.303,1.382,1.449,secondary,.032);
   }
  }
  if(lead&&m.near&&!parked)number(m,F,back?s.tail:s.head,5.842,1.248,.411,.115,.019,'shade',sign>0);
 }
 if(lead)odawaraCab(m,id,back,true,parked);
}
// Front of the 4055 set (Commons: Odakyu-Series4000_4055.jpg), scaled on the width and the
// coupler: blue dome, black screen with the door at the left edge, blue apron over a grey
// sill, and a one-piece skirt stepped at its shoulders. The mark itself is not drawn.
const odakyuWindows=[[-1.267,-.600,1.994,3.144],[-.490,1.253,1.994,3.144]];
function odakyu4055(m,back,signed=false,parked=false){
 const s=odawaraFamilies.Odakyu,W=s.half,H=s.roof,j=s.join,nose=odawaraForm('Odakyu'),f=1.285;
 const blue=paintB3('2b93e0'),silver=paintB3('c6c9cb'),sill=paintB3('b3b0ac');
 const sw=m.L(28,17,11),put=(mat,l,r,b,t,d,rad=0,tint=null,n=sw,k=m.L(4,3,2))=>m.patch(mat,nose,l,r,b,t,d,rad,n,k,false,tint);
 const steps=[s.base,1.17,1.55,1.795,1.848,2.68,3.1,3.34,3.465,3.528,H-.036,H];
 m.part='cab-face';
 m.surface('white',(u,z)=>nose(u,z),samples(-W,W,sw),steps,false,true,silver);
 for(const a of both)m.surface('white',(t,z)=>{
  const R=nose(a*W,z);return [mix(j,R[0],t),mix(a*W,R[1],t),mix(z-crown(1)*map(z,3.18,H),R[2],t)];
 },[0,.33,.65,1],steps,a>0,true,silver);
 m.surface('white',(u,t)=>{const R=nose(u,H);return [mix(j,R[0],t),mix(u,R[1],t),R[2]]},samples(-W,W,sw),[0,1],true,false,silver);
 m.surface('white',(q,z)=>nose(q*(f-.02*map(z,3.37,H)),z,.030),samples(-1,1,sw),samples(3.365,H-.001,m.L(14,6,3)),false,true,blue);
 m.part='upper-mask';
 put('panel',-f,f,1.846,3.385,.034,.012,null,sw,m.L(10,5,3));
 m.part='front-livery';
 put('white',-f,f,1.315,1.796,.036,m.near?.004:0,blue,sw,m.L(4,2,1));
 // The band stands forward of the glass: 4057 from the side.
 m.surface('white',(u,z)=>nose(u,z,.037),samples(-f,f,sw),[1.794,1.848],false,false,blue);
 put('white',-f,f,.987,1.317,.034,.004,sill);
 m.part='bumper';
 put('well',-.330,.330,.987,1.078,.040,[.004,.05],null,8,3);
 m.part='screen-frame';
 for(const [lo,hi,b,t] of odakyuWindows){
  put('gunmetal',lo-.016,hi+.024,b-.050,t+.045,.045,.030,null,10);
  put('seal',lo,hi,b-.024,t+.035,.056,.030,null,10);
  put('windscreen',lo+.013,hi-.013,b,t,.063,.035,null,10);
  put('visor',lo+.016,hi-.016,t-.22,t-.007,.068,.030,null,10);
  if(m.mid)paneReturn(m,nose,lo+.01,hi-.01,b,t,.035,[
   ['',-.021,.045,.023],['seal',-.011,.060],['rubber2',-.003,.068],['rubber',.01,.071],['rubber',.012,.060]]);
 }
 if(m.mid){
  m.part='gangway-surround';
  for(const u of [-1.262,-.545])noseSeam(m,nose,u,1.125,3.37,.046,'seam',.006);
  put('satin',-1.262,-.535,1.108,1.122,.048,.002,null,6,1);
  m.part='wipers';
  wiper(m,nose,[-1.010,1.955],[-.860,2.20],[-.660,2.62],.080);
  wiper(m,nose,[.520,1.950],[.250,2.065],[-.110,2.155],.080);
  wiper(m,nose,[1.020,1.955],[.740,2.080],[.390,2.180],.080);
 }
 m.part='lamps';
 for(const a of both){
  // Pods with an upright outer edge that run to a point towards the coupler.
  m.surface('obsidian',(u,t)=>nose(a*u,mix(1.322,1.326+.268*Math.sqrt(map(u,.635,.98))-.050*map(u,1.06,1.155)**2,t),.046),
   samples(.640,1.155,m.L(20,10,6)),[0,.5,1],a<0);
  lens(m,nose,a*1.005,1.445,.066,.060,back?'unlit':'beam');
  lens(m,nose,a*.845,1.418,.048,.060,back?'tail':'redglass');
 }
 // Without the slots that frameSkirt cuts in the plates of its solid form.
 const plain=Object.create(m);plain.mid=false;
 const S=frameSkirt(plain,{...s,id:'O400'},{solid:true,gap:0,t:.975,b:.220,W:1.315,low:1.03,knee:.70,bar:.575,post:.650,slant:.16,step:[.790,1.105],tone:'cfd1d5',x:9.690,rake:.060});
 if(m.near){
  // Hatch beside the coupler with its two catches and hinges.
  const l=.755,r=1.090;
  for(const [u0,u1,b,t] of [[l,r,.60,.606],[l,r,.915,.921],[l,l+.006,.60,.92],[r-.006,r,.60,.92]])m.patch('seam',S,u0,u1,b,t,.006,0,3,1);
  for(const u of [.82,1.02])for(const z of [.605,.915])m.patch('steel',S,u-.020,u+.020,z-.016,z+.016,.012,.004,2,1);
 }
 m.part='coupler';
 m.box('cast',9.409,0,.242,.356,1.02,.115);
 coupling(m,9.985,.685,false,back);
 if(!m.mid)return;
 m.part='destination';
 if(signed)display(m,nose,.342,3.290,1.149,.175,...(parked?['','','']:['海老名','EBINA','各停']),.050);
 if(parked)return;
 lettering(m,nose,'15E',-.375,3.316,.215,.095,.046,'matrix');
 lettering(m,nose,'ODAKYU',.930,1.885,.42,.062,.050,'snow',false,m.near);
 lettering(m,nose,back?s.tail:s.head,-.900,1.901,.40,.088,.050,'snow',false,m.near);
}
// The cab end alone, shared with the sets driven by the player.
// `signed` is the neighbour in passing. The sets driven by the player follow
// photographs of 29 December 2026: lamps low in the band, pale skirts.
function odawaraCab(m,id,back,signed=false,parked=false){
 const own=!signed;
 if(id==='Odakyu')return odakyu4055(m,back,signed,parked);
 const s=odawaraFamilies[id],jr=id==='Joban',ch=id==='Chiyoda',od=id==='Odakyu',W=s.half,H=s.roof,j=s.join;
 const main=own?paintB3(jr?'22998c':ch?'10a277':'2a86d3'):jr?[.014,.245,.104]:ch?[.018,.36,.259]:[.012,.174,.475],secondary=ch?[.485,.74,.051]:jr?[.03,.394,.202]:[.069,.405,.852];
 m.part='cab-face';
 const nose=odawaraForm(id);
 const sw=m.L(28,17,11);
 const surface=(mat,l,r,b,t,d,rad=0,tint=null,n=sw)=>m.patch(mat,nose,l,r,b,t,d,rad,n,m.L(4,3,2),false,tint);
 const steps=[s.base,1.17,1.55,1.795,2.113,2.68,3.1,3.34,3.465,3.528,H-.036,H];
 const shell=ch?'aluminium':jr?'bright':'porcelain';
 m.surface(shell,(u,z)=>nose(u,z),samples(-W,W,sw),steps);
 for(const a of both){
  const wall=(t,z)=>{
    const R=nose(a*W,z);
    return [mix(j,R[0],t),mix(a*W,R[1],t),mix(z-crown(1)*map(z,3.18,H),R[2],t)];
  };
  m.surface(shell,wall,[0,.33,.65,1],steps,a>0);
  if(!jr)m.surface('white',(t,z)=>add(wall(t,z),[0,a*.007,0]),[0,1],[1.445,1.804],a>0,true,main);
 }
 m.surface('roof',(u,t)=>{
  const R=nose(u,H);
  return [mix(j,R[0],t),mix(u,R[1],t),R[2]];
 },samples(-W,W,sw),[0,1],true);
 const frame=ch?1.344:od?1.327:1.36;
 surface('rubber',-frame,frame,ch?1.24:1.36,H-.061,.014,ch?.241:od?.164:.103);
 if(ch&&!own)surface('white',-1.306,1.306,1.32,H-.083,.024,.213,main);
 surface('panel',-frame+.046,frame-.046,jr?1.786:ch?1.673:1.822,3.527,.036,.119);
 if(jr){
  surface('frost',-1.342,1.342,1.29,1.806,.04,.034);
  surface('white',-1.337,1.337,1.381,1.748,.05,.012,main);
 }else{
  surface('white',-1.336,1.336,ch?1.352:1.425,ch?1.799:1.805,.045,.062,main);
  surface('white',-1.312,1.312,ch?1.395:1.756,ch?1.474:1.803,.049,.02,secondary);
 }
 const left=jr?-1.179:ch?-1.042:-1.146,right=jr?-.503:ch?-.34:-.48;
 surface('seam',left-.029,right+.024,1.073,3.494,.054,.041,null,6);
 surface('panel',left,right,1.109,3.47,.059,.035,null,7);
 surface(jr?'bright':'porcelain',left,right,1.108,1.366,.068,.023,null,6);
 surface('white',left,right,jr?1.381:ch?1.352:1.425,jr?1.748:ch?1.799:1.805,.068,.007,main,6);
 if(!jr)surface('white',left,right,ch?1.395:1.756,ch?1.474:1.803,.072,.006,secondary,6);
 for(const [lo,hi] of [[-1.267,left-.064],[left+.042,right-.042],[right+.074,1.253]]){
  if(hi-lo<.05)continue;
  surface('seal',lo,hi,1.97,3.179,.072,.048,null,10);
  surface('windscreen',lo+.013,hi-.013,1.994,3.144,.079,.061,null,10);
  surface('visor',lo+.016,hi-.016,2.924,3.137,.085,.036,null,10);
  if(m.mid)paneReturn(m,nose,lo+.01,hi-.01,1.994,3.144,.059,[
   ['',-.021,.059,.023],['seal',-.011,.077],['rubber2',-.003,.086],['rubber',.01,.088],['rubber',.012,.076]
  ]);
 }
 if(m.mid){
  wiper(m,nose,[.591,1.964],[.18,2.111],[-.279,2.614],.117);
  wiper(m,nose,[1.051,1.976],[.899,2.167],[.537,2.642],.123);
  wiper(m,nose,[left+.124,1.958],[left+.21,2.114],[left+.316,2.644],.117,false);
  m.rod('polish',nose(right-.044,1.433,.108),nose(right-.044,1.668,.108),.011,6);
 }
 for(const a of both){
  const cx=a*(own?(jr?1.120:ch?1.130:1.110):jr?1.161:ch?1.13:1.103),z=own?(jr?1.560:ch?1.735:1.545):jr?3.299:ch?1.878:1.908;
  const hw=own?(jr?.190:ch?.150:.185):jr?.124:ch?.128:.148;
  if(own&&od){
   // The black lamp pockets taper into the blue waist band.
   m.surface('obsidian',(u,t)=>nose(a*u,mix(1.428,1.47+.245*Math.sqrt(map(u,.866,1.307)),t),.11),
             samples(.866,1.307,m.L(13,8,5)),[0,.5,1],a<0);
  }else surface('obsidian',cx-hw,cx+hw,z-.09,z+.092,.11,.048,null,5);
  if(!own)surface('mirror',cx-hw+.012,cx+hw-.012,z-.065,z+.066,.113,.04,null,5);
  lens(m,nose,cx-a*(own?.075:.048),z,own?.060:.052,.126,back?'unlit':'beam');
  lens(m,nose,cx+a*(own?.080:.061),z,own?.042:.033,.126,back?'tail':'redglass');
  if(ch&&!own)surface('white',cx-.086,cx+.084,2.997,3.275,.089,.059,secondary,5);
  const skirt=(u,z,d)=>[9.588-.18*(u/W)**4+.13*map(z,.197,1.01)+d,u,z];
  m.patch(own?'white':ch?'gray':'steel',skirt,z=>a<0?-1.305:-.32*(1-map(z,.248,.865))+.801,
          z=>a<0?.32*(1-map(z,.248,.865))-.801:1.305,.212,.976,0,.033,7,2,false,own?paintB3(ch?'b9bdbd':'d3d6d6'):null);
  m.box('well',9.365,a*.779,.903,.425,.813,.137);
 }
 surface('steel',-1.302,1.302,.966,1.078,.039,.026);
 m.box('cast',9.409,0,.242,.356,1.02,.115);
 coupling(m,9.985,.685,false,back);
 if(m.mid){
  m.part='destination';
  if(parked){
   // Cab is instanced at both ends. Leave the unassigned unit and run blank.
   display(m,nose,.342,3.314,1.149,.199,'','','',.106);
   return;
  }
  if(signed)display(m,nose,.342,3.314,1.149,.199,'海老名','EBINA','各停',.106);
  lettering(m,nose,jr?'27K':ch?'51S':'15E',(left+right)/2,3.316,.337,.109,.115,'matrix');
  if(own&&od)lettering(m,nose,'ODAKYU',.80,1.880,.42,.070,.095,'snow',false,m.near);
  if(own&&jr){m.part='front-mark';railMark(m,nose,.93,1.905,.24,.075,.012,'snow');m.part='destination'}
  number(m,nose,back?s.tail:s.head,own&&od?-.80:.69,own&&od?1.880:jr?1.855:1.225,own&&od?.26:.362,own&&od?.066:.097,.099,own&&od?'snow':jr?'tin':'shade');
 }
}

// Fourth batch, 16117. Use the same surface for the skin, windows and LED insert.
// Coordinates estimated from the 16017 cab and a broadside view of 16117.
// Heights read from Tokyo-Metro_Series16000-16031.jpg, scaled on the width and the coupler.
function metro16117(m,s,F){
 baseNose(m,s,F,'aluminium');
 const mint=paintB3('00bc8c'),jade=paintB3('009876'),lime=paintB3('b9d93d');
 const U=samples(-1,1,m.L(48,32,20)),arch=u=>1.750+.262*(u/1.24)**2;
 const width=z=>1.025+.297*smooth(map(z,1.23,2.99))-.065*smooth(map(z,3.23,3.52));
 const band=(mat,b,t,d,tint=null)=>m.surface(mat,(v,k)=>{
  const z=mix(b(v),t(v),k);
  return F(v*width(z),z,d);
 },U,samples(0,1,m.L(9,6,4)),false,true,tint);
 m.part='front-livery';
 const line=v=>arch(v*1.20);
 band('white',()=>1.138,()=>1.441,.018,jade);
 band('white',()=>1.438,v=>line(v)-.142,.020,mint);
 band('white',v=>line(v)-.145,v=>line(v)-.055,.024,lime);
 band('white',v=>line(v)-.058,line,.026,jade);
 band('obsidian',v=>line(v)-.002,()=>3.365,.028);
 band('white',()=>3.363,()=>3.626,.022,paintB3('8b9199'));
 m.surface('white',(q,z)=>F(q*mix(1.262,1.20,map(z,3.50,3.645)),z,.034),samples(-1,1,m.L(28,14,7)),samples(3.47,3.647,m.L(12,4,2)),false,true,paintB3('8b9199'));
 // Offset escape door. The bottom follows the fold in the turquoise apron.
 for(const a of [-.675,.009]){
  m.surface('rubber',(u,z)=>F(a+u,z,.048),[-.013,.013],
   [1.14,1.20,1.30,1.438,1.70,2.06,2.47,2.85,3.19,3.36]);
 }
 m.patch('seal',F,-.66,-.007,1.132,1.150,.042,0,10,1);
 m.patch('screen',F,-1.171,-.726,3.048,3.281,.054,.028,9,4);
 m.patch('screen',F,.07,1.18,3.042,3.279,.055,.026,14,5);
 m.part='destination';
 if(m.mid)lettering(m,F,'51S',-.941,3.157,.305,.126,.076,'matrix');
 m.part='front-lettering';
 if(m.mid)number(m,F,s.back?'16017':'16117',-.333,1.512,.345,.100,.046,'satin');
 for(const a of both){
  m.part='lamps';
  // A lobe that holds the head lamp and an upright tail lamp at the outer end.
  const z=1.520;
  m.surface('obsidian',(q,k)=>{
   const u=mix(.800,1.055+.060*k,q),b=z-.072;
   return F(a*u,mix(b,z+.066+.140*smooth(map(q,.48,.66)),k),.046);
  },samples(0,1,m.L(16,9,6)),[0,.5,1],a<0);
  m.patch('obsidian',F,a*.841-.085,a*.841+.085,z-.073,z+.067,.050,.068,8,5);
  lens(m,F,a*.955,z-.004,.040,.077,s.back?'unlit':'beam');
  m.surface(s.back?'tail':'redglass',(q,k)=>F(a*mix(1.000,1.046+.055*k,q),mix(z+.070,z+.190,k),.060),[0,.5,1],[0,.5,1],a<0);
  m.part='front-livery';
  m.surface('white',(q,z)=>{
   const u=mix(.385,1.375,q);return F(a*u,z,.020);
  },samples(0,1,12),[.935,1.03,1.138],a<0,true,paintB3('c4c6c9'));
 }
 m.part='wipers';
 if(m.mid){
  wiper(m,F,[.68,1.800],[.47,2.02],[.10,2.42],.060,true,true);
 }
 m.patch('well',F,-.367,.367,.936,1.060,.044,.031,12,4);
 m.patch('white',F,-.387,.387,1.058,1.138,.022,0,12,1,false,paintB3('c4c6c9'));
 // The silver cheeks curve inward to a recessed black lower crossmember.
 m.part='pilot';
 const zs=[.315,.35,.46,.60,.81,.99,1.023], skin=(v,z)=>{
  const f=map(z,.315,1.023),w=1.123+.244*Math.sqrt(f);
  return [9.482+.126*f-.295*v*v-.117*v**8,w*v,z];
 };
 for(const a of both){
  m.surface('aluminium',(q,z)=>skin(a*mix(.704,1,q),z),samples(0,1,10),zs,a<0);
  m.surface('aluminium',(q,z)=>{const p=skin(a,z);return [mix(p[0],8.92,q),p[1],p[2]]},[0,1],zs,a<0);
  m.surface('gunmetal',(q,z)=>{const p=skin(a*.704,z);return [p[0]-.25*q,p[1],p[2]]},[0,1],zs,a>0);
  m.surface('well',(q,z)=>{const p=skin(a*mix(.24,.705,q),z);return [p[0]-.072,p[1],p[2]]},samples(0,1,6),zs,a<0);
 }
 m.surface('rubber',skin,samples(-.71,.71,20),[.316,.367,.438,.51]);
 m.box('well',9.196,0,.755,.122,1.69,.555);
 coupling(m,9.82,.866,false,s.back,false);
}
