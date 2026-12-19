function png(w,h,rgb){
  const row=w*3, raw=new Uint8Array((row+1)*h);
  for (let y=0;y<h;y++)raw.set(rgb.subarray(y*row,(y+1)*row),y*(row+1)+1)
  const data=[120,1];let n=0,c=0
  function wr(x,b){c|=x<<n;n+=b;while(n>=8){data.push(c&255);c>>>=8;n-=8}}
  function rev(x,b){let y=0;while (b-->0){y=y*2+(x&1);x>>>=1}return y}
  function sym(s){let b=s<144?8:s<256?9:s<280?7:8;let x=s<144?48+s:s<256?256+s:s<280?s-256:s-88;wr(rev(x,b),b)}
  wr(3,3);
  const table=new Int32Array(1<<17).fill(-1), lengths=[3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258],ds=[1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577]
  const hash=i=>((raw[i]*251+raw[i+1])*257+raw[i+2])&131071
  for(let i=0;i<raw.length;){
     let k=hash(i),p=table[k],e=0,d=i-p;
     if(p>=0 && d<=32768)while(e<258 && i+e<raw.length && raw[p+e]===raw[i+e])e++;
     if(e<3){table[k]=i;sym(raw[i++]);continue}
     let j=28;while(e<lengths[j])j--;sym(257+j);if(j<28&&j>=8)wr(e-lengths[j],(j>>2)-1)
     j=29;while(d<ds[j])j--;wr(rev(j,5),5);if(j>=4)wr(d-ds[j],(j>>1)-1)
     while(e-->0){table[hash(i)]=i;i++}
  }
  sym(256);if(n)data.push(c&255)
  let a=1,b=0;for (const x of raw){a=(a+x)%65521;b=(b+a)%65521}
  const u32=v=>[v>>>24,v>>16&255,v>>8&255,v&255]
  data.push(...u32((b<<16)|a))
  const out=[137,80,78,71,13,10,26,10]
  function chunk(ty,d){out.push(...u32(d.length));let crc=-1;function part(x){out.push(x);crc^=x;for(let i=0;i<8;i++)crc=(crc>>>1)^((crc&1)?0xedb88320:0)}for(const x of ty)part(x.charCodeAt());for(const x of d)part(x);out.push(...u32(~crc))}
  chunk('IHDR',[...u32(w),...u32(h),8,2,0,0,0]);chunk('IDAT',data);chunk('IEND',[])
  return Uint8Array.from(out)
}
function render(geometry,mat,options){
const {w=865,h=486,ss=2,eye=[43,-12,4.4],at=[5,0,1.96],span=10.5,coaches=2,rail=true,body='Front',warm=1}=options
const W=w*ss,H=h*ss, MathMax=Math.max, min=Math.min,max=Math.max
const buf=new Uint8Array(W*H*3),zbuf=new Float32Array(W*H)
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2], sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]]
const norm=a=>a.map(x=>x/Math.sqrt(dot(a,a))),cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
let look=sub(at,eye),dist=Math.sqrt(dot(look,look)),fwd=norm(look),right=norm(cross(fwd,[0,0,1])),up=cross(right,fwd),fs=W*dist/span
function project(p){let q=sub(p,eye),z=1/dot(q,fwd);return [W/2+z*fs*dot(q,right),H/2-z*fs*dot(q,up),z]}
function tri(a,b,c,r,g,B){
let x0=Math.max(Math.ceil(Math.min(a[0],b[0],c[0])),0),x1=Math.min(Math.floor(Math.max(a[0],b[0],c[0])),W-1),y0=Math.max(Math.ceil(Math.min(a[1],b[1],c[1])),0),y1=Math.min(Math.floor(Math.max(a[1],b[1],c[1])),H-1)
if(x0>x1||y0>y1||a[2]<0||b[2]<0||c[2]<0)return
const dx=b[0]-a[0],dy=b[1]-a[1],ex=c[0]-a[0],ey=c[1]-a[1],det=dx*ey-dy*ex;if(Math.abs(det)<1e-8)return
const du=ey/det,dv=-dy/det,udz=b[2]-a[2],vdz=c[2]-a[2]
for(let y=y0;y<=y1;y++){
let u=(x0-a[0])*du-(y-a[1])*ex/det,v=(x0-a[0])*dv+(y-a[1])*dx/det,t=y*W+x0
for(let x=x0;x<=x1;x++,t++,u+=du,v+=dv){
if(u<-1e-5 || v<-1e-5 || u+v>1.00001)continue
let z=a[2]+u*udz+v*vdz
if(z<zbuf[t])continue
zbuf[t]=z;buf[3*t]=r;buf[3*t+1]=g;buf[3*t+2]=B
}}}
function face(p,r,g,b){let a=p.map(project);for(let j=1;j<a.length-1;j++)tri(a[0],a[j],a[j+1],r,g,b)}
for(let j=0;j<H;j++){
let sky=[173,193,205],floor=[118,126,132]
for(let i=0;i<W;i++){
const v=(.5-j/H)*H/fs,u=(i/W-.5)*W/fs,sz=fwd[2]+u*right[2]+v*up[2],t=-(eye[2]+.19)/sz,x=eye[0]+t*(fwd[0]+u*right[0]+v*up[0]),y=eye[1]+t*(fwd[1]+u*right[1]+v*up[1])
let edge=Math.max(Math.abs(y)-1.19,0)**2+Math.max(x-9.58,0)**2+Math.max(-9.8-coaches*20-x,0)**2
let grd=sz<0?1-Math.exp(-Math.pow(1.41*dist/t,2)):0;
let ao=sz<0?1-.57*Math.exp(-edge*1.9)-.22*Math.exp(-edge*.31):1
let vign=(i/W-.5)**2*17+Math.max(0,j/H-.65)*35,uv=3*(j*W+i)
for(let k=0;k<3;k++)buf[uv+k]=max(0,((sky[k]+42*j/H)*(1-grd)+(floor[k]+20)*grd)*ao-vign)
}}
if(rail){
for(let j=-70;j<=40;j++){
const x=j*.64,ao=x<10?.64:1
face([[x-.11,-1.05,-.15],[x+.11,-1.05,-.15],[x+.11,1.05,-.15],[x-.11,1.05,-.15]],97*ao,98*ao,95*ao)
}
for(const s of [-1,1])for(const[y,z,Y,Z,col]of [[-.08,-.156,.08,-.15,[50,42,37]],[-.03,-.155,-.03,-.04,[70,57,48]],[.03,-.155,.03,-.04,[90,72,53]],[-.04,-.04,-.04,-.002,[110,106,98]],[-.04,0,.04,0,[188,188,176]],[.04,0,.04,-.04,[91,79,71]]]){
let a=s*(.534+y),b=s*(.534+Y)
face([[-96,a,z],[min(eye[0]-.5,30),a,z],[min(eye[0]-.5,30),b,Z],[-96,b,Z]],...col)
}}
function car(b,offset){
let f=new DataView(b.buffer,b.byteOffset,b.byteLength)
let i=0;const sun=norm([.64,-.49,.88])
while(i<b.length){let m=b[i++],ao=b[i++]/180,n=b[i++],pts=[]
for(let j=0;j<n;j++){pts.push([f.getInt16(i,true)*.0005+offset,f.getInt16(i+2,true)*.0005,f.getInt16(i+4,true)*.0005]);i+=6}
let pivot=pts[0],no=norm(cross(sub(pts[1],pivot),sub(pts[n-1],pivot))),view=norm(sub(eye,pivot))
if(!isFinite(no[0]))continue
if(dot(view,no)<0)no=no.map(t=>-t)
let [key,r,g,bl,rough,metal,em]=mat[m],height=pivot[2],normal=no[2]
let dotv=dot(view,no),lam=max(0,dot(no,sun)),amb=.63+.18*normal
let taper=height<1?.69+.28*height:height>3.48?.999:1
let diffuse=(amb+.56*lam)*ao**.47*taper
let rz=no[2]*2*dotv-view[2],fr=.29+.65*(1-dotv)**3
let reflection=(.25+.74/(1+Math.exp(-(rz-.035)*13)))*(1-rough)*fr
let shine=Math.pow(max(0,2*dotv*lam-dot(view,sun)),max(1.,65-rough*60))*(1-rough)*.47
let glass=key.toLowerCase().includes('glass')
let sky=(glass?.89:metal)*reflection
let glint=key==='ledwhite'?1:0
if(glass){diffuse*=.8;sky*=.54+.68*max(0,height-1.85)}
let punch=glass?1.04:1.056
let back=min(.28,max(0,(offset/-20)*.041)),base=[r,g,bl]
let shade=base.map((v,c)=>{
let col=v*diffuse*(1.03-c*.026)+sky*[60,107,154][c]+shine*194+em*v*.58+glint*30
return min(255,max(0,Math.round((col*punch-6)*(1-back)+back*(179+12*c))))})
face(pts,shade[0],shade[1],shade[2])
}}
car(geometry[body],0)
for(let j=1;j<=coaches;j++)car(geometry.Coach,-20*j)
const pixels=new Uint8Array(w*h*3)
for(let i=0;i<w;i++)for(let j=0;j<h;j++)for(let c=0;c<3;c++){
let sum=0
for(let u=0;u<ss;u++)for(let v=0;v<ss;v++)sum+=buf[((j*ss+v)*W+i*ss+u)*3+c]
pixels[3*(j*w+i)+c]=Math.round(sum/(ss*ss))}
return pixels
}
const fs=require('fs'),path=require('path'),dir=process.argv[2],out=process.argv[3]
const views=[["斜め前",{"w":1472,"h":836,"ss":3,"eye":[42,-9.9,3.5],"at":[0.5,0,1.98],"span":12.35,"coaches":6}],["前面",{"w":990,"h":1020,"ss":3,"eye":[41,0,2.49],"at":[9.6,0,1.97],"span":4.41,"coaches":0}],["側面",{"w":1890,"h":540,"ss":3,"eye":[11,-84,4],"at":[0.1,0,2.01],"span":21.5,"coaches":0}],["後部",{"w":1312,"h":766,"ss":3,"eye":[38,11.7,4],"at":[4.15,0,1.96],"span":11.4,"coaches":1,"body":"Rear"}]]
const read=(s)=>fs.readFileSync(path.join(dir,s))
const materials=Object.entries(JSON.parse(read('materials.json'))).map(([k,[_,...v]])=>[k,...v])
fs.mkdirSync(out,{recursive:true})
for(const [name,opt] of views){
    const body=opt.body||'Front'
    const b=render({[body]:read(body+'.bin'),Coach:read('Coach.bin')},materials,opt)
    fs.writeFileSync(path.join(out,'E233_7000_'+name+'.png'),png(opt.w,opt.h,b))
}
