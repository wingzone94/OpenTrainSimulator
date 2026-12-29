// E353, measured from photographs on 28 December 2026: an upright dark shield
// that wraps round both corners, a raised cab under its own low canopy, one
// centre pane with a slanted light each side, and lamps in a deep glazed flank.
// Heights and depths were scaled from side elevations; +/-4 cm at best.
function prowMap(s){
 const line=k=>{const f=forebody(k),n=k.length;return z=>z>=k[n-2]?k[n-1]:f(z)};
 const X=line([.98,9.885,1.20,9.90,1.60,9.90,2.20,9.88,2.80,9.84,3.05,9.79,3.16,9.73,3.24,9.63,3.30,9.52,3.45,9.25,3.60,8.97,3.75,8.67,3.83,8.46,3.875,8.26,3.90,8.02]);
 const R=line([.98,1.425,1.30,1.462,1.60,1.473,3.00,1.473,3.16,1.462,3.24,1.435,3.30,1.385,3.40,1.285,3.50,1.185,3.60,1.075,3.70,.945,3.78,.805,3.84,.655,3.875,.52,3.90,.33]);
 const C=line([.98,.88,2.65,.90,2.96,.98,3.16,1.14,3.27,1.28,3.36,1.16,3.50,.92,3.70,.62,3.84,.42,3.90,.12]);
 const P=line([.98,4,3.16,4,3.34,3.0,3.60,2.5,3.90,2.2]);
 const F=(u,z,d=0)=>{const q=Math.min(1,abs(u)/s.half);return [X(z)-C(z)*Math.pow(q,P(z))+d*(1-.6*q**6),u*R(z)/s.half+Math.sign(u)*d*.8*q**6,z+(z>3.2?d*.5:0)]};
 F.R=R;F.X=X;
 // The same skin carried on along the side: t runs in metres past the corner.
 F.wrap=(a,t,z,d=0)=>{
  if(t<=s.half)return F(a*t,z,d);
  const p=F(a*s.half,z);return [p[0]-(t-s.half),p[1]+a*d,z];
 };
 F.at=(y,z)=>y*s.half/R(z);
 return F;
}
// The company's joined numerals, drawn as bars on a common grid, 1 x .16.
const e353Bars=(()=>{
 const T=.031,H=.155,M=(H-T)/2,o=[];
 const bar=(a,b,z,la=0,lb=0,c=0)=>o.push([[a,z],[b,z],[b+lb,z+T],[a+la,z+T],c]);
 // Opening wing: the two outer strokes run together at the point.
 o.push([[.000,H/2],[.082,H-T],[.082,H],[-.000,H/2+.018],1],[[.082,H-T],[.262,H-T],[.262,H],[.082,H],1]);
 o.push([[.000,H/2-.018],[.082,0],[.082,T],[.000,H/2],0],[[.082,0],[.262,0],[.262,T],[.082,T],0]);
 bar(.030,.262,M);
 const three=x=>{bar(x,x+.185,H-T);bar(x+.03,x+.185,M);bar(x,x+.185,0);o.push([[x+.148,T],[x+.185,T],[x+.185,H-T],[x+.148,H-T],0])};
 three(.292);
 const f=.500;bar(f,f+.185,H-T);bar(f,f+.185,M);bar(f,f+.185,0);
 o.push([[f,M+T],[f+.037,M+T],[f+.037,H-T],[f,H-T],0],[[f+.148,T],[f+.185,T],[f+.185,M],[f+.148,M],0]);
 const k=1-.046;
 o.push([[k-.232,H-T],[k-.062,H-T],[k-.062,H],[k-.232,H],0],[[k-.062,H-T],[k+.020,H/2],[k+.020,H/2+.018],[k-.062,H],0]);
 o.push([[k-.232,0],[k-.062,0],[k-.062,T],[k-.232,T],0],[[k-.062,0],[k+.020,H/2-.018],[k+.020,H/2],[k-.062,T],0]);
 bar(k-.232+.03,k-.012,M);
 return o;
})();
function e353Mark(m,G,z,w,d,mat,lead,rev=false){
 for(const [p,q,r,t,c] of e353Bars){
  const at=([x,y])=>[(x-.485)*w,z+(y-.0775)*w];
  m.surface(c&&lead?'white':mat,(i,j)=>{const a=at(p),b=at(q),e=at(r),f=at(t),u=mix(mix(a[0],b[0],i),mix(f[0],e[0],i),j),v=mix(mix(a[1],b[1],i),mix(f[1],e[1],i),j);return G(u,v,d)},[0,1],[0,1],rev,true,c&&lead?paintB3('5a5fd0'):null);
 }
}
function prowFace(m,s){
 const F=prowMap(s),W=s.half,J=s.join,back=s.back,near=m.near;
 const white=paintB3('f3f4f9'),violet=paintB3('5558cc'),grey=paintB3('343841'),grey2=paintB3('454a55'),canopy=paintB3('3a3d44');
 const table=T=>{const f=forebody(T.flat()),n=T.length;return z=>z>=T[n-1][0]?T[n-1][1]:f(z)};
 const shield=table([[.98,.835],[1.20,.875],[1.60,.965],[2.00,1.070],[2.40,1.180],[2.70,1.265],[2.95,1.330],[3.12,1.368],[3.27,1.380]]);
 const reach=p=>F(W,p)[0]-J;
 const edge=table([[.98,.940],[1.20,.990],[1.60,1.105],[2.00,1.245],[2.30,1.375],[2.46,W],[2.62,W+.14],[2.76,W+.32],[2.88,W+.56],[2.98,W+.80],[3.055,W+reach(3.055)]]);
 const outer=z=>z>=3.055?W+reach(z):edge(z);
 const Z0=[.98,1.06,1.20,1.40,1.60,1.80,2.00,2.20,2.40,2.46,2.55,2.70,2.82,2.92,3.00,3.055,3.10,3.16,3.21,3.27];
 const Z=m.mid?Z0:Z0.filter((z,i)=>i%2===0||z===2.46||z===3.055);
 const U=samples(0,1,m.L(16,9,5));
 // White cheek, one sheet from the violet edge round the corner to the body.
 m.part='moulding';
 for(const a of both){
  const body=Z.filter(z=>z<=3.055),bow=Z.filter(z=>z<=2.46),bend=samples(0,1,m.L(14,8,4)).map(q=>1-(1-q)**1.6);
  m.surface('white',(q,z)=>F.wrap(a,mix(Math.min(outer(z)-.01,W-.002),W,q),z),bend,[...bow,2.46].filter((z,i,A)=>A.indexOf(z)===i),a<0,true,white);
  m.surface('white',(q,z)=>F.wrap(a,mix(Math.max(outer(z)-.01,W),W+reach(z),q),z),samples(0,1,m.L(8,5,3)),body,a<0,true,white);
  m.part='front-livery';
  m.surface('white',(q,z)=>F.wrap(a,mix(shield(z)-.01,Math.min(outer(z),W),q),z,.004),bend,Z,a<0,true,violet);
  m.surface('white',(q,z)=>F.wrap(a,mix(W,Math.max(outer(z),W+.002),q),z,.004),samples(0,1,m.L(10,6,3)),Z.filter(z=>z>=2.40),a<0,true,violet);
  m.part='moulding';
 }
 // The shield itself. A soft shoulder lights the upper edge like the real paint.
 m.part='upper-mask';
 const tone=([,y,z])=>mix3(grey,grey2,.25+.75*smooth(map(z,1.0,3.2))*(1-.35*map(abs(y),.6,1.3)));
 m.surface('white',(q,z)=>F(q*shield(z),z,.006),samples(-1,1,m.L(44,24,12)),Z,false,true,tone);
 // Canopy: rows above the brow, open where the panes stand.
 const pane=table([[3.29,.700],[3.42,.690],[3.60,.655],[3.745,.600]]);
 const lo=3.295,hi=3.745,rows=samples(lo,hi,m.L(9,6,3)).concat();
 m.part='roof';
 const around=(z0,z1,n)=>{for(const a of both)m.surface('white',(q,z)=>F(a*mix(0,W,q),z),U,samples(z0,z1,n),a<0,true,canopy)};
 around(3.262,lo,2);around(hi,3.90,m.L(8,5,3));
 for(const a of both){
  m.surface('white',(q,z)=>F(a*mix(F.at(pane(z),z),W,q),z),samples(0,1,m.L(14,8,4)),rows,a<0,true,canopy);
  // Back along the roof and down its tail.
  const len=[0,.12,.35,.6,.8,.9,1],zz=[3.262,3.30,3.36,3.42,3.50,3.60,3.70,3.78,3.84,3.875,3.90];
  m.surface('white',(k,z)=>{
   const p=F(a*W,z),x=mix(p[0],4.55,k),t=smooth(map(x,5.75,4.55)),y=mix(p[1],a*Math.min(1.40,abs(p[1])*1.12),t);
   return [x,y,mix(z,Math.min(z,s.roof-crown(y/W)-.02),t)];
  },len,zz,a<0,true,canopy);
 }
 // Lid between the two upper edges.
 m.surface('white',(q,k)=>{const p=F(q*W,3.90),x=mix(p[0],4.55,k),t=smooth(map(x,5.75,4.55));return [x,p[1]*(1+.12*t),mix(3.90+.012*(1-q*q),s.roof-crown(p[1]/W)-.015,t)]},samples(-1,1,m.L(10,6,4)),[0,.2,.5,.7,.8,.9,1],false,true,canopy);
 // Panes: rubber, then clear glass. The side lights are tinted and closed.
 m.part='windscreen';
 m.surface('clear',(q,z)=>F(q*F.at(pane(z)-.012,z),z,-.012),samples(-1,1,m.L(18,10,5)),rows);
 m.part='screen-frame';
 const rim=(pts,r,mat='seal')=>{if(m.mid)m.path(mat,pts,r,m.L(6,5,4))};
 for(const a of both)rim(samples(lo,hi,m.L(10,6,3)).map(z=>F(a*F.at(pane(z),z),z,.004)),.016);
 for(const z of [lo,hi])rim(samples(-1,1,m.L(16,9,4)).map(q=>F(q*F.at(pane(z),z),z,.004)),.016);
 for(const a of both){
  const inn=z=>F.at(pane(z)+.115,z),end=table([[3.31,W*.985],[3.45,W*.93],[3.70,W*.84]]);
  const ZQ=samples(3.315,3.70,m.L(8,5,3));
  m.surface('obsidian',(q,z)=>F(a*mix(inn(z),Math.max(inn(z)+.02,end(z)),q),z,.006),samples(0,1,m.L(10,6,3)),ZQ,a<0);
  rim(ZQ.map(z=>F(a*inn(z),z,.008)),.010);rim(ZQ.map(z=>F(a*Math.max(inn(z)+.02,end(z)),z,.008)),.010);
  rim(samples(0,1,8).map(q=>F(a*mix(inn(3.315),end(3.315),q),3.315,.008)),.010);
  // Small rear light in the canopy wall.
  const side=(x,z,d)=>[x,a*(F.R(z)+d),z];
  m.patch('seal',side,7.32,7.96,3.440,3.690,.004,.02,3,4,a>0);m.patch('obsidian',side,7.35,7.93,3.462,3.668,.008,.02,3,4,a>0);
 }
 // Seams of the end door, its two service covers and the coupler notch.
 if(m.mid){
  m.part='gangway-surround';
  for(const u of [-.64,.64])noseSeam(m,F,u,1.02,3.215,.007,'seal',.006);
  noseSeam(m,F,0,1.10,3.215,.007,'seal',.0035);
  rim(samples(-.64,.64,12).map(u=>F(u,3.215,.007)),.006,'seal');
  for(const [l,r,b,t] of [[-.475,-.010,1.235,1.640],[.010,.290,2.035,2.300]])m.patch('panel',F,l,r,b,t,.010,.004,4,3);
  m.patch('gunmetal',F,-.36,.16,3.232,3.262,.030,.008,8,2);
 }
 m.part='chin';
 m.patch('well',F,-.405,.405,.975,1.105,.011,[.0,.05],10,3);
 // Glazed flank: a tall pane that comes to a point, LED blocks by its inner
 // edge, and a slanted unit across the top that carries the tail lamp.
 m.part='lamps';
 for(const a of both){
  const inn=z=>mix(.815,.800,map(z,1.42,2.9)),out=z=>shield(z)-.040;
  const top=q=>2.800+.115*q,V=samples(0,1,m.L(12,7,4));
  const pt=(q,v,d)=>{const z=mix(1.40,top(q),v);return F(a*mix(inn(z),Math.max(inn(z)+.006,out(z)),q),z,d)};
  m.surface('gunmetal',(q,v)=>pt(q,v,.008),[0,.25,.5,.75,1],V,a<0);
  m.surface('obsidian',(q,v)=>pt(mix(.02,.98,q),mix(.01,.99,v),.012),[0,.25,.5,.75,1],V,a<0);
  if(m.mid){rim(V.map(v=>pt(0,v,.014)),.007);rim(V.map(v=>pt(1,v,.014)),.007);rim(samples(0,1,6).map(q=>pt(q,1,.014)),.007)}
  for(let g=0;g<3;g++){
   const b=1.665+g*.352,u=q=>a*mix(inn(b)+.030,inn(b)+.112,q);
   m.patch('gunmetal',F,Math.min(u(0),u(1))-.012,Math.max(u(0),u(1))+.012,b-.010,b+.310,.018,.010,2,2);
   if(near)for(let i=0;i<7;i++)for(let j=0;j<2;j++){const c=u(.25+.5*j),z=b+.022+i*.0445;m.patch(back?'marker':'led',F,c-.018,c+.018,z-.015,z+.015,.024,.006,1,1)}
   else m.patch(back?'marker':'led',F,Math.min(u(0),u(1)),Math.max(u(0),u(1)),b,b+.30,.024,.006,1,2);
  }
  m.patch('gunmetal',F,a>0?inn(1.55)+.02:-inn(1.55)-.085,a>0?inn(1.55)+.085:-inn(1.55)-.02,1.470,1.625,.018,.008,2,2);
  // Tail unit: its own slanted glass between the brow and the main pane.
  const tail=(q,v,d)=>{const z=mix(2.845+.115*q,2.930+.135*q,v);return F(a*mix(.800,shield(2.95)-.035,q),z,d)};
  m.surface('gunmetal',(q,v)=>tail(q,v,.010),samples(0,1,6),[0,1],a<0);
  m.surface(back?'tail':'glass',(q,v)=>tail(mix(.05,.95,q),mix(.14,.86,v),.016),samples(0,1,6),[0,1],a<0);
  if(near)for(let i=1;i<8;i++)rim([tail(i/8,.14,.018),tail(i/8,.86,.018)],.003,'gunmetal');
 }
 m.part='front-lettering';
 if(m.mid){
  e353Mark(m,F,2.655,.960,.013,'frost',true);
  if(near){lettering(m,F,'JR EAST JAPAN RAILWAY COMPANY',.275,2.545,.43,.022,.013,'frost');lettering(m,F,'S102',.445,1.335,.075,.028,.013,'frost')}
 }
 m.part='wipers';
 wiper(m,F,[-.50,3.300],[-.36,3.350],[.22,3.372],.030,true);
 wiper(m,F,[.36,3.300],[.20,3.332],[-.42,3.338],.030,true);
 wiper(m,F,[.66,3.300],[.690,3.40],[.735,3.62],.030,true);
 prowSkirt(m,s,F,{white,violet});
}
function prowSkirt(m,s,F,{white,violet}){
 m.part='pilot';
 const W=s.half,T=.955,run=samples(0,1,m.L(26,14,7)),end=W+.62;
 const G=(a,t,z,d=0)=>{const p=F.wrap(a,t,1.02,d),k=map(z,.23,T);return [p[0]-.045*(1-k)**2,p[1]*(1-.035*(1-k)**2),z]};
 const foot=t=>.232+.70*smooth(map(t,W-.16,end));
 const inner=k=>mix(.700,.838,k);
 for(const a of both){
  m.surface('white',(q,k)=>{const t=mix(inner(k)+.085,end,q);return G(a,t,mix(foot(t),T,k))},run,samples(0,1,m.L(8,5,3)),a<0,true,white);
  m.surface('white',(q,k)=>G(a,inner(k)+q*(.040+.065*k),mix(.232,T,k),.003),[0,.5,1],samples(0,1,m.L(8,5,3)),a<0,true,violet);
  // Return into the coupler bay, and the turned lower lip.
  m.surface('gunmetal',(d,k)=>{const p=G(a,inner(k),mix(.232,T,k));return [p[0]-d*.34,p[1],p[2]]},[0,1],[0,.5,1],a>0);
  m.surface('edge',(q,d)=>{const t=mix(inner(0),end,q),p=G(a,t,foot(t));return [p[0]-d*.05,p[1]*(1-.05*d),p[2]]},run,[0,1],a>0);
  if(m.mid){
   const cut=[[.985,.50],[1.10,.50],[1.16,T]].map(([t,z])=>G(a,t,z,.004));m.path('seal',cut,.0035,4);
   for(const [t,z] of [[1.02,.86],[1.30,.86],[1.30,.60]]){const p=G(a,t,z,.002);m.rod('steel',p,[p[0]+.006,p[1]+a*.002,p[2]],.009,6)}
  }
 }
 m.surface('white',(q,z)=>{const p=G(1,abs(q)*.76,z);return [p[0]-.02,Math.sign(q)*p[1],z]},samples(-1,1,m.L(16,9,5)),[.232,.33,.425],false,true,paintB3('5d6674'));
 m.surface('edge',(q,d)=>{const p=G(1,abs(q)*.76,.425);return [p[0]-.02-d*.22,Math.sign(q)*p[1],.425]},samples(-1,1,m.L(10,6,4)),[0,1],false);
 m.surface('seal',(q,z)=>{const p=F(q*W,1.0);return [p[0]-.05,p[1]*.985,z]},samples(-1,1,m.L(20,12,6)),[.94,.985]);
 m.box('well',9.02,0,.46,.40,1.75,.52);m.box('under',9.05,0,.90,.62,2.45,.10);
 if(m.mid){
  m.box('gunmetal',9.52,0,.67,.10,1.34,.075);
  for(const a of both){m.box('gunmetal',9.50,a*.53,.72,.12,.13,.20);m.box('edge',9.57,a*.53,.77,.02,.07,.10)}
 }
 coupling(m,9.964,.843,false,s.back);
}
// Lining of the high cab: the canopy from inside, a sill and closed ends.
function prowCab(m,s){
 const F=prowMap(s),W=s.half;
 const inside=(u,z)=>{const p=F(u,z);return [p[0]-.055,p[1]*.955,z-.03]};
 m.part='cab-lining';
 const pane=z=>.700-.10*map(z,3.42,3.745);
 const U=samples(-1,1,m.L(20,12,6));
 m.surface('desk',(q,z)=>inside(q*W,z),U,[2.30,2.80,3.05,3.18,3.285],true);
 m.surface('ivory',(q,z)=>inside(q*W,z),U,[3.755,3.82,3.87,3.90],true);
 for(const a of both){
  m.surface('desk',(q,z)=>inside(a*mix(F.at(pane(z)+.02,z),W,q),z),samples(0,1,6),samples(3.285,3.755,5),a>0);
  m.surface('desk',(k,z)=>{const p=inside(a*W,z);return [mix(p[0],6.9,k),p[1],p[2]]},[0,1],[2.30,3.0,3.30,3.50,3.70,3.84,3.90],a>0);
 }
 m.surface('ivory',(q,k)=>{const p=inside(q*W,3.90);return [mix(p[0],6.9,k),p[1],p[2]]},U,[0,1],true);
 m.surface('darkfloor',(q,k)=>[mix(6.9,9.2,k),q*1.30,2.30],[-1,1],[0,1],true);
 m.surface('desk',(q,v)=>{const z=mix(2.30,3.86,v);return [6.9,q*F.R(z)*.95,z]},samples(-1,1,8),samples(0,1,6));
 if(m.near){
  // What a passer-by sees through the glass: the desk top, two screens, a seat.
  m.box('panel',8.92,.10,3.02,.42,1.70,.16);
  for(const y of [.18,.62])m.box('shade',8.76,y,3.17,.03,.34,.17);
  m.box('navseat',7.22,.50,3.02,.14,.48,.62);m.box('navseat',7.20,.50,3.50,.10,.28,.16);
 }
}
