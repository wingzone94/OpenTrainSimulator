// Steel front of the 115-1000 and its 113 sisters, high cab with sealed beams.
// Read from Commons Series115-1000_T1040.jpg (3224 px wide) at 203 px per metre:
// body width 2.90 m and foot of the body at 1.00 m. Depths are estimates. The glass
// starts at 2.42 m, 9 cm lower than on the car, because the driver looks through it.
const jnr115=id=>['S115','T113','Y113','Y115','N115','K115','U115','U113','W113'].includes(id);
function jnr115Front(m,s,F){
 const body=z=>faceTone(s,z),door=s.doorTint||body(2.2),lo=2.415,hi=3.095,bare=paintB3('6c6e71');
 const n=m.L(22,12,7);
 const dyed=(fn,tint)=>{const k=m.faces.length;fn();tintFaces(m,k,tint,'white')};
 // A thin pressed step: section drawn from the skin outwards and back.
 const ledge=(u0,u1,z,depth,th,tint)=>{
  const S=[[.002,0],[depth,-.002],[depth,-th],[.002,-th-depth*.25]];
  m.surface('white',(u,k)=>F(u,z+S[k][1],S[k][0]),samples(u0,u1,m.L(10,5,2)),[0,1,2,3],true,false,tint);
  for(const u of [u0,u1])m.surface('white',(d,k)=>F(u,z-k*(th+.002),d),[.002,depth],[0,1],u===u0,false,tint);
 };
 // Turned housing of a lamp or a horn: [depth, radius] from the skin to the lens.
 const collar=(u,z,rows,tint)=>m.grid('white',rows.map(([d,r])=>samples(0,tau,n).map(t=>F(u+r*cos(t),z+r*sin(t),d))),false,true,tint);
 // Lower colour: its top edge rounds off towards the gangway, or sweeps down on the 113.
 const edge=s.faceRows.length>1?s.faceRows[1][0]:1.85;
 if(s.faceRows.length===3){
  m.part='front-livery';
  const r=.175,c=.635,low=s.kintaro?u=>bib(u)+edge-1.85:u=>edge-r*(1-sqrt(Math.max(0,1-Math.min(1,(c-abs(u))/r)**2)));
  for(const a of both)m.ribbon('white',F,samples(a*(s.kintaro?.44:c-r),a*(s.kintaro?1.06:c),m.L(18,10,6)),u=>[u,low(u)],u=>[u,edge+.012],.0035,a<0,()=>door);
 }
 for(const a of both){
  // One strip of glass from the gangway round the cheek, in a slim black rubber.
  m.part='screen-frame';
  const at=a*.9535,hw=.4985;
  m.patch('rubber',F,at-hw,at+hw,lo-.032,hi,.018,[.085,.085],m.L(16,10,6),8);
  m.patch('windscreen',F,at-hw+.030,at+hw-.006,lo-.004,hi-.030,.022,[.062,.062],m.L(16,10,6),8);
  wrapPane(m,s,F,a,1.273,lo-.030,hi-.002,9.336,.042,.012);
  // Bright pillar between the flat pane and the curved one.
  // The opening for the driver's view is not cut through it.
  m.part='cab-placard';
  m.rod('polish',F(a*1.262,lo-.010,.040),F(a*1.262,hi-.022,.040),.0135,m.L(8,6,4));
  m.part='lamps';
  const x=a*.985,zh=2.105,zt=1.590;
  collar(x,zh,[[.001,.120],[.040,.116],[.050,.108],[.046,.098]],body(zh));
  lens(m,F,x,zh,.083,.038,s.back?'marker':'warm');
  collar(x,zt,[[.001,.092],[.058,.088],[.066,.078],[.052,.066]],body(zt));
  lens(m,F,x,zt,.055,.040,s.back?'tail':'unlit');
  // Horn behind a round lid with a hinge bar, and the bracket above it.
  m.part='typhon';
  const y=a*.603,zy=s.lowTyphon?1.405:2.110,lid=s.lowTyphon?door:body(zy);
  if(s.domeHorn)collar(y,zy,[[.001,.118],[.020,.117],[.046,.110],[.070,.085],[.080,.045],[.082,.001]],lid);
  else{
  collar(y,zy,[[.001,.112],[.022,.110],[.027,.101],[.014,.096]],lid);
  m.patch('seal',F,y-.096,y+.096,zy-.096,zy+.096,.012,.0955,8,8);
  m.patch('white',F,y-.088,y+.088,zy-.088,zy+.088,.016,.0875,8,8,false,lid);
  if(m.mid){
   dyed(()=>m.rod('white',F(y,zy-.100,.024),F(y,zy+.100,.024),.012,6),lid);
   for(const b of both)m.patch('well',F,y+b*.074-.010,y+b*.074+.010,zy-.022,zy+.022,.018,.002,1,2);
   if(!s.lowTyphon)m.patch('white',F,y-.060,y+.060,zy+.104,zy+.165,.022,.006,3,2,false,lid.map(v=>v*.9));
  }
  }
  m.part='step-ledges';
  ledge(a>0?.510:-1.250,a>0?1.250:-.510,2.345,.026,.014,body(2.345));
  ledge(a>0?.510:-1.200,a>0?1.200:-.510,1.268,.105,.014,body(1.268));
  if(m.mid){
   for(const u of [.72,1.03])m.surface('white',(d,k)=>F(a*u,1.254-k*.055*(1-d/.085),.002+d),[0,.085],[0,1],false,false,body(1.25).map(v=>v*.6));
   const grip=(p,q,z0,z1)=>dyed(()=>{m.rod('white',F(a*p,z0,.040),F(a*q,z1,.040),.009,6);m.rod('white',F(a*p,z0,.0),F(a*p,z0,.040),.008,5);m.rod('white',F(a*q,z1,.0),F(a*q,z1,.040),.008,5)},body((z0+z1)/2));
   grip(.53,.68,1.665,1.665);grip(.625,.625,3.315,3.425);
  }
 }
 // Gangway: narrow door, deep bare frame for the bellows, clamps and two lifting eyes.
 m.part='gangway-surround';
 const first=m.faces.length;
 m.patch('shade',F,-.455,.455,1.090,3.165,.020,.09,8,8);
 m.patch('white',F,-.425,.425,1.120,3.140,.050,.075,9,8,false,()=>door);
 m.patch('rubber',F,-.372,.372,2.375,3.085,.056,.095,8,8);
 m.patch('windscreen',F,-.345,.345,2.402,3.058,.060,.075,8,8);
 const proud=(u0,u1,z)=>m.surface('white',(u,k)=>F(u,z+[0,0,-.012][k],[.050,.064,.050][k]),[u0,u1],[0,1,2],true,false,door);
 if(m.mid){
  proud(-.245,.245,2.300);proud(-.110,.110,1.985);
  m.surface('white',(u,k)=>F(u,1.235-.018*k,.052+.060*(k>0)),[-.30,.30],[0,1],true,false,door);
  m.rod('polish',F(-.385,2.185,.075),F(-.275,2.185,.082),.013,6);m.patch('steel',F,-.400,-.365,2.150,2.225,.060,.008,2,2);
 }
 // The Okayama cars have lost their bellows; a painted rib is left round the door.
 if(s.noBellows)dyed(()=>cabRim(m,F,.486,1.105,3.185,.130,[['white',0,-.012,0,.048],['white',0,.048,.010,.060],['white',.010,.060,.046,.060],['white',.046,.060,.056,.048],['white',.056,.048,.058,-.010]]),door);
 // Bands that run on over the door and its rib.
 if(s.doorBands){
  const out=m.faces.splice(first);
  for(const f of out){
   if(f[0]!=='white'){m.faces.push(f);continue}
   for(const g of s.faceRows.slice(1).reduce((l,[z])=>l.flatMap(t=>cutAt(t,z)),[f])){
    const c=body((g[1][2]+g[2][2]+g[3][2])/3),v=p=>[...p.slice(0,6),...c];m.faces.push(['white',v(g[1]),v(g[2]),v(g[3]),f[4]]);
   }
  }
 }
 if(!s.noBellows&&(!s.back||s.frameBothEnds))gangwayFrame(m,F,{face:bare,rubber:s.rimRubber,metal:paintB3('999a9c')});
 if(s.apron&&m.mid){
  // Crossing plate folded up against the door, on two hinges with a catch between.
  const top3=door.map(v=>v*.92),W3=z=>.300-.075*map(z,1.385,1.475);
  m.patch('white',F,z=>-W3(z),W3,1.165,1.475,.066,[.004,.030],8,5,false,top3);
  for(const a of both)for(const o of [-.018,.018])m.patch('gunmetal',F,a*.205+o-.006,a*.205+o+.006,1.165,1.275,.074,.003,1,2);
  for(const a of both)m.rod('cast',F(a*.205-.045,1.180,.078),F(a*.205+.045,1.180,.078),.012,6);
  m.patch('gunmetal',F,-.022,.022,1.170,1.245,.072,.004,1,1);m.patch('redglass',F,-.011,.011,1.245,1.290,.074,.004,1,1);
 }
 // Blind box standing upright against the curve of the roof.
 m.part='destination';
 const flat=F(0,3.24)[0],G=(u,z,d=0)=>[flat+d-.030*(u/.425)**2,u,z],top=body(3.4);
 dyed(()=>cabRim(m,G,.425,3.200,3.560,.075,[['white',0,-.42,0,.046],['white',0,.046,.012,.060],['white',.012,.060,.090,.060]]),top);
 m.patch('rubber',G,-.346,.346,3.238,3.494,.0605,.050,8,5);
 m.patch('white',G,-.324,.324,3.258,3.474,.064,.036,8,4,false,paintB3(s.blind?s.blind[0]:'d9d2bd'));
 if(m.mid)lettering(m,G,s.noBellows?s.blindDetail[0]:'普通',0,3.366,.44,.150,.068,s.blind?(s.blind[1]==='led'?'amber':'snow'):'gunmetal');
 m.part='cab-placard';
 if(s.number!==''){
  m.patch('ivory',F,-1.415,-1.290,2.945,3.030,.052,.006,2,1);
  if(m.near)lettering(m,F,s.number,-1.353,2.988,.105,.055,.055,'panel');
 }
 // Notch above the coupler.
 m.part='chin';
 m.patch('well',F,-.415,.415,s.base+.002,1.088,.006,[.001,.070],8,3);
 m.part='roof-equipment';
 const roof=(v,u,h)=>[v,u,s.roof-crown(u/s.half)+h];
 m.rod('satin',roof(8.86,.68,-.03),roof(8.86,.68,.050),.085,m.L(12,8,6));
 m.rod('gunmetal',roof(8.86,.68,.050),roof(8.86,.68,.240),.050,m.L(12,8,6));
 m.rod('gunmetal',roof(8.20,0,-.03),roof(8.20,0,.290),.052,m.L(12,8,6),.040);
}
// Gangway of the older cars, seen in Commons Shinano_railway_115_S10.jpg: a flanged
// steel frame with a flat face, riveted along its rim, carried in front of a folded
// cloth bellows. The cloth is tied in halfway up and hangs loose above and below.
function gangwayFrame(m,F,o={}){
 const {w=.486,b=1.105,t=3.185,r=.130,d=.254,face=[.3,.3,.3],metal=[.5,.5,.5],cloth=[.44,.385,.315],lugs=true,clamps=true,tieAt=1.86}=o;
 const at=(p,q,z)=>F(p,z,q),cz=(b+t)/2;
 // Points of the outline with their outward direction.
 const loop=n=>{
  const out=[],X=w-r,Z=(t-b)/2-r;
  for(const [sx,sz,a0] of [[1,1,0],[-1,1,1],[-1,-1,2],[1,-1,3]]){
   for(let i=0;i<=n;i++){const a=(a0+i/n)*pi/2;out.push([sx*X+r*cos(a),sz*Z+r*sin(a),cos(a),sin(a)])}
   const side=a0%2===0,k=m.L(side?4:10,side?2:4,1);
   const q=(a0+1)*pi/2,[x1,z1]=side?[-X,sz*((t-b)/2)]:[sx*w,-sz*Z],[x0,z0]=side?[X*sx,sz*((t-b)/2)]:[sx*w,sz*Z];
   for(let i=1;i<k;i++)out.push([mix(x0,side?-x0:x1,i/k),mix(z0,z1,i/k),cos(q),sin(q)]);
  }
  out.push(out[0]);return out;
 };
 const P=loop(m.L(7,4,2)),ring=(off,depth)=>P.map(([x,z,nx,nz],i)=>{const e=typeof off==='function'?off(x,z+cz,i,nz):off;return at(x+nx*e,depth,z+cz+nz*e)});
 const band=(mat,tint,rows)=>{const k=m.faces.length;m.grid(mat,rows.map(([off,depth])=>ring(off,depth)),false,true);tintFaces(m,k,tint,mat)};
 m.part='gangway-bellows';
 // Loose folds: each has a ridge and a valley, and the cloth sags away from the tie.
 const tie=z=>1-Math.exp(-(((z-1.86)/.34)**2)),wave=(i,k)=>.0035*sin(i*1.9+k*2.4)+.0025*sin(i*.7+k);
 const folds=m.near?6:m.mid?3:0;
 if(folds){
  // Each fold bulges out between two stitched valleys; the cloth is fullest at the
  // head, where it lies loose, and under the sill, where it sags.
  const row=(n,phase)=>{
   const q=(n+phase)/folds,bulge=Math.sqrt(Math.abs(sin(pi*phase)));
   return [(x,z,i,nz)=>{
    const loose=.35+.65*tie(z)+(nz>.5?.45:nz<-.5?.60:0),arch=sin(pi*Math.min(1,.10+q*.84));
    return -.016+.022*loose*arch+.046*bulge*(.62+.38*loose)*(1+.25*sin(n*2.1+i*.45))+(m.near?wave(i,n):0);
   },mix(.004,d-.066,q)];
  };
  // Dirt and shade collect in the valleys, so the flanks there are darker.
  for(let n=0;n<folds;n++){
   if(!m.near){band('roof',cloth,[0,.5,1].map(v=>row(n,v)));continue}
   band('roof',cloth.map(v=>v*.50),[row(n,0),row(n,.10)]);
   band('roof',cloth,[.10,.28,.5,.72,.90].map(v=>row(n,v)));
   band('roof',cloth.map(v=>v*.50),[row(n,.90),row(n,1)]);
  }
 }else band('roof',cloth,[[.012,.004],[.026,d*.5],[.0,d-.03]]);
 // The inside of the cloth shows between the frame and the door.
 if(m.mid){const rows=[];for(let k=0;k<=(m.near?8:2);k++)rows.push([-.060-(k%2?.010:.0),mix(d-.076,.012,k/(m.near?8:2))]);band('roof',cloth.map(v=>v*.62),rows)}
 m.part='gangway-surround';
 // Steel angle: outer flange, flat face, inner flange that runs back to the cloth.
 band('white',metal,[[-.008,d-.078],[.007,d-.074],[.009,d-.003],[.003,d+.004],[-.009,d+.004]]);
 band(o.rubber?'rubber':'white',o.rubber?[1,1,1]:face,[[-.009,d+.004],[-.012,d+.010],[-.061,d+.010],[-.064,d+.004]]);
 band('white',metal,[[-.064,d+.004],[-.076,d+.004],[-.081,d-.002],[-.081,d-.080],[-.070,d-.083]]);
 const bits=fn=>{const k=m.faces.length;fn();tintFaces(m,k,metal.map(v=>Math.min(1,v*1.15)),'white')};
 if(m.near)for(let i=0;i<P.length-1;i+=1){
  // Rivets along the outer flange.
  const [x,z,nx,nz]=P[i],[X,Z]=P[i+1],n=Math.max(1,Math.round(Math.hypot(X-x,Z-z)/.11));
  if(Math.hypot(X-x,Z-z)<.05)continue;
  for(let j=0;j<n;j++){const u=mix(x,X,(j+.5)/n),v=mix(z,Z,(j+.5)/n)+cz,p=at(u+nx*.006,d-.036,v),q=at(u+nx*.0135,d-.036,v+nz*.006);m.rod('cast',p,q,.0052,6)}
 }
 if(!m.mid)return;
 if(lugs)for(const a of both){
  // Upright eyes that hang the frame from hooks on the body.
  const c=a*(o.lugAt||.232),zz=[t-.012,t+.050,t+.083,t+.100,t+.106],hw=[.046,.046,.036,.020,.002];
  bits(()=>{m.surface('white',(q,k)=>at(c+q*hw[k],d+.001,zz[k]),[-1,0,1],[0,1,2,3,4],false,true);
   m.surface('white',(q,k)=>at(c+q*hw[k],d-.009,zz[k]),[-1,0,1],[0,1,2,3,4],true,true);
   for(const e of both)m.surface('white',(q,k)=>at(c+e*hw[k],d-.009+.010*q,zz[k]),[0,1],[0,1,2,3,4],e>0,true)});
  m.rod('cast',at(c,d-.030,t+.052),at(c,d+.010,t+.052),.017,m.L(10,6,4));
 }
 if(clamps){
  const C=[];for(const a of both)for(const z of [t-.215,b+1.02,b+.245])C.push([a,z]);
  for(const [a,z] of C){
   // Bracket on the inner flange with a pivoted lever lying against the cloth.
   const u=a*(w-.083);
   bits(()=>{m.box('white',at(u,d-.010,z)[0],u-a*.012,z,.022,.028,.050);
    m.rod('white',at(u-a*.010,d+.004,z-.012),at(u-a*.052,d+.006,z-.018),.0085,6);
    m.rod('white',at(u-a*.004,d+.002,z-.020),at(u+a*.002,d-.006,z-.135),.0065,6)});
  }
  bits(()=>{m.box('white',at(0,d-.010,t-.082)[0],0,t-.092,.022,.045,.026);m.rod('white',at(.010,d+.002,t-.100),at(.125,d-.006,t-.112),.0075,6)});
  for(const a of both){m.rod('rust',at(a*(w+.004),d-.030,1.86),at(a*(w+.030),d-.045,1.86),.008,6);m.rod('cast',at(a*(w-.002),d-.004,1.875),at(a*(w+.018),d-.010,1.875),.006,5)}
 }
}
function jnr115Wipers(m,F){
 m.part='wipers';
 // Both arms lean the same way; the blades stand upright.
 wiper(m,F,[-.875,2.365],[-1.045,2.690],[-1.085,2.900],.052,true,m.near);
 wiper(m,F,[.985,2.365],[.790,2.690],[.750,2.900],.052,true,m.near);
 for(const f of m.faces)if(f[4]==='wipers'&&['gunmetal','rubber','seam'].includes(f[0]))f[0]='polish';
}
// Door frames, rails and gutters are painted over with the body on these cars.
function paintTrim115(m,s){
 const tone=z=>{const c=(s.zones||[]).filter(c=>!c[3]).findLast(([lo,hi])=>z>=lo&&z<hi);return c?c[2]:s.tone};
 // Far away the trim keeps its plain tint; at middle distance thin stripes do not cut it.
 if(!m.mid)return;
 const out=[],limits=(s.zones||[]).filter(([lo,hi])=>m.near||hi-lo>.20).flatMap(([lo,hi])=>[lo,hi]).filter(z=>z>1.1&&z<3.4);
 for(const f of m.faces){
  const [mat,a,b,c,part]=f,low=Math.min(a[2],b[2],c[2]);
  const trim=abs(a[1])>1.30&&a[0]<9.29&&(part==='rain-rail'&&mat==='satin'||part==='livery'&&mat==='satin'||part==='cab-access'&&['polish','satin','steel'].includes(mat)||part==='entrance'&&low>1.085&&['satin','polish'].includes(mat));
  if(!trim){out.push(f);continue}
  for(const g of limits.reduce((l,z)=>l.flatMap(t=>cutAt(t,z)),[f])){
   const z=(g[1][2]+g[2][2]+g[3][2])/3,v=p=>[...p.slice(0,6),...tone(z).map(t=>t*(mat==='steel'?.8:1))];
   out.push(['white',v(g[1]),v(g[2]),v(g[3]),part]);
  }
 }
 m.faces=out;
}
// One flat sheet: a deep beam with two posts whose outer edges roll back to the
// body. They lean in towards the foot and have rounded lower corners. Everything
// behind stays open. The rail guard under it is set back in the shadow.
function jnr115Pilot(m,s){
 m.part='pilot';
 const B=.335,T=s.base+.004,cut=.628,X=9.640,R=.115,inner=1.012,steel=s.skirtTint||paintB3('696d74');
 const W=z=>1.262-.034*(1-map(z,B,T)),foot=z=>z<B+.075?.075-sqrt(Math.max(0,.075**2-(B+.075-z)**2)):0;
 const bow=u=>.030*(u/1.26)**2;
 const shade=([,,z])=>steel.map(v=>v*(.86+.14*map(z,B,B+.12)));
 // v: 0 to 1 flat sheet, 1 to 2 the rolled edge, 2 to 3 the short return.
 const P=(a,from,v,z,d=0)=>{
  const w=W(z)-foot(z),flat=w-R;
  if(v<=1){const u=mix(from,flat,v);return [X-bow(u)+d,a*u,z]}
  if(v<=2){const q=(v-1)*pi/2;return [X-bow(flat)-R+(R+d)*cos(q),a*(flat+(R+d)*sin(q)),z]}
  return [X-bow(flat)-R-.055*(v-2),a*(w+d),z];
 };
 const Z=m.mid?[B,B+.010,B+.028,B+.050,B+.075,.50,cut-.03,cut]:[B,B+.05,cut],V=[0,.5,1].concat(samples(1,2,m.L(8,4,2)).slice(1),[3]);
 m.box('well',9.02,0,.700,.28,2.10,.62);m.box('under',9.25,0,.968,.50,2.30,.074);
 for(const a of both){
  m.surface('white',(v,z)=>P(a,0,v,z),V,Z,a<0,true,shade);
  m.surface('white',(v,z)=>P(a,inner+.045*(1-Math.min(1,(z-cut)/.045))**2,v,z),V,[cut,cut+.015,cut+.045,.82,T],a<0,true,shade);
  // Edges of the sheet, 9 mm thick, and its dark back.
  const edge=steel.map(v=>v*.62),t=.009;
  m.surface('white',(v,d)=>P(a,0,v,B,-d),V,[0,t],a>0,false,edge);
  m.surface('white',(u,d)=>[X-bow(u)-d,a*u,cut],[0,.5,inner],[0,t],a<0,false,steel);
  m.surface('white',(d,z)=>[X-bow(inner)-d,a*inner,z],[0,t],[cut+.045,.82,T],a>0,false,edge);
  m.surface('under',(v,z)=>P(a,0,v,z,-t),V,[B+.005,cut],a>0);
  m.surface('under',(v,z)=>P(a,inner,v,z,-t),V,[cut,T],a>0);
  if(!m.mid)continue;
  for(const z of [.44,.90])m.box('gunmetal',9.43,a*1.10,z,.26,.030,.045);
  if(m.near)for(const z of [.40,.56])for(const u of [.30,.72])washer(m,(p,q,d)=>[X-bow(p)+d,p,q],a*u,z,.000,.007,'cast');
  // Hose cocks on plates beside the coupler.
  m.part='hoses';
  const c=a*.505;
  m.panel('gunmetal',0,9.560,c,.865,.135,.215,.010,.050);
  for(let i=0;i<4;i++)m.rod('cast',[9.593,c-.030,.815+.028*i],[9.593,c+.030,.815+.028*i],.010,6);
  m.part='pilot';
 }
 if(m.near)m.surface('well',(u,z)=>[X+.0015,u,z],[-.0035,.0035],[B+.004,cut-.004]);
 if(m.mid){
  m.box('gunmetal',9.54,0,.692,.04,1.16,.075);
  m.part='jumper-bay';
  for(const u of [-.935,-.705]){
   m.box('gunmetal',9.52,u,.90,.06,.20,.16);
   m.rod('cast',[9.50,u,.800],[9.650,u,.800],.092,m.L(14,10,6));m.rod('steel',[9.650,u,.800],[9.664,u,.800],.070,m.L(14,8,6));
   m.rod('gunmetal',[9.60,u,.70],[9.60,u,.60],.022,6);
  }
 }
 m.part='pilot';
 m.surface('tar',(u,z)=>[9.400-.04*(u/.93)**2-.05*(1-map(z,.130,.245)),u,z],samples(-.93,.93,m.L(10,5,2)),[.130,.160,.245],false);
 if(m.mid)for(const a of both)m.box('gunmetal',9.34,a*.62,.30,.10,.07,.22);
 if(m.mid&&!s.back){
  // Jumper cables hang from three heads under the driver's side.
  m.part='jumper-hoses';
  const N=faceMap(s),tone=faceTone(s,1.1);
  for(const y of [.727,.942,1.157]){
   const p=N(y,1.115,.055),x=p[0],k=m.faces.length;
   m.rod('white',[x-.06,y,1.185],[x-.06+.02,y,1.045],.058,m.L(12,8,6));
   m.rod('white',[x-.052,y,1.185],[x-.052,y,1.215],.030,8);
   tintFaces(m,k,tone,'white');
   m.rod('steel',[x-.040,y,1.045],[x-.036,y,1.022],.060,10);
   m.rod('cast',[x-.036,y,1.022],[x-.022,y,.925],.036,10);
   const hang=p=>{const out=[];for(let i=0;i<p.length-1;i++){const [a,b,c,d]=[p[Math.max(0,i-1)],p[i],p[i+1],p[Math.min(p.length-1,i+2)]];for(let k=0;k<(m.near?4:1);k++){const t=k/4;out.push(b.map((v,j)=>.5*(2*v+(c[j]-a[j])*t+(2*a[j]-5*v+4*c[j]-d[j])*t*t+(3*v-a[j]-3*c[j]+d[j])*t**3)))}}out.push(p[p.length-1]);return out};
   m.path('tar',hang([[x-.022,y,.94],[x-.004,y+.005,.78],[x+.008,y+.018,.60],[x+.008,y+.032,.45],[x-.020,y+.030,.365],[x-.070,y+.010,.385],[x-.115,y-.008,.52],[x-.150,y-.015,.72]]),.0235,m.near?9:6);
   m.rod('tin',[x+.0075,y+.019,.585],[x+.0085,y+.022,.560],.0255,9);
  }
 }
 coupling(m,9.964,.843,false,s.back);
}
