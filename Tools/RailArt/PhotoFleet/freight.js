// Container train met on the Tokaido freight line: EF210-100 and Koki 106.
// Lengths, widths, bogie positions of the locomotive and the size of the
// 12 ft boxes follow published figures (18.2 m, 2.887 m, Bo-Bo-Bo at 5.4 m;
// 20.4 m; 3.715 x 2.45 x 2.5 m). Everything else is fitted to photographs.
Object.assign(stock,{
 F210:{name:'EF210形',variant:'コキ20両',cars:21,half:1.4435,roof:3.30,base:1.05,design:'loco',wheelR:.56,truckPitch:1.25,yawDamper:true}
});
const freightPaint={brow:paintB3('1f569c'),blue:paintB3('1d3b8c'),grey:paintB3('70717a'),dark:paintB3('34363d'),white:paintB3('f0f1f1'),skirt:paintB3('9a9ea6'),
 red:paintB3('7a2347'),lilac:paintB3('8182ad'),frame:paintB3('8f989b'),cream:paintB3('e9e2cb'),red510:paintB3('a51b2b'),low:paintB3('8d9092'),sky:paintB3('2c78bd'),deep:paintB3('1a3290'),coal:paintB3('484d60'),tank:paintB3('12806b'),tankLow:paintB3('8f9291'),ink:paintB3('2b4a78'),door:paintB3('cfc48c')};
