// 8701, 9704 in navy, 10702 and 11002 in silver. No orange across the front.
// Marking uses plain vehicle lettering. Source photographs do not form textures.
function sotaSide(m,s,F,wide){
 for(const a of both){
  const start=s.join,W=s.half;
  const Z=[s.base,1.12,1.25,1.419,1.507,1.648,1.773,1.885,1.986,2.27,2.89,3.106,3.244,3.29];
  const A=(v,z)=>{
   const p=F(a*W,z);
   const off=(z<3.107&&wide?.03:0);
   const X=mix(Math.max(start,p[0]-(wide?.030:.065)-.617*smooth((z-2.952)/.266)),p[0]+.019,v);
   return [X,a*(radiusAt(s,z)+.008),p[2]+(z>=3.106?(1-v)*.007:0)];
  };
  m.surface('sblue',A,[0,.25,.5,1],Z,a>0);
  m.surface('sblue',(v,z)=>{
   const p=F(a*W,z);
   return [mix(start,p[0],v),p[1]+a*.012,mix(z,p[2],v)];
  },[0,1],[3.107,3.289],a>0);
  const borders=wide?[.183,.162,.163,.17]:[.112,.131,.127,.097];
  const left=z=>W-at(z,[.97,borders[0],1.42,borders[1],2.138,borders[2],3.29,borders[3]]);
  m.surface('sblue',(k,z)=>F(a*mix(left(z),W,k),z,.028),[0,.21,.44,.64,.816,.938,.99,1],Z,a<0);
  if(s.longCab){
   const u=z=>F(W,z,0)[0];
   const side=(x,z,d)=>[x,a*(radiusAt(s,z)+d),z];
   m.patch('rubber',side,8.62,z=>Math.min(9.29,u(z)-.10),2.500,3.075,.015,.072,3,3,a>0);
   m.patch('glass',side,8.654,z=>Math.min(9.256,u(z)-.134),2.544,3.031,.022,.063,3,3,a>0);
  }
 }
}
function sotetsuName(m,F,x,z,light=false,d=.049,k=1){
 if(!m.mid)return;
 const mat=light?'white':'steel';
 lettering(m,F,'SOTETSU',x+.059*k,z,.537*k,.066*k,d,mat);
}
function wedge(m,s,back){
 const F=faceMap(s),W=s.half;
 // 8711 beside 8708 on Commons: silver paint, one royal blue line.
 baseNose(m,s,F,'tin');
 for(const a of both){
  m.surface('sblue',(k,z)=>{const p=F(a*W,z);return [mix(s.join,p[0],k),p[1]+a*.008,mix(z,p[2],k)]},[0,1],[3.107,3.293],a>0);
 }
 m.part='upper-mask';
 m.patch('frost',F,-1.425,1.425,1.523,3.642,.018,[.067,.22],m.L(32,22,15),14);
 const U=samples(-pi/2,pi/2,m.L(42,24,13)).map(t=>1.391*sin(t));
 const low=u=>1.651+.012*(u/1.392)**4;
 m.patch('panel',F,-1.389,1.389,1.634,3.598,.035,[.052,.162],m.L(38,24,14),10);
 m.ribbon('sblue',F,U,u=>[u,low(u)-.099],u=>[u,low(u)+.03],.058);
 m.part='glazing';
 m.patch('visor',F,-1.357,1.357,3.005,3.56,.045,[.006,.129],m.L(33,19,12),5);
 m.patch('windscreen',F,-.501,1.345,2.018,3.018,.053,[.018,.01],m.L(22,16,10),5);
 m.patch('shade',F,-.533,1.36,2.958,3.083,.061,.005,16,1);
 m.patch('seal',F,-1.353,-.649,1.965,3.2,.049,[.031,.024],8,5);
 ringPanel(m,F,-1.017,2.459,.499,1.029,.039,.062,'sea',.032,false,9,4);
 m.patch('frost',F,-1.223,-.811,2.776,2.931,.074,.009,6,1);
 m.patch('panel',F,-.679,-.559,1.767,3.572,.056,.016,3,7);
 m.patch('screen',F,-1.184,-.778,3.241,3.416,.068,.013,6,2);
 if(m.mid)lettering(m,F,'63',-.962,3.338,.215,.112,.081,'jade',false,m.near);
 for(const q of [-1.342,-.651])noseSeam(m,F,q,1.135,3.203,.075,'seal',.007);
 m.patch('rubber2',F,-1.342,-.651,1.14,1.149,.066,0,12,1);
 m.patch('seam',F,-1.33,-.651,3.181,3.202,.076,0,9,1);
 wiper(m,F,[.524,1.931],[.092,2.087],[-.479,2.104],.081);
 wiper(m,F,[1.17,1.91],[.733,2.089],[.137,2.128],.081);
 m.part='identification';
 sotetsuName(m,F,-1.007,1.839,true,.069,.864);
 number(m,F,back?s.tail:s.head,.945,1.851,.396,.112,.063,'white',false,0,.147);
 // Closely spaced headlamps share a single bezel below the blue line.
 m.part='lighting';
 for(const [b,h,mat,w,d] of [[1.147,.289,'edge',.672,.029],[1.158,.269,'polish',.648,.034],[1.191,.211,'gunmetal',.581,.048],[1.209,.177,'well',.522,.059]])
  m.patch(mat,F,-w*.5,w*.5,b,b+h,d,.037,8,3);
 for(const a of both)lens(m,F,a*.159,1.296,.067,.08,back?'tail':'warm',.965);
 m.part='skirt';
 for(const a of both){
  m.surface('sblue',(v,z)=>{
   const p=F(W*a,z);
   return [mix(p[0]-.059,p[0],v),p[1]+a*.006,p[2]];
  },[0,1],[.985,1.507,1.648,1.885,1.986,3.343],a>0);
  // From the side the blue also covers the rolled corner.
  if(m.near)m.surface('sblue',(u,z)=>F(a*u,z,u<W?.030:0),[1.392,1.412,1.43,1.445,1.456,W],[.985,1.2,1.507,1.6,1.648,1.7,1.885,1.986,2.4,2.9,3.293],a<0);
 }
 plough(m,s,{mat:'tin',width:1.357,b:.335,t:.971,x:9.614,lip:.05,rake:.034,hole:.487,cut:.461,taper:.024,rad:.013,access:false,sweep:.004});
 m.panel('edge',0,9.713,0,1.018,1.039,.173,.02,.229);
 m.panel('frost',0,9.752,0,1.01,1.013,.131,.014,.232);
 coupling(m,9.96,.804);
}
function naval(m,s,back){
 // 9704 on Commons: navy only round the rim and below. The field that carries
 // both windows is charcoal, and the skirt follows the body across one fine seam.
 const F=faceMap(s),W=s.half,coal=paintB3('2b2f37');
 baseNose(m,s,F,'night');
 m.part='glazing';
 m.patch('nightTrim',F,-1.345,1.332,1.186,3.59,.012,[.043,.166],m.L(36,23,14),13);
 m.patch('white',F,-1.332,1.318,1.213,3.561,.02,[.041,.157],m.L(36,23,14),13,false,coal);
 m.patch('seal',F,-.461,1.302,1.733,3.51,.035,[.091,.147],m.L(24,15,10),9);
 m.patch('panel',F,-.427,1.287,1.768,3.475,.043,[.092,.141],m.L(24,15,10),8);
 m.patch('windscreen',F,-.383,1.251,2.11,3.442,.051,[.037,.121],m.L(24,15,10),8);
 m.patch('visor',F,-.385,1.25,2.954,3.43,.063,[.005,.123],m.L(22,15,10),4);
 m.patch('seal',F,-1.304,-.51,1.156,3.138,.028,[.018,.066],14,7);
 m.patch('white',F,-1.293,-.524,1.169,3.122,.04,[.016,.054],14,7,false,coal);
 ringPanel(m,F,-.904,2.317,.584,1.201,.106,.055,'sea',.021,false,10,4);
 m.patch('screen',F,-1.24,-.58,3.181,3.381,.036,.051,10,2);
 wiper(m,F,[.456,2.028],[.105,2.195],[-.343,2.195],.078);
 wiper(m,F,[.975,2.021],[.681,2.221],[.101,2.246],.078);
 m.part='lighting';
 for(const a of both){
  const x=a*1.008;
  m.patch('seal',F,x-.169,x+.169,3.179,3.373,.069,.061,7,3);
  m.patch('shade',F,x-.15,x+.15,3.191,3.359,.077,.045,6,3);
  lens(m,F,x,3.276,.056,.089,back?'tail':'beam');
 }
 m.part='identification';
 number(m,F,back?s.tail:s.head,.925,1.642,.440,.132,.073,'white',false,0,.117);
 sotetsuName(m,F,-.951,1.629,true,.073,.924);
 flange(m,F,1.326,1.147,1.18,'nightTrim',.046,.007);
 m.patch('well',F,-.387,.387,.937,1.081,.057,[.008,.033],8,1);
 m.box('tar',9.399,0,.87,.208,2.49,.304);
 plough(m,s,{mat:'night',width:1.365,b:.228,t:.962,x:9.86,lip:.120,rake:.020,tail:.40,reach:.11,hole:.449,cut:.464,taper:.075,rad:.05,sweep:.048,access:false});
 coupling(m,9.963,.836);
}

