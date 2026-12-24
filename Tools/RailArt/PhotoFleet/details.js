function lens(m,F,u,z,r,base,lit='led',shape=1){
 const n=m.L(24,12,7);
 const ring=(d,w)=>samples(0,tau,n).slice(0,-1).map(a=>F(u+cos(a)*r*w,z+sin(a)*r*w*shape,base+r*d));
 const bright=lit==='led'||lit==='beam'||lit==='warm'||lit==='tail';
 m.loft('seal',[ring(-.13,1.178),ring(.02,1.145)],false,false,true);
 if(m.mid){
  m.loft('mirror',[ring(.022,1.15),ring(.108,1.02),ring(.076,.94)],false,false,true);
  m.loft(bright?'halo':'liner',[ring(.076,.94),ring(-.076,.76)],false,false,true);
 }
 const rr=m.mid?.82:1;
 m.loft(lit,[ring(.016,rr),ring(.125,rr*.74),ring(.162,rr*.43)],true,false,true);
 if(m.near){
  m.loft(bright&&lit!=='tail'?'beam':lit,[ring(.16,.44),ring(.18,.32)],true,false,true);
  const line=samples(.31,2.67,9).map(a=>F(u+r*.67*cos(a),z+shape*r*.68*sin(a),base+.178*r));
  m.path(m.localNose&&lit==='tail'?'tail':bright?'led':'edge',line,r*.029,4);
 }
}
function lineOn(m,F,uvs,base,r,mat='seal',n=5){
 m.path(mat,uvs.map(([a,b])=>F(a,b,base)),r,n);
}
function washer(m,F,u,z,d,r=.021,mat='polish'){
 m.rod(mat,F(u,z,d),F(u,z,d+.012),r,m.L(8,6,4));
}
function wiper(m,F,base,mid,tip,d=.055,pair=true){
 if(!m.mid)return;
 const [a,b]=base,[c,e]=mid,[f,g]=tip;
 const end=[c-(f-c)*.34,e-(g-e)*.34];
 const strip=[end,mid,[(c+f)/2,(e+g)/2],tip];
 washer(m,F,a,b,d-.025,.039,'rubber2');
 lineOn(m,F,strip,d,.0145,'seal',5);
 lineOn(m,F,[base,mid],d+.018,.0125,'rubber',6);
 if(!m.near)return;
 if(pair)lineOn(m,F,[[a+.038,b],[c+.013,e+.026]],d+.012,.0075,'seam',5);
 const top=strip.map(([u,z])=>[u,z+.013]);
 lineOn(m,F,top,d+.011,.004,'steel',4);
 washer(m,F,a,b,d+.015,.021,'gunmetal');
 washer(m,F,c,e,d+.015,.016,'steel');
}
function keyhole(m,F,u,z,d,light=false){
 if(!m.mid)return;
 m.patch(light?'edge':'seal',F,u-.025,u+.025,z-.052,z+.052,d,.02,1,1);
 m.patch(light?'tin':'steel',F,u-.016,u+.016,z-.046,z+.046,d+.003,.012,1,1);
 if(m.near)washer(m,F,u,z+.025,d+.003,.009,'tar');
}
function coupling(m,x,z,hf=false,back=false){
 const was=m.part; m.part='coupler';
 const depth=hf?.42:.36;
 m.box('well',x-.554,0,z,.53,.74,.39);
 m.panel('gunmetal',0,x-depth,0,z,.623,.307,.065,.235,.018);
 m.rod('tar',[x-.5,0,z],[x-.141,0,z],.164,m.L(14,8,5));
 m.panel('steel',0,x-.107,0,z,.382,.273,.023,.203,.012);
 m.panel('bogie',0,x-.017,0,z,.386,.256,.028,.025,.008);
 m.box('well',x-.002,.061,z,.009,.145,.132);
 // Tapered tongue beside the socket, the face of a tight-lock coupler.
 if(m.mid)m.loft('steel',[[-.012,.139],[.0,.136],[.047,.094],[.052,.082]].map(([d,w])=>
  profile(w,w,.016,m.round).map(([u,v])=>[x+d,-.086+u,z+v])),true);
 else m.panel('steel',0,x+.012,-.086,z,.126,.127,.02,.032,.009);
 if(m.mid){
  m.rod('well',[x+.05,-.086,z],[x+.0545,-.086,z],.021,8);
  // Lock handle on the side and the two air pipes under the face.
  m.path('tyre',[[x-.17,.2,z+.02],[x-.17,.262,z+.02],[x-.08,.31,z-.01],[x-.03,.31,z-.055]],.013,m.L(7,5,4));
  if(!hf)for(const a of both){
   m.rod('cast',[x-.12,a*.066,z-.152],[x-.004,a*.066,z-.152],.031,m.sides);
   m.rod('brass',[x-.006,a*.066,z-.152],[x+.004,a*.066,z-.152],.022,m.sides);
  }
  for(const s of both){
   m.rod('cast',[x-.43,s*.306,z-.036],[x-.392,s*.306,z-.036],.055,8);
   m.box('gunmetal',x-.294,s*.207,z,.082,.057,.35);
   if(hf){
    m.panel('gunmetal',0,x-.12,0,z+s*.216,.489,.14,.022,.198,.006);
    m.panel('satin',0,x-.017,0,z+s*.216,.462,.122,.014,.028,.006);
    m.box('cast',x,0,z+s*.21,.011,.398,.049);
   }
   if(!m.near)continue;
   for(const t of both){
    const y=t*.153,zc=z+s*.087;
    m.rod('cast',[x-.014,y,zc],[x+.002,y,zc],.016,6);
    if(hf)m.rod('steel',[x-.012,t*.209,z+s*.211],[x+.004,t*.209,z+s*.211],.009,6);
   }
   m.path('tar',[[x-.25,s*.337,z+.068],[x-.185,s*.347,z-.119],[x-.278,s*.383,z-.273],[x-.558,s*.49,z-.24],[x-.678,s*.51,z-.065]],.019);
   m.rod('wire',[x-.25,s*.337,z+.068],[x-.231,s*.339,z+.006],.027,8);
   m.box('edge',x-.23,s*.187,z+.164,.194,.026,.036);
  }
 }
 m.part=was;
}
function ringPanel(m,F,u,z,w,h,r,d,face='windscreen',th=.024,rev=false,nx=5,ny=3){
 const layer=(t,delta,col)=>m.patch(col,F,u-w/2+t,u+w/2-t,z-h/2+t,z+h/2-t,d+delta,Math.max(r-t,.006),nx,ny,rev);
 layer(0,0,'seal');
 if(m.near)layer(th*.44,.0025,'rubber2');
 layer(th,.005,face);
}
function topBeacon(m,x,z,y=0,style=0){
 m.panel('steel',2,x,y,z+.027,.265,.165,.024,.055);
 m.panel('cast',2,x,y,z+.063,.18,.103,.019,.04);
 if(style===1){
  m.panel('rubber',1,x,y,z+.135,.119,.165,.036,.076,.009);
 }else{
  m.rod('rubber',[x,y,z+.06],[x,y,z+.133],.042,8);
  m.rod('gunmetal',[x,y,z+.108],[x,y,z+.28],.024,6,.019);
 }
}