// The EF510 keeps the outline of the EF210 on a longer frame.
function ef210(m,red=false){
 const s=stock.F210,W=s.half,C=freightPaint,T=3.15,B=1.05,G=red?.80:0,J=6.15+G,name=red?'EF510-12':'EF210-117',main=red?C.red510:C.blue;
 // The EF210 tucks its chin in below the white band. Both measured on side views.
 const under=red?.12:.34,rake=red?.27:.44;
 for(const e of both){
  // Second end by rotation, not reflection: the winding stays right.
  const F=(u,z,d=0)=>{const q=abs(u)/W;
   return [e*(8.74+G-.07*map(2.25-z,0,1.2)-under*smooth(map(1.72-z,0,.60))-rake*map(z,2.12,T)-.15*q*q-cornerOffset(W,.17,u)+d),e*u,z]};
  const lit=e>0;
  m.part='cab-end';
  const U=samples(-pi/2,pi/2,m.L(28,16,8)).map(v=>W*sin(v));
  const Z=[B,1.1995,1.2005,1.3,1.5995,1.6005,1.8,1.9995,2.0005,2.12,2.45,2.8,T],tone=z=>z<1.2?(red?C.low:C.grey):z<1.6?main:z<2?C.white:red&&z<2.1?main:C.dark;
  m.surface('white',(u,z)=>F(u,z),U,Z,false,true,(p,k)=>tone(Z[k]));
  // Rounded blue hood over the cab, closed towards the machine room.
  const hood=(u,v)=>{const p=F(u,T),q=abs(u)/W;
   return [mix(p[0]+e*.05,e*J,v),p[1],T+(red?.28*Math.min(1,v*14)+.19*sin(v*pi/2):.60*sin(Math.min(1,v+.03)*pi/2)**.85)*(1-q**(red?5:3.2))]};
  m.surface('white',hood,U,samples(0,1,m.L(12,7,4)),false,true,main);
  m.surface('white',(u,v)=>{const p=hood(u,1);return [p[0],p[1],mix(p[2],T-.02,v)]},U,[0,1],false,true,main);
  m.surface('tar',(u,v)=>{const p=F(u,T);return [p[0]+e*.05*v,p[1],p[2]]},U,[0,1],true);
  // Cab sides.
  for(const a of both){
   const S=(x,z,d=0)=>[e*(x+G),e*a*(W+d),z],rev=a>0;
   m.part='cab-side';
   m.surface('white',(v,z)=>{const p=F(a*W,z);return [mix(e*J,p[0],v),p[1],z]},[0,1],Z,rev,true,(p,k)=>Z[k]<1.2?(red?C.low:C.grey):main);
   // Dark corner glazing from the windscreen back to the sliding window, then
   // the door, well behind it (side views, RailFile.jp).
   const nose=z=>abs(F(W,z)[0])-G,X=red?6.54:5.82;
   const sheet=(mat,tint,x0,x1,z0,z1,d,nx=2,nz=3)=>m.surface(mat,(v,k)=>{const z=mix(z0,z1,k);return S(mix(x0(z),x1(z),v),z,d)},samples(0,1,nx),samples(0,1,nz),rev,true,tint);
   if(red)m.patch('white',S,7.02,z=>nose(z)-.02,2.20,3.10,.006,.05,2,4,rev,C.dark);
   else{
    sheet('white',C.dark,z=>6.98-.37*map(z,2.18,3.10),z=>nose(z)-.02,2.18,3.10,.006);
    // White of the front running back to a slant, grey behind the blue.
    sheet('white',C.white,z=>8.06-.15*map(z,1.6,2.0),z=>nose(z)+.01,1.60,2.0,.005,2,1);
    sheet('white',C.grey,()=>J-.01,z=>6.88-.60*map(z,1.2,2.62),1.2,2.62,.004,1,1);
   }
   sheet('glass',undefined,()=>red?7.60:7.42,z=>nose(z)-.10-(red?.02:.10)*map(z,2.3,3.0),2.28,3.02,.012);
   m.patch('glass',S,red?7.09:7.02,red?7.50:7.32,2.28,3.02,.012,.02,2,2,rev);
   m.patch('edge',S,X-.33,X+.33,1.12,3.08,.008,.03,2,3,rev);
   if(red)m.patch('white',S,X-.31,X+.31,1.14,3.06,.014,.03,2,3,rev,main);
   else{m.patch('white',S,X-.31,X+.31,1.14,2.62,.014,.03,2,2,rev,C.grey);m.patch('white',S,X-.31,X+.31,2.62,3.06,.014,.03,2,1,rev,main)}
   m.patch('glass',S,X-.17,X+.17,2.23,2.93,.026,.04,2,2,rev);
   for(const x of [X-.39,X+.39])m.rod(red?'edge':'gunmetal',S(x,1.15,.05),S(x,2.75,.05),.016,6);
   if(red)m.patch('frost',S,J-G,nose(1.19),1.17,1.21,.010,0,1,1,rev);
  }
  m.part='windscreen';
  for(const a of both){
   const l=a>0?.045:-1.20,r=a>0?1.20:-.045;
   m.patch('seal',F,l-.02,r+.02,2.16,3.08,.006,.07,m.L(10,6,4),4);
   m.patch('windscreen',F,l,r,2.18,3.06,.014,.06,m.L(10,6,4),4);
   wiper(m,F,[a*.62,2.12],[a*.55,2.32],[a*.36,2.78],.05,false);
  }
  m.rod('tar',F(-1.1,2.125,.05),F(1.1,2.125,.05),.018,6);
  m.part='lamps';
  for(const a of both){
   const c=a*.92;
   m.patch('edge',F,c-.27,c+.27,1.655,1.905,.012,.05,6,3);
   m.patch('tar',F,c-.25,c+.25,1.675,1.885,.018,.04,6,3);
   lens(m,F,c-a*.03,1.78,.072,.03,lit?'led':'unlit');
   lens(m,F,c-a*.175,1.78,.060,.03,lit?'led':'unlit');
   lens(m,F,c+a*.155,1.78,.070,.03,'marker');
  }
  if(m.mid)lettering(m,F,name,.66,2.066,.56,.070,.016,'frost');
  m.part='hand-rails';
  for(const a of both)m.path('frost',[F(a*1.22,1.55,.0),F(a*1.22,1.55,.07),F(a*1.22,1.18,.07),F(a*1.22,1.18,.0)],.016,6);
  // Pale skirt narrowing downwards, coupler, hoses and the dark plough.
  m.part='pilot';
  const g=(u,z,d=0)=>{const q=abs(u)/1.40,k=map(z,.42,B);
   return [e*(8.70+G-(red?.10:.30)+.10*(red?k:-1+k)-.12*q*q-cornerOffset(1.40,.15,u)+d),e*u*(1-.10*(1-k)),z]};
  m.surface('white',(u,z)=>g(u,z),samples(-1.40,1.40,m.L(20,12,8)),[.42,.6,.8,B],false,true,C.skirt);
  for(const a of both)m.surface('white',(v,z)=>{const p=g(a*1.40,z);return [p[0]-e*1.1*v,p[1],z+.30*v*map(B-z,0,.63)]},[0,.5,1],[.42,.7,B],a>0,true,C.skirt);
  const plough=(u,z)=>[e*(8.74+G-.16*abs(u)-.20*map(z,.16,.42)),e*u,z];
  m.surface('gunmetal',plough,samples(-1.12,1.12,m.L(12,8,4)),[.16,.29,.42]);
  m.patch('well',g,-.24,.24,.72,1.0,.006,.03,3,2);
  m.box('cast',e*(8.83+G),0,.87,.34,.20,.22);
  m.box('gunmetal',e*(9.0+G),0,.87,.18,.27,.32);
  if(m.mid)for(const a of both)m.path('tar',[g(a*.52,.92,.0),g(a*.52,.86,.13),g(a*.36,.60,.17),g(a*.20,.54,.17)],.026,7);
  if(m.near){
   m.path('gunmetal',[g(-.95,.95,.0),g(-.95,1.0,.08),g(.95,1.0,.08),g(.95,.95,.0)],.014,6);
   for(const a of both)m.patch('edge',g,a*.86-.12,a*.86+.12,.66,.70,.03,0,2,1);
  }
 }
 // Machine room. Port and starboard openings follow the same order from
 // each cab, as only one flank was visible in the photographs.
 for(const a of both){
  const S=(x,z,d=0)=>[-a*x,a*(W+d),z],rev=false,P=(mat,...v)=>m.patch(mat,S,...v);
  m.part='body';
  const Z=[B,1.1995,1.2005,1.8,2.6195,2.6205,T];
  m.surface('white',(x,z)=>S(x,z),[-J,J],Z,rev,true,(p,k)=>red?(Z[k]<1.2?C.low:C.red510):Z[k]<2.62?C.grey:C.blue);
  const louvre=(l,r,b,t)=>{
   P('edge',l-.03,r+.03,b-.03,t+.03,.008,.03,2,2,rev);P('well',l,r,b,t,.014,.02,2,2,rev);
   if(m.mid){const n=Math.round((t-b)/m.L(.075,.15,.3));
    for(let k=0;k<n;k++){const z=b+(k+.5)*(t-b)/n;m.surface('grill',(x,v)=>S(x,z-.018+.036*v,.018+.02*(1-v)),[l,r],[0,1],rev)}
    m.box('grill',-a*(l+r)/2,a*(W+.025),(b+t)/2,.03,.03,t-b)}
  };
  if(red){
   m.patch('white',S,-4.9,3.0,2.52,2.94,.006,.05,2,2,rev,C.low);
   for(const x of [4.2,5.05,5.9])louvre(x-.32,x+.32,1.55,2.85);
   louvre(-4.8,-3.4,1.30,2.10);
   m.patch('frost',S,-J,J,1.17,1.21,.010,0,1,1,rev);
  }else{
  louvre(4.35,5.15,1.80,2.90);louvre(3.35,4.05,2.32,2.90);louvre(3.35,4.05,1.55,2.16);louvre(2.35,3.10,1.80,2.90);
  louvre(-4.85,-4.10,1.25,2.10);
  }
  for(const x of red?[2.5,1.0,-.6,-2.3,-4.2]:[1.35,-.75,-2.75]){P('tin',x-.16,x+.16,2.45,2.83,.010,.07,3,3,rev);P('glass',x-.13,x+.13,2.48,2.80,.018,.06,3,3,rev)}
  if(m.mid){
   const slant=(u,z,d)=>S(u+.24*(z-1.75),z,d);
   lettering(m,slant,'JRF',-1.45,1.86,1.45,.72,.012,'frost',rev);
   m.quad('frost',S(-2.5,1.30,.012),S(.9,1.27,.012),S(.9,1.28,.012),S(-2.5,1.40,.012),rev);
   lettering(m,S,name,-5.2-G,2.30,.62,.10,.012,'frost',rev);
  }
  m.box('gunmetal',0,a*(W-.03),B-.05,12.4,.10,.10);
  m.part='underframe';
  for(const x of [-2.7-G/2,2.7+G/2]){m.panel('gunmetal',1,x,a*1.12,.72,.95,.50,.05,.45);if(m.mid)m.rod('cast',[x-.6,a*1.0,.50],[x+.6,a*1.0,.50],.13,m.L(12,7,5))}
  for(const x of [-6.95-G,6.95+G])if(m.mid){for(const z of [.45,.78])m.box('gunmetal',x,a*1.34,z,.46,.16,.03);for(const h of both)m.box('gunmetal',x+h*.23,a*1.34,.75,.03,.05,.62)}
 }
 m.box('well',0,0,1.10,16.6+2*G,2.7,.08);
 m.part='roof';
 m.surface('gunmetal',(x,u)=>[x,W*u,T+.10*(1-u*u)],[-J,J],samples(-1,1,m.L(16,10,6)));
 // Raised covers of the resistors and blowers in the middle.
 for(const [x,l,h] of [[-2.35,1.7,.34],[-.45,1.8,.30],[1.55,1.9,.36]]){
  m.panel('roof',2,x,0,T+.08+h/2,l,2.05,.14,h,.05);
  if(m.mid)for(const a of both){m.box('well',x,a*1.03,T+.08+h*.5,l*.6,.03,h*.5);if(m.near)for(let k=0;k<9;k++)m.box('edge',x-l*.27+k*l*.0675,a*1.05,T+.08+h*.5,.02,.02,h*.5)}
 }
 const rs={...s,roof:T+.08,later:false};
 raiseCollector(m,rs,-4.75-G,false,false,true);raiseCollector(m,rs,4.75+G,true,false,true);
 for(const x of [-5.4-G,0,5.4+G])truck(m,s,x,true);
 if(red)for(const e of both){m.part='lamps';const from=m.faces.length;m.box('white',e*(J+2.17),0,T+.17,.34,.62,.21);freightTint(m,from,C.red510);m.box('tar',e*(J+2.335),0,T+.17,.02,.54,.16);for(const a of both)m.rod(e>0?'led':'unlit',[e*(J+2.340),a*.14,T+.17],[e*(J+2.360),a*.14,T+.17],.072,m.L(16,9,6))}
}
// 12 ft box. Ribs, fork pockets and door bars only where they can be seen.
function box12(m,x,tint,ends=[false,false]){
 const L=3.715,H=2.5,z0=1.03,half=1.225;
 m.part='container';
 m.panel('white',2,x,0,z0+H/2,L,2*half-.05,.03,H,.0);
 const from=m.faces.length;
 for(const a of both){
  const S=(u,z,d=0)=>[x-a*u,a*(half-.025+d),z],box=(u,z,w,h,d=.05)=>m.box('white',x-a*u,a*(half-.025+d/2-.01),z,w,d,h);
  box(0,z0+.09,L,.18);box(0,z0+H-.06,L,.12);for(const h of both)box(h*(L/2-.05),z0+H/2,.10,H);
  if(m.near)for(let k=0;k<13;k++)box((k-6)*.268,z0+H/2+.03,.085,H-.30,.038);
  for(const h of both){m.patch('gold',S,h*.75-.26,h*.75+.26,z0+.0,z0+.165,.032,.02,1,1);m.patch('well',S,h*.75-.23,h*.75+.23,z0+.03,z0+.135,.036,.02,1,1)}
  if(m.mid){
   lettering(m,(u,z,d)=>S(u+.24*(z-2.95),z,d),'JRF',.10,z0+1.93,1.45,.68,.036,'frost');
   m.quad('frost',S(-1.55,z0+1.30,.036),S(1.55,z0+1.27,.036),S(1.55,z0+1.29,.036),S(-1.55,z0+1.38,.036));
   lettering(m,S,'JR',-1.35,z0+.86,.26,.17,.036,'frost');
   if(m.near)lettering(m,S,'19G',.72,z0+.62,.34,.12,.036,'frost');
  }
 }
 for(const [i,h] of [[0,-1],[1,1]])if(ends[i]&&m.mid)for(let k=0;k<8;k++)m.box('white',x+h*(L/2+.012),(k-3.5)*.29,z0+H/2,.03,.08,H-.24);
 // Paint: every plain face takes the colour of the owner.
 for(let k=from-1;k>=0&&m.faces[k][4]==='container';k--){const f=m.faces[k];if(f[0]!=='white'||f[1][6]!==1)break;m.faces[k]=[f[0],...[f[1],f[2],f[3]].map(p=>[...p.slice(0,6),...tint]),f[4]]}
 for(let k=from;k<m.faces.length;k++){const f=m.faces[k];if(f[0]==='white')m.faces[k]=[f[0],...[f[1],f[2],f[3]].map(p=>[...(p.length<9?point(p,[0,0,1]):p).slice(0,6),...tint]),f[4]]}
}
// Plain white faces of the group just drawn take one colour.
function freightTint(m,from,tint){
 for(let k=from;k<m.faces.length;k++){const f=m.faces[k];if(f[0]!=='white')continue;
  m.faces[k]=[f[0],...[f[1],f[2],f[3]].map(p=>p.length>=9&&(p[6]!==1||p[7]!==1||p[8]!==1)?p:[...p.slice(0,6),...tint]),f[4]]}
}
// Resin powder tank on a 20 ft base.
function tank20(m,x){
 const C=freightPaint,R=1.17,z=1.32+R,l=5.7;
 m.part='tank';const from=m.faces.length;
 const ring=(u)=>{const k=abs(u)/(l/2),t=k>.80?sqrt(Math.max(0,1-((k-.80)/.20)**2)):1;return R*Math.max(.05,t)};
 const U=[-1,-.985,-.95,-.90,-.80,0,.80,.90,.95,.985,1].map(k=>k*l/2);
 m.surface('white',(u,t)=>[x+u,ring(u)*cos(t),z+ring(u)*sin(t)],U,samples(0,tau,m.L(28,16,9)),true,true,C.cream);
 for(const u of [-1.35,0,1.35])m.rod('white',[x+u-.03,0,z],[x+u+.03,0,z],R+.03,m.L(28,16,9),R+.03);
 m.box('white',x,0,1.14,6.05,2.42,.22);
 for(const u of [-1.6,1.6])for(const a of both){m.box('white',x+u,a*1.05,1.60,.22,.26,.80);m.box('white',x+u,a*1.0,1.34,1.1,.24,.24)}
 for(const u of [-.75,.75])for(const a of both)m.box('gold',x+u,a*1.21,1.10,.46,.03,.13);
 for(const a of both)m.box('indigo',x,a*.42,z+R+.10,4.6,.30,.04);
 if(m.mid)for(let k=0;k<5;k++)m.box('edge',x-2+k,0,z+R+.05,.05,1.1,.05);
 if(m.mid)for(const a of both)lettering(m,(u,q,d)=>[x-a*u,a*(sqrt(Math.max(0,R*R-(q-z)**2))+d+.01),q],'UT20A',-1.0,z+.20,.80,.17,.012,'gunmetal');
 freightTint(m,from,C.cream);
}
function koki(m,load,tail=false){
 const C=freightPaint,E=9.72;
 m.part='wagon';const from=m.faces.length;
 // Flat frame with a deep middle: the side sill slopes up over the bogies.
 m.box('gunmetal',0,0,.93,19.2,2.30,.10);
 const low=x=>abs(x)<4.55?.44:abs(x)<5.45?mix(.44,.74,(abs(x)-4.55)/.90):.74;
 const X=[-E,-5.45,-4.55,0,4.55,5.45,E];
 for(const a of both){
  m.surface('white',(x,v)=>[x,a*1.20,mix(low(x),1.0,v)],X,[0,1],a>0,true,C.frame);
  m.surface('white',(x,v)=>[x,a*(1.20-.12*v),low(x)],X,[0,1],a<0,true,C.frame);
  m.surface('white',(x,v)=>[x,a*(1.22-.03*v),low(x)+.03+.002*v],X,[0,1],a>0,true,C.frame);
  m.box('white',0,a*1.215,.985,19.4,.05,.05);
  if(m.mid){
   const S=(u,z,d=0)=>[-a*u,a*(1.20+d),z];
   for(const x of [-3.2,-1.05,1.05,3.2])m.box('gunmetal',x,a*1.23,.84,.16,.07,.20);
   lettering(m,(u,z,d)=>S(u+.24*(z-.72),z,d),'JRF',-3.6,.73,.62,.26,.012,'frost');
   lettering(m,S,'106-844',.25,.75,.86,.15,.012,'frost');
   m.rod('gold',S(-4.35,.72,.03),S(-4.35,.72,.05),.15,12);
   // End ladder and step.
   for(const e of both){m.path('frost',[[e*9.4,a*1.24,.95],[e*9.4,a*1.24,.42],[e*9.1,a*1.24,.42],[e*9.1,a*1.24,.95]],.016,5)}
  }
 }
 for(const e of both){
  m.box('white',e*9.70,0,.86,.10,2.42,.28);
  m.box('cast',e*9.92,0,.87,.36,.20,.22);m.box('gunmetal',e*10.10,0,.87,.18,.27,.32);
  if(m.mid){m.path('gold',[[e*9.66,-1.12,1.0],[e*9.66,-1.12,1.95],[e*9.66,-.45,1.95],[e*9.66,-.45,1.0]],.019,6);m.rod('gunmetal',[e*9.66,-1.12,1.5],[e*9.66,-.45,1.5],.015,6);
   for(const a of both)m.path('tar',[[e*9.75,a*.40,.90],[e*9.98,a*.40,.66],[e*10.16,a*.34,.60]],.024,6)}
 }
 m.box('well',0,0,.72,9.0,.9,.34);
 if(m.mid)for(const x of [-2.4,1.9])m.rod('cast',[x-.55,.62,.66],[x+.55,.62,.66],.17,m.L(12,7,5));
 freightTint(m,from,C.frame);
 const s={design:'loco',truckType:'coil',wheelR:.405,truckPitch:1.05,bogieTint:'5d5750',yawDamper:false};
 for(const x of [-6.95,6.95])truck(m,s,x,false);
 if(load==='tank')for(const x of [-6.35,0,6.35])tank20(m,x);
 else load.forEach((c,i)=>c&&box12(m,(i-2)*3.785,freightPaint[c],[i===0||!load[i-1],i===4||!load[i+1]]));
 if(tail){
  // Red reflectors on the last wagon.
  m.part='tail-marker';
  for(const a of both){m.rod('gunmetal',[9.75,a*.98,1.14],[9.79,a*.98,1.14],.13,m.L(18,10,7));m.rod('tail',[9.79,a*.98,1.14],[9.80,a*.98,1.14],.105,m.L(18,10,7))}
 }
}

