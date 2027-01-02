function crewBay(m,s,a,back=false){
 const x=s.crew,W=s.half,F=flank(s,a),rev=a>0,J=s.join;
 const l=s.design==='egg'?.612:s.longCab?.652:.628;
 const border=x-l/2;
 m.part='cab-door';
 const T=(mat,left,right,b,t,d,r=0,n=1)=>m.patch(mat,F,left,right,b,t,d,r,1,n,rev);
 const nav=s.design==='naval',blue=s.top==='sblue',eg=s.design==='egg';
 const old=s.design==='three'&&!s.renewed;
 const mat=nav?'night':old?'bright':'inox';
 T('seam',border-.027,x+l/2+.022,1.048,3.119,.008,.027,4);
 T(nav?'nightTrim':'polish',border-.009,x+l/2+.009,1.074,3.105,.012,.023,4);
 T('rubber',border,x+l/2,1.092,3.091,.016,.021,4);
 T(mat,border+.015,x+l/2-.015,1.116,3.064,.021,.014,4);
 if(eg||s.renewed){
  const bend=eg?
   [[7.118,3.184],[7.30,3.172],[7.50,3.133],[7.66,3.055],[7.78,2.959],[7.89,2.804],[8.02,2.592],[8.22,2.25],[8.38,1.98],[8.56,1.68],[8.76,1.37],[J,1.128]]:
   [[7.681,3.176],[7.806,3.14],[7.907,3.104],[8.011,3.011],[8.122,2.881],[8.24,2.625],[8.462,2.024],[8.63,1.674],[8.84,1.242],[J,1.098]];
  const paint=eg?'meguro':s.hue||'renew';
  const left=[],right=[];
  for(let j=0;j<bend.length;j++){
   const v=bend[j],p=bend[Math.max(j-1,0)],q=bend[Math.min(j+1,bend.length-1)];
   const dx=q[0]-p[0],dy=q[1]-p[1],k=(eg?.041:.052)/Math.hypot(dx,dy);
   const a=j===0||j===bend.length-1?0:-dy*k,b=j===0||j===bend.length-1?(eg?.041:.052):dx*k;
   left.push(F(v[0]-a,v[1]-b,.027));right.push(F(v[0]+a,v[1]+b,.027));
  }
  m.grid(paint,[left,right],rev,true);
  if(s.renewed){
   const vars=[1.016,1.21,1.54,1.88,2.025,2.557,2.917,3.122];
   // The line colour hangs on the curve and thins out towards the nose.
   const curve=z=>at(z,bend.slice().reverse().flatMap(([x,y])=>[y,x]))-.025;
   m.surface('gleam',(p,z)=>F(mix(curve(z),J,p),z,.029),m.near?[0,.08,.18,.32,.5,.75,1]:[0,.5,1],vars,rev,true,p=>linColour(s.hue||'renew','white',smooth((p[2]-1.321)/1.14)*(m.near?smooth((p[0]-curve(p[2])-.05)/.36):1)));
  }
 }else if(s.design==='five'){
  T(s.top,7.79,7.813,3.124,3.249,.012);
  m.surface(s.top,(v,z)=>F(mix(8.118,7.735,map(z,1.214,3.248))+.117*v,z,.013),[0,1],[1.214,1.885,3.248],rev);
  T(s.top,8.115,J,1.214,1.338,.026);
  m.surface('tky',(v,z)=>F(mix(7.995,7.668,map(z,1.467,2.992))+.093*v,z,.013),[0,1],[1.467,1.885,2.992],rev);
 }else if(blue){
  T('sblue',border-.032,J,3.107,3.29,.008);
  // 11002: the orange line ends in a tip half way to the nose. Elsewhere it stops behind the door.
  if(s.longCab)T('sorange',x+l/2+.06,J-.21,s.base+.104,s.base+.199,.026,m.near?.045:0);
 }
 T(nav?'nightTrim':'edge',x-.214,x+.214,2.015,3.014,.032,.058);
 T('rubber',x-.196,x+.196,2.037,2.991,.035,.053);
 T('sea',x-.178,x+.178,2.059,2.966,.039,.044);
 if(m.mid){
  T('steel',x-.179,x+.179,2.641,2.677,.043);
  T('tin',x-.178,x+.178,2.642,2.654,.046);
  T('rubber',border+.016,border+.032,1.139,3.065,.042);
  T('rubber',x+l/2-.035,x+l/2-.018,1.139,3.065,.042);
  m.box('gunmetal',x,a*(radiusAt(s,1.105)+.024),1.106,l,.1,.062);
  const handle=F(x-.198,1.874,.065);
  m.rod('polish',add(handle,[-.076,0,0]),add(handle,[.077,0,0]),.014,7);
  m.rod('satin',F(x-.139,1.874,.021),F(x-.139,1.874,.073),.026,7);
  if(m.near){
   T('polish',x-.149,x+.149,1.227,1.318,.041,.01);
   T('edge',x-.136,x+.136,1.238,1.297,.044,.009);
   for(const z of [1.349,1.946,2.916])
    m.rod('tin',F(x+l/2-.018,z,.058),F(x+l/2-.018,z+.079,.058),.013,5);
   for(const i of [-1,1]){
    const p=F(x+i*.321,1.127,.048);
    m.path('polish',[p,F(x+i*.329,1.12,.119),F(x+i*.329,1.024,.119),F(x+i*.321,1.015,.032)],.012);
   }
  }
 }

}
function sideMark(m,s,back){
 if(!m.mid)return;
 for(const a of both){
  const F=flank(s,a),rev=a>0;
  const G=(p,z,d)=>F(-a*p,z,d);
  const cab=s.doors[3]-.994;
  const num=back?s.tail:s.head;
  if(s.design==='egg'){
   const q=cab-.104;
   m.rod('satin',F(q,2.817,.002),F(q,2.817,.029),.176,18);
   m.rod('tky',F(q,2.817,.03),F(q,2.817,.044),.128,20);
   if(m.near)lettering(m,G,'TOKYU',-a*q,2.817,.207,.048,.051,'white');
   number(m,G,num,-a*(s.doors[0]+1.06),1.697,.346,.116,.014,'shade');
  }else{
   number(m,G,num,-a*cab,s.design==='three'?2.823:2.74,num.length===4?.375:.418,.12,.014,s.body==='night'?'tin':'shade',false,0,.123);
  }
 }
}
