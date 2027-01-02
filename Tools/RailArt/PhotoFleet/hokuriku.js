// 521 series, second production batch. The driving line through both panes
// stays clear. The through-door, gangway, lights, guards and skirt have
// independent depth; the coloured panels are individual interchangeable meshes.
const hfZ=[1.019,1.111,1.19,1.339,1.461,1.525,1.623,1.714,1.861,1.995,2.41,2.788,3.239,3.377,3.482,3.559,3.639,3.69];
const hfCorner=.42,hfFlat=1.475-hfCorner;
const hfU=[.464,.502,.601,.707,.863,1.0,...samples(0,pi/2,9).map(q=>hfFlat+hfCorner*sin(q))];
const hfTone=[.50,.50,.525];
const hfEdge=forebody([1.019,9.764,1.111,9.81,1.339,9.835,1.623,9.837,1.861,9.829,1.995,9.822,2.41,9.820,2.788,9.816,3.239,9.806,3.377,9.797,3.482,9.771,3.559,9.710,3.639,9.580,3.69,9.400]);
function hfF(u,z,d=0){
 const t=clamp((z-2.872)/.818),q=abs(u)/1.475;
 const bow=.16*q*q+cornerOffset(1.475,hfCorner,u);
 return [hfEdge(z)-bow+d,
         u*(1-.046*clamp((1.864-z)/.845)),z-t*t*(.071*q*q+.099*q**7)];
}
// The windscreens run round the corner, so they are laid out along the girth:
// w follows the face and then the arc, up to the car side at hfGirth.
const hfGirth=hfFlat+hfCorner*pi/2;
function hfW(w,z,d=0){
 const a=abs(w),q=Math.max(0,a-hfFlat)/hfCorner,u=(w<0?-1:1)*(q>0?hfFlat+hfCorner*sin(Math.min(q,pi/2)):a);
 const p=hfF(u,z);
 return [p[0]+d*cos(q),p[1]+(w<0?-1:1)*d*sin(q),p[2]];
}
// Closed outline with one radius per corner: low inner, low outer, high outer, high inner.
function hfLoop(l,r,b,t,R,n,k){
 const C=[[l,b,1,1,pi],[r,b,-1,1,1.5*pi],[r,t,-1,-1,0],[l,t,1,-1,.5*pi]],out=[];
 C.forEach(([x,z,sx,sz,a0],i)=>{
  const q=R[i];
  for(let j=0;j<=n;j++){const a=a0+j/n*pi/2;out.push([x+sx*q+q*cos(a),z+sz*q+q*sin(a)])}
  const [X,Z,SX,SZ,A]=C[(i+1)%4],Q=R[(i+1)%4],from=out[out.length-1],to=[X+SX*Q+Q*cos(A),Z+SZ*Q+Q*sin(A)];
  for(let j=1;j<k;j++)out.push([mix(from[0],to[0],j/k),mix(from[1],to[1],j/k)]);
 });
 out.push(out[0]);
 return out;
}
function hokuScreens(m){
 const n=m.L(6,3,1),k=m.L(9,4,2);
 for(const a of both){
  const rev=a<0,G=(w,z,d=0)=>hfW(a*w,z,d);
  const L=(l,r,b,t,R)=>hfLoop(l,r,b,t,R,n,k);
  const cell=L(.4,hfGirth,1.8,3.44,[.001,.001,.001,.001]);
  const edge=L(.468,1.665,1.83,3.415,[.08,.27,.1,.05]),pane=L(.52,1.61,1.885,3.36,[.06,.23,.07,.035]);
  const at=(P,d)=>P.map(([w,z])=>G(w,z,d));
  m.part='cab-shell';
  m.grid('satin',[at(cell,0),at(edge,0)],rev,true,hfTone);
  m.part='cab-windows';
  m.grid('rubber',[at(edge,.001),at(edge,.012)],rev,false);
  m.grid('gunmetal',[at(edge,.012),at(pane,.012)],rev,true);
  m.grid('seal',[at(pane,.012),at(pane,-.035)],rev,false);
  const cut=(z,lo,hi)=>z<1.885+lo?lo-sqrt(Math.max(0,lo*lo-(1.885+lo-z)**2)):z>3.36-hi?hi-sqrt(Math.max(0,hi*hi-(z-3.36+hi)**2)):0;
  m.patch('cabclear',G,z=>.52+cut(z,.06,.035),z=>1.61-cut(z,.23,.07),1.885,3.36,.004,0,m.L(18,10,6),m.L(20,10,6),rev);
 }
}
function hokuShell(m,s){
 const F=hfF,W=s.half;
 m.part='cab-shell';
 const A=[...hfU.slice(1).reverse().map(x=>-x),-.464,0,...hfU];
 const low=[...hfZ.filter(z=>z<1.8),1.8],high=[3.44,...hfZ.filter(z=>z>3.45)];
 m.surface('satin',(u,z)=>F(u,z),A,low,false,true,hfTone);
 m.surface('satin',(u,z)=>F(u,z),A,high,false,true,hfTone);
 hokuScreens(m);
 const roof=samples(-pi/2,pi/2,m.L(36,18,10)).map(t=>W*sin(t));
 m.surface('satin',(u,v)=>{
  const p=F(u,s.roof);
  return [mix(p[0],s.join,v),u,mix(p[2],s.roof-crown(u/W),smooth(v))];
 },roof,[0,.32,.64,1],false,true,hfTone);
 m.surface('steel',(u,v)=>{const p=F(u,1.019);return [mix(p[0],s.join,v),p[1],p[2]]},roof,[0,1],true);
 m.box('darkfloor',8.996,0,1.099,1.309,2.677,.066);
 for(const a of both){
  const rev=a<0,G=(u,z,d)=>F(a*u,z,d);
  const edge=(k,z)=>{
   const p=G(W,z,0);
   return [mix(s.join,p[0],k),p[1],mix(z-crown(1)*map(z,2.72,s.roof)**2,p[2],k)];
  };
  m.surface('satin',edge,[0,.54,1],hfZ,a>0,true,hfTone);
  m.part='cab-windows';
  if(m.mid){
   const P=[[1.054,1.74],[.799,2.095],[.732,2.749]];
   wiper(m,G,P[0],P[1],P[2],.058);
   lineOn(m,G,[[.677,1.658],[1.129,1.658]],.047,.011,'gunmetal');
  }
  m.part='lamp-bezel';
  ringPanel(m,G,.873,1.457,.532,.276,.071,.048,'well',.021,rev,8,3);
  m.patch('unlit',G,.646,1.099,1.34,1.409,.077,.021,6,1,rev);
  if(m.mid)for(const u of [.769,.969])lens(m,F,u*a,1.514,.078,.064,'shade');
  m.part='guard';
  // Anti-fall hood: a pressed outer shell carrying a deep rubber cushion.
  // Colours and heights from Commons, set HF05 at Kaga: dark moulding on a grey bracket,
  // with a grey foot that turns in towards the chin.
  m.panel('rubber',1,9.73,a*1.497,1.915,.30,1.085,.07,.05,.014);
  m.panel('tar',1,9.765,a*1.437,1.915,.34,1.065,.075,.060,.018);
  if(m.mid)m.box('satin',9.66,a*1.385,1.880,.13,.20,.115);
 }
 m.part='gangway';
 // Dark surround standing a little proud, with the silver through-door in it.
 const D=hfDoor;
 m.surface('satin',(u,z)=>F(u,z),[-.4,0,.4],[1.8,2.4,2.9,3.2,3.44],false,true,hfTone);
 m.patch('gunmetal',D,-.47,.47,1.86,3.56,.01,[.012,.07],6,8);
 m.patch('satin',D,-.47,.47,1.05,1.862,.01,0,6,4,false,hfTone);
 for(const a of both){
  m.surface('gunmetal',(d,z)=>D(a*.47,z,d),[-.15,.01],[1.86,2.5,3.1,3.5],a<0);
  m.surface('satin',(d,z)=>D(a*.47,z,d),[-.15,.01],[1.05,1.5,1.862],a<0,true,hfTone);
 }
 m.surface('gunmetal',(u,d)=>D(u,3.555,d),[-.41,.41],[-.24,.01],true);
 m.patch('seam',D,-.362,.362,1.2,3.205,.014,[.03,.06],5,6);
 m.patch('satin',D,-.346,.346,1.216,3.19,.02,[.03,.055],5,6,false,[.48,.48,.50]);
 ringPanel(m,D,0,2.46,.6,1.18,.07,.026,'glass',.036,false,6,5);
 m.patch('screen',D,-.335,.335,3.235,3.47,.016,.024,6,3);
 if(m.mid){
  m.rod('polish',D(-.3,1.82,.05),D(-.18,1.82,.05),.012,6);
  for(const a of both)for(const z of [1.42,2.2,3.0])m.panel('steel',0,D(0,z)[0]+.022,a*.352,z,.03,.11,.006,.026);
  // Latch bracket across the sill.
  m.panel('steel',0,D(0,1.27)[0]+.03,0,1.27,.6,.13,.03,.03,.008);
  for(const u of [-.21,-.07,.07,.21])m.rod('cast',D(u,1.29,.03),D(u,1.29,.075),.02,7);
 }
 // Steel frame for the gangway bellows, hung from two eyes beside the blind.
 // Farther away a plain dark rim is enough.
 if(!m.near)cabRim(m,D,.488,1.120,3.225,.085,[['rubber',0,0,0,.098]]);
 else gangwayFrame(m,D,{w:.488,b:1.120,t:3.225,r:.085,d:.098,rubber:true,metal:[.17,.165,.155],cloth:[.035,.035,.036],lugAt:.405,tieAt:2.1});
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
 if(m.near){
  const P=(u,z,d=0)=>[9.791-.174*clamp((.99-z)/.75)-.283*(-u/1.313)**3+d,u*(1-.13*map(1.019-z,0,.748)),z];
  lettering(m,P,'25',-1.2,.95,.075,.05,.006,'frost');
 }
 coupling(m,9.971,.731,true);
 m.panel('tin',0,9.932,0,.893,.33,.286,.03,.166,.023);
 m.panel('satin',0,9.952,0,.576,.456,.324,.047,.138,.021);
 for(const z of [.505,.651]){
  m.panel('edge',0,10.018,0,z,.392,.123,.026,.031);
  m.panel('bright',0,10.025,0,z,.351,.111,.029,.029);
 }
 if(m.near)for(const a of both)for(const z of [.466,.603,.692])
  m.rod('gunmetal',[10.018,a*.192,z],[10.034,a*.192,z],.011,6);
 m.part='cab-equipment';
 m.panel('steel',2,8.5,0,3.725,.4,.3,.05,.07,.012);
 m.panel('gunmetal',2,8.5,0,3.82,.3,.42,.07,.13,.03);
 for(const a of both)m.rod('cast',[8.5,a*.1,3.82],[8.72,a*.1,3.82],.055,10,.075);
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
  for(const u of [.769,.969])lens(m,hfF,u*a,1.514,.067,.09,u>.9?'warm':'amber');
 }
}
