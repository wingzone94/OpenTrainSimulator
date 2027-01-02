// Yokosuka and Sobu Rapid fronts: E235-1000 and E217. Heights and widths are
// read from photographs of the trains and of the KATO and TOMIX models scaled
// to the body width. No drawing was used.
// Dots on the lower panel: cream at the top, growing until the blue closes.
function dotPanel(m,F,w,b,t,d,low,high,r0=.26){
 const mixing=z=>{const k=map(z,b+.03,t-.10);return low.map((c,i)=>mix(c,high[i],smooth(k)))};
 if(!m.near){m.patch('white',F,-w,w,b,t,d,[r0,.012],m.L(26,18,8),8,false,([,,z])=>mixing(z));return}
 m.patch('white',F,-w,w,b,t,d,[r0,.012],26,8,false,([,,z])=>{const k=map(z,b+.02,b+.16);return low.map((c,i)=>mix(c,high[i],k))});
 const pitch=.0515,rows=Math.floor((t-b-.10)/(pitch*.5));
 for(let j=0;j<rows;j++){
  const z=b+.045+j*pitch*.5,v=j/(rows-1),r=pitch*(.565-.47*Math.pow(v,.80));
  if(r<.0025)continue;
  const reach=w-.002-inset(z,b,t,r0,.012),count=Math.floor(reach/pitch);
  for(let i=-count-1;i<=count;i++){
   const u=(i+(j%2)*.5)*pitch;
   if(abs(u)>reach)continue;
   const p=[0,1,2,3,4,5].map(k=>F(u+r*cos(k*pi/3),z+r*sin(k*pi/3),d+.004)),c=low;
   const q=p.map(x=>point(x,[1,0,0],c));
   for(let k=1;k<5;k++)m.tri('white',q[0],q[k],q[k+1]);
  }
 }
}
// Front of the 0 subclass below the glass, from Commons Series-E235-0_9.jpg at 342 px/m:
// square dots on a 62 mm lattice, a proud lower lip over a hollow, a slot and the
// splayed notch for the coupler.
function e235Lower(m,F,low,high){
 const lip=1.315,sill=1.165,mid=1.672,top=1.985,d=z=>.013+.030*map(z,top,lip),shade=k=>low.map(v=>v*k);
 const reach=z=>1.349-inset(z,sill,3.5,.36,.012),P=(u,z,e=0)=>F(u,z,d(z)+e);
 const sheet=(b,t,n,c)=>m.surface('white',(q,z)=>P(q*reach(z),z),samples(-1,1,m.L(26,16,8)),samples(b,t,n),false,true,c);
 if(m.mid){sheet(lip,mid,m.L(8,5,2),low);sheet(mid,top,m.L(4,3,1),high)}
 else m.surface('white',(q,z)=>P(q*reach(z),z),samples(-1,1,8),[lip,1.47,mid,1.86,top],false,true,([,,z])=>low.map((c,i)=>mix(c,high[i],smooth(map(z,1.47,1.86)))));
 if(m.near){
  const h=.031;
  for(let j=0;j<16;j++){
   const z=1.905-j*h,up=z>mid,v=up?map(z,1.905,mid):map(z,1.440,mid),k=Math.min(.0153,mix(.0028,.0160,v));
   const n=Math.floor((reach(z-k)-k)/h);
   for(let i=-n;i<=n;i++)if((i+j)%2===0){
    const u=i*h,q=[[u-k,z-k],[u+k,z-k],[u+k,z+k],[u-k,z+k]].map(([a,b])=>point(P(a,b,.0035),[1,0,0],up?low:high));
    m.tri('white',q[0],q[1],q[2]);m.tri('white',q[0],q[2],q[3]);
   }
  }
 }
 // Underside of the lip, then the hollow that runs out to the rim.
 const U=samples(-1,1,m.L(26,16,8));
 m.surface('white',(q,e)=>F(q*reach(lip),lip-.004*e,d(lip)*(1-e)+.004*e),U,[0,1],true,false,shade(.42));
 m.surface('white',(q,z)=>F(q*reach(z),z,.004+.016*map(z,lip,sill)**2),U,m.mid?[sill,1.20,1.25,1.285,lip-.004]:[sill,lip-.004],false,true,([,,z])=>shade(mix(1,.62,smooth(map(z,1.235,lip)))));
 m.patch('seal',F,-.055,.110,1.100,1.114,.036,.002,3,1);
 const half=z=>mix(.415,.340,map(z,.985,1.067));
 m.surface('well',(k,z)=>F(half(z)*k,z,.040),samples(-1,1,7),[.985,1.067]);
 m.surface('white',(u,e)=>F(u,1.067+.010*e,.041-.004*e),[-.345,.345],[0,1],false,false,shade(.55));
 for(const a of both)m.surface('white',(e,z)=>F(a*(half(z)+.014*e),z,.041-.004*e),[0,1],[.985,1.067],a<0,false,shade(.72));
 m.patch('gunmetal',F,-.92,.95,1.958,1.984,.044,.003,18,1);
}
Object.assign(trunkFronts,{
 e235(m,s,F){
  const first=!!s.sheet;
  const blue=s.tone,cream=paintB3(s.sheet||'f3e3b4'),w=1.352;
  // Yokosuka cars, scaled on Commons SeriesE235-1000-F01.jpg.
  const suka=s.id==='Y235',lampU=suka?.945:1.055,lampZ=suka?3.392:3.336,tailU=suka?.765:.79;
  // Rounded edge of the coloured hoop, standing proud of the panel.
  m.part='front-hoop';
  const hoop=(k,t)=>{
   const R=mix(.30,.21,t),B=mix(.46,.36,t),H=[1.055+(first?.110:.055)*t,3.670-.130*t],W=mix(1.452,w,t);
   const n=k*4,side=Math.floor(n)%4,q=n-Math.floor(n);
   const cx=W-R,cb=W-B,z0=H[0]+B,z1=H[1]-R;
   const arc=(a,cxs,cz,r=R)=>[cxs+r*cos(a),cz+r*sin(a)];
   const L=[2*(z1-z0),pi*R/2,2*cx,pi*R/2];
   if(side===0)return q<.6?[W,mix(z0,z1,q/.6)]:arc((q-.6)/.4*pi/2,cx,z1);
   if(side===1)return q<.6?[mix(cx,-cx,q/.6),H[1]]:arc(pi/2+(q-.6)/.4*pi/2,-cx,z1);
   if(side===2)return q<.6?[-W,mix(z1,z0,q/.6)]:arc(pi+(q-.6)/.4*pi/2,-cb,z0,B);
   return q<.6?[mix(-cb,cb,q/.6),H[0]]:arc(1.5*pi+(q-.6)/.4*pi/2,cb,z0,B);
  };
  const K=samples(0,.99999,m.L(120,60,32));
  m.surface('white',(k,t)=>{const [u,z]=hoop(k,t);return F(u,z,at(t,[0,.001,.18,.050,.4,.055,.62,.055,.82,.050,1,.014]))},K,[0,.18,.4,.62,.82,1],false,true,blue);
  m.surface('seal',(k,t)=>{const [u,z]=hoop(k,1);return F(u*(1-.008*t),z,.014-.012*t)},K,[0,1],false);
  // Black sheet with the display strip, then the glass proper.
  m.part='upper-mask';
  m.patch('obsidian',F,-w-.004,w+.004,2.045,3.548,.012,[.006,.21],34,12);
  m.patch('panel',F,-w+.03,w-.03,3.165,3.515,.020,[.01,.18],30,4);
  m.patch('seal',F,-1.300,1.300,2.120,3.150,.018,.045,28,8);
  if(m.mid){
   m.patch('steel',F,-w+.02,w-.02,3.150,3.160,.022,0,26,1);
   m.patch('gunmetal',F,-w+.02,w-.02,2.058,2.076,.030,0,26,1);
  }
  // The lit unit: seal, border and the two lamps of each side.
  m.part='lamps';
  m.patch('seal',F,suka?-.69:-.70,suka?.69:.70,3.222,3.450,.028,.02,18,2);
  if(first)for(const a of both){
   // One square unit of twelve cells each side. The tail lamp inside it is dark by day.
   const c=a*.910;
   m.patch('shade',F,c-.070,c+.070,3.272,3.412,.026,.010,3,3);
   if(s.back)m.patch('tail',F,a*.755-.040,a*.755+.040,3.290,3.395,.030,.008,2,2);
   if(m.mid)for(let i=0;i<4;i++)for(let j=0;j<3;j++){
    const u=c+(i-1.5)*.030,z=3.342+(j-1)*.039;
    m.patch(s.back?'marker':'beam',F,u-.0125,u+.0125,z-.0165,z+.0165,.032,.005,1,1);
   }else m.patch(s.back?'marker':'beam',F,c-.055,c+.055,3.285,3.400,.032,.005,1,1);
  }else for(const a of both){
   m.patch('seal',F,a*tailU-.055,a*tailU+.055,3.232,3.440,.030,.012,2,2);
   m.patch(s.back?'tail':'unlit',F,a*tailU-.043,a*tailU+.043,3.245,3.427,.034,.010,2,4);
   m.patch('shade',F,a*lampU-.095,a*lampU+.095,lampZ-.104,lampZ+.104,.030,.020,4,2);
   for(let i=0;i<3;i++)for(let j=0;j<2;j++){
    const u=a*lampU+(i-1)*(suka?.050:.062),z=lampZ+(j-.5)*(suka?.066:.092),p=suka?.021:.025,q=suka?.027:.034;
    m.patch(s.back?'marker':'beam',F,u-p,u+p,z-q,z+q,.036,.010,2,2);
   }
  }
  // Cream sill, then the graduated panel.
  m.part='front-livery';
  m.patch('white',F,-w+.002,w-.002,1.985,2.047,.016,.004,28,1,false,cream);
  if(first)e235Lower(m,F,blue,cream);
  else if(suka){
   // The dots end above a shaded step, and the lip below it is plain paint.
   dotPanel(m,F,w-.002,1.385,1.990,.013,blue,cream,.06);
   const dark=blue.map(v=>v*.30),deep=blue.map(v=>v*.55);
   m.surface('white',(u,z)=>F(u*mix(.94,1,map(z,1.285,1.392)),z,.018),samples(-1.300,1.300,m.L(24,14,8)),[1.285,1.340,1.392],false,true,([,,z])=>z>1.33?dark:deep);
   m.part='front-hoop';
   m.surface('well',(q,z)=>F(q*(.335+.055*map(1.145-z,0,.12)),z,.040),samples(-1,1,m.L(10,6,4)),[.990,1.03,1.145]);
   if(m.mid)m.patch('well',F,-.085,.085,1.170,1.200,.046,.006,2,1);
  }else{
   dotPanel(m,F,w-.002,1.245,1.990,.013,blue,cream);
   m.patch('seal',F,-1.05,1.05,1.222,1.236,.022,.006,22,1);
  }
  if(m.near&&!first){
   m.part='front-lettering';
   lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.86,2.099,.62,.024,.034,'frost');
  }
  // Aerials: a slim one by the driver and the stout base on the centreline.
  m.part='roof';
  for(const [x,a,r,h] of [[8.72,-.55,.028,.30],[8.72,.42,.050,.25]]){
   const Z=s.roof-.06;
   m.rod('gunmetal',[x,a,Z],[x,a,Z+.07],r*2.1,m.L(12,8,6));
   m.rod('gunmetal',[x,a,Z+.05],[x,a,Z+h],r,m.L(12,8,6));
  }
 },
 e217(m,s,P){
  // Renewed cars, read from a three-quarter photograph: the head of the black
  // sheet follows the roof, so its corners sit .17 m below the middle.
  const F=(u,z,d=0)=>P(u,z-.17*(u/1.3)**2*map(z,2.60,3.55),d);
  const blue=paintB3('1f62cf'),cream=paintB3('f4e3c6'),silver=paintB3('c4c7ca'),grey=paintB3('30363a');
  m.part='upper-mask';
  const W=1.300;
  m.patch('edge',F,-W-.014,W+.014,1.962,3.574,.008,[.25,.07],36,14);
  m.patch('obsidian',F,-W,W,1.976,3.562,.018,[.24,.06],36,14);
  for(const a of both){
   m.part='screen-frame';
   const c=a*.850,h=.400;
   m.patch('windscreen',F,c-h,c+h,2.468,3.512,.026,[.030,.040],13,9);
   // The blind box behind the head of the glass reads as a grey strip.
   m.patch('white',F,c-h+.012,c+h-.012,3.190,3.500,.030,[.004,.034],13,4,false,grey);
  }
  m.part='gangway-surround';
  m.patch('obsidian',F,-.350,.350,1.982,3.330,.028,.012,8,8);
  m.patch('white',F,-.350,.350,1.205,1.972,.024,.006,8,4,false,silver);
  m.patch('gunmetal',F,-.246,.246,2.325,3.150,.033,.034,7,6);
  m.patch('windscreen',F,-.226,.226,2.345,3.130,.037,.026,7,6);
  if(m.mid){
   for(const a of both)noseSeam(m,F,a*.356,1.20,3.34,.030,'seam',.005);
   m.patch('seam',F,-.356,.356,1.194,1.204,.027,.002,8,1);
   for(const a of both)m.rod('polish',F(a*.392,3.03,.034),F(a*.392,3.11,.034),.010,6);
   m.patch('shade',F,-1.13,-.57,2.226,2.244,.026,.004,8,1);
   m.patch('shade',F,-.12,.12,2.05,2.066,.034,.004,3,1);
  }
  // Three round-cornered lamps side by side at the head of the sheet.
  m.part='lamps';
  m.patch('shade',F,-.352,.352,3.366,3.546,.030,.030,8,3);
  for(const u of [-.218,0,.218])rectangularLight(m,F,u,3.456,.178,.146,.036,s.back?'marker':'warm');
  m.part='front-livery';
  for(const [b,t,c] of [[1.477,1.591,blue],[1.591,1.790,cream],[1.790,1.849,blue]])
   for(const a of both){
    const l=a>0?.500:-1.30,r=a>0?1.30:-.500;
    m.patch('white',P,l,r,b,t,.014,0,m.L(14,8,4),2,false,c);
    returnBelt(m,s,P,a,1.27,b,t,c,.0135);
   }
  if(m.mid){
   m.part='front-mark';
   railMark(m,F,.885,2.082,.46,.028,.0125,'snow');
   if(m.near)lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.735,2.030,.70,.030,.026,'snow');
  }
  // Under the bands the body opens in a shallow arch. The tail lamps sit in it.
  m.part='chin';
  const arch=u=>1.128-.128*map(Math.abs(u),.86,1.27);
  m.surface('well',(u,v)=>P(u,mix(.986,arch(u),v),.016),samples(-1.27,1.27,m.L(30,16,8)),[0,.5,1]);
  m.surface('satin',(u,v)=>{const p=P(u,arch(u)+.004,.020);return [p[0]-.05*(1-v)+.012*v,p[1],p[2]+.018*v]},samples(-1.27,1.27,m.L(30,16,8)),[0,1],false,silver);
  m.part='lamps';
  for(const a of both)rectangularLight(m,P,a*.90,1.052,.250,.078,.026,s.back?'tail':'redglass');
  m.part='roof';
  // White cab roof, 7.5 cm above the steel one, which ends in a step at 8.30 m and runs
  // on along the eaves to 7.75 m. Scaled on the same side view as the profile.
  if(m.mid){
   const E=eaveRadius(s),H=s.roof,rise=x=>.006+at(x,[8.295,.072,8.90,.072,9.17,.069,9.26,.046,9.33,.002]),white=paintB3('e4e6e8');
   const top=(x,q)=>[x,E*q*1.004,H-crown(q)+.006+(rise(x)-.006)*(1-q**4)];
   const Q=samples(-pi/2,pi/2,m.L(24,8,4)).map(sin);
   m.surface('white',top,m.near?[8.295,8.90,9.17,9.26,9.33]:[8.295,9.17,9.33],Q,false,true,white);
   m.surface('white',(v,q)=>{const p=top(8.295,q);return [p[0],p[1],mix(p[2],H-crown(q)-.004,v)]},[0,1],Q,false,false,white);
   if(m.near)for(const a of both){
    m.surface('white',(x,q)=>[x,a*E*q*1.004,H-crown(q)+.008],[7.75,8.295],[.84,.90,.96,1],a<0,true,white);
    m.surface('white',(v,q)=>[7.75,a*E*q*1.004,H-crown(q)+.008-.012*v],[0,1],[.84,.90,.96,1],a<0,false,white);
   }
  }
  for(const [a,r,h] of [[-.62,.050,.26],[.30,.030,.13]]){const z=s.roof-.05;m.rod('gunmetal',[8.62,a,z],[8.62,a,z+h],r,m.L(12,8,6))}
 }
});
trunkWipers.e217=[[.88,2.34],[.72,2.50],[.55,2.80]];
// White guard with a six-sided opening and bevelled lower corners.
function e217Skirt(m,s){
 const t=.998,b=.235,W=1.385,x0=9.715,tone=paintB3('e6e4e0');
 const outer=z=>z<.465?mix(1.06,W,map(z,b,.465)):W;
 const gap=z=>z<.392?0:z<.692?mix(.375,.770,map(z,.392,.692)):1.115;
 const F=(u,z,d=0)=>[x0-.045*(1-map(z,b,t))-.10*(u/W)**2-cornerOffset(W,.13,u)+d,u,z];
 m.part='pilot';
 m.surface('white',(q,z)=>F(q*outer(z),z),samples(-1,1,m.L(24,14,8)),[b,.31,.391],false,true,tone);
 m.surface('under',(u,d)=>F(u*1.06,b,d),samples(-1,1,m.L(16,8,4)),[-.08,0]);
 for(const a of both){
  const Z=[.392,.465,.54,.62,.691,.693,.80,.90,t];
  m.surface('white',(q,z)=>F(a*mix(gap(z),outer(z),q),z),samples(0,1,m.L(12,7,4)),Z,a<0,true,tone);
  m.surface('edge',(q,z)=>F(a*gap(z),z,-q),[0,.075],Z,a>0);
  m.surface('white',(v,z)=>{const p=F(a*outer(z),z);return [p[0]-.52*v,p[1],p[2]]},[0,.4,1],[b,.35,.465,.7,t],a<0,true,tone);
  if(m.near){
   m.patch('edge',F,a*1.05-.135,a*1.05+.135,.470,.655,.006,.010,4,2);
   m.patch('white',F,a*1.05-.129,a*1.05+.129,.476,.649,.009,.008,4,2,false,tone);
  }
 }
 m.surface('edge',(u,d)=>F(u,.3915,-d),samples(-.375,.375,6),[0,.075]);
 m.box('well',9.235,0,.700,.231,2.44,.70);
 m.box('under',9.40,0,.942,.48,2.50,.102);
 coupling(m,9.964,.843,false,s.back);
 if(!m.mid)return;
 for(const a of both){
  m.panel('bogie',0,9.56,a*.56,.78,.14,.20,.24,.02);
  m.rod('cast',[9.58,a*.62,.955],[9.58,a*1.02,.955],.040,8);
  m.box('cast',9.55,a*.96,.80,.14,.15,.20);
  m.path('rubber',[[9.70,a*.96,.80],[9.73,a*.94,.72],[9.69,a*.86,.66],[9.62,a*.74,.70]],.017,6);
 }
}
// Dark guards of the 1000 subclass: an angular plate each side, open between
// them down to a shallow sill, with the electric coupler box in the gap.
function e235Skirt(m,s){
 if(s.sheet)return e235Skirt0(m,s);
 const suka=s.id==='Y235',t=suka?.700:.760,b=.205,W=1.372,x0=9.735,tone=paintB3('24272b'),edge=paintB3('3c4046');
 const outer=z=>suka?mix(1.130,W,map(z,b,.460)):z<.300?mix(1.285,W,map(z,b,.300)):W;
 const gap=z=>suka?mix(.455,.655,map(z,b,t)):mix(.300,.800,map(z,.318,.640));
 const F=(u,z,d=0)=>[x0-.055*(1-map(z,b,t))-.12*(u/W)**2-cornerOffset(W,.12,u)+d,u,z];
 m.part='pilot';
 // Two separate plates on the Yokosuka cars, a joined plough on the others.
 if(!suka){
 m.surface('white',(q,z)=>F(q*outer(z),z),samples(-1,1,m.L(24,14,8)),[b,.26,.317],false,true,tone);
 m.surface('under',(u,d)=>F(u*1.285,b,d),samples(-1,1,m.L(16,8,4)),[-.08,0]);
 m.surface('white',(u,d)=>F(u,.317,-d),samples(-.300,.300,6),[0,.10],false,true,edge);
 }
 for(const a of both){
  const Z=suka?(m.mid?[b,.30,.460,.58,t]:[b,.460,t]):[.318,.40,.50,.60,.641,.70,t];
  m.surface('white',(q,z)=>F(a*mix(gap(z),outer(z),q),z),samples(0,1,m.L(12,7,4)),Z,a<0,true,tone);
  m.surface('white',(q,z)=>F(a*gap(z),z,-q),[0,.10],Z,a>0,true,edge);
  m.surface('white',(q,d)=>F(a*mix(gap(t),W,q),t,-d),samples(0,1,8),[0,.30],a<0,true,edge);
  m.surface('white',(v,z)=>{const p=F(a*outer(z),z);return [p[0]-.50*v,p[1],p[2]]},[0,.4,1],suka?[b,.30,.46,.60,t]:[b,.30,.45,.60,t],a<0,true,tone);
 }
 m.box('well',9.235,0,.700,.231,2.44,.66);
 m.box('under',9.40,0,.942,.48,2.50,.102);
 coupling(m,9.964,.843,false,s.back);
 // Electric coupler: a grey housing with two rounded covers.
 m.part='socket';
 m.panel('steel',0,9.735,0,.560,.36,.500,.300,.03);
 if(m.mid){
  for(const z of [.490,.625]){m.rod('satin',[9.922,-.205,z],[9.922,.205,z],.058,m.L(12,8,6));
   for(const a of both)m.rod('cast',[9.922,a*.205,z],[9.922,a*.222,z],.050,8)}
  for(const a of both){
   m.part='pilot';
   m.rod('cast',[9.52,a*.52,.62],[9.52,a*.52,.96],.055,8);
   m.box('bogie',9.46,a*.56,.86,.16,.22,.20);
   m.rod('cast',[9.58,a*.40,.80],[9.58,a*1.12,.80],.028,6);
   m.box('bogie',9.50,a*1.05,.86,.20,.26,.18);
   m.path('rubber',[[9.62,a*.92,.90],[9.70,a*.90,.80],[9.66,a*.80,.70],[9.56,a*.70,.74]],.017,6);
  }
 }
}

