// CPU reference renderer for inspecting the exported surfaces without an engine.
// This is a neutral inspection scene. Its frame rate is not a game measurement.
function renderCPU(m,opts={}){
 const {w=720,h=580,yaw=-.43,pitch=.037,target=[8.82,0,1.984],span=4.65,distance=14,ss=1,ortho=false,wire=false}=opts;
 const W=w*ss,H=h*ss,yd=cos(yaw),ys=sin(yaw),pt=sin(pitch),pc=cos(pitch);
 const D=[pc*yd,pc*ys,pt],R=[-ys,yd,0],V=cross(D,R),cam=add(target,mul(D,distance));
 const f=H/span,proj=p=>{
  const q=sub(p,target),d=dot(q,D),k=f*(ortho?1:distance/(distance-d));
  return [W*.5+k*dot(q,R),H*.5-k*dot(q,V),d,p];
 };
 const N=W*H,buf=new Float32Array(N*3),Z=new Float32Array(N).fill(-1000),mf=new Int32Array(N).fill(-1);
 const B1=new Float32Array(N),B2=new Float32Array(N);
 const isTrans=a=>(a[0]==='cabclear'||a[0]==='clear')&&a[1][8]>.001&&(a[1][6]<.95||a[1][7]<.95||a[1][8]<.95);
 let gZ=null,gmf=null,gB1=null,gB2=null;
 function fill(A,B,C,key,zBuf,mBuf,b1Buf,b2Buf,minZBuf=null){
  const x=A[0],y=A[1],dx=B[0]-x,dy=B[1]-y,ex=C[0]-x,ey=C[1]-y;
  const det=dx*ey-dy*ex;
  if(det>=-.000001)return;
  const x0=Math.max(0,Math.floor(Math.min(x,B[0],C[0]))),x1=Math.min(W-1,Math.ceil(Math.max(x,B[0],C[0])));
  const y0=Math.max(0,Math.floor(Math.min(y,B[1],C[1]))),y1=Math.min(H-1,Math.ceil(Math.max(y,B[1],C[1])));
  if(y0>y1||x0>x1)return;
  const lx=ey/det,ly=-ex/det,kx=-dy/det,ky=dx/det;
  for(let j=y0;j<=y1;j++){
   let k=(x0+.5-x)*lx+(j+.5-y)*ly,t=(x0+.5-x)*kx+(j+.5-y)*ky;
   for(let i=x0;i<=x1;i++,k+=lx,t+=kx){
    if(k<-.000001||t<-.000001||k+t>1.000001)continue;
    const p=j*W+i,uk=ortho?1:(1-k-t)/(distance-A[2]),vk=ortho?k:k/(distance-B[2]),tk=ortho?t:t/(distance-C[2]);
    const sum=ortho?1:1/(uk+vk+tk);
    const d=ortho?A[2]+(B[2]-A[2])*k+(C[2]-A[2])*t:distance-sum;
    if(d<zBuf[p]||(minZBuf&&d<minZBuf[p]))continue;
    mBuf[p]=key;zBuf[p]=d;b1Buf[p]=vk*sum;b2Buf[p]=tk*sum;
   }
  }
 }
 const transIdx=[];
 for(let k=0;k<m.faces.length;k++){
  const a=m.faces[k];
  if(isTrans(a)){transIdx.push(k);continue;}
  const A=proj(a[1]),B=proj(a[2]),C=proj(a[3]);
  if(Math.max(A[2],B[2],C[2])<distance-.03)fill(A,B,C,k,Z,mf,B1,B2);
 }
 if(transIdx.length){
  gZ=new Float32Array(N).fill(-1000);gmf=new Int32Array(N).fill(-1);
  gB1=new Float32Array(N);gB2=new Float32Array(N);
  for(const k of transIdx){
   const a=m.faces[k],A=proj(a[1]),B=proj(a[2]),C=proj(a[3]);
   if(Math.max(A[2],B[2],C[2])<distance-.03)fill(A,B,C,k,gZ,gmf,gB1,gB2,Z);
  }
 }
 const sun=unit([.7,-.67,.939]),frac=x=>x-Math.floor(x);
 const sq=x=>x*x;
 function noise(x,y){return frac(5632.8*sin(19.231*x+81.33*y))}
 const panes=new Set(['windscreen','visor','clear','cabclear','window','glaze','sea','glass']);
 const lights=new Float32Array(N);
 for(let j=0;j<H;j++)for(let i=0;i<W;i++){
  const p=j*W+i,off=3*p;
  if(mf[p]<0){
   const v=(j+.5)/H,t=(i+.5)/W-.5;
   const bg=opts.dark?31+22*(1-v)-21*t*t:223+17*v-16*t*t-5.5*(v>.69?(v-.69)*3:0);
   let oc=0;
   const vy=(H*.5-j)/f,vx=(i-W*.5)/f;
   if(!ortho&&vy*pc<distance*pt){
    const k=cam[2]/(distance*pt-vy*pc);
    const X=cam[0]+k*(vx*R[0]+vy*V[0]-distance*D[0]),U=cam[1]+k*(vx*R[1]+vy*V[1]-distance*D[1]);
    const a=Math.max(0,abs(X)-9.37),b=Math.max(0,abs(U)-1.02);
    oc=.42*Math.exp(-.68*(a*a+b*b))+.27*Math.exp(-2.9*(a*a+b*b));
   }
   buf[off]=bg*(1-oc);buf[off+1]=(bg+4)*(1-oc);buf[off+2]=(bg+7)*(1-oc);
   continue;
  }
  const [key,A,B,C]=m.faces[mf[p]],mat=materials[key],k=B1[p],t=B2[p];
  const comp=l=>(1-k-t)*A[l]+k*B[l]+t*C[l];
  const x=comp(0),u=comp(1),z=comp(2);
  const n=unit([comp(3),comp(4),comp(5)]),eye=ortho?D:unit([cam[0]-x,cam[1]-u,cam[2]-z]);
  const nv=clamp(dot(n,eye)),L=dot(n,sun);
  const rx=2*nv*n[0]-eye[0],ry=2*nv*n[1]-eye[1],rz=2*nv*n[2]-eye[2];
  const metal=mat[4],rough=mat[3],emit=mat[5],glass=panes.has(key);
  const fr=(1-nv)**4;
  const noiseM=noise(x*5+u*7,z*286)-.5;
  const gr=clamp((.98-z)*1.86);
  const amb=.743+.22*n[2]+.052*mix(-1,1,u/2)-.07*gr;
  const direct=.37*Math.max(0,L);
  const wide=rough*.254+.016;
  const Rz=rz+.014*sin(u*3.8+z*.16)+.012*cos(z*3.47);
  const height=clamp((z-1.08)/2.25);
  const sheet=Math.abs(n[1])**8;
  const band=z+.061*u+.019*x+.033*sin(x*.53);
  const card=clamp(Math.exp(-sq((band-2.962)*4.5))*.55+Math.exp(-sq((band-1.18)*6.6))*.29+.37*height);
  const sky=smooth(.5+(Rz-.019)/wide);
  let e=.098+.675*sky+.224*smooth(.5+(Rz-.19)/.29);
  const horizon=.135+rx*.14+.033*z+.066*Math.sin(x*.7+u*.196);
  const reflpos=rx*3+ry*4.7+(u*.18+x*.093)*.78;
  const frame=abs(frac(reflpos)-.5);
  const pillar=1-smooth((frame-.013)/(.013+rough*.15));
  const upper=.032*(1+sin(reflpos*3.8))+.118;
  const tree=clamp(.5+(upper-Rz)/(wide*.92));
  e=e*(1-.19*tree)*(.965+.035*cos(reflpos*6.28));
  const plinth=1-smooth((abs(Rz-horizon)-.033)/(.021+rough*.1));
  e*=1-(.226+.142*sky)*plinth;
  e*=1-.25*pillar;
  e+=.168*(1-smooth((abs(Rz-.49)-.042)/(.032+rough*.2)))*clamp(.5-reflpos*.06);
  if(rough<.27){
   const line=(base,dy,width)=>1-smooth((abs(Rz-base-dy*ry-z*.029-x*.013)-width)/(.001+rough*.026));
   e*=1-.42*(line(.067,.077,.0014)+line(.112,.077,.0016)+line(.17,-.225,.0022));
   e*=1-.36*line(.243,-.141,.004);
   e+=.027*tree*sin(x*6.8+u*10.2+rz*20);
  }
  const pane=glass?sheet:0;
  const fringe=1.36+.24*sin(x*1.671+.264)+.163*sin(1.83*x+4.556)+.095*sin(3.12*x+5.62)+.087*cos(5.5*x+7.33);
  const glint=clamp((z-fringe-.9)*7);
  if(sheet>.1){
   const direction=rx*.28+ry*.73+.4;
   const room=clamp(.48+.4*sin(z*6.7+.71*x+1.733*direction)+.05*sin(z*11.8+2*x));
   e+=sheet*(card+.082*room+.36*glint+.141*height);
   const bars=.312+(1-smooth(Math.abs(frac(x*.652+.035*z)-.5)/.03))*.64;
   e*=1-.24*bars*sheet;
   if(glass)e+=.115+.2*room-.113*bars;
  }
  const reflect=clamp((.056+metal*.37+(glass?.228:.007))*(1-.79*rough)+fr*.24);
  const spec=Math.pow(Math.max(0,rx*sun[0]+ry*sun[1]+rz*sun[2]),Math.max(16,2/(rough**4)))*(.32+metal*.78);
  const grain=(metal>.5?2.35:.52)*noiseM;
  const AO=.981-.119*gr;
  const absU=abs(u);
  const floor=clamp((1.11-z)*1.35)*clamp((1.36-absU)*1.53)*clamp(9.73-x);
  const geoAO=1-.32*floor;
  const sunband=key==='cabclear'&&comp(8)<.001;
  const tinted=glass&&!sunband&&(comp(6)<.95||comp(7)<.95||comp(8)<.95);
  for(let c=0;c<3;c++){
   // Pane vertices carry shader data, not a paint colour, unless tinted via glassTint.
   const tint=sunband?1:Math.pow(Math.max(0,comp(6+c)),.4545);
   const base=mat[c]*tint;
   const env=e*[.86,.967,1.092][c]+(1-sky)*[.037,.024,.009][c];
   const refl=tinted?env*reflect*(.38+.18*metal)+.010*pane*tint:env*reflect*(.76+.26*metal)+.039*pane*(c===0?0:1);
   let value=base*(amb*[.993,1,1.013][c]+direct*[1.047,1,.912][c])*(1-reflect*.526);
   value+=refl+spec;
   value*=AO*geoAO;
   value+=sheet*metal*(.046+.087*height)*clamp(z-1);
   value+=.42*emit*base;
   if(value>.898)value=.898+.107*(1-Math.exp(-9.345*(value-.898)));
   buf[off+c]=wire&&Math.min(1-k-t,k,t)<.018?42:Math.max(0,value*255+grain);
  }
  lights[p]=emit;
 }
 // Second pass: physically-inspired compositing for tinted transparent glass (cabclear / clear)
 // so cab desk, controller handle, sun visor and saloon seats remain visible through the glass.
 if(gmf)for(let j=0;j<H;j++)for(let i=0;i<W;i++){
  const p=j*W+i,gp=gmf[p];
  if(gp<0)continue;
  const off=3*p,[key,A,B,C]=m.faces[gp],mat=materials[key],k=gB1[p],t=gB2[p];
  const comp=l=>(1-k-t)*A[l]+k*B[l]+t*C[l];
  const x=comp(0),u=comp(1),z=comp(2);
  const n=unit([comp(3),comp(4),comp(5)]),eye=ortho?D:unit([cam[0]-x,cam[1]-u,cam[2]-z]);
  const nv=clamp(dot(n,eye)),L=dot(n,sun),fr=(1-nv)**3.5;
  const rx=2*nv*n[0]-eye[0],ry=2*nv*n[1]-eye[1],rz=2*nv*n[2]-eye[2];
  const rough=mat[3],metal=mat[4],wide=rough*.254+.016;
  const Rz=rz+.014*sin(u*3.8+z*.16)+.012*cos(z*3.47);
  const sky=smooth(.5+(Rz-.019)/wide);
  const e=.11+.64*sky+.20*smooth(.5+(Rz-.19)/.29);
  const reflect=clamp((.16+metal*.20)*(1-.65*rough)+fr*.36);
  const spec=Math.pow(Math.max(0,rx*sun[0]+ry*sun[1]+rz*sun[2]),Math.max(24,2/(rough**4)))*.48;
  const tRGB=[0,1,2].map(c=>Math.pow(Math.max(0,comp(6+c)),.4545));
  const tMax=Math.max(.08,tRGB[0],tRGB[1],tRGB[2]);
  const sunDark=key==='cabclear'?clamp(tMax/.36):1;
  const baseTrans=(key==='cabclear'?.58:.46)*mix(.30,1,sunDark)*(1-.52*fr);
  for(let c=0;c<3;c++){
   const behind=buf[off+c]/255;
   const tintHue=mix(.72,1.12,tRGB[c]/tMax);
   const glassCol=mat[c]*tRGB[c]*(.85+.35*Math.max(0,L));
   const env=e*[.88,.97,1.06][c]+(1-sky)*[.03,.02,.01][c];
   let val=behind*baseTrans*tintHue+glassCol*(1-baseTrans)+env*reflect*.44+spec;
   if(val>.898)val=.898+.107*(1-Math.exp(-9.345*(val-.898)));
   buf[off+c]=Math.max(0,val*255);
  }
  Z[p]=gZ[p];if(mf[p]<0)mf[p]=gp;
 }
 // Screen-space contact darkening and a small optical halo, isolated from geometry.
 const out=new Uint8ClampedArray(w*h*3);
 const rad=Math.max(1,Math.round(f*.034)),dirs=[];
 for(let j=0;j<17;j++){
  const a=j*2.39996,s=Math.pow((j+.11)/17,.95)*rad*4.75;
  dirs.push([Math.round(s*cos(a)),Math.round(s*sin(a)),s/f]);
 }
 for(let j=0;j<h;j++)for(let i=0;i<w;i++){
  const dest=(j*w+i)*3;
  let r=0,g=0,b=0;
  for(let y=0;y<ss;y++)for(let x=0;x<ss;x++){
   const p=(j*ss+y)*W+i*ss+x;
   let a=0,bloom=0;
   if(mf[p]>=0){
    for(const [dx,dy,q] of dirs){
     const l=p+dx+dy*W,d=Z[l]-Z[p];
     if(d>q*.7+.001&&d<q*6+.24)a+=.031*(1-d*.84);
     if(lights[l]>.7)bloom+=(lights[l]-.7)*3.23*clamp(1-q*6);
    }
   }
   const s=1-.91*a;
   r+=buf[p*3]*s+bloom*1.1;
   g+=buf[p*3+1]*s+bloom;
   b+=buf[p*3+2]*s+bloom*.86;
  }
  out[dest]=r/(ss*ss);out[dest+1]=g/(ss*ss);out[dest+2]=b/(ss*ss);
 }
 return out;
}
