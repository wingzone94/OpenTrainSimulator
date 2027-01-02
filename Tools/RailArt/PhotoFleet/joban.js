// Front of the E233-2000 for the Joban locals, read from Commons
// Joban-Line_Series16000_E233.jpg at 331 px/m across and 341 px/m upwards: silver
// pillars (they only look white where they mirror the sky), a black sheet with an offset escape door, teal field with slanted lamp
// pockets, a darker apron and a stepped silver bumper. Depths are estimates. The panes
// end at 2.10 m, 9 cm lower than on the car, because the driver looks through them.
function joban2000(m,s,F){
 const pillar=[1,1,1],bumper=[.80,.80,.80],silver=[.60,.60,.59],teal=paintB3('22998c'),W=1.262;
 baseNose(m,{...s,tintRows:[1.4845,1.4875]},F,'bright','bright',([,,z])=>z<1.486?silver:pillar);
 const sheet=(mat,l,r,b,t,d,tint=null,rad=.004,n=22)=>m.patch(mat,F,l,r,b,t,d,rad,m.L(n,Math.ceil(n*.45),Math.ceil(n*.2)),m.L(4,2,1),false,tint);
 const arch=u=>3.515-.13*(u/W)**2;
 m.part='upper-mask';
 m.surface('obsidian',(q,k)=>F(q*W,mix(3.120,arch(q*W),k),.014),samples(-1,1,m.L(24,12,6)),m.mid?[0,.5,1]:[0,1]);
 sheet('obsidian',-W,W,1.843,3.122,.016);
 if(m.mid)m.surface('gunmetal',(q,k)=>F(q*W,3.120+.014*k,.016+.012*(1-k)),samples(-1,1,m.L(20,12,6)),[0,1]);
 m.part='front-livery';
 sheet('white',-W,W,1.487,1.845,.014,teal);
 sheet('bright',-W,W,1.178,1.489,.014);
 // Escape door with its own frame, one leaf from the apron to the head of the glass.
 m.part='escape-door';
 const l=-1.250,r=-.512;
 sheet('seam',l-.008,r+.010,1.170,3.098,.020,null,.02,7);
 sheet('obsidian',l,r,1.843,3.090,.028,null,.012,7);
 sheet('white',l,r,1.487,1.845,.028,teal,.002,7);
 sheet('bright',l,r,1.180,1.489,.028,null,.006,7);
 m.part='screen-frame';
 const panes=[[-1.212,-.560,2.070,3.040],[-.440,1.205,2.070,3.112]];
 for(const [a,b,lo,hi] of panes){
  sheet('rubber',a-.022,b+.022,lo-.022,hi+.020,.034,null,.030,12);
  sheet('windscreen',a,b,lo,hi,.039,null,.022,12);
  if(m.near)paneReturn(m,F,a,b,lo,hi,.022,[['',-.010,.039,.020],['seal',-.004,.042]]);
 }
 // Silver sill of the door glass and the ledge under the large pane.
 if(m.mid){
  sheet('tin',-1.225,-.560,1.862,1.880,.040,null,.002,5);
  sheet('gunmetal',-.45,1.22,2.008,2.022,.026,null,.002,12);
  sheet('gunmetal',-.33,1.19,1.952,1.960,.022,null,.002,10);
 }
 m.part='cab-placard';
 sheet('seal',-1.075,-.700,1.915,2.035,.040,null,.006,3);
 if(m.mid)lettering(m,F,'27K',-.890,1.975,.260,.088,.046,'sorange',false,m.near);
 if(m.near){sheet('frost',-1.170,-1.035,2.180,2.270,.046,null,.006,2);lettering(m,F,'1',-1.102,2.225,.040,.062,.049,'panel')}
 // Lamp pockets: slanted inner end, flush black panel outside.
 m.part='lamps';
 for(const a of both){
  const inner=z=>.655+.075*map(z,1.530,1.818),o=a>0;
  const d=o?.022:.036;
  m.patch('obsidian',F,z=>o?inner(z):-W,z=>o?W:-inner(z),1.525,1.822,d,[.030,.055],m.L(12,5,2),m.L(6,3,2));
  if(m.near)m.patch('seam',F,a*1.108-.003,a*1.108+.003,1.530,1.818,d+.003,.001,1,2);
  const c=a*.905,z=1.672;
  m.patch('shade',F,c-.084,c+.084,z-.078,z+.078,d+.004,.014,3,3);
  if(m.near)for(let i=0;i<4;i++)for(let j=0;j<4;j++){
   const u=c+(i-1.5)*.037,v=z+(j-1.5)*.035;
   m.patch(s.back?(j<2?'tail':'marker'):'beam',F,u-.016,u+.016,v-.015,v+.015,d+.009,.006,1,1);
  }else m.patch(s.back?'tail':'beam',F,c-.070,c+.070,z-.064,z+.064,d+.009,.01,2,2);
 }
 m.part='destination';
 sheet('screen',-.830,.745,3.172,3.420,.024,null,.010,16);
 if(m.near){
  m.part='front-lettering';
  lettering(m,F,'EAST JAPAN RAILWAY COMPANY',.495,1.902,.740,.034,.034,'frost');
  m.part='front-mark';railMark(m,F,1.040,1.905,.190,.065,.010,'snow');
 }
 // Stepped bumper: proud of the apron, cut out twice towards the coupler.
 m.part='bumper';
 const lower=u=>{const q=abs(u);return q<.400?1.132:q<.455?mix(1.132,.994,map(q,.400,.455)):q<.940?.994:q<1.030?mix(.994,.932,map(q,.940,1.030)):.932};
 const U=[...new Set([-1.330,-1.20,-1.030,-.940,-.70,-.455,-.400,-.20,0,.20,.400,.455,.70,.940,1.030,1.20,1.330])];
 m.surface('bright',(u,k)=>F(u,mix(lower(u),1.170,k),.040),U,[0,1],false,true,bumper);
 m.surface('bright',(u,k)=>F(u,1.170+.012*k,.040*(1-k)+.014*k),U,[0,1],false,false,bumper);
 m.surface('bright',(u,k)=>F(u,lower(u),.040-.16*k),U,[0,1],true,false,bumper.map(v=>v*.35));
 m.surface('well',(u,k)=>F(u,mix(.925,lower(u)+.004,k),.018),U.filter(u=>abs(u)<=1.03),[0,1]);
 if(m.mid)sheet('seal',-.085,.085,1.158,1.172,.043,null,.002,2);
 for(const a of both)m.surface('bright',(k,z)=>F(a*1.330,z,.040*(1-k)),[0,1],[.932,1.170],a<0,false,bumper);
 m.part='wipers';
 wiper(m,F,[.700,2.105],[.090,2.300],[-.270,2.318],.066,true);
 if(m.mid)m.rod('gunmetal',F(.300,2.092,.030),F(.300,2.092,.062),.020,8);
 m.part='roof';
 if(m.mid)for(const [x,u,h,w] of [[8.72,-.34,.26,.060],[8.72,.12,.20,.034],[8.95,.60,.22,.044]]){
  const z=s.roof-crown(u/s.half)-.03;
  m.rod('gunmetal',[x,u,z],[x,u,z+.06],w*1.9,m.L(12,6,4));m.rod('gunmetal',[x,u,z+.05],[x,u,z+h],w,m.L(12,6,4));
 }
 e233Skirt(m,s);
 m.part='coupler';
 coupling(m,9.964,.843,false,s.back);
}
Object.assign(localShapes.J233,{
 frontWindows:[[-1.205,-.567,2.080,3.030],[-.433,1.198,2.080,3.102]],
 signAt:{to:[-.040,3.296,1.300,.196],d:.034,ink:'snow'}});
