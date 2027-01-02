// The end joined to another set shows no lamps.
function idleLamps(m){
 const off={beam:'marker',warm:'marker',led:'marker',tail:'unlit'};
 for(const f of m.faces)if(off[f[0]])f[0]=off[f[0]];
}
const localRoles=id=>{
 const s=localShapes[id],roles=['End','Rear','Leaf'];
 if(!s.passing)roles.push('Desk'); // nobody drives the trains met on the way
 if(s.idle||s.coupled)roles.push('Idle');
 for(let i=1;i<s.cars-1;i++){
  const role=(s.pan&(1<<i))?'Pan':'Mid';
  if(!roles.includes(role))roles.push(role);
 }
 if(id==='W285')roles.push('Nobi','Deluxe');
 if(id==='W321')roles.push('EndPan','RearPan');
 if(s.spareCars)roles.push('PanSpare');
 if(s.signs)roles.push(...Object.keys(s.signs));
 else if(quietNose(id)){if(leadLeaf(id))roles.push('LeafEnd')}
 else if(id==='N233')roles.push('Omiya','Urawa','Return');
 else if(id==='S233')roles.push('City','Inland','Kawagoe','Fujisawa');
 else if(!s.jnr&&localShapes[id].kin!=='G211'&&id!=='G211')roles.push('Board','Return');
 if(id==='A131')roles.push('Mid','Chiba'); // three cars on the Abiko line
 return roles;
};
function localCar(m,id,role){
 const back=role==='Rear'||role==='RearPan',lead=role==='End'||role==='EndPan'||role==='Idle'||back;
 // Both services run towards Uno. KuHa 111-2071 and KuHa 115-348 are
 // the leading cars, with the toilet on local -Y at the gangway end.
 const s={...localShapes[id],back,jnrWC:role==='End'&&!!localShapes[id].jnr};
 // Keep the normal side displays on all other KE5 roles.
 if(id==='KE5'&&role==='Idle')s.idle=true;
 if(id==='C373'&&!m.mid){
  // Base silver on the distant moving leaf, without a duplicate full-height layer.
  s.leafZones=s.leafZones.slice(1);
  if(role==='Leaf')s.tone=paintB3('d2d5d8');
 }
 if(role==='Desk')return branchDesk(m,id);
 if(role==='Leaf')return branchLeaf(m,s);
 // The leading car is white as far as its first pair of doors.
 if(role==='LeafEnd'&&s.doors.length===1&&id!=='C85')return branchLeaf(m,s);
 if(role==='LeafEnd')return branchLeaf(m,{...s,leafZones:s.leafEndZones||s.zones.filter(z=>!z[3])});
 if(s.signs&&role in s.signs||['Omiya','Urawa','Board','Return','Chiba','City','Inland','Kawagoe','Fujisawa'].includes(role))return localSign(m,s,role);
 if(id==='W285'&&!lead)sunriseLayout(s,role);
 const pan=role==='Nobi'||role==='Pan'||role==='PanSpare'||role==='EndPan'||role==='RearPan'||(back&&(s.pan&1));
 s.spareCollector=role==='PanSpare';
 frameBody(m,s,lead);
 running(m,s,lead,pan,back);
 overhead(m,s,lead,pan,back);
 localInterior(m,s,lead);
 if(lead){
  const nose=new Mesh(m.lod);
  nose.localNose=true;
  // KE5 joined cabs use the rear unlit headlight housing (no emissive halo).
  localFace(nose,role==='Idle'&&(id==='KE5'||id==='W285')?{...s,back:true}:s);
  if(role==='Idle')idleLamps(nose);
  throughGlass(m,s,nose);
  if(m.mid&&s.prow)prowCab(m,s);
  else if(m.mid&&!s.dome)innerCabShell(m,s);
 }
 if(s.finish)twoFinish(m,s);if(s.id==='P07'&&lead)metroSwoosh(m,s);if(jnr115(s.id))paintTrim115(m,s);
}
function localPreview(m,o){
 const {id,back=false,middle=false,side=-1,open=0,pan=false}=o;
 const s=localShapes[id],role=middle?(pan?'Pan':'Mid'):back?'Rear':'End';
 localCar(m,id,role);
 if(!middle&&!s.passing)m.add(buildMesh('RSO_B3'+id+'_Desk',m.lod),10.);
 if(!middle && !s.jnr && !quietNose(id) && localShapes[id].kin!=='G211'&&id!=='G211')localSign(m,s,o.board||'Board');
 const leaf=new Mesh(m.lod),tip=new Mesh(m.lod);
 branchLeaf(leaf,s);localCar(tip,id,leadLeaf(id)&&!middle?'LeafEnd':'Leaf');
 for(const x of middle?s.midDoors:s.doors)for(const a of both)for(const h of both)
{
  const w=s.leafHalf?2*s.leafHalf:.65;if(s.solo&&h<0)continue;
  m.add(!middle&&x===s.doors.at(-1)?tip:leaf,s.solo?x:x+w*h*(.5+(a===side?open:0)),s.half*a,0,a);
 }
}