// Skirt of the 0 subclass, same photograph: one low slate blade, its horns cut off at
// 45 degrees beside the coupler, a folded lower edge and a joint just off the centre.
function e235Skirt0(m,s){
 const t=.680,b=.205,cut=.470,fold=.292,W=1.300,x0=9.745,tone=paintB3('2d323a'),lit=paintB3('3b424c'),dark=paintB3('17191d');
 const outer=z=>z<fold?mix(1.185,W,map(z,b,fold)):W,gap=z=>mix(.505,.690,map(z,cut,t));
 const F=(u,z,d=0)=>[x0-.085*(1-map(z,b,fold))-.085*(u/W)**2-cornerOffset(W,.13,u)+d,u,z];
 const tint=([,u,z])=>(u<.05?lit:tone).map(v=>v*(z<fold-.001?.62:1));
 m.part='pilot';
 for(const a of both){
  m.surface('white',(q,z)=>F(mix(a<0?-outer(z):.05,a<0?.05:outer(z),q),z),samples(0,1,m.L(18,10,5)),[b,mix(b,fold,.5),fold-.002,fold+.004,cut],false,true,tint);
  const Z=m.mid?[cut,.52,.60,t-.018,t]:[cut,t];
  m.surface('white',(q,z)=>F(a*mix(gap(z),W,q),z,z>t-.005?-.012:0),samples(0,1,m.L(10,6,3)),Z,a<0,true,tint);
  m.surface('white',(q,z)=>F(a*gap(z),z,-q),[0,.12],[cut,t],a>0,false,dark);
  m.surface('white',(q,d)=>F(a*mix(gap(t),W,q),t,-.012-d),samples(0,1,6),[0,.22],a<0,false,lit);
  // The blade returns along the side, its lower corner swept up.
  m.surface('white',(v,z)=>{const p=F(a*outer(z),z);return [p[0]-.62*v,p[1],p[2]+(z<fold?.20*v:.06*v*(1-map(z,fold,t)))]},[0,.35,1],[b,fold,cut,t],a<0,true,tone);
 }
 m.surface('white',(u,d)=>F(u,cut,-d),samples(-.505,.505,6),[0,.12],false,false,dark);
 m.surface('under',(u,d)=>F(u*1.185,b,d),samples(-1,1,m.L(16,8,4)),[-.10,0]);
 if(m.near){
  m.surface('seam',(e,z)=>F(.05+.003*(e-.5),z,.0015),[0,1],[b+.01,fold,cut-.003]);
  for(const a of both)for(const [u,z] of [[1.17,.61],[1.17,.36],[.80,.61],[.56,.36]])m.rod('cast',F(a*u,z),F(a*u,z,.007),.011,8);
 }
 m.box('well',9.20,0,.700,.20,2.30,.60);
 m.box('under',9.38,0,.950,.44,2.45,.090);
 coupling(m,9.964,.843,false,s.back);
 if(!m.mid)return;
 m.part='socket';
 // Stays, buffer brackets with their slotted plates, and the yoke under the coupler.
 const rust=paintB3('4a403a'),iron=paintB3('34302f');
 const tinted=(fn,c)=>{const k=m.faces.length;fn();tintFaces(m,k,c,'white')};
 for(const a of both){
  tinted(()=>{m.box('white',9.60,a*.465,.800,.075,.135,.250);m.box('white',9.60,a*.465,.935,.10,.24,.030)},iron);
  m.box('well',9.640,a*.465,.790,.006,.060,.105);
  if(m.near)for(let i=0;i<5;i++)m.rod('cast',[9.645,a*.465-.028,.748+i*.021],[9.645,a*.465+.028,.748+i*.021],.0055,5);
  m.rod('cast',[9.52,a*.790,.66],[9.52,a*.790,.97],.034,8);m.rod('satin',[9.46,a*1.215,.64],[9.46,a*1.215,.97],.034,8);
  tinted(()=>{m.box('white',9.44,a*1.02,.820,.20,.22,.24);m.box('white',9.62,a*.300,.665,.10,.22,.070);m.box('white',9.62,a*.400,.615,.10,.12,.110);m.box('white',9.66,a*.215,.720,.10,.06,.13)},rust);
  m.path('rubber',[[9.60,a*.92,.90],[9.66,a*.91,.79],[9.64,a*.96,.71],[9.56,a*1.00,.74]],.015,6);
  m.rod('brass',[9.60,a*.92,.89],[9.60,a*.92,.94],.022,8);
 }
}
