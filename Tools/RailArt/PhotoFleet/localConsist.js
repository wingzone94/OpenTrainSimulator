const localRoles=id=>{
 const s=localShapes[id],roles=['End','Rear','Leaf','Desk'];
 for(let i=1;i<s.cars-1;i++){
  const role=(s.pan&(1<<i))?'Pan':'Mid';
  if(!roles.includes(role))roles.push(role);
 }
 if(id==='N233')roles.push('Omiya','Urawa','Return');
 else if(id==='S233')roles.push('City','Inland','Kawagoe');
 else if(!s.jnr&&localShapes[id].kin!=='G211'&&id!=='G211')roles.push('Board','Return');
 if(id==='A131')roles.push('Chiba');
 return roles;
};
function localCar(m,id,role){
 const back=role==='Rear',lead=role==='End'||back;
 // Both services run towards Uno. KuHa 111-2071 and KuHa 115-348 are
 // the leading cars, with the toilet on local -Y at the gangway end.
 const s={...localShapes[id],back,jnrWC:role==='End'&&!!localShapes[id].jnr};
 if(role==='Desk')return branchDesk(m,id);
 if(role==='Leaf')return branchLeaf(m,s);
 if(['Omiya','Urawa','Board','Return','Chiba','City','Inland','Kawagoe'].includes(role))return localSign(m,s,role);
 const pan=role==='Pan'||(back&&(s.pan&1));
 frameBody(m,s,lead);
 running(m,s,lead,pan,back);
 overhead(m,s,lead,pan,back);
 localInterior(m,s,lead);
 if(lead){
  const nose=new Mesh(m.lod);
  nose.localNose=true;
  localFace(nose,s);
  throughGlass(m,s,nose);
  if(m.mid)innerCabShell(m,s);
 }
}
function localPreview(m,o){
 const {id,back=false,middle=false,side=-1,open=0,pan=false}=o;
 const s=localShapes[id],role=middle?(pan?'Pan':'Mid'):back?'Rear':'End';
 localCar(m,id,role);
 if(!middle)m.add(buildMesh('RSO_B3'+id+'_Desk',m.lod),10.);
 if(!middle && !s.jnr && localShapes[id].kin!=='G211'&&id!=='G211')localSign(m,s,o.board||'Board');
 const leaf=new Mesh(m.lod);
 branchLeaf(leaf,s);
 for(const x of middle?s.midDoors:s.doors)for(const a of both)for(const h of both)
  m.add(leaf,x+.65*h*(.5+(a===side?open:0)),s.half*a,0,a);
}
