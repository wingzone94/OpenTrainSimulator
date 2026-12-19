// Render sign_plan.py's layout into UE source atlases and separate proof panels.
// No network calls, vendor fonts, or dependency on a particular engine version.
'use strict'
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib')
function drawPanel(item,faces) {
    const [name,row,x0,y0,W,H,pitch,px,py,ops]=item
    const w=W/pitch,h=H/pitch
    const surface=new Float32Array(w*h*3),out=new Uint8Array(W*H*3)
    const clip=x=>Math.min(255,Math.max(0,Math.round(x)))
    const rint=x=>x-Math.floor(x)===.5?(Math.floor(x)%2===0?Math.floor(x):Math.ceil(x)):Math.round(x)
    function mask(family,word,W,H,spacing) {
        const {m,bytes}=faces[family]
        let cursor=0,x0=Infinity,y0=Infinity,x1=-Infinity,y1=-Infinity,run=[]
        for (const c of word) {
            const [start,gw,gh,dx,dy,advance]=m[c]
            const x=rint(cursor)+dx
            if(gw && gh){
                run.push([start,gw,gh,x,dy])
                x0=Math.min(x,x0);x1=Math.max(x1,x+gw)
                y0=Math.min(dy,y0);y1=Math.max(y1,dy+gh)
            }
            cursor+=advance+spacing
        }
        const sx=x1-x0,sy=y1-y0
        let src=new Uint8Array(sx*sy)
        for (const [start,gw,gh,left,top] of run) {
            for(let j=0;j<gh;j++) {
                let d=(top+j-y0)*sx+left-x0
                for(let i=0;i<gw;i++,d++)src[d]=Math.max(src[d],bytes[start+j*gw+i])
            }
        }
        // Integrate rectangles on the source glyph grid. Never thin out
        // a stroke just because it misses the centre of one LED.
        function scale(arr,a,b,n) {
            const res=new Float32Array(n*b)
            const size=a/n
            for(let j=0;j<b;j++){
                for(let i=0;i<n;i++){
                    const start=i*size,finish=(i+1)*size
                    let total=0
                    for(let k=Math.floor(start);k<finish && k<a;k++)
                        total+=arr[j*a+k]*(Math.min(k+1,finish)-Math.max(k,start))
                    res[i*b+j]=total/size
                }
            }
            return res
        }
        return scale(scale(src,sx,sy,W),sy,W,H)
    }
    for(const op of ops) {
        const [type,x,y,a,b,t,text,c,spacing,gain]=op
        if(type==='top'){
            for(let j=0;j<h;j++)for(let k=0;k<w*3;k++)
                surface[j*w*3+k]*=.54+.46*Math.min(1,Math.max(0,(j-1)/53))
            continue
        }
        if(x<0||y<0||x+a>w||y+b>h)throw Error('bounds '+name+' '+op)
        const alpha=type==='type'?mask(t,text,a,b,spacing):null
        for(let j=0;j<b;j++){
            let k=((j+y)*w+x)*3
            for(let i=0;i<a;i++,k+=3){
                if(type==='fill'){surface[k]=t[0];surface[k+1]=t[1];surface[k+2]=t[2]}
                else if(type==='multiply'){surface[k]*=t;surface[k+1]*=t;surface[k+2]*=t}
                else if(alpha){
                    const v=Math.min(1,gain*(alpha[j*a+i]/255)**(pitch>1?.69:1))
                    for(let d=0;d<3;d++)surface[k+d]+=(c[d]-surface[k+d])*v
                } else throw Error(type)
            }
        }
    }
    if(pitch===1) {
        const plane=px===16
        const fx=Array.from({length:w},(_,i)=>Math.abs(2*i/(w-1)-1)**(plane?18:6))
        for(let j=0;j<h;j++){
            const v=2*j/(h-1)-1
            const vertical=plane?1-.061*Math.abs(v)**12:1.04-.29*Math.abs(v)**7+.009*Math.cos(140*v)
            for(let i=0;i<w;i++) {
                const light=vertical-(plane ? .065 : .13)*fx[i]
                let pos=3*(j*w+i)
                for(let k=0;k<3;k++,pos++)out[pos]=clip(surface[pos]*light)
            }
        }
    } else {
        let weights=[]
        for(let j=0;j<pitch;j++)for(let i=0;i<pitch;i++)
            weights.push(.2+1.21*Math.max(0,Math.min(1,(.532-Math.hypot((j+.5)/pitch-.5,(i+.5)/pitch-.5))*pitch)))
        for(let j=0;j<h;j++)for(let i=0;i<w;i++)for(let d=0;d<3;d++){
            const a=(j*w+i)*3+d
            const center=surface[a],bleed=.04*(surface[i?a-3:a]+surface[i+1<w?a+3:a]+surface[j?a-w*3:a]+surface[j+1<h?a+w*3:a])
            for(let v=0;v<pitch;v++)for(let u=0;u<pitch;u++)
                out[((j*pitch+v)*W+i*pitch+u)*3+d]=clip(center*weights[v*pitch+u]+bleed)
        }
    }
    return out
}

