// Single source for Blender, the gallery and release geometry checks.
// Apply the photographed variants once, before cataloguing any assets.
for(const spec of new Set([...Object.values(localShapes),...Object.values(stock)])){
 qualityEast(spec);
 qualityPrivate(spec);
 qualityExpress(spec);
}
const typesSO=['T3020','T50504000','T3000','T3000R','T5080','S11000','S8000','S9000','S10000'];
const roleSO=['End','Mid','Pan','Rear','Inland','City'];
function serviceSign(m,s,city){
 const F=s.design==='egg'?eggFace(m,s):faceMap(s);
 const destination=city?(s.name.startsWith('東急')?['新横浜','SHIN-YOKOHAMA']:['横浜','YOKOHAMA']):['海老名','EBINA'];
 m.part='destination';
 switch(s.design){
  case 'egg':display(m,F,0,3.269,1.474,.202,...destination,'各停',.042);break;
  case 'three':display(m,F,.681,3.195,1.006,.245,...destination,'各停',.068);break;
  case 'five':
   display(m,F,-.446,3.237,.664,.201,'各停','LOCAL','',.078);
   display(m,F,.439,3.237,.76,.201,...destination,'',.078);break;
  case 'wedge':
   display(m,F,.118,3.323,.55,.221,'各停','LOCAL','',.073,'amber');
   display(m,F,.786,3.323,.7,.221,...destination,'',.073,'amber');break;
  case 'naval':display(m,F,.276,3.281,1.096,.211,...destination,'各停',.077);break;
  case 'east':display(m,F,0,3.3,1.348,.222,...destination,'各停',.077);break;
 }
}
function commuterSO(m,id,role){
 const s=stock[id],back=role==='Rear',lead=role==='End'||back;
 if(role==='Inland'||role==='City')return serviceSign(m,s,role==='City');
 frameBody(m,s,lead);
 running(m,s,lead,!lead,back);
 overhead(m,s,lead,role==='Pan',back);
 if(lead){
  sideMark(m,s,back);
  const fronts={egg,three,five,wedge,naval,east};
  fronts[s.design](m,s,back);
 }
 // Toyoko and Meguro belts are vermilion rather than the crimson of the shared swatch.
 if((s.design==='three'||s.design==='five')&&!s.renewed){
  const dye=paintB3(s.design==='three'?'dd4a28':'d8382b');
  for(let i=0;i<m.faces.length;i++){const f=m.faces[i];if(f[0]==='tky')m.faces[i]=['white',...f.slice(1,4).map(v=>[...v.slice(0,6),v[6]*dye[0],v[7]*dye[1],v[8]*dye[2]]),f[4]]}
 }
 // The Sotetsu line blue is a royal blue; the shared swatch is too pale for it.
 if(s.top==='sblue')tintFaces(m,0,[.50,.66,.86],'sblue');
}
function localHP(m,trailer){
 const s={...stock.HF01,trailer};
 frameBody(m,s,true);hokuInterior(m,s);hokuShell(m,s);
 running(m,s,true,!trailer,trailer);overhead(m,s,true,trailer,trailer);
}
function boardHP(m,role){
 const [type,kind,dst,roman]=role==='Rapid'?['快速','RAPID','福井','FUKUI']:role==='South'?['普通','LOCAL','敦賀','TSURUGA']:['普通','LOCAL','大聖寺','DAISHOJI'];
 m.part='destination';
 display(m,hfDoor,0,3.396,.588,.228,type,kind,'',.032,'jade');
 display(m,hfF,.855,3.109,.563,.168,dst,roman,'',.045,'amber');
 if(!m.mid)return;
 for(const a of both){
  const F=flank(stock.HF01,a),G=(u,z,d)=>F(-a*u,z,d);
  lettering(m,G,dst,a*3.2,3.15,.414,.096,.024,'jade');
 }
}
const assets={
 R521_M:m=>localHP(m,false),R521_T:m=>localHP(m,true),R521_Door:leaf521,
 HF_Head:m=>hokuLights(m,false),HF_Tail:m=>hokuLights(m,true),Cab521:cab521,
 HF_Rapid:m=>boardHP(m,'Rapid'),HF_South:m=>boardHP(m,'South'),HF_Local:m=>boardHP(m,'Local')
};
for(const p of ['HF','JR','IR'])for(const suffix of ['Band','Leaf'])
 assets[(p==='HF'?p:p+'521')+'_'+suffix]=m=>hfPaint(m,p,suffix==='Leaf');
for(const id of typesSO)for(const role of roleSO)assets['Meet'+id+'_'+role]=m=>commuterSO(m,id,role);
for(const id of ['S12000','S20000'])for(const role of ['End','Rear','Mid','Pan','Leaf','City','Inland','Ogawa','Kawagoe','0','1','2','3'])
 assets['RSO_'+id+'_'+role]=m=>navyBody(m,stock[id],role);
for(const id of ['J681','J683'])for(const role of ['End','Rear','Mid','Pan'])
 assets['RSO_'+id+'_'+role]=m=>express(m,stock[id],role);
