// Mixed-era Hokuriku traffic. Curves are visual fits, not measured sections.
Object.assign(stock,{
 J681:{name:'681系',variant:'しらさぎ色',cars:6,half:1.455,roof:3.671,base:1.015,design:'limited',later:false},
 J683:{name:'683系',variant:'サンダーバード色',cars:9,half:1.458,roof:3.684,base:1.016,design:'limited',later:true}
});
function expressNose(m,s,rear){
 const late=s.later, W=s.half,H=s.roof, J=rear?8.52:5.36;
 // The lateral returns narrow rapidly at the streamlined end. The gangway end
 // has a separate, nearly vertical lower casting and a raised driver position.
 const profile=rear?[1,9.638,1.28,9.705,1.84,9.74,2.65,9.733,2.899,9.715,3.062,9.672,3.248,9.55,3.47,9.259,3.581,9.084,3.632,8.935,H,8.698]:
 late?[1,10.238,1.12,10.339,1.204,10.351,1.422,10.292,1.719,10.141,1.983,9.967,2.23,9.761,2.672,9.283,3.223,8.463,3.494,7.965,3.59,7.72,H,7.15]:
 [1,10.230,1.138,10.310,1.340,10.319,1.571,10.246,1.946,9.944,2.365,9.498,2.843,8.898,3.192,8.395,3.474,7.875,3.599,7.480,H,6.95];
 const X=forebody(profile);
 const F=(u,z,d=0)=>{
  const q=abs(u/W);
  const extent=rear?.102:(.638-.25*map(z,1.3,2.537));
  const base=X(z);
  const w=1-.056*(1-map(z,1.012,1.911))**2-.041*map(z,2.94,H)**2;
  const rake=rear?0:map(z,1.42,3.076);
  return [base-extent*(.63*q*q+.37*q**6)-cornerOffset(W,rear?.257:.424,u)+d*(1-.58*rake),
      u*w,z-(.147*q*q+.134*q**8)*map(z,2.706,H)**2+d*.75*rake];
 };
 const U=samples(-pi/2,pi/2,m.L(38,24,12)).map(v=>W*sin(v));
 const Z=profile.filter((q,i)=>i%2===0);
 if(m.near)for(let i=Z.length-1;i>0;i--)if(Z[i]-Z[i-1]>.18)Z.splice(i,0,(Z[i]+Z[i-1])*.5);
 m.part=rear?'gangway':'streamlined-cab';
 m.surface('porcelain',(u,z)=>F(u,z),U,Z);
 for(const a of both){
  m.surface('porcelain',(x,z)=>{
   const p=F(a*W,z);
   const w=W-expCurve(z,H);
   return [mix(J,p[0],x),mix(w*a,p[1],x),mix(z-crown(1)*map(z,2.706,H)**2,p[2],x)];
  },[0,.271,.7,1],Z,a>0);
 }
 if(!rear){
  // Points of the skin by distance along the train: past the flank the
  // plan curve of the nose takes over.
  const skin=(a,x,z,d=0)=>{
   if(x<=F(W,z)[0])return [x,a*(W-expCurve(z,H)+d),z];
   let l=0,r=W;for(let i=0;i<24;i++){const c=(l+r)/2;if(F(c,z)[0]>x)l=c;else r=c}
   return [x,a*(F(r,z)[1]+d),z];
  };
  for(const a of both){
   const sheet=(mat,x0,x1,lo,hi,d,nx,nz)=>m.surface(mat,(k,v)=>{const x=mix(x0,x1,k);return skin(a,x,mix(lo(x),hi(x),v),d)},samples(0,1,m.L(nx,Math.ceil(nx/2),1)),samples(0,1,m.L(nz,Math.ceil(nz/2),1)),a>0);
   const at=z=>()=>z;
   m.part='cab-door';
   sheet('edge',6.765,7.375,at(1.165),at(3.165),.012,2,8);
   sheet('white',6.79,7.35,at(1.19),at(3.14),.020,2,8);
   sheet('glass',6.885,7.255,at(2.31),at(2.97),.030,2,3);
   m.part='quarter-light';
   const tip=late?8.65:8.32,brow=late?x=>3.12-.50*map(x,7.84,8.65):x=>3.12-.30*map(x,7.81,8.32);
   sheet('seal',7.60,tip,at(2.53),brow,.010,10,5);
   sheet('windscreen',7.63,tip-.05,at(2.56),x=>brow(x+.01)-.03,.018,10,5);
  }
  m.part='streamlined-cab';
 }
 m.surface('frost',(u,t)=>{let p=F(u,H);return [mix(p[0],J,t),mix(p[1],u,t),mix(p[2],H-crown(u/W),t)]},U,[0,.416,1]);
 if(rear){
  m.patch('visor',F,-1.34,1.34,3.029,3.471,.038,.083,19,3);
  m.patch('windscreen',F,-1.043,1.043,3.063,3.449,.059,.027,14,3);
  m.patch('screen',F,-W+.026,W-.026,1.771,1.992,.048,.038,24,2);
  for(const a of both){
   noseSeam(m,F,a*.674,1.102,3.026,.057,'edge',.007);
   lens(m,F,a*1.038,1.885,.069,.081,'tail');
   wiper(m,F,[a*.166,3.053],[a*.518,3.182],[a*.895,3.281],.086);
  }
  for(let i=0;i<(m.mid?6:2);i++)m.patch('steel',F,-.677,.677,1.789+.033*i,1.80+.033*i,.059,.004,8,1);
  lens(m,F,0,3.552,.079,.059,'unlit');
  plough(m,s,{mat:'frost',x:9.64,b:.415,t:1.051,width:1.346,hole:.442,cut:.497,lip:.23,taper:.24});
  coupling(m,9.996,.808,false,true);
  return;
 }
 const bottom=late?1.622:1.573;
 const width=z=>1.263*sqrt(Math.max(.007,1-(1-map(z,bottom,late?3.016:3.263))**2));
 const tiles=[bottom,bottom+.015,bottom+.09,bottom+.201,1.95,2.084,2.228,2.487,2.712,3.031,3.226,3.444];
 m.surface(late?'edge':'satin',(q,z)=>F(q*width(z),z,.035),samples(-1,1,m.L(24,16,10)),tiles);
 m.patch('seal',F,z=>-width(z)+.04,z=>width(z)-.04,2.523,3.404,.066,[.181,.086],20,5);
 m.patch('windscreen',F,z=>-width(z)+.09,z=>width(z)-.09,2.571,3.358,.081,[.151,.065],20,6);
 m.part='fast-lights';
 if(late){
  for(const a of both){
   const w=z=>a*(.793+.33*(z-2.04));
   const low=z=>w(z)-.133,high=z=>w(z)+.133;
   m.patch('visor',F,low,high,1.806,2.347,.064,[.103,.124],5,6);
   lens(m,F,a*.843,2.197,.084,.101,'beam',.789);
   lens(m,F,a*.771,1.971,.059,.096,'unlit',.701);
   lens(m,F,a*.078,3.502,.065,.079,'led',.631);
  }
 }else{
  lens(m,F,0,3.18,.126,.123,'warm',.878);
  for(const a of both){
   lens(m,F,a*.827,2.173,.108,.081,'warm',.917);
   lens(m,F,a*.56,1.905,.078,.074,'unlit',.928);
  }
 }
 for(const a of both)wiper(m,F,[a*.94,2.532],[a*.633,2.66],[a*.408,2.869],.109);
 const P=(u,z,d)=>[10.273-.32*(1-map(z,.305,1.054))**2-.726*(u/W)**2+d,u*(.747+.233*map(z,.311,1.012)),z+.093*(u/W)**2];
 m.surface('frost',(u,z)=>P(u,z,0),U,[.29,.431,.697,.979,1.038]);
 for(const a of both)m.surface('frost',(q,z)=>{const p=P(a*W,z,0);return [mix(p[0],7.64+.99*(1-map(z,.288,1.042)),q),p[1],p[2]+q*.383*(1-map(z,.29,1.053))]},[0,.37,.73,1],[.29,.514,.896,1.017],a<0);
 if(late){
  m.patch('gunmetal',P,-.477,.477,.367,1.033,.021,.063,9,6);
  coupling(m,10.436,.791);
 }else{
  m.patch('porcelain',P,-.626,.626,.512,1.146,.041,.094,12,5);
  noseSeam(m,P,0,.516,1.133,.046,'satin',.005);
 }
}
function expCurve(z,H){return .083*(1-map(z,.997,1.977))**2+.051*map(z,2.874,H)**2}
function express(m,s,role){
 const rear=role==='Rear',lead=rear||role==='End',P=lead?10.55:10.25;
 const x0=-P+.191,x1=lead?(rear?8.52:5.36):-x0,H=s.roof,W=s.half;
 m.part='coachwork';
 const Z=[.995,1.121,1.363,1.79,1.976,2.821,3.072,3.308,H-crown(1)];
 const shell=(a,x,z,d)=>[x,a*(W-expCurve(z,H)+d),z];
 const U=samples(-pi/2,pi/2,m.L(20,12,8)).map(sin);
 m.surface('frost',(x,u)=>[x,(W-.051)*u,H-crown(u)],[x0,x1],U);
 m.box('gunmetal',(x1+x0)*.5,0,1.046,x1-x0,2.573,.154);
 for(const end of lead?[-1]:both){
  const x=end<0?x0:x1;
  m.panel('frost',0,x,0,2.223,2.785,2.414,.17,.051);
  m.panel('tar',0,x+end*.089,0,2.135,1.321,2.241,.116,.16);
 }
 for(const a of both){
  const F=(x,z,d=0)=>shell(a,x,z,d),rev=a>0;
  m.surface('porcelain',(x,z)=>F(x,z),[x0,x1],Z,rev);
  // Cab door and side light stand on the nose itself (side views, RailFile.jp).
  const l=x0+1.805,r=rear?x1-1.523:lead?5.72:x1-1.813;
  m.part='picture-windows';
  m.patch('seal',F,l,r,1.996,2.923,.017,.035,2,2,rev);
  const panes=Math.round((r-l)/1.043);
  for(let i=0;i<panes;i++){
   const l1=mix(l,r,i/panes),r1=mix(l,r,(i+1)/panes);
   m.patch(i%3?'window':'sea',F,l1+.028,r1-.028,2.026,2.885,.024,.036,1,1,rev);
   if(m.mid){
    m.patch('visor',F,l1+.028,r1-.028,2.077,2.226,.027,.017,1,1,rev);
    m.patch('rubber',F,r1-.023,r1+.013,2.013,2.913,.028,0,1,1,rev);
   }
  }
  const first=rear?x1-.93:lead?5.72:x1;
  m.patch('jblue',F,x0,first,1.812,1.917,.016,0,1,1,rev);
  if(!s.later)m.patch('sorange',F,x0,first,1.741,1.787,.016,0,1,1,rev);
  for(const x of lead?[x0+1.006]:[x0+1.006,x1-1.006]){
   m.patch('edge',F,x-.471,x+.471,1.118,3.142,.021,.051,2,4,rev);
   m.patch('white',F,x-.452,x+.452,1.141,3.117,.032,.045,2,4,rev);
   m.patch('seal',F,x-.213,x+.213,2.037,2.913,.041,.052,1,1,rev);
   m.patch('glaze',F,x-.182,x+.182,2.071,2.883,.051,.025,1,1,rev);
   m.patch('jblue',F,x-.452,x+.452,1.812,1.917,.057,0,1,1,rev);
   if(!s.later)m.patch('sorange',F,x-.452,x+.452,1.741,1.787,.057,0,1,1,rev);
  }
  if(rear){
   m.patch('edge',F,x1-1.108,x1-.481,1.175,3.221,.014,.018,2,3,rev);
   m.patch('white',F,x1-1.084,x1-.501,1.198,3.202,.026,.018,2,3,rev);
   m.patch('glass',F,x1-.957,x1-.647,2.413,3.106,.038,.036,2,2,rev);
  }
 }
 if(lead)expressNose(m,s,rear);
 airUnit(m,s,lead?-2.979:.051,4.28,'local');
 if(role==='Pan')raiseCollector(m,s,-6.018,false,true);
 for(const a of both){
  truck(m,s,a<0?-7.178:lead&&!rear?6.267:7.178,!lead);
  for(let j=0;j<6;j++){
   const x=-4.294+j*1.62;
   m.box('steel',x,a*.764,.639,1.49,.947,.576);
   if(m.mid)for(let i=0;i<4;i++)m.box('grill',x,a*1.244,.475+i*.086,1.104,.036,.026);
  }
 }
}
