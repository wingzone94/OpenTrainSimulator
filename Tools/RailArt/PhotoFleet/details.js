// Near-model lamp. A clear lamp is a reflector bowl with its bulb at the bottom;
// a coloured one is a moulded lens with concentric ridges. The bowl stays
// in front of the plate that carries the lamp: several fronts add one just below.
function clearLamp(lit){return ['led','beam','warm','marker'].includes(lit)}
function nearLens(m,F,u,z,r,base,lit,shape){
 const n=r>.05?32:24;
 const ring=(d,w)=>samples(0,tau,n).slice(0,-1).map(a=>F(u+cos(a)*r*w,z+sin(a)*r*w*shape,base+d));
 m.loft('seal',[ring(-.13*r,1.178),ring(.02*r,1.145)],false,false,true);
 const rim=[[.022,1.15],[.130,1.115],[.185,1.055],[.180,.995],[.150,.965]].map(([d,w])=>ring(d*r,w));
 m.loft('mirror',rim,false,false,true);
 if(clearLamp(lit)){
  const on=lit!=='marker';
  m.loft('mirror',[ring(.150*r,.965),ring(.105*r,.90)],false,false,true);
  m.loft(on?'halo':'mirror',[[.105,.90],[.055,.72],[.030,.52],[.022,.34]].map(([d,w])=>ring(d*r,w)),false,false,true);
  m.loft(on&&lit!=='led'?'beam':lit,[[.022,.46],[.090,.44],[.135,.33],[.160,.16]].map(([d,w])=>ring(d*r,w)),true,false,true);
  return;
 }
 const dome=w=>.055+.115*(1-w*w);
 const steps=[[.965,0]];
 for(const w of [.80,.62,.44])steps.push([w+.02,.0],[w,-.022]);
 steps.push([.26,0]);
 m.loft(lit,steps.map(([w,d])=>ring((dome(w)+d)*r,w)),true,false,false);
}
function lens(m,F,u,z,r,base,lit='led',shape=1){
 if(m.near)return nearLens(m,F,u,z,r,base,lit,shape);
 const n=m.L(0,12,7);
 const ring=(d,w)=>samples(0,tau,n).slice(0,-1).map(a=>F(u+cos(a)*r*w,z+sin(a)*r*w*shape,base+r*d));
 const bright=lit==='led'||lit==='beam'||lit==='warm'||lit==='tail';
 m.loft('seal',[ring(-.13,1.178),ring(.02,1.145)],false,false,true);
 if(m.mid){
  m.loft('mirror',[ring(.022,1.15),ring(.108,1.02),ring(.076,.94)],false,false,true);
  m.loft(bright?'halo':'liner',[ring(.076,.94),ring(-.076,.76)],false,false,true);
 }
 const rr=m.mid?.82:1;
 m.loft(lit,[ring(.016,rr),ring(.125,rr*.74),ring(.162,rr*.43)],true,false,true);
}
function lineOn(m,F,uvs,base,r,mat='seal',n=5){
 m.path(mat,uvs.map(([a,b])=>F(a,b,base)),r,n);
}
function washer(m,F,u,z,d,r=.021,mat='polish'){
 m.rod(mat,F(u,z,d),F(u,z,d+.012),r,m.L(r<.012?8:14,6,4));
}
function ledCluster(m,F,u,z,w,h,d,lit='led',cols=4,rows=2){
 if(!m.near)return;
 const cw=w/(cols+.4),ch=h/(rows+.4),rx=cw*.30,rz=ch*.30;
 const on=lit==='led'||lit==='beam'||lit==='warm'||lit==='tail';
 const dotMat=lit==='tail'?'tail':on?lit:'unlit';
 for(let r=0;r<rows;r++)for(let c=0;c<cols;c++){
  const cu=u+(c-(cols-1)*.5)*cw,cz=z+(r-(rows-1)*.5)*ch;
  m.patch(dotMat,F,cu-rx,cu+rx,cz-rz,cz+rz,d+.005,Math.min(rx,rz)*.6,2,1);
 }
}
// Recessed rounded lamp bezel with 4 corner micro-screws (LOD0 detail).
function lampCase(m,F,o){
 const {u=0,z=1.5,w=.44,h=.18,d=.022,r=.036,frame='edge',screws=true}=o;
 m.part='lamps';
 m.patch(frame,F,u-w*.5-.020,u+w*.5+.020,z-h*.5-.020,z+h*.5+.020,d,r+.012,9,4);
 m.patch('seal',F,u-w*.5,u+w*.5,z-h*.5,z+h*.5,d+.008,r,9,4);
 m.patch('obsidian',F,u-w*.5+.012,u+w*.5-.012,z-h*.5+.012,z+h*.5-.012,d+.014,Math.max(.008,r-.010),9,4);
 if(m.near&&screws){
  const su=w*.5+.007,sz=h*.5+.007;
  for(const a of both)for(const b of both)washer(m,F,u+a*(su-r*.38),z+b*(sz-r*.38),d+.004,.0065,'cast');
 }
}
// Thin crisp shadow seam along a front panel or livery step (LOD0 detail).
function panelSeam(m,F,l,r,b,t,d=.014,rad=.012){
 if(!m.near)return;
 m.patch('well',F,l-.006,r+.006,b-.006,t+.006,d,rad,8,4);
}
function wiper(m,F,base,mid,tip,d=.055,pair=true,hi=false){
 if(!m.mid)return;
 const [a,b]=base,[c,e]=mid,[f,g]=tip;
 const end=[c-(f-c)*.34,e-(g-e)*.34];
 const strip=[end,mid,[(c+f)/2,(e+g)/2],tip];
 if(m.near&&hi){
  // Floating articulated wiper: raised pivot shaft, arched arm clear of glass,
  // distinct knuckle joint, metal blade carrier and rubber squeegee lip.
  const arch=[(a+c)*.5,(b+e)*.5];
  washer(m,F,a,b,d-.018,.034,'rubber2');
  m.rod('gunmetal',F(a,b,d-.010),F(a,b,d+.038),.016,8);
  washer(m,F,a,b,d+.034,.020,'cast');
  m.path('rubber',[F(a,b,d+.036),F(arch[0],arch[1],d+.046),F(c,e,d+.032)],.011,6);
  if(pair)m.path('seam',[F(a+.034,b,d+.026),F(arch[0]+.022,arch[1]+.012,d+.036),F(c+.012,e+.022,d+.024)],.0065,5);
  // Knuckle joint connecting floating arm down to blade carrier.
  m.rod('steel',F(c,e,d+.033),F(c,e,d+.017),.012,6);
  washer(m,F,c,e,d+.031,.015,'steel');
  // Blade carrier spine (floating 18mm off glass) and rubber lip (6mm off glass).
  lineOn(m,F,strip,d+.018,.0085,'gunmetal',5);
  lineOn(m,F,strip,d+.006,.0095,'seal',5);
  for(const pt of [end,tip])m.rod('steel',F(pt[0],pt[1],d+.018),F(pt[0],pt[1],d+.007),.005,4);
  return;
 }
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
function coupling(m,x,z,hf=false,back=false,hi=false){
 const was=m.part; m.part='coupler';
 const co=hi&&typeof hi==='object'?hi:{};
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
  if(m.near&&hi){
   // Upper & lower jaw reinforcing plates, mounting bolts, subtle rust wear, and air/electric cocks.
   for(const sg of both){
    m.panel(co.rust!==false?'rust':'cast',2,x-.115,0,z+sg*.146,.22,.395,.018,.024,.005);
    for(const by of [-.145,0,.145])m.rod('steel',[x-.115,by,z+sg*.155],[x-.115,by,z+sg*.169],.013,6);
   }
   if(co.rust!==false)m.rod('rust',[x-.33,0,z],[x-.21,0,z],.170,12);
   if(co.pipes!==false){
    for(const a of both){
     // Side air brake cock + hanging flexible air pipe + coupler head.
     m.rod('cast',[x-.24,a*.28,z-.10],[x-.10,a*.28,z-.10],.028,8);
     m.rod('brass',[x-.15,a*.28,z-.10],[x-.15,a*.33,z-.05],.012,6);
     m.path('tar',[[x-.11,a*.28,z-.10],[x-.08,a*.31,z-.25],[x-.15,a*.29,z-.37],[x-.24,a*.24,z-.35]],.020,6);
     m.rod('rust',[x-.23,a*.24,z-.35],[x-.28,a*.22,z-.34],.026,6);
    }
   }
   if(co.electric){
    // Compact electric plug/receptacle beside the coupler when confirmed on the prototype.
    const ea=co.electricSide||1;
    m.panel('gunmetal',0,x-.16,ea*.35,z-.02,.10,.11,.016,.09,.005);
    m.rod('steel',[x-.11,ea*.35,z-.02],[x-.08,ea*.35,z-.02],.028,8);
   }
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
