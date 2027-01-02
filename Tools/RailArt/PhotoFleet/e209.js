// Front of the 209-500 in white resin and of the E231-0 in pale grey: one moulding,
// see Commons E231-0_Series(For_Chuo-Soubu_Line). Scaled on a straight-on photograph
// of set C501 (Commons, JR_East_209-500_C501_Asakusabashi_2015-06-28). The rail gauge
// gives 287 px/m across and the 3.64 m roof 294 px/m upwards. Depths are estimates.
guards.e209={tone:'eef0f1',gap:0,bar:.523,post:.76,slant:.20,W:1.300,low:1.05,knee:.380,b:.140,t:.720,x:9.720,rake:.02,noJumpers:true};
trunkFronts.e209=(m,s,F)=>{
 const back=s.back;
 // One sheet of glass in a narrow black border, above the apron with the wipers.
 m.part='upper-mask';
 const w=z=>1.312-.022*map(z,2.1,3.3),n=z=>-w(z);
 m.patch('seal',F,z=>n(z)-.010,z=>w(z)+.010,1.853,3.520,.012,[.190,.170],m.L(32,28,28),12);
 m.patch('obsidian',F,n,w,1.863,3.510,.022,[.180,.160],32,12);
 // These sheets lap over the rubber of the working pane, which keeps its opening.
 m.patch('panel',F,z=>n(z)+.040,z=>w(z)-.040,3.138,3.475,.045,[.002,.130],26,4);
 for(const a of both)m.patch('panel',F,a*1.235-.038,a*1.235+.038,2.140,3.139,.045,.001,1,4);
 m.patch('obsidian',F,-1.273,1.273,2.012,2.138,.045,.002,26,1);
 if(m.mid){
  m.patch('rubber2',F,-1.270,1.270,2.132,2.144,.048,.004,26,1);
  m.patch('gunmetal',F,-1.19,1.19,1.945,1.957,.026,.004,24,1);
 }
 if(m.near){
  m.part='cab-placard';
  lettering(m,F,s.setNumber,-1.065,2.232,.056*s.setNumber.length,.080,.044,'snow');
  m.patch('frost',F,-1.135,-.995,2.292,2.322,.043,.004,2,1);
  washer(m,F,.472,2.047,.026,.020,'gunmetal');m.rod('tar',F(.472,2.047,.03),F(.472,2.047,.055),.010,8);
 }
 m.part='front-livery';
 for(const [b,t,c] of s.faceBelt)beltAll(m,s,F,b,t,c,.012);
 if(m.mid){m.part='front-mark';railMark(m,F,1.005,1.580,.545,.017,.0135,'snow')}
 // Both lamps of a side share a clear cover screwed into the black slot.
 m.part='lamps';
 const l=z=>-1.240-.050*map(z,1.159,1.424),r=z=>-l(z);
 m.patch('seal',F,z=>l(z)-.008,z=>r(z)+.008,1.151,1.432,.014,.075,28,4);
 m.patch('obsidian',F,l,r,1.159,1.424,.022,.070,28,4);
 for(const a of both){
  const c=a*.880,hw=.256;
  m.patch('gunmetal',F,c-hw-.006,c+hw+.006,1.173,1.396,.026,.016,6,2);
  m.patch('tar',F,c-hw,c+hw,1.179,1.390,.030,.014,6,2);
  rectangularLight(m,F,a*.785,1.295,.182,.132,.033,back?'marker':'warm');
  rectangularLight(m,F,a*1.005,1.295,.182,.132,.033,back?'tail':'unlit');
  if(m.near){
   for(let k=0;k<5;k++)m.patch('gunmetal',F,c-.20+k*.10-.030,c-.20+k*.10+.030,1.190,1.202,.033,.005,2,1);
   for(const q of [.600,1.172])for(const z of [1.205,1.285,1.365])washer(m,F,a*q,z,.022,.007,'steel');
  }
 }
 // Bumper lip, the cut-out above the coupler and the two sensor brackets.
 m.part='chin';
 const U=samples(-pi/2,pi/2,m.L(36,18,8)).map(v=>1.285*sin(v));
 m.grid('white',[[1.140,.002],[1.128,.010],[1.050,.032],[1.034,.030],[1.028,.002]].filter((_,i)=>m.mid||i%2===0).map(([z,d])=>U.map(u=>F(u,z,.002+(d-.002)*(1-smooth(map(abs(u),1.13,1.285)))))),false,true,paintB3(s.noseTint));
 if(m.mid)m.surface('well',(u,z)=>F(u,z,.034),samples(-.320,.320,6),[.965,1.019]);
 if(m.mid)for(const a of both){
  m.part='step-ledges';
  const p=F(a*.970,.940,.045),q=F(a*1.085,.975,.030);
  m.panel('frost',0,p[0],p[1],p[2],.094,.152,.006,.014);
  m.panel('satin',0,q[0],q[1],q[2],.150,.084,.010,.055);
  if(m.near){m.panel('tar',0,q[0]+.029,q[1],q[2],.110,.052,.006,.004);for(const k of both)for(const t of both)m.rod('steel',[p[0]+.006,p[1]+k*.030,p[2]+t*.050],[p[0]+.011,p[1]+k*.030,p[2]+t*.050],.006,6)}
 }
};
for(const [id,noseTint,setNumber,faceBelt] of [
 ['S2095','eef0f1','C501',[[1.462,1.782,'f2c417']]],['K2095','eef0f1','68',[[1.462,1.782,'45aede']]],
 ['S231','cfd2d2','B10',[[1.462,1.782,'f2c417']]],['J231','cfd2d2','101',[[1.462,1.540,'8fcf4a'],[1.540,1.782,'16a58c']]]]){
 const s=localShapes[id];
 Object.assign(s,{front:'e209',skin:'white',noseTint,setNumber,faceBelt,flushGlass:true,guard:undefined,
  wipers:[[[.266,2.047],[-.190,2.118],[-.604,2.186],.062,true],[[1.005,2.047],[.545,2.130],[.134,2.206],.062,true]],
  signAt:{...s.signAt,to:[0,3.262,.800,.196],run:[-.785,3.245,.340,.160,s.signAt.run[4],'sorange'],d:.050},hiDetail:{...s.hiDetail,skirt:{hatches:false,bolts:false,wear:false}}});
}
// Body section and bands from the three-quarter view of set 511 (Commons,
// JREast-209-500-Mitsu511). Its camera was solved from the door edges, the 2.95 m
// width and the lamps, with a residual of one pixel: the screen leans by 3 degrees,
// the side belt runs from 1.394 to 1.794 m and the leaves lie 65 mm inside.
// The taper under the belt follows the E231, which shares the body shell.
for(const id of ['S2095','K2095','S231','J231','S2319','M231']){
 const s=localShapes[id],c=id==='S2095'||id==='S231'||id==='S2319'?paintB3('f2c417'):s.scheme[0][2],two=id==='J231';
 Object.assign(s,{flare:.078,flareZ:1.50,flarePow:1.5,base:1.00,leafDepth:.062,brightFrame:true,crewRail:.030,
  scheme:[...(two?[[1.394,1.490,s.scheme[1][2]],[1.490,1.794,c]]:[[1.394,1.794,c]]),[3.035,3.234,c]],sideJR:5.90,sideInk:'edge',finish:[1.800,3.028],
  sideSign:{...s.sideSign,b:3.055,t:3.215},
  // The nose of KuHa E231-35, -512 and -804 is .42 m deep on their side views (RailFile).
  join:9.400,hiBandStop:9.385,profile:{knots:[1.00,9.772,1.06,9.806,1.16,9.824,1.42,9.832,1.776,9.832,2.20,9.818,2.70,9.795,3.20,9.769,3.40,9.752,3.50,9.727,3.57,9.684,3.62,9.618,3.646,9.520],curve:.045,rad:.140,cap:.183}});
}
Object.assign(localShapes.T231,{join:9.400,hiBandStop:9.385,profile:localShapes.S231.profile});
// Mirror-like sheet outside the window zone, dull finish within it. Triangles of
// the flank that cross a limit are cut there, in every level of detail alike.
function cutAt(f,z){
  const [mat,...v]=f,part=v.pop(),up=v.map(p=>p[2]>z);
  if(up.every(k=>k)||!up.some(k=>k))return [f];
  const i=[0,1,2].find(k=>up[k]!==up[(k+1)%3]&&up[k]!==up[(k+2)%3]),[a,b,c]=[v[i],v[(i+1)%3],v[(i+2)%3]];
  const at=(p,q)=>{const t=(z-p[2])/(q[2]-p[2]);return p.map((x,j)=>mix(x,q[j],t))},ab=at(a,b),ac=at(a,c);
 return [[mat,a,ab,ac,part],[mat,ab,b,c,part],[mat,ab,c,ac,part]];
}
function twoFinish(m,s){
 const out=[];
 for(const f of m.faces){
  const flat=f[0]===s.body&&(f[4]==='coachwork')&&abs(f[1][4])>.5;
  if(!flat){out.push(f);continue}
  for(const g of s.finish.reduce((l,z)=>l.flatMap(t=>cutAt(t,z)),[f])){
   const z=(g[1][2]+g[2][2]+g[3][2])/3;
   out.push(z>s.finish[0]&&z<s.finish[1]?g:['mirror',...g.slice(1)]);
  }
 }
 m.faces=out;
}
// The belt goes on ahead of the crew door, KuHa E231-35, -21 and 209-3502 (RailFile).
for(const id of ['S231','J231','S2095','K2095'])localShapes[id].bandFront=true;
// The Sobu cars leave their cab doors bare; those of the Joban line are emerald.
localShapes.S231.crewPaint=undefined;
// Yamanote, Tozai and Tokaido relatives, from Commons: East_Japan_Railway_Company_
// E231-500_Series_Tou_514_set.jpg and the galleries of the E231-800 and E231-1000.
Object.assign(localShapes.M231,{wipers:localShapes.S2095.wipers,
 guard:{tone:'eceeef',gap:0,bar:.500,post:.455,slant:.02,W:1.330,low:1.10,knee:.400,b:.150,t:.960,x:9.720,rake:.02,step:[.700,.700],noJumpers:true},
 hiDetail:{...localShapes.M231.hiDetail,skirt:{hatches:false,bolts:false,wear:false}}});
for(const id of ['T231','K231'])Object.assign(localShapes[id],{guard:{...guards.e209,W:id==='T231'?1.260:1.300},
 hiDetail:{...localShapes[id].hiDetail,skirt:{hatches:false,bolts:false,wear:false}},crewRail:.030});
// Pocket doors lie well inside the flank on every class. 62 mm was measured on the
// 209-500 alone; 50 mm elsewhere and the closer cab rails are estimates.
for(const s of Object.values(localShapes))if(s.localStock&&!s.solo&&!s.flushDoor){s.leafDepth??=.050;s.crewRail??=.036}