function eastScoop(m,s){
 m.part='pilot';
 const W=s.longCab?1.388:1.335;
 const top=u=>.623+.047*(u/W)**2+.172*smooth((abs(u)/W-.579)/.226);
 const F=(u,z,d=0)=>{
  const q=abs(u)/W,k=map(z,.251,.878);
  return [9.838-.067*k-.090*q*q-cornerOffset(W,.149,u)+d,u*(.846+.154*k),z+.049*q*q*(1-k)];
 };
 const U=samples(-pi/2,pi/2,m.L(44,26,14)).map(t=>W*sin(t));
 m.surface('frost',(u,t)=>F(u,mix(.246,top(u),t)),U,[0,.093,.562,.93,1]);
 m.surface('satin',(u,v)=>F(u,top(u),v),U,[-.094,0],true);
 m.surface('grill',(u,v)=>F(u,.246,v),U,[-.132,0]);
 m.box('well',9.356,0,.844,.227,2.20,.616);
 for(const a of both){
  m.surface('tin',(v,z)=>{const p=F(a*W,z);return [p[0]-v*(.20+.50*(z-.25)),a*abs(p[1]),p[2]]},[0,1],[.246,.462,.842],a<0);
  m.box('steel',9.707,.48*a,.864,.167,.126,.241);
  m.box('steel',9.713,.379*a,.733,.176,.311,.067);
  m.box('tar',9.712,.491*a,.86,.177,.066,.158);
  if(m.mid){
   m.box('satin',9.725,.476*a,.966,.197,.123,.019);
   m.rod('mirror',[9.783,.473*a,.932],[9.832,.473*a,.932],.018,7);
   m.box('steel',9.41,1.08*a,.849,.237,.076,.248);
   m.rod('steel',[9.417,.708*a,.763],[9.671,.708*a,.851],.032,8);
  }
 }
}
function east(m,s,back){
 const F=faceMap(s),W=s.half,E=s.longCab;
 baseNose(m,s,F,'bright');
 sotaSide(m,s,F,E);
 m.part='upper-mask';
 const w=E?1.318:1.36,base=E?1.999:2.036,top=E?3.521:3.48;
 if(E){
  const U=samples(-pi/2,pi/2,m.L(42,22,14)).map(t=>W*sin(t));
  m.surface('frost',(u,k)=>F(u,mix(3.138+.12*(u/W)**2,s.roof,k),.013),U,[0,.13,.36,.55,.66,.808,.941,1]);
 }
 m.patch('rubber2',F,-w-.013,w+.013,base-.01,top+.016,.034,[.009,.335],m.L(40,24,14),7);
 m.patch('obsidian',F,-w,w,base,top,.04,[.009,.302],m.L(40,24,14),7);
 m.part='glazing';
 m.patch('windscreen',F,-w+.046,w-.046,base+.159,3.156,.055,[.009,.061],m.L(36,23,14),7);
 m.patch('visor',F,-w+.044,w-.044,2.916,3.177,.063,[.009,.087],m.L(36,23,14),4);
 m.patch('shade',F,-w+.046,w-.046,base+.158,base+.333,.067,.009,m.L(38,23,12),3);
 m.patch('panel',F,-w+.003,w-.003,3.142,top,.061,[.011,.234],m.L(36,23,14),6);
 const y=E?2.15:2.078;
 wiper(m,F,[.226,y],[-.249,y+.224],[-.795,y+.234],.082);
 wiper(m,F,[.898,y+.001],[.392,y+.206],[-.146,y+.234],.082);
 if(m.mid){
  const U=samples(-pi/2,pi/2,m.L(42,25,12)).map(t=>w*sin(t));
  m.ribbon('slight',F,U,u=>[u,base-.064+.04*(u/w)**4],u=>[u,base+.001],.054);
  sotetsuName(m,F,-.932,base-.152,false,.057,1.01);
  number(m,F,back?s.tail:s.head,1.038,base-.153,.361,.093,.059,'gunmetal',false,.021,.158);
 }else m.patch('sblue',F,-w,w,base-.055,base+.007,.071,0,9,1);
 m.part='lighting';
 for(const a of both){
  if(E){
   m.patch('shade',F,a*.955-.116,a*.955+.116,3.214,3.412,.077,.056,5,2);
   lens(m,F,a*.955,3.306,.054,.087,back?'tail':'beam');
   if(m.mid)m.patch('marker',F,a*.955-.041,a*.955+.041,3.376,3.389,.087,.006,4,1);
  }else{
   const lo=(z)=>.68+.036*map(z,1.147,1.465),hi=z=>1.195+.072*map(z,1.15,1.469);
   const shape=(r,b,t,mat,d,cut)=>{
    const left=z=>lo(z)+cut+.113*map(z,b,t)**3;
    const right=z=>hi(z)-cut-.114*map(z,t,b)**3;
    const S=(u,z,d)=>F(a*u,z+.049*map(u,.67,1.28),d);
    m.patch(mat,S,left,right,b,t,d,r,m.L(12,7,4),4,a<0);
   };
   shape([.102,.132],1.111,1.489,'satin',.02,0);
   shape([.083,.113],1.123,1.477,'panel',.034,.017);
   shape([.077,.108],1.15,1.453,'seam',.041,.035);
   const x=a*1.036;
   m.patch('marker',F,x-.105,x+.105,1.274,1.435,.061,.056,5,3);
   m.patch(back?'shade':'warm',F,x-.084,x+.084,1.289,1.417,.073,.041,5,3);
   m.patch(back?'tail':'unlit',F,a*.862-.067,a*.862+.067,1.223,1.258,.067,.012,4,1);
  }
 }
 m.patch('well',F,-.527,.527,.937,E?1.151:1.122,.048,[.014,.148],10,4);
 eastScoop(m,s);coupling(m,9.97,.837);
}
