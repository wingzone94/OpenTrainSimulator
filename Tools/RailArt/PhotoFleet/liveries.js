// Separate detachable overlays on exactly the same flank/door datum.
// No part of a permanent band crosses a passenger aperture.
function hfPaint(m,paint,leaf){
 const IR=paint==='IR',hapi=paint==='HF';
 const s=stock.HF01;
 m.part=paint+'-colour';
 const bands=hapi?
  [['hapi',1.029,1.603],['lime',1.603,1.686]]:
  IR?[['irblue',1.026,1.534],['grassIR',1.534,1.586],['gray',1.586,1.71],['irblue',1.71,1.953]]:
  [['jblue',1.471,1.698],['jcream',1.698,1.757],['jblue',1.757,1.842]];
 if(leaf){
  const F=(x,z,d)=>[x,radiusAt(s,z)-1.44-.031+d,z];
  for(const [mat,b,t] of bands){
   m.patch(mat,F,-.309,.309,Math.max(b,1.149),t,.009,0,1,t>1.885?3:1,true);
  }
  if(IR)for(const a of both)m.patch('irblue',F,a*.287-.024,a*.287+.024,1.918,2.296,.008,0,1,2,true);
  return;
 }
 for(const a of both){
  const F=flank(s,a),rev=a>0;
  for(let i=0;i<=3;i++){
   const l=i?s.doors[i-1]+.672:-9.81,r=i===3?s.join:s.doors[i]-.672;
   if(!IR){
    for(const [mat,b,t] of bands)m.patch(mat,F,l,r,b,t,.009,0,1,2,rev);
   }else{
    // Blue leading half with a stepped diagonal into stainless. The narrow
    // lime-green accent continues through the last doorway.
    const start=z=>1.38+.58*(z-1.4);
    for(const [mat,b,t] of bands){
     if(i===2)m.patch(mat,F,start,r,b,t,.009,0,1,3,rev);
     else if(i===3)m.patch(mat,F,l,r,b,t,.009,0,1,4,rev);
     else if(i<=1){
      const mid=1.598;
      m.patch(mat==='irblue'?'irteal':mat,F,l,r,mid+(b-mid)*.49,mid+(t-mid)*.49,.009,0,1,1,rev);
     }
    }
    if(i===2){
     m.patch('irteal',F,l,start,1.043,1.899,.011,0,1,4,rev);
     m.patch('irblue',F,l,z=>start(z)-.24,1.513,1.689,.013,0,1,2,rev);
    }
   }
  }
  const C=(u,z,d)=>hfF(a*u,z,d);
  const frontBand=hapi?
    [['hapi',1.024,1.396],['lime',1.396,1.465],['gray',1.616,1.708],['satin',1.708,1.794]]:
    IR?[['irblue',1.022,1.857],['irblue',3.463,3.669]]:
     [['jblue',1.59,1.737],['jcream',1.737,1.796],['jblue',1.796,1.85]];
  for(const [mat,b,t] of frontBand){
   const Z=[b,...hfZ.filter(z=>z>b&&z<t),t];
   m.surface(mat,(u,z)=>C(u,z,.016),[.395,...hfU],Z,a<0);
   const sideBand=hapi?(mat==='hapi'?[1.03,1.603]:mat==='lime'?[1.603,1.686]:null):
       IR?(t<2?[1.03,1.959]:[3.236,3.351]):bands[frontBand.findIndex(e=>e[0]===mat&&e[1]===b)].slice(1);
   if(sideBand){
    m.surface(mat,(v,q)=>{
     const p=C(s.half,mix(b,t,q),.016),u=F(s.join,mix(...sideBand,q),.009);
     return lerp(u,p,v);
    },[0,.33,.63,1],[0,.381,.63,1],a>0);
   }
  }
  if(hapi||IR){
   if(m.mid)lettering(m,(x,z,d)=>F(-a*x,z,d),hapi?'HAPI-LINE FUKUI':'IR',-a*3.518,hapi?1.43:1.788,hapi?1.536:.39,hapi?.093:.135,.025,hapi?'white':'frost');
  }
  // Anti-fall guards. The lower bracket angles inward under the lights.
  const col=hapi?'hapi':IR?'irblue':'gray';
  const X=(x,y,z)=>[x,a*y,z];
  m.rod(col,X(9.914,1.185,1.154),X(9.896,1.378,1.546),.078,m.L(12,7,5),.047);
  m.rod(col,X(9.771,1.192,1.149),X(9.952,1.192,1.149),.078,m.L(12,7,5));
  m.panel(col,2,9.814,a*1.34,1.854,.192,.201,.033,.063,.014);
  if(IR)m.panel('grassIR',1,9.871,a*1.494,1.91,.126,1.013,.051,.029,.006);
  if(hapi)hapiMotifs(m,a,F);
  if(IR){
   m.patch('irblue',F,-9.767,-1.082,3.138,3.345,.013,0,1,1,rev);
   m.patch('irteal',F,-7.401,-.039,3.092,3.173,.017,0,1,1,rev);
   if(m.mid)lettering(m,(u,z,d)=>F(-a*u,z,d),'IR',-a*7.002,2.557,.646,.416,.017,'irblue');
  }
 }
 for(const [mat,b,t] of hapi?[['hapi',1.164,1.41],['lime',1.41,1.466],['satin',1.709,1.79]]:
       IR?[['irblue',1.162,1.82]]:[['jblue',1.587,1.737],['jcream',1.737,1.797],['jblue',1.797,1.846]]){
  m.patch(mat,hfDoor,-.392,.392,b,t,.036,.009,6,2);
 }
 m.panel(hapi?'hapi':IR?'irblue':'gray',0,9.955,0,1.32,.497,.15,.022,.024,.009);
 for(const a of both)m.rod('steel',[9.952,a*.178,1.279],[9.987,a*.178,1.279],.019,6);
}
function hapiMotifs(m,a,F){
 // Small overlapping petals and rotated lozenges alternate above the bays,
 // with deliberate clear space around the destination boxes and door seals.
 const rev=a>0;
 const leaf=(x,z,w,h,k,mat)=>{
  const u=cos(k)*w*.5,v=sin(k)*w*.5,p=-sin(k)*h*.5,q=cos(k)*h*.5;
  const pt=(i,j,d=.016)=>F(x+i*u+j*p,z+i*v+j*q,d);
  m.quad(mat,pt(0,-1),pt(1,0),pt(0,1),pt(-1,0),rev);
 };
 for(const [x,z,w,h,k,color] of [
  [-9.124,3.182,.163,.275,.48,'hapi'],[-8.259,2.417,.207,.405,.067,'hapi'],
  [-6.477,2.491,.362,.784,.012,'lime'],[-5.709,3.151,.213,.271,-.48,'hapi'],
  [-3.722,3.13,.211,.287,.395,'lime'],[-2.035,2.578,.279,.624,.034,'hapi'],
  [-1.86,3.142,.202,.269,-.468,'lime'],[-.031,2.424,.266,.498,-.314,'hapi'],
  [.62,3.121,.226,.339,.444,'lime'],[2.116,3.14,.197,.239,-.172,'petal'],
  [3.234,3.147,.344,.353,-.02,'hapi'],[4.493,2.276,.204,.356,-.461,'hapi'],
  [4.385,3.212,.216,.282,.309,'lime'],[6.521,3.175,.16,.258,-.445,'hapi'],
  [6.688,2.544,.33,.621,.08,'lime'],[7.71,3.177,.163,.263,.44,'petal']
 ])leaf(x,z,w,h,k,color);
 if(!m.mid)return;
 for(const [x,z,col] of [[-8.234,2.608,'hapi'],[-6.498,2.488,'lime'],[-2.03,2.613,'hapi'],[-.04,2.396,'hapi'],[3.245,3.12,'hapi']]){
  for(const b of both)leaf(x+b*.129,z-.031,.173,.332,b*.846,col);
 }
 for(const [x,z] of [[7.226,2.784],[6.449,2.247],[-8.294,2.129],[-6.68,2.052],[-3.682,3.198],[2.983,3.174],[.066,3.16]])
  leaf(x,z,.093,.164,.301,z>3?'hapi':'lime');
}
