// Contact shade and wear for the finished meshes, kept in the corner colours.
// Rays leave 35 mm above each vertex. Sheets that lie on one another, such as
// a livery band on its shell, therefore never darken their neighbours.
const shadeDirs=(()=>{
 const out=[],n=12;
 for(let i=0;i<n;i++){const u=(i+.5)/n,r=Math.sqrt(u),f=i*2.399963;out.push([r*Math.cos(f),r*Math.sin(f),Math.sqrt(1-u)])}
 return out;
})();
function shadeTree(tris){
 const n=tris.length,V=new Float32Array(n*9),C=new Float32Array(n*3),order=new Uint32Array(n);
 tris.forEach((f,i)=>{
  order[i]=i;
  for(let k=0;k<3;k++)for(let a=0;a<3;a++){V[i*9+k*3+a]=f[1+k][a];C[i*3+a]+=f[1+k][a]/3}
 });
 const box=[],kids=[];
 const make=(lo,hi)=>{
  const id=kids.length/2;kids.push(0,0);
  const b=[1e9,1e9,1e9,-1e9,-1e9,-1e9],c=[1e9,1e9,1e9,-1e9,-1e9,-1e9];
  for(let i=lo;i<hi;i++){const t=order[i];
   for(let a=0;a<3;a++){
    for(let k=0;k<3;k++){const v=V[t*9+k*3+a];if(v<b[a])b[a]=v;if(v>b[a+3])b[a+3]=v}
    const v=C[t*3+a];if(v<c[a])c[a]=v;if(v>c[a+3])c[a+3]=v;
   }}
  for(let a=0;a<6;a++)box[id*6+a]=b[a];
  let axis=0;for(let a=1;a<3;a++)if(c[a+3]-c[a]>c[axis+3]-c[axis])axis=a;
  if(hi-lo<=6||c[axis+3]-c[axis]<1e-6){kids[id*2]=-1-lo;kids[id*2+1]=hi;return id}
  const cut=(c[axis]+c[axis+3])/2;let m=lo;
  for(let i=lo;i<hi;i++)if(C[order[i]*3+axis]<cut){const t=order[i];order[i]=order[m];order[m++]=t}
  if(m===lo||m===hi){order.subarray(lo,hi).sort((p,q)=>C[p*3+axis]-C[q*3+axis]);m=(lo+hi)>>1}
  kids[id*2]=make(lo,m);kids[id*2+1]=make(m,hi);return id;
 };
 make(0,n);
 return {V,order,box:Float32Array.from(box),kids:Int32Array.from(kids)};
}
const shadeStack=new Int32Array(256);
function shadeRay(T,ox,oy,oz,dx,dy,dz,reach){
 const {V,order,box,kids}=T,ix=1/(dx||1e-9),iy=1/(dy||1e-9),iz=1/(dz||1e-9);
 let top=1,best=reach;shadeStack[0]=0;
 while(top){
  const id=shadeStack[--top],b=id*6;
  const x0=(box[b]-ox)*ix,x1=(box[b+3]-ox)*ix,y0=(box[b+1]-oy)*iy,y1=(box[b+4]-oy)*iy,z0=(box[b+2]-oz)*iz,z1=(box[b+5]-oz)*iz;
  const near=Math.max(Math.min(x0,x1),Math.min(y0,y1),Math.min(z0,z1),0),far=Math.min(Math.max(x0,x1),Math.max(y0,y1),Math.max(z0,z1),best);
  if(near>far)continue;
  const l=kids[id*2];
  if(l>=0){shadeStack[top++]=l;shadeStack[top++]=kids[id*2+1];continue}
  for(let i=-1-l;i<kids[id*2+1];i++){
   const t=order[i]*9,ax=V[t],ay=V[t+1],az=V[t+2];
   const ex=V[t+3]-ax,ey=V[t+4]-ay,ez=V[t+5]-az,gx=V[t+6]-ax,gy=V[t+7]-ay,gz=V[t+8]-az;
   const px=dy*gz-dz*gy,py=dz*gx-dx*gz,pz=dx*gy-dy*gx,det=ex*px+ey*py+ez*pz;
   if(Math.abs(det)<1e-10)continue;
   const q=1/det,sx=ox-ax,sy=oy-ay,sz=oz-az,u=(sx*px+sy*py+sz*pz)*q;
   if(u<0||u>1)continue;
   const rx=sy*ez-sz*ey,ry=sz*ex-sx*ez,rz=sx*ey-sy*ex,v=(dx*rx+dy*ry+dz*rz)*q;
   if(v<0||u+v>1)continue;
   const d=(gx*rx+gy*ry+gz*rz)*q;
   if(d>1e-4&&d<best)best=d;
  }
 }
 return best;
}
// The coach paint decodes coloured corners once more. Find the scale which
// darkens the decoded paint by the wanted share, whatever its saturation.
const shadeScale=(()=>{
 const seen=new Map();
 const light=(c,s)=>{
  const v=c.map(x=>clamp(x*s)),chroma=Math.max(...v)-Math.min(...v),w=smooth(clamp((chroma-.015)/.06));
  return v.reduce((a,x)=>a+mix(x,.78*(x<=.04045?x/12.92:Math.pow((x+.055)/1.055,2.4)),w),0);
 };
 return (c,share)=>{
  const q=Math.round(share*40)/40,key=c.map(x=>Math.round(clamp(x)*255)).join()+','+q;
  if(seen.has(key))return seen.get(key);
  // Walk down from the full tint. A very dark colour loses its saturation on
  // the way and would turn lighter again, so stop at the first such turn.
  const goal=light(c,1)*q;let s=1,last=light(c,1);
  while(last>goal&&s>.03){const next=light(c,s-.01);if(next>last)break;last=next;s-=.01}
  seen.set(key,s);return s;
 };
})();
function shadeMesh(faces){
 const see=f=>f[0]==='clear'||f[0]==='cabclear',lit=f=>materials[f[0]]&&materials[f[0]][5]>0;
 const solid=faces.filter(f=>!see(f)&&!lit(f));
 if(solid.length<40)return faces;
 const T=shadeTree(solid),known=new Map(),reach=.85;
 const wear=(x,y,z,nx,ny,nz)=>{
  const drift=.5+.25*Math.sin(x*1.7+y*.9)+.25*Math.sin(x*4.3-y*2.1+1.3);
  let k=1;
  if(z<1.02)k*=.90+.12*drift;                                          // brake dust under the floor
  if(Math.abs(ny)>.6&&Math.abs(y)>1.30)k*=1-.10*smooth(map(1.75,1.02,z)); // spray along the sill
  if(nz>.35&&z>3.25)k*=.84+.09*drift;                                   // soot on the roof
  return k;
 };
 const share=v=>{
  const [x,y,z,nx,ny,nz]=v,key=[Math.round(x*100),Math.round(y*100),Math.round(z*100),Math.round(nx*6),Math.round(ny*6),Math.round(nz*6)].join();
  let k=known.get(key);if(k!==undefined)return k;
  const up=Math.abs(nz)<.9?[0,0,1]:[1,0,0],t=unit(cross(up,[nx,ny,nz])),b=cross([nx,ny,nz],t);
  let hidden=0;
  for(const [p,q,r] of shadeDirs){
   const d=shadeRay(T,x+nx*.035,y+ny*.035,z+nz*.035,t[0]*p+b[0]*q+nx*r,t[1]*p+b[1]*q+ny*r,t[2]*p+b[2]*q+nz*r,reach);
   hidden+=1-d/reach;
  }
  const inside=Math.abs(y)<1.33&&z>1.05&&z<3.3;
  k=Math.max(.48,1-(inside?.45:z<1.02?.70:.85)*hidden/shadeDirs.length)*wear(x,y,z,nx,ny,nz);
  known.set(key,k);return k;
 };
 return faces.map(f=>{
  if(see(f)||lit(f))return f;
  return [f[0],...[1,2,3].map(i=>{
   const v=f[i],c=v.slice(6),s=shadeScale(c,share(v));
   return [...v.slice(0,6),c[0]*s,c[1]*s,c[2]*s];
  }),f[4]];
 });
}
