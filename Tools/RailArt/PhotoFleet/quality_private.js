// Hand-fitted profiles from the side views in docs/QUALITY_PRIVATE.md.
// Local +X points toward the cab. Leave door/collector and collision datums alone.
function qualityPrivate(s){
 const id=s.id||Object.keys(stock).find(key=>stock[key]===s);
 // Stations for visible short aerials, measured independently of HVAC covers.
 // The leads share a roof recipe with their reversed ends; midAc stays separate.
 const roof=(center,length,stations)=>{
  s.ac=[[center,length]];
  if(stations)s.beacons=stations.map(x=>({x,h:.21,r:.049}));
 };
 // The shared guestStock is shallow-copied. Replace nested objects on this car.
 const board=(bay,w)=>{
  s.sideSign={...s.sideSign,midBay:s.sideSign.midBay??s.sideSign.bay,bay,w};
 };
 switch(id){
  case 'T3000R': // 3112: two aerials ahead of the cover
   s.beacons=[{x:7.31,h:.22},{x:3.98,h:.22}];
   break;
  case 'T3000': // Original mask, 3102 reference
   roof(.13,4.33,[7.49,4.03]);
   break;
  case 'T3020':
   s.beacons=[{x:7.88,h:.18},{x:3.18,h:.18}];
   break;
  case 'T5080':
   roof(-.21,4.84,[8.75]);
   break;
  case 'T50504000':
   roof(-.34,4.79,[7.10,3.98]);
   break;
  case 'T50A':
   roof(-.39,5.14,[7.31,4.24]);
   break;
  case 'T505': // Use only the roof silhouette from the pre-renewal photograph.
   roof(-.35,5.02,[7.20,4.11]);
   break;
  case 'S8000':
   roof(-.15,3.92,[5.49]);
   break;
  case 'S9000': // 9504: long segmented cover with separate short rear section
   s.ac=[[-7.24,2.47],[1.31,10.96]];
   break;
  case 'S10000':
   roof(-.54,3.36,[3.09]);
   break;
  case 'S11000':
   roof(-.73,4.10,[8.94,5.90]);
   break;
  case 'S12000':
   s.beacons=[{x:7.82,h:.24},{x:4.17,h:.18},{x:2.88,h:.24},{x:-4.68,h:.17}];
   break;
  case 'S20000':
   roof(-.41,4.85,[6.55,3.51]);
   break;
  case 'O400': // 4057: uninterrupted glazing in each passenger bay
   roof(-1.02,3.83,[8.43,6.42,3.68]);
   Object.assign(s,{windows:1,paneWidth:1.88,windowCorner:.15});
   board(2,.54);
   break;
  case 'C160':
   s.seatMat='navseat';
   roof(-.37,4.86);
   Object.assign(s,{windows:1,paneWidth:1.84,paneLights:2,windowCorner:.13});
   board(1,.48);
   break;
  case 'P05':
   s.seatMat='upholstery';
   roof(-.49,5.18,[7.90,4.11]);
   Object.assign(s,{paneWidth:1.82,paneLights:2});
   s.sideSign={bay:1,midBay:2,w:.49,b:3.095,t:3.256};
   break;
  case 'P07':
   s.seatMat='upholstery';
   roof(-.04,5.17,[7.46,4.51]);
   board(1,.49);
   break;
  case 'P15':
   roof(-.48,5.26,[8.42,4.56]);
   board(2,.47);
   break;
  case 'M100':
   roof(-.42,5.21,[7.98,5.94,4.02]);
   Object.assign(s,{paneLights:2,paneWidth:1.85});
   board(1,.51);
   break;
  case 'M17T': // ten-car 17103
   roof(-.44,5.18,[6.98,3.99]);
   Object.assign(s,{paneLights:2,paneWidth:1.86});
   board(1,.64);
   break;
  case 'M170': // eight-car 17182
   roof(-.39,5.17,[7.04,4.04]);
   Object.assign(s,{paneLights:2,paneWidth:1.84});
   board(1,.68);
   break;
  case 'S600':
   roof(-.36,4.31);
   s.paneLights=2;
   board(2,.58);
   break;
  case 'S400':
   roof(-.31,4.81,[7.86,5.90,4.02]);
   Object.assign(s,{paneLights:2,paneWidth:1.84,windowCorner:.12});
   break;
  case 'T900': // 9108: split the long casing at the two visible central seams.
   s.ac=[[-3.54,6.32],[3.01,6.39]];
   // 9108 has two separate panes in a 2.05 m opening, including the pillar.
   Object.assign(s,{windows:2,split:.105,paneWidth:undefined,windowCorner:.05,
     bayWindows:{margin:.69,endMargin:.217,endEdge:.261,panes:2,mullionW:.052}});
   board(2,.52);
   break;
  case 'T507':
   roof(-.38,5.22);
   board(2,.57);
   break;
  case 'PKQ': // One roof unit on 1065, no change to the engine's coupling pitch.
   roof(-.65,3.59);
   // 1065 has a single uninterrupted light between adjacent doors.
   Object.assign(s,{windows:1,paneWidth:2.46,windowCorner:.055});
   break;
 }
}

// The shared console is wider than the strongly curved 16000 nose. Draw its
// shell back behind the lining; the instruments and handles stay in place.
function deskInside(m,F){
 for(const f of m.faces)if(f[4]==='desk')for(const v of f.slice(1,4))
  v[0]=Math.min(v[0],F(v[1],v[2])[0]-10.13);
}

// The 383's windscreen rakes far back over the console. Gather the outer end
// of the board and hold everything behind the glass. The two dials, whose
// pointers are driven by the game, lie inboard of the fold and stay put.
function deskUnderRake(m,F){
 const fold=.90,moved=new Set();
 for(const f of m.faces)for(const v of f.slice(1,4)){
  if(moved.has(v))continue;moved.add(v);
  if(abs(v[1])>fold)v[1]=Math.sign(v[1])*(fold+(abs(v[1])-fold)*.45);
  if(f[4]!=='speedometer'&&f[4]!=='controller-indicator')v[0]=Math.min(v[0],F(v[1],v[2])[0]-10.09);
 }
}

// The folded front of the 07 would otherwise let the outer fittings show outside.
function cabInside(m,F,x0,parts){
 const seen=new Set();
 for(const f of m.faces)if(parts.includes(f[4]))for(const v of f.slice(1,4)){
  if(seen.has(v))continue;seen.add(v);
  v[0]=Math.min(v[0],F(v[1],v[2])[0]-x0-.06);
 }
}
// Explicit dispatch at the assembly boundary keeps non-Metro generators intact.
function qualityPrivateCar(m,id,role){
 localCar(m,id,role);
 if(role==='Desk'&&(id==='C160'||id==='O400'))deskInside(m,faceMap(localShapes[id]));
 if(role==='Desk'&&(id==='M170'||id==='M17T'))cabInside(m,faceMap(localShapes[id]),10,['desk']);
 if(id==='P07'){
  const F=faceMap(localShapes.P07);
  if(role==='Desk')cabInside(m,F,10,['desk','assistant-desk']);
  if(role==='End'||role==='Rear')cabInside(m,F,0,['cab-interior','cab-lining']);
 }
 if(role==='Desk'&&(id==='C383'||id==='C353'))deskUnderRake(m,faceMap(localShapes[id]));
 if(!m.near)return;
 if(role==='Desk'&&['P07','P15','C160'].includes(id))metroDeskTrim(m,id);
 if((id==='P15'||id==='C160')&&['End','Rear','Mid','Pan'].includes(role))
  metroDividers(m,localShapes[id],role==='End'||role==='Rear');
}
