// 521 series, second production batch. The driving line through both panes
// stays clear. The through-door, gangway, lights, guards and skirt have
// independent depth; the coloured panels are individual interchangeable meshes.
const hfZ=[1.019,1.111,1.19,1.339,1.461,1.525,1.623,1.714,1.861,1.995,2.41,2.788,3.239,3.377,3.482,3.559,3.639,3.69];
const hfU=[.464,.502,.601,.707,.863,1.041,1.216,1.308,1.356,1.405,1.44,1.466,1.475];
const hfEdge=forebody([1.019,9.764,1.111,9.81,1.339,9.835,1.623,9.837,1.861,9.829,1.995,9.822,2.41,9.801,2.788,9.78,3.239,9.747,3.377,9.733,3.482,9.712,3.559,9.664,3.639,9.553,3.69,9.384]);
function hfF(u,z,d=0){
 const t=clamp((z-2.872)/.818),q=abs(u)/1.475;
 const bow=.137*q*q+cornerOffset(1.475,.238,u);
 return [hfEdge(z)-bow+d,
         u*(1-.046*clamp((1.864-z)/.845)),z-t*t*(.071*q*q+.099*q**7)];
}
function hokuShell(m,s){
 const F=hfF,W=s.half;
 m.part='cab-shell';
 const A=[...hfU.slice(1).reverse().map(x=>-x),-.464,0,...hfU];
 m.surface('nimbus',(u,z)=>F(u,z),A,hfZ.filter(z=>z<=1.861));
 m.surface('nimbus',(u,z)=>F(u,z),A,hfZ.filter(z=>z>=3.377));
 const roof=samples(-pi/2,pi/2,m.L(36,18,10)).map(t=>W*sin(t));
 m.surface('gray',(u,v)=>{
  const p=F(u,s.roof);
  return [mix(p[0],s.join,v),u,mix(p[2],s.roof-crown(u/W),smooth(v))];
 },roof,[0,.32,.64,1]);
 m.surface('steel',(u,v)=>{const p=F(u,1.019);return [mix(p[0],s.join,v),p[1],p[2]]},roof,[0,1],true);
 m.box('darkfloor',8.996,0,1.099,1.309,2.677,.066);
 for(const a of both){
  const rev=a<0,G=(u,z,d)=>F(a*u,z,d);
  const V=[1.861,1.995,2.41,2.788,3.239,3.377];
  m.surface('nimbus',(u,z)=>G(u,z,0),[.402,.464,.51],V,rev);
  m.surface('gray',(u,z)=>G(u,z,0),[1.312,1.352,1.405,1.44,1.466,1.475],V,rev);
  const edge=(k,z)=>{
   const p=G(W,z,0);
   return [mix(s.join,p[0],k),p[1],mix(z-crown(1)*map(z,2.72,s.roof)**2,p[2],k)];
  };
  m.surface('gray',edge,[0,.54,1],hfZ,a>0);
  m.patch('rubber',G,.455,1.376,1.818,1.888,.023,[.016,.024],10,2,rev);
  m.patch('seam',G,.436,1.39,3.289,3.477,.018,[.014,.098],12,4,rev);
  m.patch('rubber',G,.434,.512,1.864,3.402,.023,.016,2,4,rev);
  m.patch('rubber',G,1.299,1.404,1.842,3.391,.024,.022,7,4,rev);
  m.part='cab-windows';
  m.patch('cabclear',G,.502,1.322,1.866,3.346,.021,[.054,.048],m.L(12,7,4),5,rev,
     ([,,z])=>[map(z,1.866,3.346),1,0]);
  if(m.mid)paneReturn(m,G,.502,1.322,1.866,3.346,.058,[
    ['',-.024,.009,.018],['seal',-.009,.034],['rubber',.006,.039],['rubber2',.008,.017]
  ],rev);
  m.patch('visor',G,.509,1.319,3.271,3.346,.032,[.011,.045],8,2,rev);
  if(m.mid){
   lineOn(m,G,[[.483,1.889],[.483,3.389]],.037,.012,'liner');
   const P=[[1.054,1.74],[.799,2.095],[.732,2.749]];
   wiper(m,G,P[0],P[1],P[2],.058);
   lineOn(m,G,[[.677,1.658],[1.129,1.658]],.047,.011,'gunmetal');
  }
  m.part='lamp-bezel';
  ringPanel(m,G,.873,1.457,.532,.276,.071,.048,'well',.021,rev,8,3);
  m.patch('unlit',G,.646,1.099,1.34,1.409,.077,.021,6,1,rev);
  if(m.mid)for(const u of [.769,.969])lens(m,F,u*a,1.514,.078,.064,'shade');
  m.part='guard';
  m.panel('nimbus',2,9.711,a*1.346,1.819,.247,.209,.029,.097,.017);
  m.panel('rubber2',1,9.829,a*1.417,1.902,.277,1.035,.064,.061,.017);
  m.panel('under',1,9.819,a*1.455,1.91,.173,1.001,.056,.063,.012);
  if(m.near){
   for(let i=0;i<4;i++)
    m.rod('rubber',[9.763+.045*i,a*1.483,1.461],[9.763+.045*i,a*1.483,2.352],.013,6);
   m.rod('gunmetal',[9.657,a*1.351,1.805],[9.792,a*1.39,2.147],.032,7);
  }
 }
 m.part='gangway';
 // Raised bellows with a narrow, glazed centre through-door.
 m.patch('gray',F,-.448,.448,1.089,3.548,.013,.041,8,12);
 const D=hfDoor;
 m.patch('nimbus',D,-.413,.413,1.164,3.176,.017,[.047,.098],6,5);
 ringPanel(m,D,0,2.384,.571,1.204,.063,.024,'glass',.044,false,6,5);
 m.patch('screen',D,-.331,.331,3.239,3.548,.014,.024,6,3);
 for(const a of both){
  m.panel('rubber',0,9.881,a*.427,2.154,.08,2.101,.036,.165,.012);
  m.panel('nimbus',0,9.958,a*.429,2.148,.035,2.053,.014,.036,.005);
  m.panel('edge',0,9.889,a*.461,2.22,.038,2.013,.013,.122);
  if(m.mid){
   for(const z of [1.224,1.449,2.101,2.943,3.128]){
    washer(m,D,a*.423,z,.019,.014,'cast');
    m.box('steel',9.935,a*.427,z,.071,.078,.047);
   }
   const u=a*.337;
   m.path('satin',[[9.897,u,2.515],[9.937,u,2.511],[9.939,u,2.309],[9.894,u,2.303]],.011);
   m.rod('edge',[9.859,u,3.244],[9.977,u,3.244],.042,10);
   m.rod('rubber2',[9.909,u,3.244],[9.983,u,3.244],.019,8);
  }
 }
 m.panel('rubber',0,9.876,0,3.167,.897,.112,.04,.201,.018);
 m.panel('tar',0,9.881,0,1.153,.856,.078,.03,.207,.012);
 m.panel('nimbus',0,9.862,0,1.059,.534,.205,.037,.134);
 m.patch('rubber',D,-.272,.273,1.098,1.144,.042,.019,4,1);
 if(m.mid){
  m.rod('polish',[9.961,-.363,1.817],[9.961,-.242,1.817],.012,6);
  for(const a of both){
   m.panel('steel',0,9.946,a*.235,1.246,.053,.094,.007,.07);
   m.rod('cast',[9.969,.193*a,1.241],[9.991,.193*a,1.241],.016,6);
   m.rod('polish',[9.951,.129*a,1.344],[9.963,.129*a,1.344],.013,6);
  }
 }
 m.part='pilot';
 for(const a of both){
  const P=(u,z,d=0)=>[9.791-.174*clamp((.99-z)/.75)-.283*(u/1.313)**3+d,
   a*u*(1-.13*map(1.019-z,0,.748)),z];
  const lo=z=>.609-.117*smooth((.641-z)/.104);
  for(const [b,t,mat] of [[.298,.553,'gunmetal'],[.553,1.035,'satin']]){
   m.surface(mat,(v,z)=>P(mix(lo(z),1.354,v),z),samples(0,1,m.L(13,6,4)),[b,mix(b,t,.16),mix(b,t,.5),t],a<0);
   m.surface('steel',(v,z)=>P(1.354,z,-v),[0,.426],[b,t],a<0);
   m.surface('under',(v,z)=>P(lo(z),z,-v),[0,.094],[b,t],a>0);
  }
  m.panel('well',0,9.117,a*.795,.711,.708,.553,.111,.483);
  m.rod('gunmetal',[9.254,a*.288,.73],[9.601,a*.781,.74],.062,8);
  if(m.mid){
   for(const u of [.635,.98]){
    lineOn(m,P,[[u,.565],[u,1.026]],.005,.005,'grill');
    for(let j=0;j<3;j++)washer(m,P,u+.024,.639+.166*j,.009,.012,'edge');
   }
   m.panel('bright',0,9.485,a*1.126,.897,.247,.163,.019,.035);
  }
 }
 coupling(m,9.971,.731,true);
 m.panel('frost',0,9.932,0,.893,.33,.286,.03,.166,.023);
 m.panel('satin',0,9.952,0,.576,.456,.324,.047,.138,.021);
 for(const z of [.505,.651]){
  m.panel('edge',0,10.018,0,z,.392,.123,.026,.031);
  m.panel('bright',0,10.025,0,z,.351,.111,.029,.029);
 }
 if(m.near)for(const a of both)for(const z of [.466,.603,.692])
  m.rod('gunmetal',[10.018,a*.192,z],[10.034,a*.192,z],.011,6);
 m.part='cab-equipment';
 m.rod('gunmetal',[9.063,0,3.674],[9.063,0,3.772],.112,10);
 m.rod('cast',[9.063,-.135,3.758],[9.063,.135,3.758],.115,12);
}
function hfDoor(u,z,d=0){
 return [9.904+.021*map(3.22-z,0,2.144)+d,u,z];
}
function hokuLights(m,back){
 m.part=back?'rear-lamps':'headlamps';
 for(const a of both){
  const G=(u,z,d)=>hfF(a*u,z,d);
  if(back){
   m.patch('tail',G,.651,1.093,1.353,1.4,.091,.016,6,2,a<0);
   continue;
  }
  for(const u of [.769,.969])lens(m,hfF,u*a,1.514,.067,.09,u>.9?'warm':'led');
 }
}
