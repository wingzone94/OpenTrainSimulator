// Mechanical regressions on generated meshes. Photographic targets are not
// manufacturing tolerances. Rotation and scale in the FBX/Shipping build
// are independently checked by the game-side profile and joining cameras.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const dir=path.resolve(__dirname,'../../Tools/RailArt/PhotoFleet');
const src=require(path.join(dir,'order.json')).map(f=>fs.readFileSync(path.join(dir,f+'.js'),'utf8')).join('\n');
const {localShapes,buildMesh,faceMap}=new Function(src+'\nreturn {localShapes,buildMesh,faceMap};')();
const which=process.argv.slice(2);
const limits={U113:.036,U115:.041,U227:.037,G313:.034,G315:.048,G211:.03,Y205:.02,A131:.058,U223:.108,N233:.14,Y233:.14};
const bounds=(points,axis)=>{
 assert(points.length>0,'missing surface');
 let lo=Infinity,hi=-Infinity;
 for(const p of points){lo=Math.min(lo,p[axis]);hi=Math.max(hi,p[axis]);}
 return [lo,hi];
};
const vertices=(faces,part,mat)=>faces.filter(f=>f[4]===part&&(!mat||mat===f[0])).flatMap(f=>f.slice(1,4));
let count=0;
const cabs=[];
for(const [id,limit] of Object.entries(limits)){
 if(which.length&&!which.includes(id))continue;
 const s=localShapes[id],F=faceMap(s);
 const X=z=>F(0,z)[0];
 const setBack=X(2.15)-X(3.15);
 assert(setBack>=-.004&&setBack<=limit,id+' excessive rake '+setBack);
 for(const role of ['End','Rear'])for(let level=0;level<3;level++){
  const key='RSO_B3'+id+'_'+role,{faces}=buildMesh(key,level);
  const points=(part,mat)=>vertices(faces,part,mat);
  const sheet=points('moulding').filter(p=>Math.abs(p[1])<.38);
  assert(sheet.length>0,key);
  const glass=points('windscreen','cabclear');
  assert(glass.length>0 && glass.every(p=>p[8]===0&&p[6]>=0&&p[6]<=1),key+' glass attributes');
  for(const a of [-1,1]){
   const side=p=>p[1]*a>0;
   const pane=glass.filter(p=>side(p)&&Math.abs(p[1])>.64&&Math.abs(p[1])<1.03);
   const upper=pane.filter(p=>p[2]>2.86),lower=pane.filter(p=>p[2]<2.5);
   const delta=bounds(lower,0)[1]-bounds(upper,0)[1];
   assert(Math.abs(delta)<Math.max(.064,limit+.012),key+' glazing '+delta);
   const area=points('crew-window','cabclear').filter(side);
   const [l,r]=bounds(area,0);
   const driver=s.jnr&&a>0;
   const centre=driver?s.driverDoor:s.crew;
   assert(Math.abs(l+r-2*centre)<.001 && l>s.doors.at(-1)+.66,key+' crew door');
   if(['U227','G313','G315','Y205'].includes(id))
    assert(!points('saloon-window','clear').filter(side).some(p=>p[0]>s.doors.at(-1)+.66),
           key+' phantom cab-side window');
   if(id==='U227'){
    const wing=points('deflector').filter(side);
    const tip=bounds(wing,0)[1];
    assert(tip>9.936 && tip<9.961,key+' rubbers touch before coupler');
    const inset=points('pocket-inset','liner').filter(side);
    assert(inset.length>0 && bounds(inset,0)[1]<s.doors[2]-.65,key+' grey insert overlapped the door');
    const bands=points('livery','white').filter(side);
    for(const [b,t] of s.scheme){
     const row=bands.filter(p=>Math.abs(p[2]-t)<.00001||Math.abs(p[2]-b)<.00001);
     assert(row.length>0&&row.every(p=>s.doors.every(x=>Math.abs(p[0]-x)>=.655)),key+' clipped waist stripe');
    }
    const field=points('crew-livery','white').filter(side);
    const [x,y]=bounds(field,0);
    assert(x>s.doors[2]+.656 && y<l && y-x>.635 && y-x<.707,key+' peach panel');
   }
   if(id==='G313')assert(bounds(points('cab-side-moulding').filter(side),0)[0]<s.crew-.4);
   if(id==='Y205')assert(points('skirt-folds').length>0 && points('hose').length>0);
   if(id==='U223'){
    assert(points('front-livery').length===0,key+' side stripe on front');
    assert(points('valance').length>0);
   }
   if(id==='A131')assert(points('dot-pattern').filter(side).length>0);
   if(s.design==='east'){
    assert(points('frp-cheek').filter(side).length>0);
    const [p,q]=bounds(points('saloon-window','clear').filter(v=>side(v)&&v[0]>s.doors[2]+.68),0);
    assert(q-p>.69 && q-p<.76 && q<s.doors[3]-.656,key+' narrow bay before cab');
   }
   const paneNearDriver=points('corner-window','cabclear').filter(side);
   if(['N233','Y233','Y205','A131'].includes(id)){
    const [x,y,b,t]=s.quarter;
    assert(x>r+.163&&y<s.join&&y-x>=.41,key+' side-return dimensions');
    assert.deepEqual(bounds(paneNearDriver,0),[x,y]);
    assert.deepEqual(bounds(paneNearDriver,2),[b,t]);
    const filled=points('coachwork').filter(v=>side(v)&&Math.abs(v[1])>s.half-.1&&v[0]>x+.005&&v[0]<y-.005&&v[2]>b+.005&&v[2]<t-.005);
    assert(!filled.length,key+' sheeting in corner window');
   }else if(driver){
    const [x,y,b,t]=s.driverLight;
    assert(x>centre+.355&&y<s.join-.04&&y-x>.28&&y-x<.34&&t-b>.54,key+' driver side light');
    assert.deepEqual(bounds(paneNearDriver,0),[x,y]);
    assert.deepEqual(bounds(paneNearDriver,2),[b,t]);
    assert(s.crew-centre>.3&&s.crew-centre<.37,key+' asymmetric crew doors');
   }else assert(!paneNearDriver.length);
   if(s.jnr){
    assert(points('typhon').length>0);
    assert(points('wrap-glass').some(p=>side(p)&&Math.abs(p[1])>s.half-.002));
    const rail=points('saloon-window','clear').filter(p=>side(p)&&p[0]>s.doors.at(-1)+.66);
    const [door,nearCab]=bounds(rail,0);
    assert(door<s.doors.at(-1)+.82 && nearCab-door<1.56 && nearCab<centre-(driver?.445:.69),key+' pocket sash');
   }
  }
  if(['U113','U115','U227'].includes(id)){
   const nose=faces.filter(f=>!['coupler','mating-face','tongue','receiver'].includes(f[4])).flatMap(f=>f.slice(1,4));
   const tip=bounds(nose,0)[1],metal=bounds(points('mating-face'),0)[1];
   assert(tip<metal && Math.abs(metal-9.964)<1e-6,key+' head clearance '+tip+'/'+metal);
   const pin=points('tongue'),cup=points('receiver');
   const throat=cup.filter(p=>p[0]<9.95);
   const opening=bounds(throat,1),height=bounds(throat,2);
   assert(pin.every(([x,y,z])=>x<10&&-y>opening[0]&&-y<opening[1]&&z>height[0]&&z<height[1]));
   const lavatory=points('lavatory-window');
   const wc=s.jnr===true && role==='End';
   assert(lavatory.length>0===wc,key+' WC placement');
   if(wc){
    const [b,t]=bounds(lavatory,2);
    assert(lavatory.every(p=>p[0]<-8.38&&p[1]<0) && (id==='U113'?t-b<.38:t-b>.65),key+' WC light');
    if(level<2)assert(points('lavatory-partition').length>0);
   }
   if(s.jnr&&level<2)assert((points('jumper-hoses').length>0)===(role==='Rear'),key+' Okayama end jumper');
   if(id==='U113'&&level<2)assert(points('40N-frame').length>0);
   cabs.push({id,role,level,tip,metal,reach:bounds(pin,0)[1]-metal,depth:metal-bounds(cup,0)[0]});
  }
  count++;
 }
 console.log(id,'roofward setback 2.15 to 3.15 m (mm)',(setBack*1000).toFixed(1));
}
for(const left of cabs)for(const right of cabs){
 const gap=20-2*.036-left.metal-right.metal;
 assert(Math.abs(gap)<1e-6 && 20-2*.036-left.tip-right.tip>gap && left.reach<right.depth,'couplers first on contact');
}
assert(count>0);
console.log('PASS',count,'ends x LOD;',cabs.length**2,'pairs of coupler envelopes');
