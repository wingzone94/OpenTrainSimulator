// KiHa 11 series 300 subclass of the Johoku line: one 18 m stainless diesel
// car with a cab at each end. Drawn from photographs of KiHa 11-300 cars;
// dimensions off the published 18.0 m length and 2.8 m body width are
// estimates. The 3.188 m published maximum includes the mirrors.
// X towards the leading cab, U to the right in a face-on view, Z from the rail.
const kiha={half:1.40,H:3.66,base:.95,x:8.74,bow:.05,r:.16,lip:.13,shoulder:3.14,floor:1.13,doors:[-6.02,6.02],crew:[7.02,7.52]};
const kihaOrange=paintB3('ee7424'),kihaWhite=paintB3('eff0ee'),kihaSteel=paintB3('9d9992');
const kihaTop=u=>kiha.H-crown(Math.min(1,abs(u)/kiha.half));
const kihaBack=u=>kiha.bow*(u/kiha.half)**2+cornerOffset(kiha.half,kiha.r,u);
// Face: upright below the shoulder, then one roll back to the edge of the roof.
const kihaF=(u,z,d=0)=>{
 const top=kihaTop(u),v=clamp((z-kiha.shoulder)/(top-kiha.shoulder));
 return [kiha.x-kihaBack(u)-kiha.lip*(1-sqrt(1-v*v*.999))+d,u,z];
};
// Sheet with rectangular openings. Rows keep one smooth surface between them.
function kihaSheet(m,mat,F,u0,u1,z0,z1,holes,rev,tint=null,fine=[]){
 const inside=holes.filter(h=>h[1]>u0&&h[0]<u1&&h[3]>z0&&h[2]<z1);
 const Z=[...new Set([z0,z1,...inside.flatMap(h=>[h[2],h[3]])])].filter(z=>z>=z0&&z<=z1).sort((a,b)=>a-b);
 for(let j=1;j<Z.length;j++){
  const b=Z[j-1],t=Z[j],mid=(b+t)/2;let left=u0;
  const open=inside.filter(h=>h[2]<mid&&h[3]>mid).sort((a,c)=>a[0]-c[0]);
  for(const h of [...open,[u1,u1]]){
   const l=left,r=Math.min(u1,h[0]);
   if(r-l>1e-4)m.surface(mat,(u,z)=>F(u,z,0),[l,...fine.filter(u=>u>l+.002&&u<r-.002),r],[b,t],rev,true,tint);
   left=Math.max(left,h[1]);
  }
 }
}
// Rounded opening: reveal, coloured corner infill, metal or rubber frame.
function kihaPane(m,F,l,r,b,t,rad,skin,tint,frame,glass,rev){
 m.patch(glass,F,l-.004,r+.004,b-.004,t+.004,-.026,0,m.L(6,3,1),m.L(5,2,1),rev,glass==='cabclear'?([,,z])=>[map(z,b,t),1,0]:null);
 if(!m.mid)return;
 paneReturn(m,F,l,r,b,t,rad,m.near?[
  ['',-.001,.0015,.0008],[skin,.004,.003,rad,tint],[frame,-.022,.006,rad+.022],[frame,.004,.012],['rubber',.014,.006],['seal',.014,-.03]
 ]:[['',-.018,.004,rad+.014],[frame,.008,.008],['seal',.01,-.03]],rev,true);
}
const kihaScreens=[[-1.225,-.515,2.055,3.395],[.515,1.225,2.055,3.395]],kihaDoorPane=[-.232,.232,1.885,2.83];
function kihaMirror(m,a){
 m.part='mirrors';
 const x=kiha.x-.34,y=a*kiha.half;
 m.path('polish',[[x,y,2.72],[x+.02,y+a*.12,2.72],[x+.18,y+a*.19,2.71],[x+.20,y+a*.20,2.50]],.013,m.L(6,5,3));
 m.path('polish',[[x,y,2.62],[x+.02,y+a*.10,2.62],[x+.17,y+a*.18,2.61]],.010,m.L(6,5,3));
 m.panel('frost',0,x+.19,y+a*.20,2.36,.165,.30,.05,.075,.02);
 m.panel('mirror',0,x+.148,y+a*.20,2.36,.145,.275,.045,.008);
}
function kihaFace(m,rear){
 m.localNose=true;
 const F=kihaF,w=kiha.half,fine=samples(-w,w,m.L(36,18,8)).concat(samples(w-kiha.r,w,m.L(8,4,2)),samples(-w,-w+kiha.r,m.L(8,4,2))).sort((a,b)=>a-b);
 const holes=[...kihaScreens,kihaDoorPane];
 m.part='face';
 kihaSheet(m,'white',F,-w,w,kiha.base,kiha.shoulder,holes,false,kihaWhite,fine);
 // Above the shoulder the sheet ends on the arch of the roof. The upper part
 // of both windscreens lies in it, so the strip is split at their edges.
 const rows=m.L(9,5,2),z1=kihaScreens[0][3];
 const strip=(l,r,lo)=>{
  const U=[l,...fine.filter(u=>u>l+.002&&u<r-.002),r];
  m.surface('white',(u,v)=>F(u,mix(lo,kihaTop(u),v),0),U,samples(0,1,rows),false,true,kihaWhite);
 };
 const [a,b]=kihaScreens;
 strip(-w,a[0],kiha.shoulder);strip(a[1],b[0],kiha.shoulder);strip(b[1],w,kiha.shoulder);
 // The glazed corners reach nearly to the roof edge; close what is left.
 for(const s of kihaScreens){
  const U=[s[0],...fine.filter(u=>u>s[0]+.002&&u<s[1]-.002),s[1]];
  m.surface('white',(u,v)=>F(u,mix(Math.min(z1,kihaTop(u)-.02),kihaTop(u),v),0),U,samples(0,1,m.L(4,2,1)),false,true,kihaWhite);
 }
 // Black screen panels: glass above, a plain apron below, one common outline.
 for(const [l,r,lo,hi] of kihaScreens){
  m.part='windscreen';
  const zt=hi-.002;
  m.patch('cabclear',F,l-.004,r+.004,lo-.004,zt,-.018,0,m.L(12,7,4),m.L(9,5,3),false,glassColor('283234','cabclear'));
  m.part='screen-panel';
  m.patch('panel',F,l-.012,r+.012,1.795,lo+.004,.004,[.085,0],m.L(10,5,3),2);
  if(m.mid){
   // Printed border over the glass edge and a rubber line around everything.
   paneReturn(m,F,l,r,1.80,hi,.10,[['',-.026,.003,.126],['seal',-.012,.010],['panel',-.002,.010],['panel',.040,.009],['rubber',.044,.004]],false,true);
   if(m.near){
    lineOn(m,F,[[l+.05,2.055],[r-.05,2.055]],.012,.008,'satin',5);
    lineOn(m,F,[[l+.09,1.86],[r-.11,1.86]],.010,.006,'edge',5);
   }
   const o=l<0?-1:1;
   m.part='wipers';
   wiper(m,F,[l+(o<0?.40:.30),1.885],[l+(o<0?.46:.20),2.13],[l+(o<0?.57:.08),2.40],.050,true);
  }
 }
 // Gangway door in its raised frame.
 m.part='gangway-door';
 const D=(u,z,d=0)=>F(u,z,d);
 if(m.mid)paneReturn(m,D,-.445,.445,.955,3.085,.035,[['',-.004,.001],['seam',0,.004],['white',.006,.010,.03,kihaWhite],['white',.055,.012,.03,kihaWhite],['seal',.06,-.004]],false,true);
 m.patch('white',D,-.33,.33,1.10,1.885,.012,[.03,0],4,2,false,kihaWhite);
 for(const [l,r,b,t] of [[-.33,-.232,1.885,2.83],[.232,.33,1.885,2.83],[-.33,.33,2.83,3.0]])m.patch('white',D,l,r,b,t,.012,0,2,1,false,kihaWhite);
 m.part='windscreen';
 m.patch('cabclear',D,-.236,.236,1.88,2.835,-.008,0,3,3,false,glassColor('343a38','cabclear'));
 m.part='gangway-door';
 if(m.mid){
  paneReturn(m,D,-.232,.232,1.885,2.83,.045,[['',-.02,.013,.06],['rubber',-.014,.018],['seal',.012,.016],['seal',.012,-.008]],false,true);
  paneReturn(m,D,-.33,.33,1.10,3.0,.03,[['',-.008,.004],['seal',0,.013],['white',.008,.013,.03,kihaWhite]],false,true);
  for(const z of [1.30,2.10,2.80])m.rod('satin',D(-.335,z-.05,.016),D(-.335,z+.05,.016),.014,6);
  m.panel('satin',0,D(.285,1.78,.02)[0],.285,1.78,.035,.15,.012,.016);
  // Tread plate over the coupler and the two foot rails on the apron.
  m.box('rust',kiha.x+.045,0,1.055,.10,.62,.03);
  m.box('hub',kiha.x+.05,0,1.02,.07,.52,.03);
  for(const a of both){
   m.rod('frost',F(a*.62,1.07,.045),F(a*1.03,1.07,.045),.012,6);
   for(const u of [.64,1.01])m.rod('frost',F(a*u,1.07,.0),F(a*u,1.07,.045),.010,5);
   lineOn(m,F,[[a*.452,.96],[a*.452,3.30]],.001,.004,'seam',4);
  }
 }
 // Orange band, broken by the door frame, carried round both corners.
 m.part='livery';
 for(const a of both){
  const l=a<0?-w:.462,r=a<0?-.462:w;
  m.patch('white',F,l,r,1.495,1.745,.0035,0,m.L(20,10,5),1,false,kihaOrange);
 }
 m.part='lamps';
 for(const a of both){
  const u=a*.93;
  m.patch('gunmetal',F,u-.235,u+.235,1.495,1.735,.010,.045,m.L(6,3,2),2);
  if(m.mid)paneReturn(m,F,u-.225,u+.225,1.505,1.725,.04,[['',-.016,.006,.05],['polish',-.012,.028],['polish',.010,.030],['liner',.014,.012]],false,true);
  const head=a*.815,red=a*1.045;
  m.patch('mirror',F,head-.098,head+.098,1.525,1.705,.016,.03,3,3);
  lens(m,F,head,1.615,.074,.022,rear?'marker':'beam',.92);
  m.patch(rear?'tail':'unlit',F,red-.092,red+.092,1.53,1.70,.020,.02,4,3);
  if(m.near)for(let k=1;k<4;k++)lineOn(m,F,[[red-.085,1.53+k*.0425],[red+.085,1.53+k*.0425]],.022,.003,rear?'halo':'redglass',4);
 }
 // Two small lamps in the box over the gangway door.
 m.panel('satin',0,kiha.x-.005,0,3.205,.475,.215,.03,.06,.012);
 for(const a of both){
  const G=(u,z,d=0)=>[kiha.x+.026+d,u,z];
  m.patch('liner',G,a*.108-.095,a*.108+.095,3.125,3.285,.002,.02,2,2);
  lens(m,G,a*.108,3.205,.066,.004,rear?'marker':'beam',.94);
 }
 // Headmark: golden castle dolphins over the name of the line.
 m.part='headmark';
 const disc=(mat,r,d)=>m.rod(mat,F(0,1.52,d),F(0,1.52,d+.006),r,m.L(48,24,12));
 disc('porcelain',.262,.020);
 {const p=paintB3('1c4fb4'),n=m.L(48,24,12),c=F(0,1.52,.0275);
  for(let i=0;i<n;i++){const q=k=>F(.243*cos(tau*k/n),1.52+.243*sin(tau*k/n),.0275);
   m.tri('white',point(c,[1,0,0],p),point(q(i),[1,0,0],p),point(q(i+1),[1,0,0],p));}}
 if(m.mid){
  lettering(m,F,'城北線',0,1.425,.315,.110,.031,'porcelain');
  for(const a of both){
   const S=pts=>{const q=pts.map(([u,z])=>point(F(a*u,1.53+z,.0305),[1,0,0],paintB3('f0c020')));
    for(let i=1;i<q.length-1;i++)m.tri('white',q[0],q[i],q[i+1],a<0);};
   S([[.035,.015],[.13,.005],[.155,.05],[.13,.075],[.06,.06]]);S([[.105,.06],[.155,.05],[.15,.115],[.115,.13]]);
   S([[.115,.12],[.15,.11],[.185,.165],[.145,.155],[.10,.175]]);S([[.03,.02],[.06,.06],[.045,.085],[.02,.05]]);
  }
 }
 if(m.mid){
  m.part='destination';
  const L=kihaScreens[0];
  m.patch('frost',F,L[0]+.085,L[1]-.085,3.055,3.235,.006,.012,4,1);
  lettering(m,F,'勝川ー枇杷島',(L[0]+L[1])/2,3.165,.47,.082,.010,'rubber');
  if(m.near)lettering(m,F,'KACHIGAWA - BIWAJIMA',(L[0]+L[1])/2,3.088,.42,.026,.010,'rubber');
  m.patch('white',F,L[0]+.205,L[1]-.165,2.83,2.925,.006,.012,3,1,false,paintB3('2f8f7c'));
  lettering(m,F,'ワンマン',(L[0]+L[1])/2+.02,2.877,.29,.066,.010,'porcelain');
  kihaMark(m,F,.87,3.13,.155,.010,true);
 }
}
// TKJ in a flat diamond.
function kihaMark(m,F,u,z,r,d,framed,rev=false){
 const red=paintB3('e2452c');
 if(framed)for(const [k,col] of [[1.12,kihaWhite],[1,red]]){
  const P=[[-1.12*r*k,0],[0,.52*r*k],[1.12*r*k,0],[0,-.52*r*k]].map(([x,y])=>F(u+x,z+y,d+(k===1?.002:0)));
  m.quad('white',...[P[0],P[3],P[2],P[1]].map(p=>point(p,unit(cross(sub(P[3],P[0]),sub(P[2],P[0]))).map(v=>rev?-v:v),col)),rev);
 }
 lettering(m,F,'TKJ',u,z,r*1.5,r*.55,d+.006,'porcelain',rev);
}
function kihaSkirt(m){
 // Open welded frame below the apron, with the brake hoses in front of it.
 m.part='skirt';
 const x=kiha.x-.13,col='frost',tint=paintB3('b9bfc2');
 const bar=(u0,u1,z0,z1)=>{const c=(u0+u1)/2;m.panel('white',0,x-.05*(c/1.3)**2,c,(z0+z1)/2,u1-u0,z1-z0,.004,.05);
  const n=m.faces.length;return n;};
 const from=m.faces.length;
 for(const a of both){
  bar(Math.min(a*1.18,a*1.30),Math.max(a*1.18,a*1.30),.42,.96);
  bar(Math.min(a*.44,a*.54),Math.max(a*.44,a*.54),.42,.96);
  // Lower plate with the clipped outer corner.
  const T=(u,z)=>[x+.026-.05*(u/1.3)**2,u,z],B=(u,z)=>[x-.026-.05*(u/1.3)**2,u,z];
  const P=[[0,.17],[a*1.03,.17],[a*1.27,.34],[a*1.30,.62],[a*1.18,.46],[0,.44]];
  for(const [G,flip] of [[T,a<0],[B,a>0]])for(let i=1;i<P.length-1;i++){
   if(i===3)continue;
   m.tri('white',G(...P[0]),G(...P[i]),G(...P[i+1]),flip);
  }
  for(const [G,flip] of [[T,a<0],[B,a>0]]){m.tri('white',G(a*1.27,.34),G(a*1.30,.62),G(a*1.18,.46),flip);}
  // Side plate running back to the truck.
  m.panel('white',1,x-.33,a*1.285,.62,.62,.50,.02,.03);
 }
 for(let i=from;i<m.faces.length;i++)for(const p of m.faces[i].slice(1,4)){p[6]=tint[0];p[7]=tint[1];p[8]=tint[2];}
 m.box('tar',x-.32,0,.72,.10,2.30,.42);
 coupling(m,kiha.x+.02,.82);
 if(!m.mid)return;
 m.part='hoses';
 const h=x+.05;
 for(const [u,q] of [[-1.04,-1.00],[-.80,-.93]]){
  m.box('rust',h,u,.86,.09,.11,.10);
  m.rod('hub',[h,u,.84],[h+.05,u,.74],.042,8);
  m.path('tar',[[h+.05,u,.74],[h+.09,u,.56],[h+.10,mix(u,q,.5),.36],[h+.09,q-.02,.24],[h+.06,q+.05*(u<-.9?1:-1),.30]],.028,m.L(8,6,4));
 }
 for(const u of [.42,.62]){
  m.box('hub',h,u,.80,.08,.09,.09);
  m.path('tar',[[h+.02,u,.78],[h+.10,u-.04,.62],[h+.11,u-.18,.46],[h+.10,u-.34,.36],[h+.07,u-.50,.34]],.026,m.L(8,6,4));
 }
 if(m.near)for(const u of [-.22,.24])for(let k=0;k<6;k++)m.box('rust',h+.03,u,.70-k*.05,k%2?.012:.03,k%2?.03:.012,.045);
}
function kihaSide(m,a){
 const F=(x,z,d=0)=>[x,a*(kiha.half+d),z],rev=a>0,xe=kiha.x-kiha.bow-kiha.r,eave=kihaTop(kiha.half);
 if(m.near)for(const e of both)for(const x of [5.47,6.57])m.rod('polish',F(e*x,1.28,.034),F(e*x,2.10,.034),.012,8);
 // Six lights between the doors; the crew door stands before the front one.
 const panes=samples(-4.29,4.29,5).map(c=>[c-.60,c+.60,2.04,2.985]);
 const doors=kiha.doors.map(c=>[c-.43,c+.43,1.06,3.09]);
 const crew=[[...kiha.crew,2.02,2.98],[-kiha.crew[1],-kiha.crew[0],2.02,2.98]];
 const quarter=[[7.93,8.22,2.02,2.86],[-8.22,-7.93,2.02,2.86]];
 const holes=[...panes,...doors,...crew,...quarter];
 m.part='coachwork';
 kihaSheet(m,'bright',F,-xe,xe,kiha.base,kiha.shoulder,holes,rev,kihaSteel,[]);
 // Upper strip runs back with the roll of the front.
 m.surface('bright',(q,v)=>F(q*(xe-kiha.lip*(1-sqrt(1-v*v*.999))),mix(kiha.shoulder,eave,v)),samples(-1,1,2),samples(0,1,m.L(5,3,1)),rev,true,kihaSteel);
 const clear=(b,t)=>{const cut=[...doors,...crew.map(([l,r])=>[l-.05,r+.05,1.02,3.05])].filter(h=>h[2]<t&&h[3]>b).sort((p,q)=>p[0]-q[0]);const out=[];let l=.10-xe;for(const h of cut){out.push([l,h[0]-.012]);l=h[1]+.012}out.push([l,xe-.10]);return out};
 // Pressed ribs of the lower panels, each a shallow roll.
 if(m.mid){
  m.part='ribs';
  for(const z of m.near?[1.045,1.10,1.155,1.21,1.265,1.32,1.375,1.43]:[1.07,1.19,1.31,1.43])for(const [l,r] of clear(z-.01,z+.01))
   m.surface('bright',(x,q)=>F(x,z+q*.012,.006*(1-q*q)),[l,r],m.near?[-1,-.4,.4,1]:[-1,0,1],rev,true,kihaSteel);
  if(m.near)for(const z of [1.955,3.055])for(const [l,r] of clear(z-.01,z+.01))
   m.surface('bright',(x,q)=>F(x,z+q*.008,.004*(1-q*q)),[l,r],[-1,0,1],rev,true,kihaSteel);
 }
 m.part='livery';
 const paint=(b,t,tint)=>{for(const [l,r] of clear(b,t))m.patch('white',F,l,r,b,t,.0065,0,1,1,rev,tint)};
 paint(1.535,1.80,kihaOrange);
 for(const e of both)m.patch('white',F,Math.min(e*xe,e*(xe-.10)),Math.max(e*xe,e*(xe-.10)),1.535,1.80,.0065,0,1,1,rev,kihaOrange);paint(1.500,1.530,kihaWhite);
 m.patch('white',F,-xe+.06,xe-.06,3.195,3.285,.0065,0,1,1,rev,kihaOrange);
 // The front colour returns a hand's breadth on to the side.
 for(const e of both)m.patch('white',F,Math.min(e*xe,e*(xe-.10)),Math.max(e*xe,e*(xe-.10)),kiha.base,3.14,.003,0,1,1,rev,kihaWhite);
 m.part='saloon-window';
 for(const [l,r,b,t] of panes){
  kihaPane(m,F,l,r,b,t,.055,'bright',kihaSteel,'polish','clear',rev);
  if(m.mid){m.patch('satin',F,l+.02,r-.02,2.60,2.628,-.012,0,1,1,rev);}
 }
 m.part='crew-window';
 for(const [l,r,b,t] of crew){
  kihaPane(m,F,l,r,b,t,.05,'bright',kihaSteel,'gunmetal','clear',rev);
  if(m.mid){
   // Slam door outline, grab rails and footholds.
   paneReturn(m,F,l-.055,r+.055,1.03,3.07,.03,[['',-.005,.0045],['seam',.003,.0055],['bright',.012,.0045,.02,kihaSteel]],rev,true);
   const e=l>0?1:-1;
   for(const x of [e>0?l-.10:r+.10,e>0?r+.10:l-.10]){
    m.rod('polish',F(x,1.34,.045),F(x,2.52,.045),.014,m.L(8,6,4));
    for(const z of [1.36,2.50])m.rod('polish',F(x,z,0),F(x,z,.045),.012,6);
   }
   m.panel('satin',1,(l+r)/2+.14*e,a*(kiha.half+.012),1.90,.10,.05,.012,.02);
   m.box('gunmetal',(l+r)/2,a*(kiha.half+.02),.62,.36,.10,.03);
  }
 }
 m.part='corner-window';
 for(const [l,r,b,t] of quarter)kihaPane(m,F,l,r,b,t,.045,'bright',kihaSteel,'rubber','clear',rev);
 // Doorway: step well, header and jambs.
 m.part='doorway';
 for(const [l,r,b,t] of doors){
  for(const x of [l,r])m.surface('satin',(d,z)=>F(x,z,d),[-.12,.002],[b,t],(x===l)!==rev);
  m.surface('satin',(x,d)=>F(x,t,d),[l,r],[-.12,.002],!rev);
  m.box('polish',(l+r)/2,a*(kiha.half-.05),b-.012,r-l,.14,.03);
  if(m.mid)paneReturn(m,F,l,r,b,t,.02,[['',-.016,.003],['satin',-.008,.012],['rubber',0,.006]],rev,true);
 }
 if(m.mid){
  m.part='notices';
  for(const e of both){
   const x=e*5.24;
   m.patch('white',F,x-.075,x+.075,2.80,2.965,.007,.01,1,1,rev,paintB3('2f6fc0'));
   kihaMark(m,(u,z,d)=>F(rev?-u:u,z,d),rev?-x:x,2.64,.082,.008,true);
   m.patch('porcelain',F,x-.085,x+.085,2.27,2.49,.007,.012,1,1,rev);
   lettering(m,(u,z,d)=>F(rev?-u:u,z,d),'ワンマン',rev?-x:x,2.43,.13,.034,.011,'tky');
   if(m.near)number(m,(u,z,d)=>F(rev?-u:u,z,d),'11-301',(rev?-1:1)*e*4.15,1.30,.52,.085,.010,'dial');
   m.panel('frost',1,e*8.33,a*(kiha.half+.03),2.55,.10,.15,.02,.05);
  }
 }
 m.part='sills';
 m.box('edge',0,a*(kiha.half-.05),kiha.base-.012,2*xe,.11,.05);
 m.box('satin',0,a*(kiha.half+.012),eave+.006,2*(xe-kiha.lip),.036,.04);
}
function kihaRoof(m){
 m.part='roof';
 const Q=samples(-pi/2,pi/2,m.L(28,16,8)).map(sin),rust=paintB3('8a7c70');
 const end=q=>kiha.x-kihaBack(q*kiha.half)-kiha.lip*(1-sqrt(.001));
 m.surface('white',(k,q)=>[k*end(q),kiha.half*q,kiha.H-crown(abs(q))],[-1,-.97,0,.97,1],Q,false,true,p=>abs(p[0])>8.25?kihaWhite:rust);
 // Drip rails, walkway mats and the lashing eyes.
 if(m.mid)for(const a of both){
  m.rod('ridge',[-8.2,a*1.18,kihaTop(1.18)+.012],[8.2,a*1.18,kihaTop(1.18)+.012],.016,6);
  if(m.near)for(let k=-3;k<4;k++)m.path('hub',[[k*2.2,a*.95,3.58],[k*2.2+.02,a*.95,3.65],[k*2.2+.10,a*.95,3.65],[k*2.2+.12,a*.95,3.58]],.009,5);
 }
 // Cooler, amidships and slightly towards one end: a low white case with grilles.
 m.part='air-unit';
 for(const [x,l] of [[2.35,2.5]]){
  m.box('hub',x,0,kiha.H-.015,l+.12,1.62,.05);
  const R=(k,h)=>profile(l-2*k,1.52-2*k,.09,m.round).map(([u,v])=>[x+u,v,kiha.H+h]);
  m.loft('frost',[R(0,.005),R(0,.16),R(.035,.215),R(.10,.235)],true,false,false);
  if(m.mid)for(const s of both){
   for(const u of [-.75,0,.75])m.panel('grill',1,x+u,s*.765,kiha.H+.10,.56,.11,.015,.012);
   m.rod('tar',[x+s*.62,0,kiha.H+.235],[x+s*.62,0,kiha.H+.25],.36,m.L(28,14,6));
   if(m.near)for(let k=0;k<5;k++)m.rod('steel',[x+s*.62-.34,(k-2)*.13,kiha.H+.256],[x+s*.62+.34,(k-2)*.13,kiha.H+.256],.007,4);
  }
 }
 // Two ventilators, the exhaust stack beside the bulkhead and the aerial.
 for(const x of [-2.2,-4.0]){m.panel('satin',2,x,0,kiha.H+.05,.62,.62,.06,.12,.02);}
 m.rod('gunmetal',[-5.05,.52,3.55],[-5.05,.52,3.84],.085,m.L(16,9,5));m.rod('tar',[-5.05,.52,3.84],[-5.05,.52,3.842],.065,12);
 m.part='roof-gear';
 for(const e of both){
  m.box('hub',e*7.75,.10,kiha.H+.02,.30,.26,.05);
  m.rod('gunmetal',[e*7.75,.10,kiha.H+.03],[e*7.75,.10,kiha.H+.13],.085,m.L(16,8,5),.075);
  m.rod('cast',[e*7.75,.10,kiha.H+.13],[e*7.75,.10,kiha.H+.27],.055,m.L(14,8,5),.048);
  if(m.mid){m.rod('satin',[e*7.30,-.35,kiha.H],[e*7.30,-.35,kiha.H+.09],.05,10);m.rod('polish',[e*7.55,-.55,3.62],[e*8.02,-.55,3.62],.032,10,.06);}
 }
}
function kihaInterior(m){
 const w=kiha.half-.105,f=kiha.floor,cab=6.52,seat=paintB3('3b62a0');
 m.part='saloon-shell';
 m.box('darkfloor',0,0,f-.02,17.0,2*w+.06,.04);
 m.surface('ivory',(x,q)=>[x,q*w,3.32-.10*q*q],[-8.35,8.35],samples(-1,1,m.L(8,4,2)),true,true);
 for(const a of both){
  const G=(x,z)=>[x,a*w,z],holes=[...samples(-4.29,4.29,5).map(c=>[c-.62,c+.62,2.02,3.0]),...kiha.doors.map(c=>[c-.44,c+.44,1.0,3.10]),
   ...both.map(e=>e>0?[kiha.crew[0]-.01,kiha.crew[1]+.01,2.0,3.0]:[-kiha.crew[1]-.01,-kiha.crew[0]+.01,2.0,3.0]),...both.map(e=>e>0?[7.92,8.23,2.0,2.88]:[-8.23,-7.92,2.0,2.88])];
  kihaSheet(m,'ivory',G,-8.42,8.42,f-.02,3.24,holes,a<0);
  if(!m.mid)continue;
  // Reveals between the outer skin and the lining.
  for(const [l,r,b,t] of holes){if(b<1.5)continue;
   for(const x of [l,r])m.surface('ivory',(d,z)=>[x,a*(w+d),z],[0,.085],[b,t],(x===l)===(a>0));
   m.surface('ivory',(x,d)=>[x,a*(w+d),b],[l,r],[0,.085],a<0);
  }
  m.rod('polish',[-5.3,a*.86,2.86],[5.3,a*.86,2.86],.016,m.L(8,6,4));
  m.box('ivory',0,a*(w-.13),3.05,10.4,.26,.03);
 }
 // Facing bays on both sides, longitudinal seats beside the doors.
 m.part='seats';
 const cushion=(x,y,l,d,h)=>{const i=m.faces.length;m.panel('white',2,x,y,f+h,l,d,.05,.12,.02);tintFrom(i)};
 const tintFrom=i=>{for(;i<m.faces.length;i++){m.faces[i][0]='upholstery';for(const p of m.faces[i].slice(1,4)){p[6]=seat[0]*2;p[7]=seat[1]*2;p[8]=seat[2]*1.6}}};
 for(const a of both)for(const c of samples(-2.55,2.55,3)){
  for(const e of both){
   cushion(c+e*.44,a*.80,.44,.88,.40);
   const i=m.faces.length;m.panel('white',0,c+e*.70,a*.80,f+.80,.88,.72,.06,.10,.02);tintFrom(i);
   if(m.near)m.panel('porcelain',0,c+e*.70-e*.056,a*.80,f+1.09,.80,.13,.02,.006);
  }
 }
 for(const a of both)for(const e of both){
  cushion(e*4.55,a*.98,1.45,.46,.40);
  const i=m.faces.length;m.panel('white',1,e*4.55,a*1.20,f+.72,1.45,.52,.05,.08,.02);tintFrom(i);
  if(m.mid)m.rod('polish',[e*5.36,a*.80,f],[e*5.36,a*.80,3.26],.017,m.L(8,6,4));
 }
 if(m.mid)for(const x of samples(-5.2,5.2,6))m.box('led',x,0,3.285,1.1,.16,.02);
 m.part='cab-bulkhead';
 for(const e of both){
  const B=(y,z)=>[e*cab,y,z];
  for(const flip of m.mid?[false,true]:[false])kihaSheet(m,'ivory',(y,z)=>[e*(cab+(flip?.03:0)),y,z],-w,w,f,3.30,[[-.36,.36,f-.1,2.95],[.50,1.10,1.95,2.85],[-1.10,-.50,1.95,2.85]],(e>0)===!flip);
  m.box('gunmetal',e*(cab+.35),e*.82,f+.45,.42,.44,.10);m.box('gunmetal',e*(cab+.18),e*.82,f+.78,.09,.42,.60);
  m.rod('steel',[e*(cab+.35),e*.82,f],[e*(cab+.35),e*.82,f+.42],.05,8);
 }
}
// Inside of the cab front: lining with the same three openings.
function kihaCab(m){
 m.part='cab-lining';
 const w=kiha.half-.09,I=(u,z)=>{const p=kihaF(u,Math.min(z,3.34),0);return [p[0]-.095,u*.94,z]};
 const holes=[...kihaScreens.map(([l,r,b,t])=>[l-.012,r+.012,b-.012,3.4]),[-.245,.245,1.87,2.845]].map(([l,r,b,t])=>[l/.94,r/.94,b,t]);
 kihaSheet(m,'liner',I,-w/.94,w/.94,kiha.floor,3.40,holes,true,null,samples(-w,w,m.L(14,8,4)));
 for(const [l,r,b,t] of kihaScreens){
  for(const u of [l,r])m.surface('rubber',(d,z)=>{const p=kihaF(u,Math.min(z,3.34));return [p[0]+d,u+(u===l?-.006:.006),z]},[-.10,-.018],[b,3.40],(u===l));
  m.surface('rubber',(u,d)=>{const p=kihaF(u,b);return [p[0]+d,u,b-.006]},[l,r],[-.10,-.018],true);
 }
}
function kihaUnder(m){
 m.part='underframe';
 m.box('well',0,0,.90,16.9,1.75,.15);m.box('under',0,0,.965,17.0,2.5,.05);
 truck(m,{localStock:true},6.0,true);truck(m,{localStock:true},-6.0,false);
 m.part='floor-equipment';
 // Horizontal engine and transmission, silencer, radiator, fuel and air tanks.
 m.panel('gunmetal',1,-.55,.40,.60,2.05,.50,.05,.86,.03);
 m.box('hub',-.55,.90,.60,1.80,.16,.36);
 m.rod('cast',[.55,.30,.60],[1.28,.30,.60],.30,m.L(20,12,6),.22);
 m.rod('steel',[1.28,.30,.60],[4.9,.12,.50],.055,8);
 if(m.mid){
  for(let k=0;k<6;k++){m.rod('cast',[-1.35+k*.30,.94,.62],[-1.35+k*.30,1.05,.62],.085,m.L(14,8,5));if(m.near)m.path('wire',[[-1.35+k*.30,1.05,.66],[-1.32+k*.30,1.10,.76],[-1.28+k*.30,1.06,.86]],.011,5);}
  m.rod('rust',[-1.6,1.10,.80],[.5,1.10,.80],.052,m.L(12,8,5));
 }
 m.rod('rust',[2.0,-.86,.62],[3.3,-.86,.62],.205,m.L(20,12,6));
 m.path('rust',[[.5,1.10,.80],[1.4,.5,.82],[2.0,-.86,.62]],.05,m.L(10,6,4));
 m.box('factory',-2.75,.72,.62,1.45,.86,.56);
 if(m.mid){m.box('tar',-2.75,1.155,.62,1.30,.02,.46);for(let k=0;k<m.L(15,7,0);k++)m.box('hub',-3.34+k*(m.near?.084:.18),1.17,.62,.018,.02,.46);}
 equipment(m,1,2.2,1.15,'batt',true);equipment(m,1,3.55,1.2,'aux',true);equipment(m,1,-3.95,.7,'valve',true);
 equipment(m,-1,-3.3,1.4,'tank',true);equipment(m,-1,-1.75,1.3,'default',true);equipment(m,-1,-.25,1.3,'aux',true);equipment(m,-1,1.15,.9,'valve',true);
 if(m.mid)for(const a of both)for(const e of both){
  // Steps under every doorway and the lifeguards before the wheels.
  m.box('steel',e*6.02,a*1.24,.63,.82,.20,.03);
  for(const u of [-.38,.38])m.rod('steel',[e*6.02+u,a*1.30,.63],[e*6.02+u,a*1.30,.94],.016,6);
  m.box('steel',e*7.75,a*.76,.34,.05,.14,.42);
 }
}
function kihaCar(m){
 for(const a of both)kihaSide(m,a);
 kihaRoof(m);kihaUnder(m);kihaInterior(m);
 for(const sign of both){
  const n=new Mesh(m.lod);
  kihaFace(n,sign<0);kihaSkirt(n);
  if(m.mid)kihaCab(n);
  for(const a of both)kihaMirror(n,a);
  m.add(n,0,0,0,sign);
 }
}
// One sliding leaf with a tall light. Outer skin at Y=0, facing +Y.
function kihaLeaf(m){
 const F=(x,z,d=0)=>[x,-.034+d,z],w=.445,b=1.075,t=3.085,p=[-.175,.175,1.90,2.93];
 m.part='door-leaf';
 kihaSheet(m,'bright',F,-w,w,b,t,[p],true,kihaSteel);
 m.part='door-window';
 kihaPane(m,F,...p,.05,'bright',kihaSteel,'rubber','clear',true);
 m.part='door-leaf';
 kihaSheet(m,'ivory',(x,z)=>[x,-.072,z],-w,w,b,t,[[p[0]-.01,p[1]+.01,p[2]-.01,p[3]+.01]],false);
 m.patch('white',F,-w+.004,w-.004,1.535,1.80,.002,0,1,1,true,kihaOrange);
 m.patch('white',F,-w+.004,w-.004,1.500,1.530,.002,0,1,1,true,kihaWhite);
 if(m.mid){
  for(const x of [-w,w])m.box('rubber',x,-.053,(b+t)/2,.018,.036,t-b);
  m.panel('satin',1,.30,-.028,2.05,.06,.20,.02,.012);
 }
}
