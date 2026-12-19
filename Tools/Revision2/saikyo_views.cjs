'use strict'
// Allow background proof generation to yield between small batches of scanlines.
const yieldMs=Number(process.env.PROOF_YIELD_MS||0)
const signal=new Int32Array(new SharedArrayBuffer(4))
function pause(){if(yieldMs>0)Atomics.wait(signal,0,0,yieldMs)}
const {packPng}=require('../RailArt/raster_signs.cjs')
function png(w,h,rgb){
  const row=w*3, raw=new Uint8Array((row+1)*h)
  for(let y=0;y<h;y++)raw.set(rgb.subarray(y*row,(y+1)*row),y*(row+1)+1)
  return packPng(w,h,raw)
}
function render(geometry,mat,options){
const {w=865,h=486,ss=2,eye=[43,-12,4.4],at=[5,0,1.96],span=10.5,coaches=2,rail=true,body='Front',warm=1}=options
const W=w*ss,H=h*ss, MathMax=Math.max, min=Math.min,max=Math.max
const buf=new Uint8Array(W*H*3),zbuf=new Float32Array(W*H)
const dot=(a,b)=>a[0]*b[0]+a[1]*b[1]+a[2]*b[2], sub=(a,b)=>[a[0]-b[0],a[1]-b[1],a[2]-b[2]]
const norm=a=>a.map(x=>x/Math.sqrt(dot(a,a))),cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
let look=sub(at,eye),dist=Math.sqrt(dot(look,look)),fwd=norm(look),right=norm(cross(fwd,[0,0,1])),up=cross(right,fwd),fs=W*dist/span
function project(p){let q=sub(p,eye),z=1/dot(q,fwd);return [W/2+z*fs*dot(q,right),H/2-z*fs*dot(q,up),z]}
function tri(a,b,c,r,g,B,shade){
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
zbuf[t]=z
if(shade){
const k=shade[0]+u*(shade[1]-shade[0])+v*(shade[2]-shade[0])
buf[3*t]=min(255,r*k);buf[3*t+1]=min(255,g*k);buf[3*t+2]=min(255,B*k)
}else{buf[3*t]=r;buf[3*t+1]=g;buf[3*t+2]=B}
}}}
function face(p,r,g,b){let a=p.map(project);for(let j=1;j<a.length-1;j++)tri(a[0],a[j],a[j+1],r,g,b)}
for(let j=0;j<H;j++){
if(j%48===0)pause()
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
face([[-96,a,z],[(Math.abs(eye[1])>40?36:min(eye[0]-.5,30)),a,z],[(Math.abs(eye[1])>40?36:min(eye[0]-.5,30)),b,Z],[-96,b,Z]],...col)
}}
function car(b,offset){
let f=new DataView(b.buffer,b.byteOffset,b.byteLength)
let i=0,faceIndex=0;const sun=norm([.64,-.49,.88])
// Smooth the FRP on its actual vertices, like the "soft" export group.
// Other parts retain their hard material edges.
const normals=new Map()
for(let k=0;k<b.length;){
  const index=b[k],len=b[k+2];k+=3
  if(mat[index][0]==='fibreglass'){
    const coords=[]
    for(let j=0;j<len;j++){
      const a=k+j*6
      coords.push([f.getInt16(a,true)*.0005+offset,f.getInt16(a+2,true)*.0005,f.getInt16(a+4,true)*.0005])
    }
    const ns=norm(cross(sub(coords[1],coords[0]),sub(coords[len-1],coords[0])))
    if(isFinite(ns[0]))for(let pt of coords){
      const key=pt.join(','),sum=normals.get(key)||[0,0,0]
      normals.set(key,[sum[0]+ns[0],sum[1]+ns[1],sum[2]+ns[2]])
    }
  }
  k+=len*6
}
while(i<b.length){if(faceIndex++%750===0)pause();let m=b[i++],ao=b[i++]/180,n=b[i++],pts=[]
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
if(key==='fibreglass'){
  const factors=pts.map(pt=>{
    let v=norm(normals.get(pt.join(','))||no)
    if(dot(v,view)<0)v=v.map(t=>-t)
    return min(1.22,.768+.11*v[2]+.49*max(0,dot(v,sun))+.11*(1.-Math.abs(dot(v,view)))**2)
  })
  const p=pts.map(project)
  for(let j=1;j<p.length-1;j++)tri(p[0],p[j],p[j+1],r,g,bl,[factors[0],factors[j],factors[j+1]])
}else face(pts,shade[0],shade[1],shade[2])
}}
car(geometry[body],0)
for(let j=1;j<=coaches;j++)car(geometry.Coach,-20*j)
const pixels=new Uint8Array(w*h*3)
for(let i=0;i<w;i++)for(let j=0;j<h;j++)for(let c=0;c<3;c++){
if(yieldMs && !j && !c && i%96===0)pause()
let sum=0
for(let u=0;u<ss;u++)for(let v=0;v<ss;v++)sum+=buf[((j*ss+v)*W+i*ss+u)*3+c]
pixels[3*(j*w+i)+c]=Math.round(sum/(ss*ss))}
return pixels
}
const fs=require('fs'),path=require('path'),dir=process.argv[2],out=process.argv[3]
const side={w:1890,h:515,ss:2,eye:[0,-260,2.02],at:[0,0,2.02],span:21.5,coaches:0}
const views=[
    ["側面",side],
    ["中間車",{...side,body:'Coach'}],
    ["反対側",{...side,eye:[0,260,2.02]}],
    ["斜め前",{w:1472,h:836,ss:2,eye:[42,-9.9,3.5],at:[0.5,0,1.98],span:12.35,coaches:6}],
    ["前面",{w:990,h:1020,ss:2,eye:[41,0,2.49],at:[9.6,0,1.97],span:4.41,coaches:0}],
    ["後部",{w:1312,h:766,ss:2,eye:[38,11.7,4],at:[4.15,0,1.96],span:11.4,coaches:1,body:'Rear'}],
    ["先頭部",{w:1330,h:666,ss:2,eye:[12,-27,2.81],at:[5.8,0,1.98],span:10.5,coaches:0}],
    ["正側面拡大",{w:1344,h:882,ss:2,eye:[6.99,-174,2.05],at:[6.99,0,2.05],span:7.03,coaches:0}],
    ["前頭部拡大",{w:1200,h:1050,ss:2,eye:[24,-9.8,3.7],at:[8.97,0,1.955],span:5.42,coaches:0}],
    ["旧構図",{w:1890,h:540,ss:2,eye:[11,-84,4],at:[0.1,0,2.01],span:21.5,coaches:0}],
]
const read=(s)=>fs.readFileSync(path.join(dir,s))
const materials=Object.entries(JSON.parse(read('materials.json'))).map(([k,[_,...v]])=>[k,...v])
fs.mkdirSync(out,{recursive:true})
for(const [name,opt] of views){
    if(process.argv[4] && !process.argv.slice(4).includes(name))continue
    if(process.env.DRAFT) {opt.h=Math.round(opt.h*1150/opt.w);opt.w=1150;opt.ss=1}
    const body=opt.body||'Front'
    const b=render({[body]:read(body+'.bin'),Coach:read('Coach.bin')},materials,opt)
    fs.writeFileSync(path.join(out,(process.env.PROOF_CODE||'E233_7000')+'_'+name+'.png'),png(opt.w,opt.h,b))
}
