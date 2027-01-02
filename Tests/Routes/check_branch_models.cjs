// Run from project root before Blender export. These tests exercise the
// geometry sent to the importer, including material names and cab sightlines.
'use strict';
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const dir=process.env.PHOTOFLEET||path.resolve(__dirname,'../../Tools/RailArt/PhotoFleet');
const source=require(path.join(dir,'order.json')).map(f=>fs.readFileSync(path.join(dir,f+'.js'),'utf8')).join('\n');
const {buildMesh,assets,localShapes,palette,sub,dot,cross}=new Function(source+
 '\nreturn {buildMesh,assets,localShapes,palette,sub,dot,cross};')();
// Segment/triangle, both windings. The driving eye in OTWorld is at -215
// cm from the front. Blender U is reflected once by Unreal's FBX reader.
function intersects(origin,dir,a,b,c){
 const e=sub(b,a),f=sub(c,a),h=cross(dir,f),det=dot(e,h);
 if(Math.abs(det)<1e-12)return false;
 const r=sub(origin,a),u=dot(r,h)/det;
 if(u<0||u>1)return false;
 const q=cross(r,e),v=dot(dir,q)/det;
 if(v<0||u+v>1)return false;
 const t=dot(f,q)/det;
 return t>0&&t<1;
}
function pathTest(faces,name,origin,rays){
 let panes=0;
 for(const delta of rays){
  let glass=false;
  for(const [mat,a,b,c,part] of faces){
   if(Math.max(a[0],b[0],c[0])<origin[0])continue;
   if(part==='wipers')continue;
   if(!intersects(origin,delta,a,b,c))continue;
   if(mat==='clear'||mat==='cabclear'){glass=true;continue;}
   assert.fail([name,part,mat,'driver view obstructed',delta].join(' '));
  }
  if(glass)panes++;
 }
 return panes;
}
const expected={
 F210:'End',F510:'End',H200:'End',F64:'End',F62:'End',Koki:'Mid Pan Upper Rear',Taki:'Mid Rear',
 G313:'End Rear Leaf Desk Board Return Nakatsugawa Shiojiri',G211:'End Rear Leaf Desk Pan',
 G315:'End Rear Leaf Desk Mid Pan Board Return Nakatsugawa Shiojiri Nagoya',N233:'End Rear Leaf Desk Mid Pan Omiya Urawa Return OfunaRapid OmiyaRapid',
 Y233:'End Rear Leaf Desk Mid Pan Board Return Rapid',Y205:'End Rear Leaf Desk Mid Pan Board Return',
 U113:'End Rear Leaf Desk Mid Pan',U115:'End Rear Leaf Desk Pan',U223:'End Rear Leaf Desk Board Return',
 U227:'End Rear Leaf Desk Mid Board Return Hiroshima Shimonoseki',A131:'End Rear Leaf Desk Board Return Mid Chiba',
 KSR1:'End Rear Leaf Desk Board Return',E127:'End Rear Leaf Desk Board Return',K115:'End Rear Leaf Desk Pan',N115:'End Rear Leaf Desk Pan',S115:'End Rear Leaf Desk Pan Mid',L189:'End Rear Mid Pan Desk Leaf',D11:'End Leaf Desk',F63:'End Rear Desk',
 T113:'End Rear Leaf Desk Mid Pan',
 Y113:'End Rear Idle Leaf Desk Mid Pan',Y217:'End Rear Idle Leaf Desk Mid Pan',Y235:'End Rear Idle Leaf Desk Mid Pan',
 W113:'End Rear Leaf Desk Mid Pan',
 T211:'End Rear Leaf Desk Mid Pan',
 E185:'End Rear Leaf Desk Mid Pan',
 E215:'End Rear Leaf Desk Mid Pan',
 E257T:'End Rear Idle Leaf Desk Mid Pan LeafEnd',
 E257U:'End Rear Idle Leaf Desk Mid Pan LeafEnd',
 V251:'End Rear Leaf Desk Mid Pan LeafEnd',
 L183:'End Rear Mid Pan Desk Leaf',
 M600:'Idle End Rear Mid Pan Desk Leaf',
 T505:'End Rear Mid Pan Desk Leaf Board Return Express ExpressUp Sakuragicho ExpressSakuragicho',
 O400:'End Rear Leaf Desk Pan Mid Board Return Local Rapid RapidUp LocalUp Fujisawa Enoshima Karakida Yurigaoka Sagami RapidFujisawa ExpressFujisawa ExpressSagami RapidSagami Toride Uehara',
 M100:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',M170:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',M17T:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',S600:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',S400:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',T507:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',T900:'End Rear Leaf Desk Pan Mid Board Return Express ExpressUp Motomachi Shibuya',
 T50A:'End Rear Leaf Desk Mid Pan Board Return Express ExpressUp Sakuragicho ExpressSakuragicho',
 C160:'End Rear Leaf Desk Pan Mid Board Return Abiko',
 J233:'End Rear Leaf Desk Pan Mid Board Return Abiko',
 J231:'End Rear Leaf Desk Pan Mid Board Return Shinagawa',
 C373:'End Rear Idle Leaf Desk Pan',C383:'End Rear Leaf Desk Mid Pan LeafEnd',C85:'End Rear Leaf Desk Mid LeafEnd',
 H7000:'End Rear Leaf Desk Mid LeafEnd',W285:'End Rear Idle Leaf Desk Mid Pan Nobi Deluxe LeafEnd',
 K231:'End Rear Idle Leaf Desk Mid Pan Board Return Tokyo Atami',
 K233:'End Rear Leaf Desk Mid Pan Board Return Tokyo Atami',
 M131:'End Rear Leaf Desk Mid Pan Board Return Hachioji',
 B131:'End Rear Leaf Desk Pan Board Return Sea',
 C313:'End Rear Leaf Desk Mid Pan Board Return Rapid Special Nakatsugawa NakatsuRapid Nagoya',
 C311:'End Rear Leaf Desk Mid Pan Board Return Rapid Special',
 W221:'End Rear Leaf Desk Mid Pan Board Return Rapid Special Kosei Namba NambaRapid Ogaki',
 W223:'End Rear Leaf Desk Mid Pan Board Return Rapid Special Kosei KoseiSpecial Ogaki',
 W225:'End Rear Leaf Desk Mid Pan Board Return Rapid Special Kosei KoseiSpecial Ogaki',
 W207:'End Rear Leaf Desk Mid Pan Board Return',
 KE5:'End Rear Idle Leaf Desk Mid Pan PanSpare Katsuura Naruto Tokyo',
 Y115:'End Rear Leaf Mid Pan',
 W321:'End Rear EndPan RearPan Leaf Desk Mid Pan Board Return',
 S233:'End Rear Leaf Desk Mid Pan City Inland Kawagoe Fujisawa',
 P05:'End Rear Leaf Desk Pan Mid Board Return Tsudanuma',
 P07:'End Rear Leaf Desk Pan Mid Board Return Tsudanuma',
 P15:'End Rear Leaf Desk Pan Mid Board Return Tsudanuma',
 P50:'End Rear Leaf Mid Pan',
 PKQ:'End Rear Leaf Mid Pan',
 P257:'End Rear Leaf Mid Pan LeafEnd',
 P259:'End Rear Leaf Mid Pan LeafEnd',
 P209:'End Rear Leaf Desk Pan Mid Board Return',
 P2099:'End Rear Leaf Mid Pan Board',
 P2092:'End Rear Leaf Mid Pan Board',
 S231:'End Rear Leaf Desk Pan Mid Board Return',
 S2095:'End Rear Leaf Desk Pan Mid Board Return',
 K2095:'End Rear Leaf Desk Pan Mid Board Return Rapid',
 H233:'End Rear Leaf Mid Pan Board',
 M205:'End Rear Leaf Desk Mid Pan Board',
 C201:'End Rear Leaf Desk Pan Mid Board Return Special Ome',
 B103:'End Rear Leaf Desk Pan Board Return Sea',
 B101:'End Rear Leaf Desk Board Return',
 B205:'End Rear Leaf Desk Pan Board Return Sea',
 J205:'End Rear Leaf Desk Board Return',
 B127:'End Rear Leaf Desk Board Return',
 N131:'End Rear Leaf Desk Pan Board Return Nagano',
 N211:'End Rear Leaf Desk Pan Mid',
 S2319:'End Rear Leaf Desk Pan Mid Board Return',
 M231:'End Rear Leaf Desk Mid Pan Board',
 T231:'End Rear Leaf Desk Pan Mid Board Return Mitaka',
 C233:'End Rear Leaf Desk Pan Mid Board Return Local Special Ome Okutama',
 M235:'End Rear Leaf Desk Mid Pan Board',
 S235:'End Rear Leaf Desk Pan Mid Board Return',
 C257:'End Rear Leaf Desk Mid Pan LeafEnd',
 C353:'End Rear Leaf Desk Mid Pan LeafEnd',
 P20:'End Rear Leaf Desk Pan Mid Board Return',
 MSE:'End Rear Mid Pan',RSE:'End Rear Mid Pan Upper'
};
const all=Object.entries(expected).flatMap(([id,r])=>r.split(' ').map(role=>'RSO_B3'+id+'_'+role)).sort();
assert.deepEqual(Object.keys(assets).filter(k=>k.startsWith('RSO_B3')).sort(),all);
const rays=[[-.19,-.144],[0,-.169],[.21,-.137],[0,.041],[-.22,.1]].map(([y,z])=>[2.28,y,z]);
function checkCalibration(faces,name,id,role,lod){
 const end=role==='End',rear=role==='Rear',body=end||rear||role==='Mid'||role==='Pan'||role==='Deluxe'||role==='Nobi';
 const has=(part,k=null)=>faces.some(([mat,,,,group])=>group===part&&(!k||mat===k));
 if(id==='U115'&&role==='Pan')assert(has('diamond-collector'),name);
 if(id==='G315'&&role==='Leaf')assert(!has('window-band'),name);
 if(role==='Leaf' && lod<2)assert(has('door-reveal')&&has('door-lining'),name);
 if(id==='W285'&&role==='Desk'){
  for(const part of ['sunrise-console','sunrise-watch','sunrise-monitor','sunrise-instruments'])
   assert(has(part),name+' '+part);
  assert(!has('assistant-desk')&&!has('screen'),name+' donor cab');
  if(lod<2){
   // Check all 33 marks including the red major ticks from 120. Use
   // end rings rather than relying on the text labels.
   const pts=faces.filter(f=>f[4]==='speedometer'&&['tky','dial'].includes(f[0])).flatMap(f=>f.slice(1,4));
   for(let tick=0;tick<=32;tick++){
    const a=-2.33+4.66*tick/32;
    assert(pts.some(v=>Math.hypot(v[1]-.796+.108*.985*Math.sin(a),v[2]-2.123-.108*.985*Math.cos(a))<.0021),name+' '+5*tick);
   }
  }
 }
 if(id==='W285'&&['End','Rear','Idle','Mid','Deluxe','Pan','Nobi'].includes(role)){
  if(['End','Rear','Idle'].includes(role)){
   const guard=localShapes.W285.guard;
   const well=faces.filter(f=>f[4]==='pilot'&&f[0]==='well');
   assert(well.length,name+' missing skirt recess');
   for(const f of well)for(const [,y,z] of f.slice(1,4)){
    const width=guard.low+(guard.W-guard.low)*Math.max(0,Math.min(1,(z-guard.b)/(guard.knee-guard.b)));
    assert(Math.abs(y)<width-.01,name+' skirt backing crosses outer skin');
   }
   const mask=faces.filter(f=>f[4]==='upper-mask'&&f[0]==='windscreen');
   assert(mask.length,name+' missing upper glazing');
   assert(has('sunrise-carrier'),name+' missing coupler support');
   for(const [mat,a,b,c,part] of faces){
    if(part!=='moulding'&&part!=='upper-mask')continue;
    // UE converts positions to cm, then normalizes the cross product
    // using a squared threshold of 1e-8. Allow headroom for FBX rounding.
    const area=cross(sub(b,c),sub(a,c));
    assert(dot(area,area)*1e8>1e-8,name+' '+part+'/'+mat+' sliver at '+a.slice(0,3));
   }
  }
  assert(has('sunrise-cove'),name+' missing roof band');
  if(!['Pan','Nobi'].includes(role)){
   // Upper windows must turn onto the roof, with intermediate stations.
   // The single-floor motor cars retain their own bed-height glazing.
   const rows=new Map();
   for(const [mat,a,b,c,part] of faces){
    if(part!=='saloon-window'||mat!=='clear')continue;
    for(const [,y,z] of [a,b,c])if(z>=2.7)rows.set(z,Math.abs(y));
   }
   const top=Math.max(...rows.keys());
   assert(top>3.65&&rows.size>=5,name+' flat or truncated upper glass');
   assert(rows.get(top)<rows.get(Math.min(...rows.keys()))-.13,name+' missing inward rake');
   assert(has('low-body'),name+' missing lower fairing');
  }
  const scale=['End','Rear','Idle'].includes(role)?21.67/20:21.30/20;
  const wheels=new Set();
  for(const f of faces)if(f[4]==='wheels'&&f[0]==='wheel')for(const v of f.slice(1,4)){
   if(Math.abs(Math.abs(v[1])-.61)>1e-6)continue;
   const x=v[0]*scale,axle=Math.sign(x)*(Math.abs(x)<6.9?5.85:7.95);
   const radius=Math.hypot(x-axle,v[2]-.43);
   if(radius<1e-6)continue;
   assert(Math.abs(radius-.43)<1e-6,name+' out of round');
   wheels.add([axle,Math.sign(v[1])].join('/'));
  }
  assert.equal(wheels.size,8,name+' missing wheel');
  assert.equal(has('sunrise-yaw'),lod<2,name);
  if(!lod)assert(has(['Pan','Nobi'].includes(role)?'sunrise-drive':'sunrise-trailer'),name);
  if(role==='Nobi')assert.equal(faces.filter(f=>f[4]==='nobi-carpet'&&f[0]==='liner').length,lod<2?28*12:0,name);
  assert.equal(has('room-basin'),role==='Deluxe'&&lod<2,name);
 }
 if(!body)return;
 if(lod<2)assert(has('inside-wall')&&has('inside-sill')&&has('inner-window'),name);
 if(id==='G313' && lod<2)assert(has('tokai-box')&&has('tokai-bench'),name);
 if(!lod)assert(has(id==='W285'?'berth-trim':'inside-trim'),name);
 if(id==='W285' && lod<2){
  assert(has('berth'),name);
  assert.equal(has('lounge'),role==='Pan',name);
  assert.equal(has('room-desk'),role==='Deluxe',name);
  assert.equal(has('brake-resistors'),role==='Pan'||role==='Nobi',name);
  assert.equal(has('spare-collector'),role==='Pan'||role==='Nobi',name);
 }
 if(id==='G315'){
  const bands=faces.filter(f=>f[4]==='window-band');
  assert(bands.length>0,name);
  let orange=false;
  for(const [,a,b,c] of bands){
   for(const pt of [a,b,c]){
    assert(pt[2]>=1.79 && pt[2]<=3.05,name+' missing belt at window height');
    if(pt[2]>2.2&&pt[6]>.8&&pt[7]<.4&&pt[8]<.1)orange=true;
    const doors=end||rear?localShapes.G315.doors:localShapes.G315.midDoors;
    assert(doors.every(x=>Math.abs(x-pt[0])>=.65),name+' band across moving door');
   }
  }
  assert(orange,name+' missing orange window surround');
 }
 if(id==='U223'){
  assert(has('airport-gradient'),name);
  const blues=faces.filter(f=>f[4]==='airport-gradient').flatMap(f=>f.slice(1,4));
  assert(blues.some(p=>p[8]>.9)&&blues.some(p=>p[8]>p[6]*3),name+' missing colour gradient');
 }
 if(!end&&!rear)return;
 if(['G313','G315','U223','U115','U113'].includes(id)){
  const on=faces.filter(f=>f[4]==='lamps'&&['beam','led','warm','tail'].includes(f[0]));
  assert(on.length,name+' no lamps');
  assert(on.every(f=>(f[0]==='tail')===rear),name+' head and tail lamps interchanged');
  for(const side of [-1,1])assert(on.some(f=>f[1][1]*side>.5),name+' asymmetric marker');
  if(id==='U223')assert(on.every(f=>f[1][2]<(rear?1.21:1.61)),name+' original lamp positions');
  if(id==='G313'){
   assert(has('gangway-surround')&&has('cheek')&&has('bridge-plate'),name);
   assert(rear||on.some(f=>f[1][2]>3.25),name+' upper lamps');
   assert(on.every(f=>f[1][2]>3.25||(f[1][2]>1.65&&f[1][2]<1.89)),name+' lower lamps outside stripe');
  }
  if(id==='G315')assert(has('bridge-plate')&&has('gangway-surround'),name);
 }
}
let checked=0,count=0;
for(const name of all){
 const [,series,role]=name.split('_'),local=localShapes[series.slice(2)];
 if(process.argv.length>2&&!process.argv.slice(2).some(k=>series==='B3'+k))continue;
 const levels=[];
 for(let lod=0;lod<3;lod++){
  const {faces}=buildMesh(name,lod);
  assert(faces.length,name);
  if(local)checkCalibration(faces,name,local.id,role,lod);
  const groups=new Set();
  let xmin=20,xmax=-20,zmin=8,zmax=0;
  for(const [mat,a,b,c,part] of faces){
   groups.add(part);
   assert(Object.hasOwn(palette,mat),mat);
   for(const u of [a,b,c]){
    if(u.length!==9 || !u.every(Number.isFinite))assert.fail(name+' invalid vertex '+mat);
    xmin=Math.min(xmin,u[0]);xmax=Math.max(xmax,u[0]);zmin=Math.min(zmin,u[2]);zmax=Math.max(zmax,u[2]);
   }
  }
  // Locomotives and wagons have lengths of their own.
  if(/^B3(F210|F510|H200|F64|F62|Koki|Taki)$/.test(series))assert(xmax-xmin>12&&xmax-xmin<25.2&&zmin>=-.072&&zmax<5.55,name+' '+xmin+' '+xmax);
  else if(['End','Rear','Idle'].includes(role)){
   assert(xmin>=-10.6&&xmax<=10.6&&xmax>(series==='B3F63'?9:series==='B3D11'?8.7:9.62)&&zmin>=-.072&&zmax<5.55,name);
   if(local){
    assert(groups.has('windscreen')&&groups.has('saloon-shell'),name);
    if(lod<2)assert(groups.has('cab-lining'),name);
   }
  }
  if(role==='Desk'){
   assert(groups.has('speedometer')&&groups.has('controller-indicator')&&groups.has('control-binnacles'),name);
   assert(xmin>=-2.82&&xmax<-.124&&zmax<=(series==='B3F63'?3.45:2.77),name);
  }
  if(series==='B3L189'&&role==='End'){
   // BranchStock.h raises the driving eye by .76 m in the high cab.
   const glass=pathTest(faces,name,[7.85,.82,2.655+.76],rays);
   assert.equal(glass,rays.length,name+' holes in front glass');
   checked+=rays.length;
  }
  if(series==='B3D11'&&role==='End'){
   // One 18 m car with a cab at each end: look out of both.
   for(const e of [1,-1]){
    const glass=pathTest(faces,name,[6.85,.82,2.655],rays);
    assert.equal(glass,rays.length,name+' holes in front glass');
    checked+=rays.length;
    for(const f of faces)for(const p of f.slice(1,4)){p[0]*=-1;p[1]*=-1}
    const lit=faces.filter(f=>f[4]==='lamps'&&f[0]==='beam').map(f=>f[1][0]);
    assert(lit.length&&lit.every(x=>x*e<0),name+' head lamps at the wrong end');
   }
  }
  if(role==='Upper'&&series!=='B3Koki')assert(groups.has('observation-windows'));
  // Nobody drives the E259: its high cab is closed off behind dark glass.
  if(local&&!local.dome&&['End','Desk','Board','Rapid','Special','Urawa','Omiya'].includes(role)){
   // The E353 is driven .85 m higher, .50 m further back and nearer the middle.
   const high=local.id==='C353'&&role!=='Desk';
   // Convert from the elevated eye to the 20 m unscaled body.
   const origin=local.id==='W285'?(role==='Desk'?[-2.15,.82,2.655]:[10-2.15/1.0835,.60,3.485]):[role==='Desk'?-2.15:high?7.35:7.85,high?.46:.82,high?3.505:2.655];
   if(local.id==='W285' && role==='Desk'){
    pathTest(faces,name+' Okayama',[-1.68,.82,2.61],rays);
    checked+=rays.length;
   }
   if(local.id==='W285' && role==='End'){
    const eye=[10-1.68/1.0835,.60,3.44];
    assert.equal(pathTest(faces,name+' Okayama',eye,rays),rays.length);
    checked+=rays.length;
   }
   const glass=pathTest(faces,name,origin,rays);
   if(role==='End')assert.equal(glass,rays.length,name+' holes in front glass');
   checked+=rays.length;
  }
  if(local&&local.driverLight&&['End','Rear','Desk'].includes(role)){
   const [l,r,b,t]=local.driverLight,desk=role==='Desk';
   const eye=[desk?-2.15:7.85,.82,2.655];
   const side=[];
   // Extend just beyond the side skin. Detect accidental fillers in either
   // the glazing cutout, the inner cab return or the moving desk frame.
   for(const x of [l+.079,(l+r)/2,r-.079])for(const z of [b+.103,t-.105])
    side.push([(x-7.85)*1.37,(local.half-.82)*1.37,(z-2.655)*1.37]);
   const panes=pathTest(faces,name,eye,side);
   if(!desk)assert.equal(panes,side.length,name+' side light missing');
   checked+=side.length;
  }
  if(local&&local.jnr&&['End','Rear','Idle','Mid','Pan'].includes(role)){
   // Probe the centre of every separate clear opening. A frame on top
   // of an uncut sheet otherwise passes the vertex and material checks.
   const apertures=new Map();
   for(const [mat,p,q,r,part] of faces){
    if(part!=='saloon-window'||mat!=='clear')continue;
    const a=Math.sign(p[1]);
    const x=(Math.min(p[0],q[0],r[0])+Math.max(p[0],q[0],r[0]))*.5;
    const z=Math.min(p[2],q[2],r[2])*.309+Math.max(p[2],q[2],r[2])*.691;
    apertures.set(a+'_'+x.toFixed(4),[a,x,z]);
   }
   assert(apertures.size>=20,name+' missing side apertures');
   for(const [a,x,z] of apertures.values()){
    assert.equal(pathTest(faces,name+' x='+x,[x,a*1.54,z],[[0,-a*.206,0]]),1,name+' opaque bay');
    checked++;
   }
  }
  levels.push(faces.length);
 }
 // The folding-door 189 has only a fixed step plate here.
 assert(levels[2]<levels[0]||levels[0]<=12,name+' distant LOD too heavy');
 ++count;
 console.log(name,levels.join('/'));
}
assert(count>0);
console.log('PASS',count,'meshes x 3 LOD,',checked,'sight line checks');
