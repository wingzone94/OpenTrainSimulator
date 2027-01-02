// Trains met on the way: Tozai Line, Keikyu, Boso and Narita expresses.
// Read from front photographs scaled to the body width. No drawing was used.
Object.assign(trunkFronts,{
 // Shared by the metro fronts: three panes behind one dark sheet.
 metroSheet(m,F,b,t,W,[l,r],o={}){
  const {sill=b+.09,head=t-.27,foot=[.10,.16]}=o;
  m.part='upper-mask';
  m.patch('edge',F,-W-.022,W+.022,b-.022,t+.022,.010,[foot[0]+.02,foot[1]+.02],30,11);
  m.patch('obsidian',F,-W,W,b,t,.020,foot,30,11);
  m.part='screen-frame';
  for(const [u0,u1] of [[-W+.05,l-.035],[r+.035,W-.05]]){
   m.patch('seal',F,u0-.012,u1+.012,sill-.012,head+.012,.026,[.05,.05],12,8);
   m.patch('windscreen',F,u0,u1,sill,head,.032,[.04,.04],12,8);
  }
  m.part='gangway-surround';
  m.patch('seal',F,l+.045,r-.045,sill+.02,head+.10,.030,.045,7,8);
  m.patch('windscreen',F,l+.062,r-.062,sill+.04,head+.08,.036,.035,7,8);
  if(m.mid)for(const u of [l,r])noseSeam(m,F,u,b+.02,t-.02,.026,'gunmetal',.007);
 },
 metroSigns(m,s,F,z,run,ja,en,o={}){
  if(s.signs)return; // drivable trains carry changeable blinds
  const {u0=-.83,u1=.68,w0=.40,w1=.86,h=.165,ink='snow'}=o;
  m.part='destination';
  display(m,F,u0,z,w0,h,run,'','',.040,ink);
  display(m,F,u1,z,w1,h,ja,en,'',.040,ink);
 },
 // 15000: a black face let into a sky-blue arch that runs on into the edge of
 // the roof. The two screens are cut away at their lower outer corners.
 m15(m,s,F){
  const sky='3fa3dc',navy='22306f',W=s.half;
  m.part='upper-mask';
  const w=z=>1.318-.10*map(z,3.28,3.64)**1.6;
  m.patch('obsidian',F,z=>-w(z),w,1.525,3.646,.014,[.02,.02],m.near?36:30,m.near?18:16);
  // The black runs on into the roof; finer rows keep it clear of the rolled edge.
  m.surface('obsidian',(q,z)=>F(q*Math.min(w(z),1.290-.120*map(z,3.50,3.64)),z,.032),samples(-1,1,m.L(28,14,8)),samples(3.42,3.649,m.L(14,5,2)),false);
  m.part='front-livery';
  beltAll(m,s,F,.985,1.345,'c3c6c8',.010,1.24);
  for(const a of both)m.surface('white',(v,z)=>{const p=F(a*1.21,z,.012);return [mix(p[0],s.join,v),a*mix(abs(p[1]),radiusAt(s,z)+.010,Math.min(1,v*3.2)**.5),z]},samples(0,1,m.L(12,7,4)),[.985,1.10,1.22,1.345],a<0,true,paintB3('c3c6c8'));
  frontStripe(m,F,-1.318,1.318,1.345,1.425,inkB3(sky),.018);
  frontStripe(m,F,-1.318,1.318,1.425,1.488,inkB3(navy),.018);
  frontStripe(m,F,-1.318,1.318,1.488,1.526,inkB3('f3f5f6'),.018);
  m.part='screen-frame';
  const top=z=>.17*map(z,3.22,3.50)**1.5;
  const panes=[
   [z=>-1.228+top(z)+.43*(1-map(z,1.925,2.19)),()=>-.752,1.925,3.500],
   [()=>-.688,()=>-.034,1.925,3.520],
   [()=>.030,z=>1.228-top(z)-.52*(1-map(z,1.925,2.19)),1.925,3.500]];
  for(const [l,r,b,t] of panes){
   m.patch('gunmetal',F,z=>l(z)-.024,z=>r(z)+.024,b-.024,t+.024,.022,[.035,.05],14,14);
   m.patch('seal',F,l,r,b,t,.027,[.03,.045],14,14);
   m.patch('windscreen',F,z=>l(z)+.016,z=>r(z)-.016,b+.016,Math.min(t-.016,3.045),.033,[.022,.01],14,12);
  }
  if(m.mid)for(const u of [-.720,-.002])noseSeam(m,F,u,1.03,3.60,.024,'gunmetal',.006);
  // Bumper: two bright bars that leave the coupler free.
  m.part='bumper';
  m.patch('seal',F,-.44,.44,.985,1.185,.024,[.05,.01],8,2);
  for(const a of both){
   m.surface('tin',(q,z)=>F(a*mix(.400+.03*map(z,1.18,.99),1.335,q),z,.046),samples(0,1,m.L(18,10,6)),[.990,1.085,1.180],a<0);
   m.surface('polish',(q,d)=>F(a*mix(.400,1.335,q),1.180,d),samples(0,1,m.L(18,10,6)),[.012,.046],a>0);
  }
  m.part='lamps';
  for(const a of both){
   const c=a*1.035;
   // White keyhole rim: a round head lamp with a lower tube out to the tail lamp.
   for(const [mat,g,d] of [['porcelain',0,.024],['obsidian',.022,.030]]){
    m.patch(mat,F,a*.958-.124+g,a*.958+.124-g,1.737-.124+g,1.737+.124-g,d,.122-g,m.L(10,5,3),m.L(8,4,3));
    m.patch(mat,F,c-.192+g,c+.192-g,1.737-.088+g,1.737+.088-g,d+.001,.086-g,m.L(10,5,3),m.L(6,4,2));
   }
   lens(m,F,a*.958,1.737,.062,.036,s.back?'marker':'beam');
   lens(m,F,a*1.112,1.737,.050,.036,s.back?'tail':'unlit');
  }
  if(m.mid){
   m.part='front-lettering';
   lettering(m,F,'15101',-.325,1.690,.42,.125,.028,'tin');
   m.patch('porcelain',F,-.545,-.395,1.985,2.085,.038,.01,2,2);lettering(m,F,'51',-.470,2.035,.105,.066,.042,'rubber');
   m.rod('gunmetal',F(.10,1.880,.03),F(.52,1.880,.03),.009,6);
  }
  trunkFronts.metroSigns(m,s,F,3.205,'57S','三鷹','MITAKA',{u0:-.965,u1:.605,w0:.335,w1:.92,h:.175});
 },
 // 5000: flat stainless end, folding door and four round lamps on a blue field,
 // read from Model_5000-Stainless_Steel_of_Teito_Rapid_Transit_Authority.JPG (Commons).
 m50(m,s,F){
  const blue=paintB3('4a9fd4');
  m.part='front-livery';
  beltAll(m,s,F,1.445,1.978,'4a9fd4',.012);
  m.part='screen-frame';
  for(const [l,r,b,t] of [s.frontWindows[0],s.frontWindows[2]]){
   m.patch('gunmetal',F,l-.040,r+.040,b-.040,t+.040,.018,.10,10,8);
   m.patch('seal',F,l-.022,r+.022,b-.022,t+.022,.028,.085,10,8);
   m.patch('windscreen',F,l,r,b,t,.034,.075,10,8);
  }
  trunkDoor(m,F,{w:.345,b:1.225,t:3.015,d:.016,mat:'inox',rim:'gunmetal',win:[.205,2.165,2.805],trim:'cast',handle:0});
  m.part='front-livery';
  m.patch('white',F,-.340,.340,1.445,1.978,.030,0,8,2,false,blue);
  if(m.near){
   // Corrugated sheets under the blue field.
   m.part='front-ribs';
   for(let k=0;k<6;k++){const z=1.060+k*.066;
    for(const a of both)m.patch('gunmetal',F,a*.845-.415,a*.845+.415,z,z+.010,.010,0,8,1);
    if(z>1.25)m.patch('gunmetal',F,-.325,.325,z,z+.010,.032,0,4,1);
   }
  }
  m.part='chin';
  m.patch('well',F,-.385,.385,1.002,1.105,.012,[.004,.05],8,2);
  m.patch('gunmetal',F,-.360,.360,1.190,1.218,.040,.004,6,1);
  if(m.mid){m.part='front-lettering';m.patch('panel',F,-.24,.24,1.755,1.910,.036,.02,4,1);lettering(m,F,'5817',0,1.832,.40,.105,.042,'snow')}
  m.part='lamps';
  for(const a of both){
   for(const [u,r,lit] of [[1.110,.092,s.back?'tail':'redglass'],[.830,.125,s.back?'marker':'warm']]){
    m.rod('polish',F(a*u,1.600,.0),F(a*u,1.600,.040),r,m.L(20,12,7),r-.010);
    lens(m,F,a*u,1.600,r-.032,.040,lit);
   }
  }
  m.part='destination';
  m.patch('gunmetal',F,-.368,.368,3.258,3.492,.014,.05,8,3);
  m.patch('seal',F,-.345,.345,3.280,3.470,.022,.04,8,3);
  m.patch('ivory',F,-.320,.320,3.298,3.452,.028,.03,8,3);
  if(m.mid)lettering(m,F,'三鷹',0,3.375,.36,.105,.034,'panel',false,m.near);
  m.patch('gunmetal',F,-1.045,-.640,2.915,3.130,.012,.05,5,2);
  m.patch('seal',F,-1.025,-.660,2.935,3.110,.018,.04,5,2);
  if(m.mid)lettering(m,F,'97S',-.842,3.022,.29,.120,.026,'snow');
  if(m.mid){
   m.part='step-ledges';
   for(const a of both)m.rod('polish',F(a*.405,1.985,.040),F(a*.405,2.310,.040),.012,6);
   m.rod('brass',F(.17,2.075,.050),F(.27,2.075,.050),.011,6);
   // One rain pipe comes down the corner post on the driver's side.
   m.rod('satin',F(1.335,1.890,.030),F(1.335,3.280,.030),.024,8);
   // Without a skirt the cross beam and the boxes behind it lie open.
   m.part='pilot';
   m.box('gunmetal',9.48,0,.625,.08,1.20,.075);
   for(const a of both)m.box('gunmetal',9.44,a*.50,.80,.08,.11,.34);
   m.box('cast',9.44,-1.04,.790,.16,.17,.28);m.box('cast',9.44,1.03,.750,.16,.23,.26);
  }
 },
 // Keikyu 1000: scarlet shell, cream panel and the slanted class number. The
 // left third is one plug door, so the screen has two panes and no centre door.
 // Read from Keikyu-railway-1065F-20200101-122012.jpg (Commons).
 kq(m,s,F){
  const cream='f0ead6',slant=z0=>(u,z,d)=>F(u+(z-z0)*.24,z,d);
  m.part='front-livery';
  m.patch('white',F,-1.345,1.345,1.685,2.033,.013,[.05,.01],30,3,false,paintB3(cream));
  m.part='upper-mask';
  m.patch('edge',F,-1.345,1.345,2.090,3.512,.014,[.02,.30],32,8);
  m.surface('obsidian',(u,z)=>F(u,z,.0145),samples(-1.345,1.345,m.L(32,16,8)),[2.031,2.094]);
  m.patch('obsidian',F,-1.325,1.325,2.100,3.490,.022,[.02,.28],32,9);
  m.part='screen-frame';
  for(const [u0,u1,c] of [[-1.250,-.560,.12],[-.425,1.270,.20]]){
   m.patch('seal',F,u0-.012,u1+.012,2.103,3.452,.028,[.03,c],12,8);
   m.patch('windscreen',F,u0,u1,2.113,3.440,.034,[.02,c],12,8);
  }
  if(m.mid){
   m.part='gangway-surround';
   noseSeam(m,F,-.485,1.190,2.050,.018,'seam',.006);noseSeam(m,F,-1.300,1.190,2.050,.018,'seam',.006);
   m.path('seam',samples(-1.300,-.485,6).map(u=>F(u,1.190,.008)),.006,6);
   m.part='front-lettering';
   lettering(m,slant(1.895),'1000',.655,1.895,.90,.265,.020,'panel');
   lettering(m,slant(1.790),'469',-.745,1.790,.36,.125,.020,'panel');
  }
  m.part='chin';
  m.patch('well',F,-.335,.335,1.002,1.095,.012,[.004,.04],8,2);
  // Oval pockets: the red lamp inside, the white marker outside.
  m.part='lamps';
  for(const a of both){
   m.patch('seal',F,a*.912-.222,a*.912+.222,1.290,1.470,.018,.085,9,3);
   rectangularLight(m,F,a*.825,1.380,.170,.105,.026,s.back?'tail':'redglass');
   rectangularLight(m,F,a*1.025,1.380,.085,.110,.026,s.back?'marker':'warm');
   rectangularLight(m,F,a*1.090,3.195,.165,.115,.040,s.back?'marker':'beam');
  }
  m.part='destination';
  display(m,F,-.205,3.225,.33,.185,'普通','LOCAL','',.040,'snow');
  display(m,F,.490,3.225,.70,.185,'横浜','YOKOHAMA','',.040,'snow');
  if(m.mid){
   // Damper drum and jumper sockets in the coupler pocket.
   m.part='pilot';
   m.rod('porcelain',[9.60,-.22,.545],[9.60,.22,.545],.088,m.L(16,10,6));
   for(const a of both)m.box('cast',9.60,a*.53,.840,.10,.12,.21);
  }
 },
});
Object.assign(trunkFronts,{
 // E257-500: yellow hood, grey gangway frame, black cheeks with the lamps.
 e2575(m,s,F){
  // One dark screen under a yellow hood, light grey aprons, lamps in black
  // wedges at the outer corners and a yellow lip that rolls under the face.
  const izu=s.izu,grey=paintB3(izu?'1b2027':'c4c7c9');
  m.part='upper-mask';
  m.patch('obsidian',F,-1.372,1.372,2.330,3.372,.014,[.14,.17],m.L(34,24,14),m.L(14,10,7));
  for(const a of both){
   const l=a>0?.47:-1.325,r=a>0?1.325:-.47;
   m.patch('windscreen',F,l,r,2.372,3.262,.034,[.10,.13],14,10);
  }
  m.part='front-livery';
  for(const a of both){
   const l=a>0?.43:-1.300,r=a>0?1.300:-.43;
   m.patch('seal',F,l-.006,r+.006,1.352,2.332,.009,.015,14,8);
   m.patch('white',F,l,r,1.360,2.324,.013,.012,14,8,false,grey);
   if(m.mid){m.rod('satin',F(a*.58,2.165,.045),F(a*1.02,2.165,.045),.013,6);
    for(const [u,z] of [[1.25,2.27],[1.25,1.98],[.50,2.27]])washer(m,F,a*u,z,.018,.016,'steel')}
   // Wedge: upright outside, long slope down to the coupler.
   m.part='lamps';
   const hi=v=>v<.20?mix(1.470,1.505,v/.20):mix(1.505,1.930,(v-.20)/.80);
   const at=v=>a*mix(.745,1.300,v);
   for(const [mat,g,d] of [['gunmetal',.018,.018],['obsidian',0,.024]])
    m.surface(mat,(v,k)=>F(at(v),mix(1.385-g,hi(v)+g,k),d),samples(0,1,m.L(14,8,5)),[0,.5,1],a<0);
   lens(m,F,a*1.150,1.600,.088,.036,s.back?'marker':'beam');
   lens(m,F,a*.960,1.475,.062,.036,s.back?'marker':'beam');
   lens(m,F,a*.625,1.480,.058,.022,s.back?'tail':'redglass');
   m.part='front-livery';
   m.surface('white',(q,z)=>{const k=map(z,1.02,1.10)*(1-map(z,1.16,1.33));return F(a*mix(.430,1.462,q),z,.004+.050*smooth(k)*map(q,0,.10))},
    samples(0,1,m.L(20,9,4)),samples(1.0,1.34,m.L(10,7,4)),a<0,true,paintB3(izu?'0b5c8a':'f1b51f'));
   if(izu)m.surface('white',(q,z)=>F(a*mix(.440,1.340,q),z,.040),samples(0,1,m.L(12,7,4)),[2.215,2.330],a<0,true,paintB3('0e76a8'));
  }
  // Boso cab side glass, sloping sill ahead of the white crew door.
  m.part='quarter-light';
  for(const a of both)for(const [mat,g,d] of [['seal',0,.009],['windscreen',.024,.013]])
   m.surface(mat,(k,v)=>{
    const x=mix(8.24+g,8.87-g,k),z=mix(mix(2.53,2.24,k)+g,2.93-g,v);
    return [x,a*(radiusAt(s,z)+d),z];
   },[0,.5,1],samples(0,1,m.L(6,4,2)),a>0);
  m.part='gangway-surround';
  m.patch('rubber',F,-.470,.470,1.060,3.330,.030,.07,10,12);
  m.patch('gunmetal',F,-.425,.425,1.070,3.300,.062,.05,10,12);
  m.patch('satin',F,-.410,.410,1.085,3.285,.070,.045,10,12);
  m.patch('rubber',F,-.295,.295,1.150,3.215,.078,.03,8,10);
  m.patch('satin',F,-.275,.275,1.165,3.200,.084,.025,8,10);
  m.patch('seal',F,-.200,.200,2.165,3.110,.090,.03,5,7);
  m.patch('windscreen',F,-.182,.182,2.183,3.092,.095,.02,5,7);
  if(m.mid)for(const a of both){m.rod('polish',F(a*.350,1.35,.090),F(a*.350,3.05,.090),.012,6);
   for(const z of [1.32,2.16,3.10])washer(m,F,a*.350,z,.080,.013,'steel')}
  m.part='destination';
  m.patch('gunmetal',F,-.205,.205,1.480,2.060,.090,.012,4,4);m.patch('screen',F,-.190,.190,1.495,2.045,.096,.010,4,4);
  if(izu){if(m.mid&&!s.back){lettering(m,F,'湘',0,1.915,.20,.20,.104,'tail',false,m.near);lettering(m,F,'南',0,1.645,.20,.20,.104,'tail',false,m.near)}}
  else if(m.mid&&!s.back){lettering(m,F,'BOSO',0,1.975,.16,.052,.104,'tail',false,m.near);lettering(m,F,'EXPRESS',0,1.910,.26,.052,.104,'tail',false,m.near);
   lettering(m,F,'わかしお',0,1.785,.33,.092,.104,'sorange',false,m.near);
   m.surface('jade',(u,k)=>F(u,1.62+.075*sin(u*13)+k*.030,.104),samples(-.15,.16,m.L(12,7,4)),[0,1])}
  m.part='lamps';
  m.patch('gunmetal',F,-.190,.190,3.425,3.545,.012,.055,8,4);
  m.patch('obsidian',F,-.172,.172,3.438,3.532,.017,.045,8,4);
  for(const a of both)rectangularLight(m,F,a*.072,3.485,.105,.066,.024,s.back?'marker':'led');
  if(izu){if(m.mid){m.part='front-mark';lettering(m,F,'SERIES E257',.90,2.120,.46,.050,.024,'snow');lettering(m,F,'NC-31',-1.08,3.170,.26,.066,.044,'frost')}}
  else if(m.mid){m.part='front-mark';railMark(m,F,.86,2.075,.38,.024,.0115,'panel');lettering(m,F,'BOSO EXPRESS',1.02,2.015,.34,.042,.024,'panel');
   lettering(m,F,'NB-10',-1.08,3.170,.26,.066,.044,'frost')}
 },
 // E259: silver centre panel under a high windscreen, tall lamps at the edges.
// The cab stands in a dome above the body; a silver sheet falls from its
 // windscreen to the coupler between white arches. Livery of 2023.
 e259(m,s,F){
  const line=(rows,x)=>{for(let i=1;i<rows.length;i++)if(x<=rows[i][0])return mix(rows[i-1][1],rows[i][1],smooth(map(x,rows[i-1][0],rows[i][0])));return rows[rows.length-1][1]};
  const top=[[6.05,3.655],[6.7,3.79],[7.3,3.96],[7.9,4.03],[8.35,3.99],[8.75,3.84],[9.10,3.62],[9.30,3.46],[9.44,3.33]];
  const wide=[[6.05,.80],[7.0,.95],[8.0,.99],[8.7,.93],[9.15,.82],[9.44,.735]];
  const D=(x,f,d=0)=>{
   const h=line(top,x),w=line(wide,x),z=3.20,c=Math.max(0,cos(f)),q=sin(f);
   return [x+d*.5-.30*Math.pow(abs(q),3)*map(x,8.6,9.44),q*(w+d),z+(h+d*.8-z)*Math.pow(c,.62)];
  };
  const X=(a,b,n)=>samples(a,b,m.L(n,Math.ceil(n*.48),Math.ceil(n*.28)));
  const dome=(mat,x0,x1,f0,f1,d,nx,nf,tint=null)=>{for(const a of both)m.surface(mat,(k,x)=>D(x,a*mix(f0(x),f1(x),k),d),X(0,1,nf),X(x0,x1,nx),a>0,!!tint,tint)};
  m.part='cab-dome';
  const foot=[[6.05,.52],[8.2,.60],[8.8,.645],[9.44,.705]],arch=x=>Math.asin(Math.min(.97,line(foot,x)/line(wide,x))),zero=()=>0;
  // One lattice for every pane, so that no layer cuts through another.
  dome('obsidian',6.05,8.42,zero,x=>arch(x)+.02,0,30,12);
  m.part='cab-lining';
  dome('obsidian',8.38,9.44,zero,x=>arch(x)+.02,-.045,12,10);
  dome('obsidian',7.70,9.10,x=>arch(x)+.08,()=>pi/2,-.045,10,6);
  m.part='windscreen';
  dome('windscreen',8.42,9.45,zero,x=>arch(x)+.02,0,20,12);
  m.part='cab-dome';
  dome('obsidian',6.05,7.75,arch,()=>pi/2,0,20,8);
  dome('windscreen',7.75,9.05,x=>arch(x)+.10,()=>pi/2,0,18,8);
  dome('obsidian',9.05,9.45,x=>arch(x)+.10,()=>pi/2,0,6,5);
  dome('obsidian',7.70,7.79,arch,()=>pi/2,.012,2,8);
  // White shoulders rest on the shell itself and climb to the dome.
  const shell=m.faces.filter(f=>f[1][1]>.3&&f[1][2]>2.9).map(f=>f.slice(1,4));
  const crest=(x,y)=>{
   let top=0;
   for(const [a,b,c] of shell){
    const d=(b[0]-a[0])*(c[1]-a[1])-(c[0]-a[0])*(b[1]-a[1]);if(abs(d)<1e-9)continue;
    const u=((x-a[0])*(c[1]-a[1])-(c[0]-a[0])*(y-a[1]))/d,v=((b[0]-a[0])*(y-a[1])-(x-a[0])*(b[1]-a[1]))/d;
    if(u>-.01&&v>-.01&&u+v<1.01)top=Math.max(top,a[2]+u*(b[2]-a[2])+v*(c[2]-a[2]));
   }
   return top;
  };
  const xs=X(s.join+.02,9.36,20),ks=X(0,1,14);
  const fair=xs.map(x=>{
   const p=D(x,1.30,.030);let out=1.36;while(out>p[1]+.08&&crest(x,out)<3.10)out-=.02;
   const foot=crest(x,p[1])||p[2],lift=Math.max(0,p[2]-foot);
   return ks.map(k=>{const y=mix(out,p[1],k);return [x,y,(crest(x,y)||foot)-.012+(lift+.022)*smooth(k)]});
  });
  for(const a of both)m.grid('white',fair.map(r=>r.map(p=>[p[0],a*p[1],p[2]])),a>0,true,paintB3('737c86'));
  // Behind the joint the fairing follows the car roof.
  for(const a of both)m.surface('white',(k,x)=>{
   const r=fair[0][Math.round(k*(ks.length-1))],p=D(x,1.30,.030),e=fair[0][fair[0].length-1],q=map(x,6.55,s.join);
   return [x,a*mix(r[1],p[1],k*k),mix(3.40,r[2]+(p[2]-e[2])*k*k,smooth(q))];
  },ks,X(6.55,s.join+.02,14),a<0,true,paintB3('737c86'));
  // Steel grey from the eaves up, as on the car roof, Commons JRE_Series-E259R-Ne003.jpg.
  const slate=paintB3('737c86');
  const cut=(list,g)=>{
   const yes=[],no=[];
   for(const f of list){
    const P=f.slice(1,4),G=P.map(g),n=G.filter(v=>v>0).length;
    if(n===3||!n){(n?yes:no).push(f);continue}
    const k=G.findIndex(v=>(v>0)===(n===1)),[a,b,c]=[P[k],P[(k+1)%3],P[(k+2)%3]],at=(q,h)=>a.map((v,i)=>mix(v,q[i],G[k]/(G[k]-h)));
    const p=at(b,G[(k+1)%3]),q=at(c,G[(k+2)%3]),tri=(...v)=>[f[0],...v,f[4]];
    (n===1?yes:no).push(tri(a,p,q));(n===1?no:yes).push(tri(p,b,c),tri(p,c,q));
   }
   return [yes,no];
  };
  const own=m.faces.filter(f=>f[4]==='moulding'&&f[0]==='white'),[high,below]=cut(own,p=>p[2]-3.13),[out,inside]=cut(high,p=>abs(p[1])-.835);
  m.faces=[...m.faces.filter(f=>!own.includes(f)),...below,...inside,...out.map(f=>[f[0],...f.slice(1,4).map(p=>[...p.slice(0,6),...slate]),f[4]])];
  // The white arches run up beside the glass and back over the side lights.
  dome('white',7.35,9.46,arch,x=>arch(x)+.135,.026,32,3,paintB3('eef0f1'));
  if(m.mid)for(const f of [.30,-.34])m.path('gunmetal',[D(9.36,f+.26,.030),D(9.30,f,.040),D(9.24,f-.40,.034)],.012,5);
  m.part='front-livery';
  const g=z=>.655+.070*smooth(map(z,1.55,3.30)),Z=m.near?[1.042,1.09,1.14,1.20,1.30,1.60,1.8849,2.2,2.5,2.8,3.05,3.20,3.30,3.335]:m.mid?[1.042,1.15,1.30,1.60,1.8849,2.5,3.05,3.25,3.335]:[1.042,1.30,1.8849,2.5,3.05,3.335];
  m.surface('seam',(q,z)=>F(q*(g(z)+.012),z,.006),samples(-1,1,m.L(18,10,6)),Z);
  m.surface('white',(q,z)=>F(q*g(z),z,.014),samples(-1,1,m.L(18,10,6)),Z,false,true,([,,z])=>mix3(paintB3('666b70'),paintB3('a3abb2'),map(z,1.1,3.2)));
  if(m.mid)noseSeam(m,F,0,1.13,3.31,.018,'seam',.004);
  m.part='front-lettering';
  if(m.mid){
   // Square numerals: [left,right,bottom,top] on a unit cell, one heavy stroke.
   const t=.235,l=.27,r=.73,mid=[0,1,.3825,.6175],top=[0,1,1-t,1],low=[0,1,0,t];
   const cell={E:[top,mid,low,[0,l,t,.3825],[0,l,.6175,1-t]],2:[top,mid,low,[0,l,t,.3825],[r,1,.6175,1-t]],S:[top,mid,low,[r,1,t,.3825],[0,l,.6175,1-t]],
    9:[top,mid,low,[r,1,t,.3825],[0,l,.6175,1-t],[r,1,.6175,1-t]],R:[top,mid,[0,l,0,.3825],[r,1,0,.3825],[0,l,.6175,1-t],[r,1,.6175,1-t]],I:[[0,1,0,1]]};
   const ink=paintB3('27485a'),write=(str,u,b,w,h,gap)=>{for(const c of str){const k=c==='I'?w*.28:w;for(const [p,q,y,z] of cell[c==='5'?'S':c])m.patch('white',F,u+p*k,u+q*k,b+y*h,b+z*h,.022,0,1,1,false,ink);u+=k+gap}};
   write('SERIES',-.585,2.865,.085,.096,.015);write('E259',-.585,2.540,.250,.272,.0567);
   m.patch('well',F,-.40,.40,1.030,1.158,.020,[0,.035],6,3);
  }
  if(m.near){railMark(m,F,.36,1.52,.34,.022,.0085,'shade');lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.24,1.455,.60,.022,.022,'shade')}
  m.part='lamps';
  const rows=[[2.17,.835,.900],[2.20,.820,.925],[2.30,.815,.985],[2.39,.815,1.040],[2.58,.815,1.005],[2.76,.815,.962],[2.80,.830,.945]];
  const at=(z,k)=>{for(let i=1;i<rows.length;i++)if(z<=rows[i][0])return mix(rows[i-1][k],rows[i][k],map(z,rows[i-1][0],rows[i][0]));return rows[6][k]};
  for(const a of both){
   for(const [mat,n,d] of [['edge',.014,.010],['obsidian',0,.018]])
    m.surface(mat,(k,z)=>F(a*mix(at(z,1)-n,at(z,2)+n,k),z+(z>2.79?n:z<2.18?-n:0),d),[0,.5,1],rows.map(r=>r[0]),a<0);
   lens(m,F,a*.890,2.690,.055,.026,s.back?'marker':'beam');
   lens(m,F,a*.920,2.465,.076,.026,s.back?'marker':'beam');
   if(s.back)rectangularLight(m,F,a*.880,2.290,.085,.095,.024,'tail');
  }
  m.part='chin';
  m.patch('seam',F,-1.40,1.40,1.000,1.040,.010,.004,28,1);
 }
});
Object.assign(trunkFronts,{
 // 209: one dark sheet from the roof to the lamps, the band runs across it.
 k209(m,s,F){
  m.part='upper-mask';
  const W=1.235;
  m.patch('edge',F,-W-.022,W+.022,1.150,3.545,.010,[.11,.15],32,14);
  m.patch('obsidian',F,-W,W,1.172,3.523,.020,[.10,.14],32,14);
  m.patch('panel',F,-W+.04,W-.04,3.190,3.490,.026,[.02,.11],28,3);
  m.part='front-livery';
  for(const [b,t,c] of s.sash209)m.patch('white',F,-W+.012,W-.012,b,t,.030,.004,30,2,false,paintB3(c));
  if(m.mid){m.part='front-mark';railMark(m,F,.80,1.555,.52,.038,.0125)}
  m.part='lamps';
  for(const a of both){
   if(s.id==='P209'){
    m.patch('gunmetal',F,a*.865-.235,a*.865+.235,1.255,1.405,.026,.03,8,3);
    rectangularLight(m,F,a*.965,1.330,.150,.105,.032,s.back?'tail':'redglass');
    rectangularLight(m,F,a*.765,1.330,.170,.120,.032,s.back?'marker':'beam');
    continue;
   }
   lens(m,F,a*.985,1.330,.054,.030,s.back?'tail':'redglass');
   lens(m,F,a*.800,1.330,.062,.030,s.back?'marker':'beam');
  }
  if(s.id==='P209'&&m.mid){
   // The class number in its white slanted plate at the left of the band.
   m.part='front-mark';
   m.surface('white',(q,z)=>F(-1.065+q*.40+.10*map(z,1.535,1.69),z,.036),[0,.5,1],[1.535,1.69],false,true,paintB3('f1f3f4'));
   lettering(m,(u,z,d=0)=>F(u+.55*(z-1.612),z,d),'209',-.815,1.612,.27,.092,.041,'gunmetal');
  }
  m.part='destination';
  if(s.unit209&&m.near){m.patch('sea',F,-1.09,-.92,2.985,3.065,.058,.008,4,2);lettering(m,F,s.unit209,-1.005,3.025,.10,.050,.064,'snow')}
 }
});
const mix3=(a,b,t)=>a.map((v,i)=>mix(v,b[i],t));
