// MSE and M600 share the exterior. Orientation along the approach to Shinjuku:
// 60251 leads with a connecting cab, 60551 has the curved escape door.
// The RSE uses one uninterrupted compound-curved pane over both lamp boxes.
// Profiles are interpolated photographic sections, not works drawings.
// Photo-based approximations. See Nihon Sharyo, oer60000.htm.
// Keep all body colours in the existing regional vertex-tint palette.
const mseBlue=paintB3('488fc0'),mseRed=paintB3('ed532a');
const mseSill=paintB3('3776a1'),msePin=paintB3('e0ecf0');
const rseSea=paintB3('6fc4d6'),rsePink=paintB3('b96083');
const romanceRoles={MSE:['End','Rear','Mid','Pan'],RSE:['End','Rear','Mid','Pan','Upper']};
function mseRoofSamples(m,W,back){
 const r=(back?.564:.523)-.089;
 const wing=cutline(0,1,m.L(16,9,6)).slice(1).map(v=>mix(r,W,sin(pi*.5*v)));
 return [...wing.slice().reverse().map(u=>-u),...cutline(-1,1,8).map(u=>u*r),...wing].map(u=>u/W);
}
function romanceFront(m,s){
 const {half:W,roof:H,join:J,blue,back}=s;
 const flat=blue&&!back;
 const Zx=flat?
  [.314,9.49,.382,9.565,.555,9.617,.982,9.693,1.086,9.747,1.177,9.75,1.649,9.752,2.019,9.75,2.285,9.746,2.978,9.732,3.217,9.714,3.316,9.694,3.406,9.652,3.562,9.504,3.662,9.274,3.725,8.996,H,8.73]:
  blue?[.261,9.432,.329,9.504,.432,9.536,.467,9.599,.501,9.688,
        .586,9.753,.765,9.804,.961,9.847,1.072,9.86,1.175,9.841,
        1.277,9.785,1.398,9.711,1.645,9.561,1.824,9.443,
        2.046,9.282,2.301,9.077,2.574,8.846,2.832,8.597,
        3.096,8.297,3.279,8.033,3.427,7.763,3.545,7.474,
        3.642,7.125,3.714,6.691,H,6.205]:
  [.291,9.986,.372,9.981,.643,10.047,.704,10.143,.811,10.282,.935,10.357,1.139,10.384,1.34,10.357,1.488,10.317,1.858,10.204,2.012,10.115,2.12,10.013,2.643,9.515,3.251,8.868,3.519,8.49,3.691,8.16,3.797,7.878,3.865,7.558,H,6.98];
 // The two streamlined cabs retain their raked windshields. Use the
 // local profile normal to offset the glazing and the integral lamp panels.
 const stockContour=forebody(Zx);
 // Preserve both the lamp mounting plane and the foot of the glass.
 // At the high point of the nose the shell leaves the skirt vertically,
 // then rolls back into the rake of the windscreen with matched tangents.
 const rounded=blue&&!flat,heel=1.072,sill=2.028,span=sill-heel;
 const upperSlope=(stockContour(sill+.0001)-stockContour(sill-.0001))/.0002;
 const contour=z=>{
  if(!rounded||z<=heel||z>=sill)return stockContour(z);
  const t=(z-heel)/span,k=1-t;
  return mix(stockContour(heel),stockContour(sill),t*t*(3-2*t))
      -span*upperSlope*t*t*k+.24*t*t*k*k;
 };
 const F=(u,z,d=0)=>{
  const q=u/W,y=q*q;
  const rake=flat?0:map(z,1.238,2.1);
  const trim=map(z,H-.991,H);
  const lower=1-map(z,Zx[0],1.145);
  // Raked glass rolls into the cheeks. Ease the change in curvature at
  // both ends of the waist so the normal does not kink through the band.
  const roll=rake*rake*(3-2*rake);
  const edge=flat?.082:blue?.186+.225*roll:.18+.381*rake;
  const radius=flat?.246:blue?.331:.32;
  const flare=1-(flat?.105:blue?.148:.073)*lower**2-.042*trim**2;
  const gradient=d?(contour(z-.005)-contour(z+.005))/.01:0;
  const dn=d/Math.sqrt(1+gradient**2);
  // Carry the upper cheeks forward into the dome. Limit the total
  // setback to keep the outer eave ahead of the saloon at all heights.
  // Tighten the wrap towards both outside corners, leaving the ridge
  // clear of the emergency hatch and rejoining the old shoulder at the sill.
  const t=map(z,heel,sill);
  const cheek=rounded?.054*(16*t*t*(1-t)*(1-t))*y:0;
  const setback=edge*(.57*y+.43*y**3)+cornerOffset(W,radius,u)+cheek;
  const dome=blue?1-(flat?.62:.76)*map(z,3.427,H)**2:1;
  return [blue?contour(z)-dome*setback+dn:contour(z)-edge*(.57*y+.43*y**3)-cornerOffset(W,radius,u)+dn,
      u*flare,z+.081*lower*y-crown(q)*trim**2+gradient*dn];
 };
 s.map=F;
 const U=samples(-pi/2,pi/2,m.L(36,22,14)).map(x=>W*sin(x));
 const Z=Zx.filter((v,i)=>i%2===0);
 if(m.near)for(let i=Z.length-1;i>0;i--)if(Z[i]-Z[i-1]>.14)Z.splice(i,0,.5*(Z[i]+Z[i-1]));
 if(rounded)Z.push(...samples(heel,sill,m.L(18,12,7)));
 const floor=Z[0],body=blue?mseBlue:null;
 m.part=flat?'connecting-cab':blue?'evacuation-cab':'panoramic-cab';
 const split=blue?1.177:1.139;
 const low=blue?(flat?.49:.581):0,high=flat?1.122:1.042;
 const hole=flat?.523:.564;
 const outline=z=>hole-inset(z,low,high,.061,.089);
 // Shared cross sections at the two lips of the coupling recess.
 const flank=cutline(0,1,m.L(16,9,6)),centre=cutline(-1,1,8);
 const section=z=>{
  if(!blue)return U;
  const r=outline(z),wing=flank.slice(1).map(v=>mix(r,W,sin(pi*.5*v)));
  return [...wing.slice().reverse().map(u=>-u),...centre.map(u=>u*r),...wing];
 };
 const roofU=blue?mseRoofSamples(m,W,back).map(q=>q*W):U,baseU=section(low);
 const recessRows=roundedRows(low,high,.061,.089,m.round,2);
 if(blue){
  const rise=h=>h<=H-.991?h:H-.991+(.991**2)/(2*.331)*(1-Math.sqrt(1-4*.331*(h-H+.991)/(.991**2)));
  Z.push(...recessRows,low,high,split,...romanceWallRows(H).slice(0,-1).map(rise));
  Z.sort((a,b)=>a-b);
  for(let i=Z.length-1;i>0;i--)if(Z[i]-Z[i-1]<1e-8)Z.splice(i,1);
 }
 const face=(tint,b,t,crop=false)=>{
  const cuts=Z.filter(z=>z>b&&z<t);
  if(crop){
   const S=[b,...cuts,t];
   for(const a of both){
    const P=(v,z)=>F(mix(a*outline(z),a*W,sin(pi*.5*v)),z);
    m.surface('white',P,flank,S,a<0,true,tint);
    m.surface('gunmetal',(v,z)=>{const p=F(a*outline(z),z);return [p[0]-.658*v,p[1],p[2]]},[0,1],S,a>0);
   }
   for(const z of [b,t])m.surface('gunmetal',(u,v)=>{const p=F(u*outline(z),z);return [p[0]-.658*v,p[1],p[2]]},cutline(-1,1,8),[0,1],z===t);
   m.box('well',contour((b+t)/2)-.572,0,(b+t)/2,.164,1.253,t-b+.152);
  }else m.surface('white',(u,z)=>F(u,z),t<=low?baseU:roofU,[b,...cuts,t],false,true,tint);
 };
 if(blue){
  face(mseSill,floor,flat?.382:.467);
  face(body,flat?.382:.467,low);face(body,low,high,true);face(body,high,H);
 }
 else{face(rseSea,floor,split);face(null,split,H)}
 // Return surfaces meet the saloon at identical ordinate and roof radius.
 const shoulder=(a,v,z,d=0)=>{
  const p=F(a*W,z);
  if(blue){
   const k=1-map(z,floor,.983);
   const seam=J+k*(flat?.536:1.84);
   const h=z-crown(1)*map(z,H-.991,H)**2+(.983-floor)*k;
   return [mix(seam,p[0],v),mix(a*romanceWallWidth(s,h),p[1],v)+a*d,mix(h,p[2],v)];
  }
  const k=1-map(z,floor,1.119);
  const seam=J+k*(flat?.536:blue?1.84:1.352);
  return [mix(seam,p[0],v),mix(romanceWidth(s,z)*a,p[1],v)+a*d,
   mix(z-crown(1)*map(z,H-.991,H)**2+.691*k,p[2],v)];
 };
 for(const a of both){
  const Q=(v,z,d)=>shoulder(a,v,z,d);
  const trim=(tint,b,t,d=.0)=>m.surface('white',(v,z)=>Q(v,z,d),[0,.274,.632,1],[b,...Z.filter(z=>z>b&&z<t),t],a>0,true,tint);
  trim(blue?body:rseSea,floor,split);
  trim(body,split,H);
  if(blue){
   // The vermilion line leaves the straight body with zero slope and
   // tapers to a point below the triangular quarter light.
   const reach=flat?.495:1;
   const edge=v=>1.875-(flat?.031:.534)*v*v;
   m.part='mse-nose-stripe';
   for(const [tint,dv] of [[msePin,-.027],[mseRed,0]]){
    const h=dv?.027:.071;
    const bands=(v,z,d)=>Q(v*reach,z,d);
    m.ribbon('white',bands,samples(0,1,12),v=>[v,edge(v)+dv*(1-v**3)],v=>[v,edge(v)+(dv+h)*(1-v**3)],.012,a>0,tint);
   }
   m.part=flat?'connecting-cab':'evacuation-cab';
  }else{
   m.surface('white',(v,z)=>Q(v,z,.029),[0,.35,.6,.78,.95,1],[1.171,1.193,1.221,1.242],a>0,true,rsePink);
   m.surface('white',(v,z)=>lerp(Q(1,z,.029),F(a*W,z,.039),v),[0,1],[1.171,1.242],a>0,true,rsePink);
  }
  // Back the narrow vertical joint by an internal overlap. The skirt
  // return undercuts the side and must not show sky through the joint.
  m.surface('white',(v,z)=>{const p=Q(0,z);return [p[0]+v,p[1]-a*.026,p[2]]},[-.102,.151],Z.filter(z=>z>=.955),a>0,true,body);
  const lowEdge=v=>flat?2.042:blue?2.046+.122*v:2.125+.031*v;
  if(blue){
   m.part='mse-quarter-light';
   if(flat){
    for(const [mat,k,d] of [['seal',0,.018],['glass',.031,.032]])
     m.patch(mat,Q,z=>.526+k+.042*(z-1.95),z=>.958-k-.098*(z-1.95),1.95+k,2.93-k,d,.061,5,5,a>0);
   }else{
    // The aft edge of the quarter light is nearly vertical in profile.
    for(const [mat,k,d] of [['seal',0,.018],['windscreen',.032,.033]]){
     const edge=(v,z,depth)=>{
      const x=mix(7.76-.158*(z-2.13)+k,8.805-k*2,v);
      return Q((x-J)/(Q(1,z)[0]-J),z,depth);
     };
     m.surface(mat,(v,t)=>edge(v,mix(2.115-.149*v+k,2.826-.521*v-.245*v*v-k,t),d),
       samples(0,1,m.L(11,7,4)),samples(0,1,m.L(6,4,2)),a>0);
    }
   }
   m.part=flat?'connecting-cab':'evacuation-cab';
  }else if(!flat){
   const end=v=>mix(3.213,3.291,v);
   for(const [mat,k,d] of [['seal',0,.014],['windscreen',.031,.026]]){
    const v0=.066+k,v1=blue?.942-k:.988;
    m.ribbon(mat,Q,samples(v0,v1,9),v=>[v,lowEdge(v)+k],v=>[v,end(v)-k],d,a>0);
   }
  }else{
   m.patch('seal',Q,.197,.88,2.11,3.085,.027,.075,5,4,a>0);
   m.patch('glass',Q,.232,.842,2.149,3.046,.038,.059,5,4,a>0);
  }
 }
 m.surface('white',(u,t)=>{const p=F(u,H);return [mix(p[0],J,t),mix(p[1],u*romanceWidth(s,H)/W,t),mix(p[2],H-crown(u/W),t)]},roofU,blue?[0,.368,.726,1]:[0,.24,.56,1],false,true,body);
 if(blue){
  const X=shoulder(1,0,floor)[0],Y=romanceWallWidth(s,.983);
  m.surface('under',(u,v)=>lerp([X,Y*u/W,.983],F(u,floor),v),baseU,[0,.274,.632,1],false);
  m.surface('under',(u,x)=>[x,Y*u/W,.983],baseU,[J,X],false);
 }else m.surface('under',(u,v)=>{const p=F(u,floor);return [mix(p[0],J,v),p[1],mix(p[2],.995,v)]},U,[0,1],true);
 if(blue)mseMask(m,F,flat,s.own,s.joint);
 else rseMask(m,F,back,W);
}
// Driver's eye in this coordinate system is (7.35,+.82,2.655).
// The opaque lining ends at the same three apertures as throughGlass.
function mseCab(m,F){
 if(!m.mid)return;
 m.part='cab-lining';
 const l=6.12,W=1.252,b=1.48,t=3.092;
 const skin=(u,z)=>{const p=F(u,z);return [p[0]-.074,u,z]};
 const cols=[-W,-1.105,-.938,-.789,-.093,.021,1.105,W];
 const rows=[b,1.89,2.12,2.944,t];
 for(let i=1;i<cols.length;i++){
  const U=samples(cols[i-1],cols[i],m.L(6,3,1));
  if(i%2)m.surface('desk',skin,U,rows,true);
  else{
   m.surface('desk',skin,U,rows.slice(0,3),true);
   m.surface('factory',skin,U,rows.slice(3),true);
   for(const z of [2.12,2.944])m.surface('rubber',(u,v)=>lerp(skin(u,z),F(u,z),v),U,[0,1],z===2.944);
  }
  for(const z of [b,t])m.surface(z===b?'rubber':'factory',(u,v)=>lerp([l,u,z],skin(u,z),v),U,[0,1],z===b);
 }
 for(const a of both){
  const side=(x,z)=>[mix(l,skin(a*W,z)[0],x),a*W,z];
  m.surface('factory',side,[0,1],[b,1.89,2.12],a<0);
  m.surface('factory',side,[0,1],[2.8,t],a<0);
  const edge=(x,z)=>[x,a*W,z];
  m.surface('desk',edge,[l,6.97],[2.12,2.8],a<0);
  m.surface('desk',edge,[7.272,7.68],[2.12,2.8],a<0);
  m.surface('desk',(v,z)=>[mix(7.68,skin(a*W,z)[0],v),a*W,z],[0,1],[2.12,2.8],a<0);
  m.box('rubber',7.123,a*1.232,2.089,.429,.043,.063);
  m.box('desk',7.27,a*1.164,1.817,2.235,.192,.375);
  m.box('rubber2',7.27,a*1.156,2.018,2.24,.213,.042);
  m.box('rubber2',7.023,a*.936,3.034,1.784,.254,.111);
  m.box('halo',7.023,a*.936,2.975,1.295,.056,.009);
 }
 m.box('factory',7.192,0,3.06,2.13,1.64,.044);
 m.box('desk',8.397,0,1.774,.514,2.361,.414);
 m.box('rubber',8.437,0,1.995,.544,2.358,.048);
}
function mseInterior(m,s){
 if(!m.mid)return;
 const L=-6.51,R=s.joint?7.61:s.cab?6.12:9.343,C=(L+R)*.5,D=R-L;
 const wall=1.319;
 const wood=paintB3('aa7149'),cloth=paintB3('554f51'),carpet=paintB3('746251');
 m.part='mse-interior';
 const plank=(x,y,z,l,w,h,tint)=>{
  const start=m.faces.length;
  m.box('white',x,y,z,l,w,h);
  for(let i=start;i<m.faces.length;i++)for(const p of m.faces[i].slice(1,4))
   for(let k=0;k<3;k++)p[6+k]=tint[k];
 };
 plank(C,0,1.111,D,2.656,.084,carpet);
 const ceiling=y=>3.436-.293*(y/wall)**2;
 m.surface('ivory',(x,y)=>[x,y,ceiling(y)],[L,R],samples(-wall,wall,m.L(28,12,6)),true);
 if(m.near)for(let i=-23;i<=23;i++){
  const y=i*.047;
  m.box('sand',C,y,ceiling(y)-.006,D,.005,.009);
 }
 const left=-6.515,right=s.joint?7.042:s.cab?5.78:9.181;
 const panes=s.cab&&!s.joint?7:Math.round((right-left)/1.966);
 for(const a of both){
  const y=a*wall;
  m.box('ivory',C,y,1.567,D,.063,.854);
  m.box('ivory',C,y,2.996,D,.063,.356);
  m.box('liner',C,y-a*.031,1.996,D,.089,.047);
  m.box('liner',C,y-a*.024,2.811,D,.081,.045);
  for(let i=0;i<=panes;i++){
   const x=mix(left,right,i/panes);
   m.box('liner',x,y,2.399,.092,.067,.829);
   if(i&&m.near)m.box('satin',x-.056,y-a*.037,2.39,.012,.012,.771);
  }
  m.box('sand',(right+R)*.5,y,2.407,R-right,.068,.869);
  m.box('liner',C,a*1.11,2.893,D,.433,.065);
  m.box('gunmetal',C,a*.891,2.921,D,.045,.112);
  m.box('halo',C,a*.936,2.852,D,.025,.019);
  m.box('sand',C,a*1.067,3.151,D,.252,.058);
  m.box('warm',C,a*.943,3.177,D,.048,.025);
  if(m.near)for(let j=1;j<=6;j++)m.box('gray',C,a*(.955+j*.05),2.854,D,.016,.014);
 }
 for(const a of both){
  const x=a>0?R:L;
  plank(x,0,2.289,.062,2.649,2.327,wood);
  m.box('liner',x-a*.055,0,2.061,.066,.914,1.834);
  m.box('glass',x-a*.094,0,2.192,.024,.801,1.466);
  m.box('satin',x-a*.115,0,2.053,.025,.021,1.758);
  m.box('screen',x-a*.074,0,3.116,.126,1.157,.317);
  m.box('factory',x-a*.14,0,3.116,.014,.929,.164);
  if(m.near)for(const j of both){
   m.box('glass',x-a*.044,j*.857,2.44,.039,.768,.871);
   m.box('satin',x-a*.078,j*.855,1.982,.09,.792,.033);
  }
 }
 m.part='mse-seating';
 const n=Math.floor((D-.52)/1.005);
 for(let i=0;i<n;i++){
  const x=C+(i-(n-1)/2)*1.005;
  for(const a of both){
   m.box('gunmetal',x,a*.799,1.336,.279,.573,.351);
   for(const offset of [.542,1.019]){
    const y=a*offset;
    plank(x,y,1.562,.49,.449,.128,cloth);
    const start=m.faces.length;
    m.block('white',(u,v,d)=>[x-.218-.109*v+d,y+u,1.986+v],.449,.908,.064,.125,0,m.near?2:1);
    for(let j=start;j<m.faces.length;j++)for(const p of m.faces[j].slice(1,4))
     for(let k=0;k<3;k++)p[k+6]=cloth[k];
    m.surface('white',(u,v)=>[x-.284-.109*v,y+u,1.986+v],[-.19,.19],[-.314,.349],true,true,wood);
    if(m.near){
     m.box('satin',x-.326,y,2.34,.013,.384,.014);
     m.box('rust',x-.194,y,2.363,.042,.318,.159);
     m.box('satin',x-.309,y,1.932,.038,.052,.039);
    }
   }
   for(const q of [.307,.781,1.258])m.box('liner',x+.012,a*q,1.764,.439,.047,.064);
  }
 }
}
function mseMask(m,F,flat,own=null,joint=false){
 m.part='windscreen';
 const w=flat?1.325:1.319,b=flat?2.01:2.028,t=flat?3.261:3.226;
 // The outer pair of pillars converge to a narrower brow. The skirt
 // of the glass has much larger corner radii than the upper edge.
 const G=flat?F:(u,z,d)=>{
  const top=map(z,b,t),q=u/w;
  return F(u*(1-.071*top*top),z-.047*q*q*top*top,d);
 };
 m.patch('seal',G,-w,w,b,t,.024,[flat?.149:.286,flat?.069:.044],m.L(29,17,10),7);
 m.patch('windscreen',G,-w+.035,w-.035,b+.043,t-.034,.042,[flat?.122:.261,flat?.045:.028],m.L(29,17,10),6);
 m.patch('obsidian',G,-1.251,1.251,t-(flat?.222:.151),t-.032,.055,.035,22,2);
 if(m.mid){
  m.part='mse-screen-trim';
  for(const a of both){
   const u=a*(w-.018);
   m.path('rubber2',samples(b+.24,t-.079,12).map(z=>G(u,z,.047)),.009,5);
  }
  m.part='windscreen';
 }
 if(flat){
  m.patch('edge',F,-.466,.466,1.199,3.281,.067,.01,10,10,false,[.47,.49,.5]);
  m.patch('white',F,-.456,.456,1.211,3.268,.072,.01,10,10,false,mseBlue);
  m.patch('seal',F,-.465,.465,b-.008,t,.079,.009,9,6);
  for(const a of both){
   const c=a*.237;
   m.patch('windscreen',F,c-.193,c+.193,b+.038,t-.061,.087,.01,4,4);
   noseSeam(m,F,.461*a,1.206,3.264,.092,'rubber',.013);
   wiper(m,F,[a*.98,1.91],[a*1.167,2.272],[a*1.194,2.645],.093);
   const u=a*.954;
   m.patch('nightTrim',F,u-.247,u+.247,.999,1.144,.031,.059,9,3);
   m.patch('obsidian',F,u-.227,u+.227,1.016,1.126,.046,.051,9,2);
   lens(m,F,a*.824,1.071,.046,.062,joint?'unlit':'beam');
   lens(m,F,a*.962,1.071,.036,.06,'marker');
   lens(m,F,a*1.071,1.071,.036,.059,'unlit');
  }
  noseSeam(m,F,0,1.213,3.295,.087,'rubber2',.012);
  if(!joint)display(m,F,-.864,3.032,.606,.206,'ふじさん','FUJISAN','',.086);
  else{
   // Each half-gangway terminates on the 20 m car's centre of coupling.
   m.part='mse-bellows';
   m.panel('well',0,9.854,0,2.22,.936,2.024,.064,.071);
   const rings=samples(9.844,10,m.L(10,8,4)).map((x,i)=>{
    const k=i%2?.055:0;
    return profile(.956+k,2.056+k,.064,m.round).map(([u,v])=>[x,u,2.22+v]);
   });
   m.loft('rubber2',rings,false);
   m.panel('tar',0,9.991,0,2.22,.968,2.074,.059,.018);
  }
 }else{
  const doorU=z=>-.906+.048*map(z,2.037,3.206);
  m.patch('seal',F,doorU,z=>doorU(z)+.045,b+.021,t-.050,.069,.006,2,6);
  m.patch('seal',F,-.061,-.012,b+.021,t-.050,.069,.006,2,6);
  lineOn(m,F,[...samples(3.150,1.477,23).map(z=>[doorU(z),z]),[-.853,1.413],[-.772,1.358],[-.668,1.315],[-.543,1.285],[-.384,1.267],[-.191,1.258],[-.039,1.257],...samples(1.281,3.150,24).map(z=>[-.039,z])],.018,.008,'seam');
  // Keep the off-centre low destination blind and wiper assemblies
  // intact when throughGlass clips the opaque layers on the player car.
  m.part='cab-placard';
  if(own)display(m,F,.841,2.181,.572,.178,own.name,own.roman,'',.077,'amber');
  else display(m,F,.841,2.181,.572,.178,'ふじさん','FUJISAN','',.077,'amber');
  m.part='mse-wipers';
  wiper(m,F,[.591,1.982],[.289,2.113],[.063,2.516],.097,true,true);
  m.part='lamps';
  for(const a of both){
   const u=a*.752;
   m.patch('gunmetal',F,u-.065,u+.065,.612,.976,.022,.018,4,5);
   m.patch('obsidian',F,u-.054,u+.054,.624,.964,.038,.012,4,4);
   // Two white units above the red one: Odakyu-Type60000-MSE-Hakone.jpg (Commons).
   for(const z of [.902,.782])lens(m,F,u,z,.036,z>.85?.046:.054,own&&!own.back?'beam':'marker');
   lens(m,F,u,.664,.027,.058,own&&!own.back?'redglass':'tail');
   if(m.mid){
    const l=a*.949;
    m.patch('seam',F,l-.111,l+.111,.682,.941,.009,.018,4,4,false);
    m.patch('white',F,l-.105,l+.105,.688,.935,.014,.014,4,4,false,mseBlue);
    for(const i of both)for(const j of both)m.panel('gunmetal',0,...F(l+i*.082,.811+j*.098,.019),.011,.011,.003,.008);
   }
  }
 }
 m.part='pilot';
 for(const a of both){
  if(!flat){
   const ys=samples(.08,1.384,m.L(20,12,8));
   m.path('seam',ys.map(u=>F(a*u,.465+.104*(u/1.384)**4,.015)),.008,4);
  }
  m.path('edge',samples(flat?.476:.432,1.407,m.L(19,11,6)).map(u=>F(a*u,flat?.972:.961,.015)),.006,4);
 }
 coupling(m,joint?9.945:flat?9.901:9.884,.814,false,!flat);
 if(!flat){
  // Exposed transverse bearer, twin mounting ears and the recessed
  // silver frame. Leave the socket open and below the emergency flap.
  m.part='mse-coupler-frame';
  m.box('satin',9.686,0,.632,.088,.652,.043);
  for(const a of both){
   m.rod('satin',[9.686,a*.314,.632],[9.686,a*.464,.672],.026,6);
   m.box('steel',9.634,a*.478,.699,.111,.061,.092);
   m.box('aluminium',9.732,a*.305,.987,.082,.176,.061);
   if(m.mid){
    m.box('bright',9.833,a*.204,.813,.025,.019,.223);
    m.rod('satin',[9.826,a*.188,.706],[9.862,a*.188,.706],.019,8);
   }
  }
 }
}
function rseMask(m,F,back,W){
 m.part='windscreen';
 const w=z=>1.359*Math.sqrt(Math.max(.004,1-(1-map(z,1.432,2.252))**2));
 const z0=[1.433,1.452,1.501,1.57,1.648,1.747,1.854,2.01,2.119,2.639,3.205,3.387,3.586];
 m.surface('edge',(v,z)=>F(v*w(z),z,.022),cutline(-1,1,m.L(34,21,12)),z0,false,true,[.81,.87,.91]);
 m.patch('seal',F,-1.366,1.366,2.021,3.631,.052,[.078,.208],m.L(27,17,10),6);
 m.patch('windscreen',F,-1.341,1.341,2.044,3.599,.068,[.064,.197],m.L(30,18,9),6,false,[.96,1,.978]);
 for(const a of both){
  const p=z=>a*(.997+.057*(z-2.1));
  m.patch('edge',F,z=>p(z)-.043,z=>p(z)+.043,2.037,3.551,.089,0,2,7);
  wiper(m,F,[.261+a*.314,1.968],[.005+.339*a,2.114],[-.334+.368*a,2.138],.108);
 }
 m.part='destination';
 const lo=z=>-.848-.899*(z-1.59),hi=z=>-lo(z);
 m.patch('steel',F,lo,hi,1.579,1.923,.061,.049,18,5);
 m.patch('satin',F,z=>lo(z)+.028,z=>hi(z)-.028,1.604,1.905,.074,.034,18,4);
 display(m,F,0,1.748,.735,.214,'あさぎり','ASAGIRI','',.091,'amber');
 for(const a of both){
  const c=z=>a*(.689+.233*(z-1.73));
  m.patch('shade',F,z=>c(z)-.236,z=>c(z)+.236,1.625,1.883,.089,.019,7,3);
  m.patch('edge',F,z=>c(z)-.211,z=>c(z)+.211,1.644,1.862,.106,.016,8,4);
  const centre=a*.688;
  m.patch('obsidian',F,centre-.143,centre+.143,1.639,1.871,.118,.091,8,4);
  lens(m,F,centre,1.755,.094,.14,back?'tail':'warm');
  if(m.mid)for(const side of both)washer(m,F,centre+side*.166,1.753,.121,.014,'bright');
 }
 m.surface('white',(u,z)=>F(u,z,.039),samples(-pi/2,pi/2,m.L(44,24,15)).map(v=>Math.sin(v)*W),[1.171,1.201,1.231,1.242],false,true,rsePink);
 m.part='pilot';
 for(const a of both){
  const c=a*.588;
  m.patch('edge',F,c-.215,c+.215,.344,.621,.022,.12,8,5);
  m.patch('well',F,c-.201,c+.201,.365,.608,.035,.102,8,5);
  m.patch('under',F,c-.17,c+.17,.37,.409,.047,.014,6,2);
  if(m.mid)noseSeam(m,F,.517*a,.774,1.154,.025,'edge',.004);
 }
}
function romanceWidth(s,z){
 return s.half-.062*(1-map(z,.962,1.741))**2-.063*map(z,s.roof-.764,s.roof-.331)**2;
}
// Interpolate on the same straight segments as the tessellated wall.
const romanceWallRows=H=>[.983,.987,1.095,1.278,1.536,1.732,H-.759,H-.571,H-.411,H-.331];
function romanceWallWidth(s,h){
 const H=s.roof,rows=romanceWallRows(H);
 for(let i=1;i<rows.length;i++)if(h<=rows[i])
  return mix(romanceWidth(s,rows[i-1]),romanceWidth(s,rows[i]),map(h,rows[i-1],rows[i]));
 return romanceWidth(s,H);
}
function romanceSide(m,s,a,x0,x1){
 const {roof:H,half:W,blue,upper,cab}=s,rev=a>0;
 const tint=blue?mseBlue:null;
 const F=(x,z,d=0)=>[x,a*(romanceWidth(s,z)+d),z];
 const coat=(l,r,b,t,d,c)=>m.patch('white',F,l,r,b,t,d,0,1,3,rev,c);
 const bod=(l,r,b,t)=>m.surface('white',(x,z)=>F(x,z),[l,r],[b,...[.987,1.095,1.278,1.536,1.732,H-.759,H-.571,H-.411].filter(z=>z>b&&z<t),t],rev,true,tint);
 const stripe=(l,r,d)=>{
  if(blue){
   coat(l,r,1.848,1.875,d,msePin);
   coat(l,r,1.875,1.946,d,mseRed);
  }else{
   coat(l,r,.983,1.139,d,rseSea);
   coat(l,r,1.171,1.242,d,rsePink);
   if(!upper){
    coat(l,r,2.028,2.175,d,rsePink);
    coat(l,r,2.193,3.317,d,rseSea);
   }
  }
 };
 m.part='saloon-shell';
 bod(x0,x1,.983,H-.331);
 stripe(x0,x1,.012);
 const deck=upper?-6.521:0;
 const cabin=(l,r,b,t,steps,band)=>{
  m.part='observation-windows';
  if(band){
   coat(l-.082,r+.082,b-.073,t+.072,.021,rseSea);
   coat(l-.08,r+.08,b-.195,b-.089,.021,rsePink);
  }
  m.patch('seal',F,l,r,b,t,.028,.051,2,3,rev);
  for(let i=0;i<steps;i++){
   const L=mix(l,r,i/steps),R=mix(l,r,(i+1)/steps);
   const br=blue?.014:m.near?.046:.016;
   if(m.mid)for(const z of [b,t])
    m.patch('edge',F,L+.012,R-.012,z-.009,z+.009,.032,0,1,1,rev);
   const gap=blue?.019:.032;
   m.patch(!blue&&i%3===2?'sea':'window',F,L+gap,R-gap,b+.03,t-.036,.039,br,1,3,rev);
   if(blue&&m.mid){
    m.patch('rubber',F,R-.018,R+.002,b+.005,t-.005,.044,0,1,1,rev);
    m.patch('obsidian',F,L+.02,R-.02,t-.068,t-.027,.045,0,1,1,rev);
   }
   if(m.mid){
    m.patch('glass',F,L+.047,R-.047,b+.068,b+(t-b)*.263,.043,.018,1,1,rev);
    if(!blue)m.patch('edge',F,R-.023,R+.001,b+.012,t-.013,.041,0,1,2,rev);
    if(m.near){
     const drawn=!blue&&(i*23+steps)%7===4;
     if(!blue)m.patch(drawn?'liner':'clear',F,L+.051,R-.051,t-(drawn?.24:.097),t-.047,.048,.019,1,1,rev,drawn?null:.57);
    }
   }
  }
 };
 const w=blue?.45:.3785;
 // Match the M600 door datum used by the simulation, including Mid/Pan.
 const x=s.player?branchDatums.M600.doors[0]:x0+1.355;
 if(upper){
  // Central well between the bogies and a continuous upper saloon.
  bod(deck,-deck,.359,.986);
  coat(deck,-deck,.359,.596,.018,rseSea);
  cabin(deck+.314,-deck-.316,.861,1.616,6,true);
  cabin(deck+.076,-deck-.078,2.713,3.458,6,true);
  cabin(-deck+.513,x1-.455,2.121,2.982,1,true);
  m.box('under',0,0,.381,12.95,2.766,.107);
 }else{
  const l=x+w+(blue?.435:.159),r=blue&&cab?(s.back?5.78:7.042):x1-(cab?.807:.569);
  const n=blue&&s.back?7:Math.round((r-l)/(blue?1.966:1.927));
  cabin(l,r,blue?1.994:2.263,blue?2.836:3.222,n,false);
 }
 if(blue){
  m.part='mse-sill';
  coat(x0,x1,1.009,1.072,.009,mseSill);
  if(m.mid){
   m.patch('edge',F,x0,x1,1.081,1.094,.011,0,1,1,rev);
   // Reverse the lettering axis on the opposite side of the car.
   const anchor=cab?(s.back?5.78:7.042):x-w-.395;
   const mark=(u,z,d)=>F(anchor-(cab?.715:0)-a*u,z,d);
   m.part='mse-side-mark';
   if(cab){
    if(!s.joint)number(m,mark,s.player&&s.lead?'60051':s.back?'60551':'60251',-.587*a,1.328,.244,.065,.023,'frost');
    if(m.near)lettering(m,mark,'ROMANCECAR MSE',0,1.727,1.41,.113,.021,'rouge');
   }else number(m,mark,'60000',0,1.635,.426,.094,.019,'frost');
  }
 }
 m.part='coach-door';
 const ht=blue?3.089:3.132;
 m.patch('rubber',F,x-w-.015,x+w+.015,1.064,ht,.037,.031,2,6,rev);
 m.patch('white',F,x-w+.004,x+w-.004,1.088,ht-.023,.046,.016,2,6,rev,tint);
 stripe(x-w+.006,x+w-.006,.052);
 for(const i of blue?[0]:both){
  const c=x+i*.184,r=blue?.182:.119;
  m.patch('seal',F,c-r,c+r,1.995,2.923,.058,.061,2,3,rev);
  m.patch('glaze',F,c-r+.028,c+r-.028,2.039,2.882,.064,.038,2,3,rev);
 }
 if(!blue)m.patch('rubber',F,x-.014,x+.014,1.098,3.114,.062,0,1,4,rev);
 m.patch('tin',F,x-w,x+w,1.067,1.109,.069,0,1,1,rev);
 if(m.mid){
  const dlg=blue?x+w+.785:x;
  const z=blue?3.116:3.296;
  if(m.near)fleetBlind(m,(x,y,d)=>F(x,y,d+.022),a,dlg,z-.102,z+.102,.708,['新宿','SHINJUKU','',blue?'led':'orange']);
  else {
  m.patch('screen',F,dlg-.354,dlg+.354,z-.102,z+.102,.051,.018,1,2,rev);

  }
 }
 if(cab&&blue){
  m.part='mse-crew-door';
  const c=s.back?7.126:8.414,d=.227;
  const D=(x,z,h=0)=>[x,a*(W+h-.018*(1-map(z,1.16,1.73))**2),z];
  m.patch('rubber',D,c-d-.013,c+d+.013,1.152,2.963,.031,.078,3,6,rev);
  m.patch('white',D,c-d,c+d,1.167,2.947,.041,.066,3,6,rev,tint);
  m.patch('seal',D,c-.169,c+.169,2.023,2.824,.046,.042,2,4,rev);
  m.patch('glass',D,c-.154,c+.154,2.051,2.79,.053,.035,2,4,rev);
  const band=(x,z,h)=>D(x,z-(s.back?.534*Math.pow((x-x1)/3.42,2):.031*Math.pow(Math.max(0,x-x1)/.46,2)),h);
  for(const [b,t,col] of [[1.848,1.875,msePin],[1.875,1.946,mseRed]])
   m.patch('white',band,c-d,c+d,b,t,.056,0,4,1,rev,col);
  if(m.mid){
   m.box('edge',c,a*(W+.04),2.974,.551,.035,.014);
   for(const i of both){
    m.patch('seam',D,c+.282*i-.024,c+.282*i+.024,1.351,2.46,.026,.009,1,2,rev);
    m.box('steel',c+.282*i,a*(W+.037),1.908,.014,.018,1.048);
   }
   m.patch('steel',D,c-.222,c-.113,1.792,1.978,.059,.039,3,3,rev);
   m.box('polish',c-.168,a*(W+.084),1.904,.092,.036,.022);
   m.box('edge',c,a*(W+.038),1.145,.444,.045,.017);
   m.box('steel',c-.193,a*(W+.061),1.496,.038,.024,.059);
  }
 }else if(cab){
  const c=x1-.376;
  const d=blue?.25:.276;
  m.patch('edge',F,c-d-.009,c+d+.009,1.182,3.142,.041,.034,1,5,rev);
  m.patch('white',F,c-d,c+d,1.201,3.122,.056,.024,1,5,rev,tint);
  if(blue)stripe(c-d,c+d,.064);
  if(blue || a<0){
   m.patch('seal',F,c-.164,c+.164,2.071,3.006,.074,.032,1,4,rev);
   m.patch('glass',F,c-.139,c+.139,2.098,2.984,.082,.021,1,4,rev);
  }
  if(m.near)m.box('polish',c-d+.046,a*(s.half+.081),1.728,.022,.028,.206);
 }
 if(!blue){
  for(const x of upper?[-7.338,7.338]:[-5.919,-2.141,2.141,5.919]){
   if(x+.21>x1-.74)continue;
   m.patch('grill',F,x-.216,x+.216,1.302,1.575,.028,.024,1,2,rev);
   if(m.mid)for(let k=1;k<6;k++)coat(x-.221,x+.221,1.287+k*.05,1.308+k*.05,.039,null);
  }
 }
 // Covered gutters and the thin raised casing along the air conditioners.
 if(blue){
  const z=H-.253;
  m.box('edge',(x1+x0)*.5,a*(s.half-.089),z,x1-x0,.044,.089);
  m.patch('white',F,x0,x1,z-.083,z+.091,.003,0,1,1,rev,mseBlue);
  m.surface('white',(u,t)=>[x1-u,a*(W-.061-t*.074),z-.081+.173*t],[0,.098],[0,1],a<0,true,mseBlue);
 }
}
function rseCollector(m,s,x){
 const h=s.roof+.239;
 m.part='pantograph';
 for(const a of both){
  m.box('cast',x,a*.506,s.roof+.014,1.795,.211,.137);
  for(const b of both){
   const p=x+b*.617,y=a*.426;
   m.rod('sand',[p,y,s.roof+.046],[p,y,h],.074,m.L(12,7,4));
   if(m.mid)for(let j=0;j<3;j++)m.rod('ivory',[p,y,h-.131+.045*j],[p,y,h-.102+.045*j],.103,m.sides,.078);
   const q=[x-.628*b,a*.35,h+.334],top=[x+.053*b,a*.299,4.913];
   m.rod('gunmetal',[x+.398*b,a*(.365+.051*b),h+.055],q,.032);
   m.rod('steel',q,top,.026);
   if(m.mid)m.rod('wire',q,[top[0]+.19*b,top[1],top[2]-.073],.013);
  }
  m.box('steel',x,a*.396,h,1.533,.104,.096);
  m.rod('gunmetal',[x+a*.628,-.382,h+.334],[x+a*.628,.382,h+.334],.037);
  const p=x+.104*a;
  m.box('cast',p,0,4.961,.068,1.541,.062);
  m.box('tar',p,0,5.009,.069,1.546,.028);
  for(const b of both)m.path('steel',[[p,b*.762,4.977],[p,b*.883,4.929],[p,b*.963,4.765]],.018,6);
 }
}
function romance(m,id,role,own=null,player=false){
 const blue=id==='MSE',back=role==='Rear',joint=role==='Idle',cab=back||joint||role==='End',upper=role==='Upper',pan=role==='Pan';
 const W=blue?1.425:1.45,H=blue?3.747:upper?4.08:3.904;
 const pitch=blue?(back?20.22:20):cab?20.90:upper?20.25:20;
 const x0=-.5*pitch+.25,x1=cab?(blue?(back?5.793:8.501):6.238):-x0;
 const s={blue,back,cab,upper,player,joint,lead:own&&!own.back,roof:H,half:W,join:x1,design:'limited'};
 const U=blue&&cab?mseRoofSamples(m,W,back):samples(-pi/2,pi/2,m.L(25,17,9)).map(sin);
 m.part='roof';
 m.surface('white',(x,u)=>[x,romanceWidth(s,H)*u,H-crown(u)],[x0,x1],U,false,true,blue?mseBlue:null);
 m.box('under',(x0+x1)/2,0,1.032,x1-x0,2.731,.103);
 for(const a of cab?[-1]:both){
  const x=a===-1?x0:x1;
  m.panel('edge',0,x,0,(H+.74)*.5,W*2-.115,H-1.23,.195,.059);
  m.panel('tar',0,x+a*.117,0,upper?2.65:2.151,1.202,upper?2.144:2.261,.093,.242);
  if(m.mid)for(let i=0;i<3;i++)m.panel('rubber2',0,x+a*(.084+i*.067),0,upper?2.65:2.151,1.261,2.253,.093,.029);
 }
 for(const a of both)romanceSide(m,s,a,x0,x1);
 if(cab&&own){const nose=new Mesh(m.lod),t={...s,own};nose.localNose=true;romanceFront(nose,t);throughGlass(m,{...t,localStock:true,flushGlass:true,join:5.6,frontWindows:[[-1.105,-.938,2.12,2.944],[-.789,-.093,2.12,2.944],[.021,1.105,2.12,2.944]]},nose);mseCab(m,t.map)}
 else if(cab)romanceFront(m,s);
 if(blue&&player)mseInterior(m,s);
 if(blue){
  for(const x of [-3.776,3.042])airUnit(m,s,x,3.794,'local');
  if(pan)raiseCollector(m,s,-7.734,true);
 }else{
  if(upper){
   for(const a of both)airUnit(m,{...s,roof:H-.197},a*8.215,2.629,'local');
  }else if(pan||cab)rseCollector(m,s,-7.549);
 }
 for(const a of both){
  truck(m,s,a<0?x0+2.789:cab?6.861:6.984,blue?!cab:!upper&&!pan);
  if(upper)continue;
  m.part='floor-equipment';
  const xs=blue?[-4.055,-2.22,-.439,1.827,4.16]:[-4.194,-2.056,0,2.056,4.194];
  xs.forEach((x,i)=>{
   const span=blue?[1.529,1.822,1.488,2.452,1.854][i]:1.846;
   m.box('steel',x,a*.753,.668,span,1.019,.624);
   m.box('cast',x,a*1.243,.656,span-.072,.057,.495);
   if(m.mid){
    m.box('under',x,a*1.272,.659,span*.822,.031,.352);
    for(let k=0;k<6;k++)m.box('cast',x,a*1.298,.504+k*.064,span*.809,.018,.024);
   }
  });
 }
}
// Both ends of the ten-car train have the streamlined cab.
function mseOwn(m,role){
 if(role==='Desk'){branchDesk(m,'G315');return}
 if(role==='Leaf')return asamaLeaf(m);
 if(role==='Mid'||role==='Pan'||role==='Idle')return romance(m,'MSE',role,null,true);
 romance(m,'MSE','Rear',{back:role==='Rear',name:'はこね',roman:'HAKONE'},true);
}