// EH200: two bodies of 12.5 m under one number, faceted cab fronts.
function eh200(m){
 const C=freightPaint,W=1.404,T=3.18,B=1.02,L=12.26;
 const s={...stock.F210,half:W,roof:T+.08,later:false};
 for(const e of both){
  // Height, distance behind the nose, colour of the middle and the corners.
  const P=[[B,.10,C.coal,C.coal],[1.38,.03,C.coal,C.coal],[1.3801,.03,C.white,C.sky],[1.76,0,C.white,C.sky],[1.7601,0,C.deep,C.sky],[2.24,.34,C.deep,C.sky],
   [2.2401,.34,C.dark,C.dark],[2.32,.38,C.dark,C.dark],[3.06,.85,C.dark,C.dark],[3.0601,.85,C.sky,C.sky],[3.30,.95,C.sky,C.sky],[3.58,1.25,C.sky,C.sky]];
  if(m.near)P.splice(10,0,[3.10,.867,C.sky,C.sky]); // the corner starts to narrow here, with the hood
  const back=z=>{for(let i=1;i<P.length;i++)if(z<=P[i][0])return mix(P[i-1][1],P[i][1],(z-P[i-1][0])/(P[i][0]-P[i-1][0]));return P[P.length-1][1]};
  const edge=z=>W-.30*map(z,3.10,3.58);
  const F=(u,z,d=0)=>[e*(L-back(z)-.55*Math.max(0,abs(u)-.98)-.03*abs(u)+d),e*u,z];
  m.part='cab-end';
  for(let i=1;i<P.length;i++){
   const [z0,,,]=P[i-1],[z1,,mid,corner]=P[i];if(z1-z0<.001)continue;
   m.surface('white',(u,z)=>F(u,z),[-.98,0,.98],[z0,z1],false,true,mid);
   for(const a of both)m.surface('white',(v,z)=>F(a*mix(.98,edge(z),v),z),[0,1],[z0,z1],a<0,true,corner);
  }
  // Hood from the raised brow back to the roof behind the collector.
  for(let i=0;i<1;i++){
   const top=[-1.104,-.98,0,.98,1.104];
   m.surface('white',(u,v)=>{const p=F(u,3.58);return [mix(p[0],e*9.6,v),p[1],3.58+.02*sin(v*pi)]},top,[0,.5,1],false,true,C.sky);
   for(const a of both)m.surface('white',(v,z)=>{const p=F(a*edge(z),z);return [mix(e*9.6,p[0],v),p[1],p[2]]},[0,1],[3.10,3.30,3.58],a>0,true,C.sky);
   m.surface('white',(u,z)=>[e*9.6,e*u*edge(z)/W,z],[-W,0,W],[3.10,3.58],true,true,C.deep);
  }
  m.part='windscreen';
  m.patch('windscreen',F,-.95,.95,2.36,3.02,.012,.05,m.L(8,5,3),4);
  for(const a of both){m.patch('windscreen',F,a>0?1.02:z=>-edge(z)+.05,a>0?z=>edge(z)-.05:-1.02,2.38,3.0,.012,.04,3,4);wiper(m,F,[a*.52,2.28],[a*.45,2.42],[a*.16,2.66],.05,false)}
  m.part='lamps';
  for(const a of both){
   const c=a*.80;m.patch('edge',F,c-.24,c+.24,1.44,1.70,.012,.03,4,2);m.patch('tar',F,c-.215,c+.215,1.46,1.68,.018,.02,4,2);
   lens(m,F,c-a*.07,1.57,.070,.03,e>0?'warm':'unlit');lens(m,F,c+a*.11,1.57,.065,.03,'marker');
  }
  m.patch('edge',F,-.30,.30,3.27,3.49,.014,.03,3,2);m.patch('tar',F,-.27,.27,3.295,3.465,.02,.02,3,2);
  for(const a of both)lens(m,F,a*.13,3.38,.075,.03,e>0?'warm':'unlit');
  if(m.mid)lettering(m,F,'EH200-14',.55,1.98,.72,.14,.014,'frost');
  for(const a of both)m.path('indigo',[F(a*1.02,1.86,0),F(a*1.02,1.86,.08),F(a*1.02,1.30,.08),F(a*1.02,1.30,0)],.016,6);
  // Skirt, coupler and plough.
  m.part='pilot';
  const g=(u,z,d=0)=>[e*(L-.10-.34*map(B-z,0,.62)-.40*Math.max(0,abs(u)-.98)+d),e*u*(1-.10*map(B-z,0,.62)),z];
  m.surface('white',(u,z)=>g(u,z),[-W,-.98,0,.98,W],[.42,.7,B],false,true,C.coal);
  for(const a of both)m.surface('white',(v,z)=>{const p=g(a*W,z);return [p[0]-e*1.0*v,p[1],z+.34*v*map(B-z,0,.6)]},[0,1],[.42,.7,B],a>0,true,C.coal);
  m.surface('gunmetal',(u,z)=>[e*(L-.12-.16*abs(u)-.18*map(z,.16,.42)),e*u,z],samples(-1.12,1.12,8),[.16,.29,.42]);
  m.patch('well',g,-.22,.22,.72,.98,.006,.02,3,2);
  m.box('cast',e*(L+.03),0,.87,.34,.20,.22);m.box('gunmetal',e*(L+.17),0,.87,.16,.27,.32);
  if(m.mid)for(const a of both)m.path('tar',[g(a*.52,.92,0),g(a*.52,.86,.13),g(a*.36,.60,.17),g(a*.2,.54,.17)],.026,7);
  // Flanks of this half, both sides alike as far as the photograph shows.
  for(const a of both){
   const S=(x,z,d=0)=>[e*x,e*a*(W+d),z],rev=a>0,X=10.5;
   m.part='body';
   m.surface('white',(v,z)=>{const p=F(a*edge(z),z);return [mix(e*.16,p[0],v),e*a*W,z]},[0,1],m.near?[B,1.18,1.1801,1.38,1.76,2.24,2.32,3.06,3.10]:[B,1.18,1.1801,1.8,2.4,3.10],rev,true,(p,k)=>k<2?C.coal:C.deep);
   m.surface('white',(x,z)=>[e*x,e*a*mix(W,W-.30,map(z,3.10,3.36)),z],[.16,9.6],[3.10,3.36],rev,true,C.sky);
   m.surface('white',(k,z)=>S(mix(.20,8.76-.68*map(z,1.78,3.08),k),z,.006),[0,1],[1.78,3.08],rev,true,C.sky);
   // Side view of EH200-18: door, and a window that leans with the nose.
   m.patch('white',S,9.29,9.93,1.12,3.06,.010,.03,2,3,rev,C.door);
   m.patch('seal',S,9.41,9.81,2.24,2.96,.016,.06,2,2,rev);m.patch('glass',S,9.44,9.78,2.27,2.93,.022,.05,2,2,rev);
   for(const [mat,g,d] of [['seal',0,.010],['glass',.035,.016]])m.surface(mat,(v,z)=>S(mix(10.12+g,11.42-g-.38*map(z,2.28,3.02),v),z,d),[0,.5,1],[2.28+g,3.02-g],rev);
   for(const x of [9.18,10.04])m.rod('indigo',S(x,1.2,.05),S(x,2.6,.05),.016,6);
   for(const [l,r] of [[8.0,8.85],[.45,1.05]]){
    m.patch('well',S,l,r,2.08,3.0,.012,.02,1,1,rev);
    const n=m.L(14,7,3);for(let k=0;k<n;k++){const z=2.08+(k+.5)*.92/n;m.surface('white',(x,v)=>S(x,z-.02+.04*v,.016+.02*(1-v)),[l,r],[0,1],rev,true,C.skirt)}
   }
   for(const x of [7.0,5.6,4.2]){m.patch('tin',S,x-.36,x+.36,2.70,2.98,.010,.07,3,3,rev);m.patch('glass',S,x-.33,x+.33,2.73,2.95,.016,.06,3,3,rev)}
   if(m.mid){
    // Yellow flash of the nickname panel.
    for(let k=0;k<4;k++){const q=a*e;m.quad('gold',S(6.9-k*.62,2.14+k*.10,.012),S(6.35-k*.62,2.14+k*.10,.012),S(6.02-k*.62,2.32+k*.10,.012),S(6.55-k*.62,2.32+k*.10,.012),!rev)}
    for(const x of [11.05])for(const z of [.45,.78])m.box('gunmetal',e*x,e*a*1.30,z,.42,.16,.03);
   }
   m.part='underframe';
   m.panel('gunmetal',1,e*6.2,e*a*1.10,.70,1.35,.52,.05,.45);
   m.rod('cast',[e*.8,e*a*1.0,.55],[e*1.7,e*a*1.0,.55],.14,m.L(12,7,5));
  }
  m.part='roof';
  m.surface('gray',(x,u)=>[e*x,e*u,3.36],[.16,9.6],[-1.10,1.10]);
  m.surface('well',(u,z)=>[e*.16,e*u,z],[-W+.02,W-.02],[B,3.3],true);
  m.box('well',e*6.0,0,1.06,11.6,2.6,.08);
  for(const [x,l,h] of [[2.2,2.6,.30],[5.2,2.2,.34]]){
   m.panel('gray',2,e*x,0,3.36+h/2,l,1.9,.12,h,.04);
   if(m.mid)for(const a of both)m.box('grill',e*x,a*.96,3.36+h*.5,l*.6,.03,h*.5);
  }
  raiseCollector(m,{...s,roof:3.36},e*8.0,e>0,false,true);
  for(const x of [3.0,9.4])truck(m,s,e*x,true);
 }
 m.box('tar',0,0,2.1,.34,2.3,2.0);
}
// Taki 1000: 13.57 m over the couplers, 9.37 m between the bogies. Colour edge,
// belly, walkway, ladder and saddles follow the side view of 1000-111, RailFile.jp.
function taki(m,tail=false){
 const C=freightPaint,R=1.31,z0=2.36,L=5.75,from=m.faces.length;
 m.part='tank';
 const r=u=>{const k=abs(u)/L;return k>.92?R*sqrt(Math.max(.002,1-((k-.92)/.08)**2)):R};
 const U=[-1,-.995,-.98,-.955,-.92,-.4,0,.4,.92,.955,.98,.995,1].map(k=>k*L);
 // Belly sags towards the outlet; the lower half is grey.
 const low=u=>.34*Math.max(0,1-abs(u)/L);
 const n=m.L(32,18,10),A=samples(0,tau,n);
 for(const [r0,r1,tone] of [[-.345,pi+.345,C.tank],[pi+.345,tau-.345,C.tankLow]])
  m.surface('white',(u,t)=>{const y=r(u)*cos(t),h=r(u)*sin(t);return [u,y,z0+h-low(u)*smooth(map(-h/R,.34,1))]},U,samples(r0,r1,m.L(18,10,6)),true,true,tone);
 for(const u of [-3.2,0,3.2])if(m.near)m.path('edge',samples(0,pi,14).map(t=>[u,(R+.004)*cos(t),z0+(R+.004)*sin(t)]),.012,4);
 // Walkway, domes and rails along the top.
 m.part='walkway';
 for(const a of both)m.box('white',-1.02,a*.62,z0+R*.90+.12,3.93,.34,.03);
 for(const x of [-.46,.14])m.rod('white',[x,0,z0+R-.02],[x,0,z0+R+.17],.24,m.L(16,9,6));
 if(m.near)for(const x of [-2.67,-2.26])m.rod('white',[x,0,z0+R-.02],[x,0,z0+R+.10],.12,12);
 if(m.mid)for(const a of both){m.path('white',[[-3.0,a*.80,z0+1.16],[-3.0,a*.80,z0+1.68],[.93,a*.80,z0+1.68],[.93,a*.80,z0+1.16]],.016,5);for(const x of [-1.69,-.38])m.rod('white',[x,a*.80,z0+1.16],[x,a*.80,z0+1.68],.013,5)}
 if(m.near)for(const a of both)m.rod('white',[-3.0,a*.80,z0+1.55],[.93,a*.80,z0+1.55],.011,5);
 freightTint(m,from,C.tank);
 for(const a of both){
  if(m.mid){
   const S=(u,z,d=0)=>[-a*u,a*(sqrt(Math.max(0,R*R-(z-z0)**2))+d),z];
   const rungs=m.faces.length;
   for(const x of [-3.45,-3.13])m.path('white',samples(-.80,1.2,8).map(t=>[x,a*(R+.06)*cos(t),z0+(R+.06)*sin(t)]),.016,5);
   if(m.near)for(let k=0;k<7;k++){const t=-.72+k*.29,p=x=>[x,a*(R+.06)*cos(t),z0+(R+.06)*sin(t)];m.rod('white',p(-3.45),p(-3.13),.011,5)}
   freightTint(m,rungs,C.tank);
   lettering(m,S,'1000-437',0,z0-.17,1.05,.15,.012,'snow');
   m.surface('tail',(t,q)=>S(-4.03+q*cos(t),z0+.30+q*sin(t),.010),samples(0,tau,m.L(20,12,8)),[.20,.34]);
   m.surface('snow',(t,q)=>S(-4.03+q*cos(t),z0+.30+q*sin(t),.010),samples(0,tau,m.L(20,12,8)),[.001,.20]);
   m.box('gunmetal',0,a*1.16,.78,1.5,.10,.26);
  }
 }
 const f2=m.faces.length;
 m.part='wagon';
 for(const e of both){
  m.box('white',e*5.55,0,.98,2.25,2.30,.12);m.box('white',e*4.68,0,1.30,.58,2.44,.78);
  m.box('white',e*6.45,0,.88,.09,2.44,.26);
  m.box('cast',e*6.62,0,.87,.30,.20,.22);m.box('gunmetal',e*6.74,0,.87,.10,.27,.32);
  if(m.mid)for(const a of both)m.path('frost',[[e*6.42,a*1.16,1.0],[e*6.42,a*1.16,1.85],[e*5.85,a*1.16,1.85],[e*5.85,a*1.16,1.0]],.017,5);
 }
 freightTint(m,f2,C.frame);
 const s={design:'loco',truckType:'coil',wheelR:.405,truckPitch:1.0,bogieTint:'5d5750',yawDamper:false};
 for(const x of [-4.685,4.685])truck(m,s,x,false);
 if(tail){m.part='tail-marker';for(const a of both){m.rod('gunmetal',[6.50,a*.98,1.20],[6.54,a*.98,1.20],.13,m.L(18,10,7));m.rod('tail',[6.54,a*.98,1.20],[6.55,a*.98,1.20],.105,m.L(18,10,7))}}
}
// One asset for each engine; the wagons are shared by all trains.
const freightAssets={F210_End:m=>ef210(m),F510_End:m=>ef210(m,true),H200_End:m=>eh200(m),F64_End:m=>ef63(m,false,{L:8.65,name:'EF64 1024'}),
 Koki_Mid:m=>koki(m,['red','red','red','red','red']),Koki_Pan:m=>koki(m,['red','lilac','red',null,'red']),Koki_Upper:m=>koki(m,'tank'),
 Koki_Rear:m=>koki(m,['red','red',null,'red','red'],true),Taki_Mid:m=>taki(m),Taki_Rear:m=>taki(m,true)};
