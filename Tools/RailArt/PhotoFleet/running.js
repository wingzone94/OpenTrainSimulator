// Wheel treads straddle the rail heads. Keep heavy equipment inside the gauge,
// and group repetitive fasteners into the near model only.
function truck(m,s,x,motor){
 const hf=s.design==='hokuriku',nav=s.design==='naval';
 const pitch=hf?1.05:s.design==='wedge'?1.1:1.05;
 const R=hf?.43:.43, base=nav?'gunmetal':'bogie';
 const n=m.L(24,12,8);
 m.part='truck';
 m.box('well',x,0,.736,2.94,1.861,.272);
 m.box('tar',x,0,.612,.447,2.236,.311);
 for(const sign of both){
  const ax=x+sign*pitch;
  m.rod('wheel',[ax,-1.125,R],[ax,1.125,R],.104,m.L(10,7,5));
  for(const a of both){
   m.part='wheels';
   const hub=(mat,start,end,r,segs=n,rb=r,cap=true)=>{
    const p=[ax,a*start,R],q=[ax,a*end,R];
    m.rod(mat,p,q,r,segs,rb,cap);
   };
   hub('wheel',.474,.61,R);
   if(m.mid){
    hub('tyre',.477,.605,R+.001,n,R-.005,false);
    hub('wheel',.467,.485,R+.017,n,R+.01);
    hub('hub',.611,.632,R*.804,n,R*.681);
    hub('under',.632,.664,R*.65,m.L(18,10,6),R*.608);
    hub('wheel',.664,.705,R*.344,m.L(16,9,6));
    if(m.near){
     hub('steel',.315,.35,.297,16);
     hub('hub',.197,.292,.25,16);
     for(let j=0;j<6;j++){
      const t=j*pi/3;
      m.rod('bogie',[ax+.189*cos(t),a*.662,R+.189*sin(t)],[ax+.189*cos(t),a*.674,R+.189*sin(t)],.027,6);
     }
    }
   }
   m.part='axlebox';
   if(m.mid){
    m.panel(base,1,ax,a*.987,.446,.378,.31,.109,.343,.017,m.L(3,2,1));
    hub('hub',1.112,1.19,.146,12);
    hub('gunmetal',1.194,1.221,.121,12);
    hub('steel',1.221,1.227,.079,9);
    m.box('wheel',ax,a*.973,.759,.427,.329,.108);
    m.rod('rubber',[ax,a*.974,.599],[ax,a*.974,.725],.128,9);
    if(m.near){
     for(let j=0;j<4;j++)m.rod('hub',[ax,a*.974,.61+.031*j],[ax,a*.974,.629+.031*j],.146,10);
     for(let j=0;j<5;j++){
      const t=j*tau/5;
      m.rod('cast',[ax+.096*cos(t),a*1.218,R+.097*sin(t)],[ax+.096*cos(t),a*1.24,R+.097*sin(t)],.015,6);
     }
     m.rod('tar',[ax+.058*sign,a*.988,.36],[ax+.322*sign,a*.916,.596],.042,8);
     m.path('rubber',[[ax,a*1.24,.429],[ax+sign*.216,a*1.237,.374],[ax+sign*.316,a*1.21,.519],[ax+sign*.31,a*1.179,.768],[ax+sign*.121,a*1.09,.858]],.014,6);
    }
   }
  }
  if(motor)m.rod('gunmetal',[ax-sign*.34,-.461,.547],[ax-sign*.34,.461,.547],.222,10);
 }
 for(const a of both){
  m.part='suspension';
  const v=a*1.021;
  m.panel(base,1,x,v,.672,2.841,.181,.047,.212,.012,m.L(2,1,1));
  if(!m.mid){
   m.box('tar',x,v,.798,2.038,.323,.204);
   continue;
  }
  // Cast fork and spring cradle.
  for(const b of both){
   const x0=x+b*.063,x1=x+b*.69,x2=x+b*.979;
   m.loft('hub',[.944,1.15].map(p=>[[x0,a*p,.415],[x1,a*p,.421],[x2,a*p,.666],[x1,a*p,.734],[x0,a*p,.602]]),true,a===b);
   m.rod('steel',[x+b*.347,a*1.152,.472],[x+b*.803,a*1.14,.68],.042,7);
   m.rod('cast',[x+b*.428,a*1.161,.526],[x+b*.567,a*1.159,.586],.054,7);
   if(m.near){
    m.panel('bogie',1,x+b*.494,a*1.167,.526,.145,.125,.025,.037);
    m.rod('hub',[x+b*.477,a*1.174,.528],[x+b*.477,a*1.211,.528],.038,8);
    m.box('steel',x+b*1.399,v,.64,.117,.34,.341);
    m.box('rubber',x+b*1.464,v,.58,.042,.253,.181);
   }
  }
  const p=a*.941;
  m.rod('wheel',[x,p,.568],[x,p,.655],.293,12);
  m.rod('tar',[x,p,.657],[x,p,.883],.289,12);
  m.rod('wheel',[x,p,.888],[x,p,.944],.324,12);
  if(!m.near)continue;
  m.rod('rubber2',[x,p,.705],[x,p,.764],.307,14);
  m.rod('tar',[x,p,.776],[x,p,.858],.322,14);
  m.path('wire',[[x-.651,a*1.139,.65],[x-.628,a*1.198,.697],[x-.331,a*1.203,.751],[x-.276,a*1.228,.879],[x+.379,a*1.229,.883],[x+.452,a*1.183,.748]],.013);
  m.path('tar',[[x+.933,a*1.23,.444],[x+.71,a*1.244,.301],[x+.578,a*1.239,.302],[x+.45,a*1.182,.544]],.015);
  m.rod('steel',[x,a*1.257,.677],[x,a*1.289,.919],.029,8);
  for(const z of [.69,.883])m.rod('cast',[x,a*1.244,z],[x,a*1.331,z],.049,8);
 }
}
function cabinet(m,a,x,length,height,width,tone,vent,lv=0){
 const h=height,z=.928-h*.5-lv,y=a*(1.164-width/2);
 const front=a*1.164;
 m.box(tone,x,y,z,length,width,h);
 if(!m.mid)return;
 m.box('under',x,a*(1.14-width/2),z+h*.5,length-.026,width-.031,.032);
 const leaf=length>1.27?2:1,seg=length/leaf;
 for(let j=0;j<leaf;j++){
  const X=x-length/2+(j+.5)*seg;
  m.panel('gunmetal',1,X,front,z,seg-.041,h-.037,.018,.026,0,1);
  m.panel(tone,1,X,front+a*.018,z,seg-.067,h-.063,.013,.021,0,1);
  if(!m.near)continue;
  for(const b of both){
   const l=X+b*(seg*.5-.068);
   m.box('edge',l,front+a*.038,z+.084,.031,.043,.068);
   m.box('steel',l,front+a*.038,z-.106,.031,.045,.051);
  }
  if(vent){
   m.box('tar',X,front+a*.035,z+.015,seg*.65,.022,h*.55);
   const count=Math.floor(h*13);
   for(let i=0;i<count;i++)
    m.box('hub',X,front+a*.054,z-h*.18+h*.528*i/count,seg*.62,.019,.016);
  }else{
   const c=X-seg*.218;
   m.box('grill',c,front+a*.037,z+h*.143,.119,.018,.054);
   m.box('edge',c,front+a*.049,z+h*.158,.098,.013,.006);
  }
 }
}
function running(m,s,lead,motor,back){
 const hf=s.design==='hokuriku',old=s.design==='wedge'||s.design==='three';
 m.part='underframe';
 m.box('well',0,0,.873,18.065,1.737,.165);
 for(const a of both){
  const pivot=hf?6.9:lead?(a>0?(s.longCab?6.4:6.58):7.088):6.9;
  truck(m,s,a*pivot,motor);
  m.part='floor-equipment';
  const shift=lead?-.27:0,y=a*.647;
  const tone=old?'hub':'steel';
  const gear=hf?(back?[1.17,.83,1.693,1.18,.752,1.22,1.488,.792]:[1.76,.647,1.094,2.189,1.355,1.127,.879]):
   (motor?[1.68,.709,2.66,1.098,1.849,1.34]:[.911,1.29,1.103,.81,1.699,.855,1.528,.967]);
  let pos=-4.94+shift;
  for(let j=0;j<gear.length;j++){
   const l=gear[j],x=pos+l/2;
   const kind=(j+(a>0?2:0)+(hf?3:old?1:0)+(back?2:0))%5;
   if(kind===1&&m.mid){
    m.rod('gunmetal',[pos,a*.932,.592],[pos+l,a*.932,.592],.207,12);
    if(m.near)for(const b of both){
     const X=x+b*l*.318;
     m.rod('hub',[X,a*.932,.592],[X+.044,a*.932,.592],.219,12);
     m.box('steel',X,a*.932,.823,.047,.315,.244);
    }
   }else if(kind===3&&m.mid){
    cabinet(m,a,x,l,.468,.878,'gunmetal',true);
    m.box('wheel',x,a*.747,.372,l*.71,.633,.066);
   }else cabinet(m,a,x,l,.52+(kind%3)*.053,.95,kind===0?'cast':tone,kind===2||kind===1);
   pos+=l+.084;
  }
  if(m.near){
   for(const z of [.83,.869,.908])m.rod('wheel',[-7.09,a*1.216,z],[6.71,a*1.216,z],.017,6);
   for(const X of [-5.42,-2.876,-.456,2.373,4.89]){
    m.path('tar',[[X,a*1.184,.909],[X+.027,a*1.199,.738],[X+.034,a*1.235,.585],[X+.097,a*1.217,.504],[X+.141,a*1.152,.507]],.019);
   }
  }
  for(const sign of both){
   if(lead&&sign>0)continue;
   m.box('hub',9.142*sign,y,.736,.83,.686,.272);
   if(m.near){
    m.rod('steel',[9.104*sign,a*.832,.94],[9.095*sign,a*.856,.303],.019);
    m.box('under',9.103*sign,a*.876,.298,.214,.135,.042);
   }
  }
  if(lead){
   m.box('tar',8.331,.686*a,.79,1.101,.575,.243);
   if(m.mid)for(const q of [8.063,8.576]){
    m.rod('gunmetal',[q,a*1.041,.964],[q,a*1.056,.432],.021,6);
    m.rod('hub',[q,a*1.227,.96],[q,a*1.193,.44],.019,6);
   }
   if(m.mid)for(const z of [.414,.717])m.box('steel',8.329,a*1.121,z,.583,.247,.034);
  }
 }
}
