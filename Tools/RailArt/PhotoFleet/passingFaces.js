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
 // 05: navy and sky bands under the sheet, square lamps in black cases.
 m05(m,s,F){
  trunkFronts.metroSheet(m,F,2.055,3.475,1.235,[-.47,.10]);
  m.part='front-livery';
  beltAll(m,s,F,1.985,2.018,'f2f4f4',.012);
  beltAll(m,s,F,1.795,1.955,'27429c',.012);
  beltAll(m,s,F,1.600,1.790,'6fc0df',.012);
  for(const a of both)trunkLamps(m,s,F,a,{u:1.045,z:1.735,w:.43,h:.175,out:!!s.passing});
  if(m.mid){
   m.part='front-lettering';lettering(m,F,'05 120',-.185,1.695,.36,.074,.026,'frost');
   m.part='gangway-surround';for(const u of [-.47,.10])noseSeam(m,F,u,1.16,2.05,.014,'seam',.006);
   m.patch('seam',F,-.47,.10,1.155,1.163,.014,.001,6,1);
  }
  trunkFronts.metroSigns(m,s,F,3.335,'55S','三鷹','MITAKA');
 },
 // 07: a lower waist and two round lamps on each side of the band.
 m07(m,s,F){
  trunkFronts.metroSheet(m,F,1.945,3.485,1.275,[-.50,.13],{foot:[.07,.17]});
  m.part='front-livery';
  beltAll(m,s,F,1.660,1.850,'58aee2',.012);
  beltAll(m,s,F,1.590,1.645,'2b3f8f',.012);
  m.part='lamps';
  for(const a of both){
   m.patch('edge',F,a*1.055-.245,a*1.055+.245,1.565,1.815,.020,.115,12,4);
   m.patch('obsidian',F,a*1.055-.228,a*1.055+.228,1.582,1.798,.030,.105,12,4);
   lens(m,F,a*(s.passing?1.165:.955),1.690,.077,.036,s.back?'marker':'warm');
   lens(m,F,a*(s.passing?.955:1.165),1.690,.077,.036,s.back?'tail':'redglass');
  }
  if(m.mid){
   m.part='gangway-surround';for(const u of [-.50,.13])noseSeam(m,F,u,1.14,1.94,.014,'seam',.006);
   m.patch('seam',F,-.50,.13,1.135,1.143,.014,.001,6,1);
   m.part='front-lettering';lettering(m,F,'07 103',-.185,3.335,.34,.055,.040,'frost');
  }
  trunkFronts.metroSigns(m,s,F,3.335,'97S','三鷹','MITAKA',{u0:-.89});
 },
 // 15000: a black face let into a sky-blue arch that runs on into the edge of
 // the roof. The two screens are cut away at their lower outer corners.
 m15(m,s,F){
  const sky='3fa3dc',navy='22306f',W=s.half;
  m.part='upper-mask';
  const w=z=>1.318-.10*map(z,3.28,3.64)**1.6;
  m.patch('obsidian',F,z=>-w(z),w,1.525,3.646,.014,[.02,.02],36,18);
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
   m.patch('gunmetal',F,z=>l(z)-.007,z=>r(z)+.007,b-.007,t+.007,.022,[.035,.05],14,14);
   m.patch('seal',F,l,r,b,t,.027,[.03,.045],14,14);
   m.patch('windscreen',F,z=>l(z)+.016,z=>r(z)-.016,b+.016,Math.min(t-.016,3.045),.033,[.022,.01],14,12);
  }
  if(m.mid)for(const u of [-.720,-.002])noseSeam(m,F,u,1.03,3.60,.024,'gunmetal',.006);
  // Bumper: two bright bars that leave the coupler free.
  m.part='bumper';
  m.patch('seal',F,-.52,.52,.985,1.185,.024,[.05,.01],8,2);
  for(const a of both){
   m.surface('satin',(q,z)=>F(a*mix(.50+.10*map(z,1.18,.99),1.335,q),z,.046),samples(0,1,m.L(18,10,6)),[.990,1.085,1.180],a<0);
   m.surface('polish',(q,d)=>F(a*mix(.50,1.335,q),1.180,d),samples(0,1,m.L(18,10,6)),[.012,.046],a>0);
  }
  m.part='lamps';
  for(const a of both){
   const c=a*1.035;
   m.patch('porcelain',F,c-.192,c+.192,1.632,1.842,.024,.100,10,6);
   m.patch('obsidian',F,c-.168,c+.168,1.656,1.818,.030,.078,10,6);
   lens(m,F,a*.958,1.737,.062,.036,s.back?'marker':'beam');
   lens(m,F,a*1.112,1.737,.050,.036,s.back?'tail':'unlit');
  }
  if(m.mid){
   m.part='front-lettering';
   lettering(m,F,'15101',-.362,1.690,.42,.118,.028,'tin');
   m.patch('porcelain',F,-.545,-.395,1.985,2.085,.038,.01,2,2);lettering(m,F,'51',-.470,2.035,.105,.066,.042,'rubber');
   m.rod('gunmetal',F(.10,1.880,.03),F(.52,1.880,.03),.009,6);
  }
  trunkFronts.metroSigns(m,s,F,3.205,'57S','三鷹','MITAKA',{u0:-.965,u1:.605,w0:.335,w1:.92,h:.175});
 },
 // 5000: flat stainless end, folding door and four round lamps on a blue field.
 m50(m,s,F){
  m.part='front-livery';
  beltAll(m,s,F,1.560,1.985,'4a9fd4',.012);
  m.part='screen-frame';
  for(const a of both){
   const c=a*.895;
   m.patch('gunmetal',F,c-.330,c+.330,2.225,2.945,.022,.11,10,8);
   m.patch('seal',F,c-.305,c+.305,2.250,2.920,.032,.095,10,8);
   m.patch('windscreen',F,c-.285,c+.285,2.270,2.900,.038,.085,10,8);
  }
  trunkDoor(m,F,{w:.375,b:1.13,t:3.13,d:.040,mat:'aluminium',rim:'gunmetal',win:[.235,2.275,2.895],trim:'gunmetal'});
  m.part='front-livery';
  m.patch('white',F,-.375,.375,1.560,1.985,.053,0,8,2,false,paintB3('4a9fd4'));
  if(m.mid){m.part='front-lettering';m.patch('panel',F,-.17,.17,1.735,1.845,.058,.01,4,1);lettering(m,F,'5817',0,1.79,.26,.075,.064,'snow')}
  m.part='lamps';
  for(const a of both){
   for(const [u,lit] of [[1.075,s.back?'tail':'redglass'],[.845,s.back?'marker':'warm']]){
    m.rod('polish',F(a*u,1.735,.0),F(a*u,1.735,.040),.108,m.L(20,12,7),.100);
    lens(m,F,a*u,1.735,.075,.040,lit);
   }
  }
  m.part='destination';
  m.patch('polish',F,-.345,.345,3.205,3.435,.018,.05,8,3);
  m.patch('seal',F,-.320,.320,3.228,3.412,.026,.04,8,3);
  m.patch('ivory',F,-.300,.300,3.246,3.394,.032,.03,8,3);
  if(m.mid)lettering(m,F,'三鷹',0,3.32,.36,.105,.038,'panel',false,m.near);
  m.patch('seal',F,-1.02,-.72,3.085,3.225,.022,.03,5,2);
  if(m.mid)lettering(m,F,'97S',-.87,3.155,.22,.085,.030,'snow');
  if(m.mid){
   m.part='step-ledges';
   for(const a of both)m.rod('polish',F(a*.50,2.02,.050),F(a*.62,2.02,.050),.011,6);
   for(const a of both)m.rod('polish',F(a*1.18,1.62,.050),F(a*1.18,2.05,.050),.011,6);
  }
 },
 // Keikyu 1000: scarlet shell, cream panel and the slanted class number.
 kq(m,s,F){
  const cream='f0ead6';
  m.part='front-livery';
  m.patch('white',F,-1.33,1.33,1.610,2.120,.010,[.03,.02],30,4,false,paintB3(cream));
  m.part='upper-mask';
  m.patch('edge',F,-1.285,1.285,2.095,3.560,.014,[.05,.20],32,12);
  m.patch('obsidian',F,-1.265,1.265,2.115,3.540,.022,[.04,.18],32,12);
  m.part='screen-frame';
  for(const [u0,u1] of [[-1.215,-.535],[.135,1.215]]){
   m.patch('seal',F,u0-.012,u1+.012,2.165,3.185,.028,[.05,.05],12,8);
   m.patch('windscreen',F,u0,u1,2.178,3.172,.034,[.04,.04],12,8);
  }
  m.part='gangway-surround';
  m.patch('seal',F,-.455,.055,2.215,3.205,.032,.05,7,8);
  m.patch('windscreen',F,-.438,.038,2.232,3.188,.038,.04,7,8);
  if(m.mid){
   for(const u of [-.495,.095])noseSeam(m,F,u,1.14,3.52,.030,'seam',.007);
   m.part='front-lettering';
   lettering(m,F,'1000',.72,1.865,.62,.17,.020,'panel');
   lettering(m,F,'469',-.89,1.835,.25,.085,.020,'panel');
  }
  m.part='lamps';
  for(const a of both){
   m.patch('seal',F,a*1.02-.215,a*1.02+.215,1.355,1.505,.018,.04,9,3);
   rectangularLight(m,F,a*.925,1.430,.150,.085,.026,s.back?'marker':'led');
   rectangularLight(m,F,a*1.115,1.430,.150,.085,.026,s.back?'tail':'redglass');
   lens(m,F,a*1.045,3.375,.068,.034,s.back?'marker':'warm');
  }
  m.part='destination';
  display(m,F,-.555,3.365,.52,.185,'普通','LOCAL','',.040,'snow');
  display(m,F,.330,3.365,.90,.185,'横浜','YOKOHAMA','',.040,'snow');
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
  for(const a of both)m.grid('white',fair.map(r=>r.map(p=>[p[0],a*p[1],p[2]])),a>0,true,paintB3('eff1f2'));
  // Behind the joint the fairing follows the car roof.
  for(const a of both)m.surface('white',(k,x)=>{
   const r=fair[0][Math.round(k*(ks.length-1))],p=D(x,1.30,.030),e=fair[0][fair[0].length-1],q=map(x,6.55,s.join);
   return [x,a*mix(r[1],p[1],k*k),mix(3.40,r[2]+(p[2]-e[2])*k*k,smooth(q))];
  },ks,X(6.55,s.join+.02,14),a<0,true,paintB3('eff1f2'));
  // The white arches run up beside the glass and back over the side lights.
  dome('white',7.35,9.46,arch,x=>arch(x)+.135,.026,32,3,paintB3('eef0f1'));
  if(m.mid)for(const f of [.30,-.34])m.path('gunmetal',[D(9.36,f+.26,.030),D(9.30,f,.040),D(9.24,f-.40,.034)],.012,5);
  m.part='front-livery';
  const g=z=>.612+.115*smooth(map(z,1.55,3.30)),Z=[1.115,1.30,1.60,1.8849,2.2,2.5,2.8,3.05,3.20,3.30,3.335];
  m.surface('seam',(q,z)=>F(q*(g(z)+.012),z,.006),samples(-1,1,m.L(18,10,6)),Z);
  m.surface('white',(q,z)=>F(q*g(z),z,.014),samples(-1,1,m.L(18,10,6)),Z,false,true,([,,z])=>mix3(paintB3('8a9197'),paintB3('c3c8cc'),map(z,1.1,3.2)));
  if(m.mid)noseSeam(m,F,0,1.13,3.31,.018,'seam',.004);
  m.part='front-lettering';
  if(m.mid){
   lettering(m,F,'SERIES',-.345,2.905,.50,.092,.022,'shade');
   lettering(m,F,'E259',.0,2.655,1.16,.290,.022,'shade');
  }
  if(m.near){railMark(m,F,.36,1.52,.34,.022,.0085,'shade');lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.24,1.455,.60,.022,.022,'shade')}
  m.part='lamps';
  const rows=[[2.13,.865,.925],[2.20,.835,.955],[2.28,.812,.985],[2.42,.792,1.030],[2.58,.796,1.024],[2.72,.815,1.010],[2.80,.842,.990]];
  const at=(z,k)=>{for(let i=1;i<rows.length;i++)if(z<=rows[i][0])return mix(rows[i-1][k],rows[i][k],map(z,rows[i-1][0],rows[i][0]));return rows[6][k]};
  for(const a of both){
   for(const [mat,n,d] of [['edge',.014,.010],['obsidian',0,.018]])
    m.surface(mat,(k,z)=>F(a*mix(at(z,1)-n,at(z,2)+n,k),z+(z>2.79?n:z<2.14?-n:0),d),[0,.5,1],rows.map(r=>r[0]),a<0);
   lens(m,F,a*.915,2.620,.078,.026,s.back?'marker':'beam');
   lens(m,F,a*.912,2.420,.078,.026,s.back?'marker':'beam');
   rectangularLight(m,F,a*.895,2.245,.085,.095,.024,s.back?'tail':'redglass');
  }
  m.part='chin';
  m.patch('seam',F,-1.40,1.40,1.018,1.040,.010,.004,28,1);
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