function compose(plan,faces,drawPanel,emit,size){
    const [W,H]=size,stride=3*W+1
    const rows=new Uint8Array(stride*H)
    for(const p of plan){
        const [key,i,left,top,w,h,pitch,dx,dy]=p
        const rgb=drawPanel(p,faces)
        if(emit)emit(p,rgb)
        if(left-dx<0||top-dy<0||left+w+dx>W||top+h+dy>H)throw Error(key)
        let buffer=new Uint8Array((w+2*dx)*3)
        for(let j=-dy;j<h+dy;j++){
            const offset=(Math.min(h-1,Math.max(j,0))*w)*3
            buffer.set(rgb.subarray(offset,offset+w*3),dx*3)
            for(let x=0;x<dx;x++){
                buffer.set(rgb.subarray(offset,offset+3),x*3)
                buffer.set(rgb.subarray(offset+3*w-3,offset+3*w),(dx+w+x)*3)
            }
            rows.set(buffer,(top+j)*stride+1+3*(left-dx))
        }
    }
    return rows
}

function packPng(w,h,rows){
    const put=n=>{let d=Buffer.alloc(4);d.writeUInt32BE(n>>>0);return d}
    function chunk(code,data) {
        const name=Buffer.from(code)
        let crc=-1
        for(const src of [name,data])for(const byte of src){
            crc^=byte
            for(let i=0;i<8;i++)crc=(crc>>>1)^((crc&1)?0xedb88320:0)
        }
        return Buffer.concat([put(data.length),name,data,put(~crc)])
    }
    if(rows.length!==(3*w+1)*h)throw Error('invalid RGB data')
    const hdr=Buffer.concat([put(w),put(h),Buffer.from([8,2,0,0,0])])
    return Buffer.concat([
        Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',hdr),
        chunk('IDAT',zlib.deflateSync(rows,{level:4})),chunk('IEND',Buffer.alloc(0))])
}

function proof(dir,p,rgb) {
    const [name,i,,,w,h]=p
    const rows=new Uint8Array((w*3+1)*h)
    for(let y=0;y<h;y++)rows.set(rgb.subarray(w*3*y,w*3*(y+1)),y*(w*3+1)+1)
    if(!/^[\p{Letter}\p{Number}ー_.-]+$/u.test(name))throw Error('invalid proof name')
    fs.writeFileSync(path.join(dir,name+(i<32?'_fwd':'_rev')+'.png'),packPng(w,h,rows))
}

function generate(input,output){
    const json=name=>JSON.parse(fs.readFileSync(path.join(input,name+'.json'),'utf8'))
    const faces={}
    for(const [name,m] of Object.entries(json('faces'))){
        if(!/^[a-z]+$/.test(name))throw Error('invalid font key')
        faces[name]={m,bytes:fs.readFileSync(path.join(input,name+'.raw'))}
    }
    const proofs=path.join(output,'proof')
    fs.mkdirSync(proofs,{recursive:true})
    for(const atlas of ['CarSigns','SobuBoards','PlatformPanels']) {
        const data=json(atlas),station=atlas==='PlatformPanels'
        const size=[4096,station?4096:2048]
        const rows=compose(data,faces,drawPanel,station?(p,rgb)=>proof(proofs,p,rgb):null,size)
        fs.writeFileSync(path.join(output,atlas+'.png'),packPng(...size,rows))
        console.log(atlas,data.length)
    }
}

if(require.main===module){
    if(process.argv.length!==4)throw Error('raster_signs.cjs PLAN_DIR OUTPUT_DIR')
    generate(...process.argv.slice(2))
}
module.exports={drawPanel,compose,generate,packPng}
