// The same triangle stream goes to the interactive catalogue and the FBX bridge.
// Coordinates are in metres. Normals can remain hard at a crease or be specified
// per corner on a continuous surface. The last three channels are linear tint/AO.
function point(p,n,tint){
 const c=typeof tint==='number'?[tint,tint,tint]:tint||[1,1,1];
 return [p[0],p[1],p[2],n[0],n[1],n[2],c[0],c[1],c[2]];
}
const ortho=(axis,x,y,z)=>axis===0?(u,v,d)=>[x+d,y+u,z+v]:
 axis===1?(u,v,d)=>[x+u,y-d,z+v]:(u,v,d)=>[x+u,y+v,z+d];
const profile=(w,h,r,n)=>{
 if(r<=0)return [[-w/2,-h/2],[w/2,-h/2],[w/2,h/2],[-w/2,h/2]];
 r=Math.min(r,.499*w,.499*h);
 const out=[];
 for(let j=0;j<4;j++){
  const x=(j===1||j===2?-1:1)*(w/2-r),y=(j>=2?-1:1)*(h/2-r);
  for(let i=0;i<=n;i++){
   const a=(j+i/n)*pi/2;
   out.push([x+r*cos(a),y+r*sin(a)]);
  }
 }
 return out;
};
function cutline(start,end,n){
 return n===1?[start,end]:samples(start,end,n);
}
function roundedRows(base,top,rb,rt,n,m){
 const Z=[];
 if(rb) for(let i=0;i<n;i++)Z.push(base+rb*(1-cos(pi*.5*i/n)));
 Z.push(...samples(base+rb,top-rt,m));
 if(rt)for(let i=1;i<=n;i++)Z.push(top-rt+rt*sin(pi*.5*i/n));
 return Z;
}
function inset(z,b,t,rb,rt){
 const d=z<b+rb?z-b:t-z,r=z<b+rb?rb:rt;
 return d>=r||!r?0:r-sqrt(Math.max(0,d*(2*r-d)));
}
// Detail level of the mesh being built; coarser levels take fewer rows up a curved side.
let rowDetail=0;
class Mesh {
 constructor(lod=0){
  rowDetail=lod;
  this.lod=lod; this.near=!lod; this.mid=lod<2;
  this.faces=[]; this.part='shell'; this.sides=[12,7,4][lod]; this.round=[4,2,1][lod];
 }
 L(a,b,c){return this.near?a:this.mid?b:c}
 tri(mat,a,b,c,rev=false){
  if(rev){const tmp=b;b=c;c=tmp}
  const n=cross(sub(b,a),sub(c,a));
  const ls=dot(n,n);
  if(ls<1e-18)return;
  if(a.length<6){
   const u=mul(n,1/sqrt(ls));
   a=point(a,u); b=point(b,u); c=point(c,u);
  }else{
   // At the exact tip of a taper, use this triangle's normal if a derivative vanishes.
   if(!(a[3]||a[4]||a[5]))a=point(a,unit(n),a.slice(6));
   if(!(b[3]||b[4]||b[5]))b=point(b,unit(n),b.slice(6));
   if(!(c[3]||c[4]||c[5]))c=point(c,unit(n),c.slice(6));
  }
  this.faces.push([mat,a,b,c,this.part]);
 }
 quad(mat,a,b,c,d,rev=false){
  this.tri(mat,a,b,c,rev);
  this.tri(mat,a,c,d,rev);
 }
 grid(mat,rows,rev=false,rounded=false,tint=null){
  const n=rows.length-1,m=rows[0].length-1;
  let P=rows;
  if(rounded||tint!==null){
   P=rows.map((row,j)=>row.map((p,i)=>{
    const x=sub(row[Math.min(i+1,m)],row[Math.max(i-1,0)]);
    const y=sub(rows[Math.min(j+1,n)][i],rows[Math.max(j-1,0)][i]);
    return point(p,unit(rev?cross(y,x):cross(x,y)),typeof tint==='function'?tint(p,j,i):tint);
   }));
  }
  for(let j=0;j<n;j++)for(let i=0;i<m;i++)
   this.quad(mat,P[j][i],P[j][i+1],P[j+1][i+1],P[j+1][i],rev);
 }
 surface(mat,fn,A,B,rev=false,smooth=true,tint=null){
  this.grid(mat,B.map(b=>A.map(a=>fn(a,b))),rev,smooth,tint);
 }
 // Skin warped onto an existing surface. Optional scalar functions at edges
 // allow a window or band to follow a taper or an arched roof.
 patch(mat,F,u0,u1,b,t,depth=0,r=0,nu=1,nv=1,rev=false,tint=null){
  const rv=Math.min(.499*(t-b),typeof u0==='number'&&typeof u1==='number'?.499*(u1-u0):1);
  const rb=Math.min(rv,Array.isArray(r)?r[0]:r),rt=Math.min(rv,Array.isArray(r)?r[1]:r);
  const V=roundedRows(b,t,rb,rt,this.round,nv),U=cutline(0,1,nu);
  this.grid(mat,V.map(z=>{
   const q=inset(z,b,t,rb,rt);
   const a=(typeof u0==='number'?u0:u0(z))+q;
   const h=(typeof u1==='number'?u1:u1(z))-q;
   return U.map(i=>F(mix(a,h,i),z,depth));
  }),rev,true,tint);
 }
 // A pair of endpoints per sample. This also covers ruled flanks and pinstripes.
 ribbon(mat,F,ts,edge0,edge1,depth=0,rev=false,tint=null){
  this.grid(mat,[edge0,edge1].map(fn=>ts.map(t=>F(...fn(t),depth))),rev,true,tint);
 }
 loft(mat,rings,caps=true,rev=false,rounded=false){
  const n=rings[0].length;
  if(caps){
   const r=rings[0],s=rings[rings.length-1];
   for(let i=1;i<n-1;i++){this.tri(mat,r[0],r[i+1],r[i],rev);this.tri(mat,s[0],s[i],s[i+1],rev)}
  }
  let P=rings;
  if(rounded)P=rings.map((r,j)=>r.map((p,i)=>{
   const x=sub(r[(i+1)%n],r[(i+n-1)%n]);
   const y=sub(rings[Math.min(j+1,rings.length-1)][i],rings[Math.max(0,j-1)][i]);
   return point(p,unit(rev?cross(y,x):cross(x,y)));
  }));
  for(let j=0;j<P.length-1;j++){
   const a=P[j],b=P[j+1];
   for(let i=0;i<n;i++){const k=(i+1)%n;this.quad(mat,a[i],a[k],b[k],b[i],rev)}
  }
 }
 block(mat,F,w,h,r,t,bevel=0,n=this.round){
  if(Math.min(w,h,t)<=0)return;
  const b=Math.min(bevel,.41*t,.49*r,.21*w,.21*h);
  const sections=b>0&&this.near?[[-.5*t,b],[-.5*t+b,0],[.5*t-b,0],[.5*t,b]]:[[-.5*t,0],[.5*t,0]];
  this.loft(mat,sections.map(([d,e])=>profile(w-2*e,h-2*e,r-e,n).map(([u,v])=>F(u,v,d))));
 }
 box(mat,x,y,z,l,w,h){
  if(Math.min(l,w,h)<=0)return;
  // Castings and equipment cases have eased edges. Cut the XZ outline
  // only, leaving mounting planes, attachment centres and distant LODs intact.
  if(this.near && ['suspension','underframe','floor-equipment','truck','axlebox','air-conditioning'].includes(this.part)
    && ['hub','steel','cast','bogie','gunmetal','edge','under','satin','roof','tin'].includes(mat)
    && Math.min(l,w,h)>=.035 && Math.max(l,w,h)<2.6){
   return this.panel(mat,1,x,y,z,l,h,Math.min(.009,.11*l,.11*h),w,0,1);
  }
  if(this.near && ['interior','saloon','inside-trim','saloon-shell','tokai-box','tokai-bench','cab-interior','cab-lining','assistant-desk','switches','ats-unit','seat'].includes(this.part)
    && ['seat','navseat','desk','cast','liner','ivory','steel','gunmetal','satin','rubber','edge'].includes(mat)
    && Math.min(l,w,h)>=.028 && Math.max(l,w,h)<1.95){
   const soft=mat==='seat'||mat==='navseat';
   const r=Math.min(soft?.026:.005,.19*l,.19*h);
   return this.panel(mat,1,x,y,z,l,h,r,w,0,soft?2:1);
  }
  this.block(mat,ortho(2,x,y,z),l,w,0,h);
 }
 panel(mat,axis,x,y,z,w,h,r,t,b=0,n=this.round){
  this.block(mat,ortho(axis,x,y,z),w,h,r,t,b,n);
 }
 rod(mat,a,b,r,n=this.sides,r1=r,caps=true){
  // Grab rails, pipes and pins that are seen against the light in the near model.
  if(this.near&&n<16){
   const e=Math.max(r,r1);
   n=Math.max(n,e>=.10?24:e>=.045?16:e>=.012&&len(sub(b,a))>.25?10:0);
  }
  const d=unit(sub(b,a)),u=unit(cross(d,abs(d[2])<.8?[0,0,1]:[1,0,0])),v=cross(d,u);
  const P=[[],[]];
  for(let i=0;i<n;i++){
   const angle=tau*i/n;
   const t=add(mul(u,cos(angle)),mul(v,sin(angle)));
   P[0].push(add(a,mul(t,r)));P[1].push(add(b,mul(t,r1)));
  }
  this.loft(mat,P,caps,false,n>=6);
 }
 path(mat,ps,r,n=this.L(7,5,4)){
  for(let j=1;j<ps.length;j++)this.rod(mat,ps[j-1],ps[j],r,n,r,false);
 }
 add(other,x=0,y=0,z=0,sign=1,part=''){
  const T=p=>[x+sign*p[0],y+sign*p[1],z+p[2],sign*p[3],sign*p[4],p[5],p[6],p[7],p[8]];
  for(const [mat,a,b,c,group] of other.faces)this.faces.push([mat,T(a),T(b),T(c),part+group]);
 }
}
// Plane coordinates parallel to the car side or its front. Up remains +Z.
const sidePlane=(s,d)=>(x,z,y)=>[x,s*(d+y),z];
function cornerOffset(w,r,u){
 const q=Math.max(0,abs(u)-w+r);
 return r-sqrt(Math.max(0,r*r-q*q));
}
function linColour(a,b,t){
 const A=materials[a],B=materials[b];
 return [0,1,2].map(k=>Math.pow(mix(A[k],B[k],t)/materials.gleam[k],2.2));
}