for(const id of throughStock)for(const role of ['End','Rear','Mid','Pan','Leaf','City','Inland']){
 // The two 3000 liveries share doors and destination displays. The narrow
 // stainless 5080 and 3020 have the same movable leaf.
 if(id==='T3000R'&&['Leaf','City','Inland'].includes(role))continue;
 if(id==='T5080'&&role==='Leaf')continue;
 assets['RSO_'+id+'_'+role]=m=>throughBody(m,id,role);
}
for(const role of ['End','Rear','Mid','Pan','Leaf','Desk','Board','Return','Express','ExpressUp','Sakuragicho','ExpressSakuragicho'])for(const id of ['T505','T50A'])assets['RSO_B3'+id+'_'+role]=m=>throughBody(m,id,role);
// Meguro Line. The two 3000 liveries share their destination displays.
for(const id of ['T3020','T3000','T5080'])for(const role of ['Hiyoshi','ExpressHiyoshi','Meguro','ExpressMeguro'])assets['RSO_'+id+'_'+role]=m=>throughBody(m,id,role);
for(const role of ['Motomachi','Shibuya'])assets['RSO_T50504000_'+role]=m=>throughBody(m,'T50504000',role);
assets.RSO_T50504000_Ogawa=m=>throughBody(m,'T50504000','Ogawa');
for(const role of ['Mid','Cab'])assets['RSO_EbinaRed_'+role]=m=>ebinaVehicle(m,true,role==='Cab');
// The blue trains in the yard are the 4000 class met on the line, lamps out.
for(const [role,part] of [['Cab','End'],['Mid','Mid']])assets['RSO_EbinaBlue_'+role]=m=>{odawaraVehicle(m,'Odakyu',part,true);idleLamps(m)};
for(const id in odawaraFamilies)for(const role of ['End','Mid','Pan','Rear'])
 assets['RSO_Oda'+id+'_'+role]=m=>odawaraVehicle(m,id,role);
for(const id in localShapes)for(const role of localRoles(id))
 assets['RSO_B3'+id+'_'+role]=m=>qualityPrivateCar(m,id,role);
for(const id in romanceRoles)for(const role of romanceRoles[id])
 assets['RSO_B3'+id+'_'+role]=m=>romance(m,id,role);
for(const role of ['End','Rear','Mid','Pan','Desk','Leaf'])assets['RSO_B3L189_'+role]=m=>role==='Desk'?asamaDesk(m):role==='Leaf'?asamaLeaf(m):asama(m,role);
assets.RSO_B3M600_Idle=m=>mseOwn(m,'Idle');
for(const role of ['End','Rear','Mid','Pan','Desk','Leaf']){
 assets['RSO_B3L183_'+role]=m=>role==='Desk'?asamaDesk(m):role==='Leaf'?asamaLeaf(m):express183(m,role);
 assets['RSO_B3M600_'+role]=m=>mseOwn(m,role);
}
for(const role of ['End','Rear','Desk'])assets['RSO_B3F63_'+role]=m=>role==='Desk'?ef63Desk(m):ef63(m,role==='Rear');
for(const id in freightAssets)assets['RSO_B3'+id]=freightAssets[id];
// One car with a cab at each end. The desk is the 313's: JR Central's own.
assets.RSO_B3D11_End=kihaCar;assets.RSO_B3D11_Leaf=kihaLeaf;assets.RSO_B3D11_Desk=m=>branchDesk(m,'G313');
// Header and ceiling of the Toyoko line cabs. The shell is open inside, so
// the wires showed above the windscreen. Origin: coupling face.
assets.RSO_CabHood=m=>{
 m.part='cab-lining';
 m.box('rubber',-.64,0,3.09,.05,2.56,.20);
 m.box('liner',-1.95,0,3.205,2.66,2.60,.03);
 m.box('gunmetal',-.70,0,2.985,.09,2.50,.022);
 for(const a of both)m.box('liner',-2.1,a*1.29,3.10,2.3,.03,.20);
};
for(const id in roadVehicles)assets['RSO_RV_'+id]=roadVehicles[id];
function buildMesh(name,lod=0){
 const m=new Mesh(lod);
 assets[name](m);
 if(!m.faces.length)throw Error('empty '+name);
 return m;
}
function assemble(o={}){
 const {id='T3020',back=false,lod=0,paint='HF',open=0,side=-1,city=false,route='Rapid',middle=false,pan=false}=o;
 const m=new Mesh(lod);
 if(roadVehicles[id]){roadVehicles[id](m)}else if(id==='L189'){asama(m,middle?(pan?'Pan':'Mid'):back?'Rear':'End')}else if(id==='F63'){ef63(m,back)}else if(romanceRoles[id]){romance(m,id,o.upper?'Upper':middle?(pan?'Pan':'Mid'):back?'Rear':'End')}else if(localShapes[id]){localPreview(m,o)}else if(stock[id]?.design==='limited'){express(m,stock[id],middle?(pan?'Pan':'Mid'):back?'Rear':'End')}else if(stock[id]?.rider){navyPreview(m,o)}else if(id==='HF01'){
  const p=paint==='HF'?paint:paint+'521';
  localHP(m,back);hokuLights(m,back);boardHP(m,route);
  hfPaint(m,paint,false);
  m.add(buildMesh('Cab521',lod),10.05);
  const leaf=buildMesh('R521_Door',lod);hfPaint(leaf,paint,true);
  for(const x of stock.HF01.doors)for(const a of both)for(const h of both)
   m.add(leaf,x+.65*h*(.5+(a===side?open:0)),1.44*a,0,a);
 }else{
  commuterSO(m,id,middle?(pan?'Pan':'Mid'):back?'Rear':'End');
  if(!middle)serviceSign(m,stock[id],city);
 }
 return m;
}
