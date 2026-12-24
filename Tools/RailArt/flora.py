"""Procedural botanical atlas for railway cuttings. Never samples a photo.
Coordinates in texels, y down. The lighting is local occlusion + pigment, with
a light centre vein and dark basal fold. UE handles incident light and wind.
"""
import random
from math import cos, sin, atan2, hypot, pi
import numpy as np
from surfaces import png,field
from plant_regions import SIZE,SHOOTS,CANOPY,TUFTS,BARK,BLADES,FERN,PLUME,BLOOM,VINE

def rgb(r,g,b):
    return np.array([r,g,b],dtype=np.float32)

class Tile:
    def __init__(self,rect,seed):
        self.w,self.h=rect[2:]
        self.img=np.zeros((self.h,self.w,4),np.float32)
        self.r=random.Random(seed)
        self.noise=np.random.default_rng(seed+13)
        self.X,self.Y=np.meshgrid(np.arange(self.w,dtype='f')+.5,np.arange(self.h,dtype='f')+.5)

    def stroke(self,a,b,w,c,end=0.,kind=None,curve=0.,fold=0.):
        # Signed distance to a variable-width stem or curved, tapered blade.
        x,y=a;u,v=b
        d=max(.02,hypot(u-x,v-y))
        L=(u-x)/d;M=(v-y)/d
        ext=max(w,end)+abs(curve)+1.25
        l=max(0,int(min(x,u)-ext));h=min(self.w,int(max(x,u)+ext+1))
        t=max(0,int(min(y,v)-ext));k=min(self.h,int(max(y,v)+ext+1))
        if h<=l or k<=t:return
        s=np.s_[t:k,l:h]
        A=self.X[s]-x;B=self.Y[s]-y
        z=(A*L+B*M)/d
        ok=(z>=-.015)&(z<=1.003)
        z=np.clip(z,0,1)
        q=(B*L-A*M)-4*z*(1-z)*curve
        if kind:
            wing=np.maximum(0.,4*z*(1.-z))
            width=w*wing**(.735 if kind==2 else .648)
            if kind!=2:
                width*=1.+.02*np.sin(z*93.+q*.26)-.238*(z-.5)
                if kind==3:width*=1.+.116*np.sin(29.*z)
        else:width=w+(end-w)*z
        mask=ok&(np.abs(q)<width+.24)
        if not mask.any():return
        dist=q[mask]/np.maximum(width[mask],.51)
        tx=z[mask]
        if kind:
            # One half of a folded leaflet catches more skylight than the other.
            illum=1.026-.226*dist**2+.196*tx+fold*dist-.387*(1-tx)**4
            if w>3.1:
                illum+=.203*np.exp(-dist*dist*w*w*1.36)
                if kind!=2:illum+=.054*np.maximum(0,np.cos(44*tx-4.16*np.abs(dist)))**4
            illum+=.075*(np.abs(dist)>.86)
        else:
            illum=1.-.17*dist**2+.175*dist+fold*tx
        area=self.img[s]
        area[mask,:3]=c*illum[:,None]
        area[mask,3]=255

    def leaf(self,x,y,d,w,a,c,k=1):
        self.stroke((x,y),(x+d*cos(a),y+d*sin(a)),w,c,kind=k,
                    curve=self.r.uniform(-.61,.61)*w,fold=self.r.uniform(-.251,.251))

    def merge(self,src,x,y,w,h,tint,twist=0.):
        hx,hy=w//2,h//2
        u,v=int(x)-hx,int(y)-hy
        left,top=max(0,u),max(0,v)
        right,bottom=min(u+w,self.w),min(v+h,self.h)
        if right<=left or bottom<=top:return
        s=np.s_[top:bottom,left:right]
        I,J=self.X[s]-x,self.Y[s]-y
        ix=((I*cos(twist)+J*sin(twist))/w+.5)*src.shape[1]
        iy=((J*cos(twist)-I*sin(twist))/h+.5)*src.shape[0]
        sx=ix.astype('i').clip(0,src.shape[1]-1)
        sy=iy.astype('i').clip(0,src.shape[0]-1)
        leaf=src[sy,sx]
        ok=(ix>=0)&(iy>=0)&(ix<src.shape[1])&(iy<src.shape[0])&(leaf[:,:,3]>127)
        dest=self.img[s]
        dest[ok,:3]=leaf[ok,:3]*tint
        dest[ok,3]=255

    def finish(self,opaque=False):
        dst=self.img
        dst[:,:,:3]*=np.clip(1+self.noise.standard_normal(dst.shape[:2],dtype='f')*.048,.73,1.285)[:,:,None]
        if not opaque:
            # Bleed pigment, never alpha, through the padded tile edge.
            for i in range(6):
                dst[i,:,3]=dst[-1-i,:,3]=dst[:,i,3]=dst[:,-i,3]=0
            y=dst[:,:,:3]
            full=dst[:,:,3]>.5
            for _ in range(5):
                f=full.copy()
                for axis,shift in ((1,1),(0,-1),(1,-1),(0,1)):
                    hit=(~f)&np.roll(full,shift,axis)
                    y[hit]=np.roll(y,shift,axis)[hit]
                    f|=hit
                full=f
            y[~full]=[78,76,40]
        return dst

def spray(s,kind):
    r=s.r;R=r.uniform
    # December: evergreens beside oaks that keep their brown leaves.
    col=[rgb(60,82,42),rgb(108,104,52),rgb(54,84,48),rgb(112,90,50)][kind]
    twig=rgb(93,75,44)
    leaves=[]
    def branch(x,y,a,L,d,depth):
        a+=R(-.168,.162)
        u,v=x+L*cos(a),y+L*sin(a)
        s.stroke((x,y),(u,v),d,twig*R(.72,1.04),d*.619)
        if depth:
            for sg in (-1,1):
                t=R(.31,.8)
                branch(x+(u-x)*t,y+(v-y)*t,a*.803-.311+sg*R(.42,.981),
                       L*R(.46,.646),d*.613,depth-1)
            branch(u,v,a*.77-.35,L*R(.43,.599),d*.694,depth-1)
        else:
            for j in range(12):
                t=(j+1)*.082
                xx=x+t*(u-x);yy=y+t*(v-y)
                length=R(.73,1.2)*[27,24,31,28][kind]
                angle=a+(-1 if j%2 else 1)*R(.51,1.29)
                if j==11:angle=a
                if not (16<xx<496 and 16<yy<492):continue
                length=min(length,(xx-7),(506-xx),(yy-8))
                if length<6:continue
                w=length*R(.112,.26)*[1.12,.944,1.34,1.18][kind]
                c=col*R(.65,1.34)*(1.37-.714*yy/512-.17*xx/512)
                leaves.append((xx,yy,length,w,angle,c,3 if kind==0 else 1))
    for j in (0,-1,1):
        branch(255,507,-pi/2+.596*j,[211.,157.][abs(j)],R(4.71,7.4),3)
    r.shuffle(leaves)
    for args in leaves:s.leaf(*args)

def canopy(s,shoots,kind):
    # An alternative crown for small screen sizes. Build the outline from
    # several scales, keeping the lower branches jagged rather than spherical.
    # Drawn at twice the texel density so each leaf is a few centimetres.
    R=s.r.uniform
    for j in range(9):
        for k in range(47):
            a=k*2.399+j*.391
            d=R(0.,1.)**.5
            w=R(104,262);h=R(88,214)
            x=1010+d*858*cos(a)*R(.93,1.07);y=512+d*338*sin(a)+R(-72,66)
            tint=(1.147-.486*y/1024-.071*x/2048)*R(.769,1.279)
            s.merge(s.r.choice(shoots[kind:kind+2]),x,y,int(w),int(h),tint,R(-.48,.48))

def grain(s,x,y,a,d,w,col):
    R=s.r.uniform
    u,v=x+d*cos(a),y+d*sin(a)
    s.stroke((x,y),(u,v),w*.242,col,w*.181)
    for j in range(43):
        t=(j+.33)/44
        px=x+t*(u-x);py=y+t*(v-y)
        L=w*R(.72,1.867)*(1.06-.68*t)
        dd=a+(-1 if j%2 else 1)*R(.38,1.29)
        s.leaf(px,py,L,w*.134,dd,col*R(.74,1.22),2)

def tuft(s,kind):
    r=s.r;R=r.uniform
    n=[23,14,17,19][kind]
    for i in range(n):
        x=R(32,480)
        h=R(226,461)*(.902+.152*cos(x/43))*(1.-.349*((x-256)/256)**2)
        base=rgb(*r.choice([[(112,104,56),(138,124,72),(120,116,62)],
                            [(104,104,56),(134,118,64),(152,136,82)],
                            [(150,128,74),(184,154,92),(148,130,80)],
                            [(106,108,54),(132,124,72),(118,114,58)]][kind]))*R(.78,1.17)
        for j in range(14):
            k=R(.32,1.03);a=R(-1,1)*(.94-k*.45)
            dx=h*sin(a)*k
            w=R(1.54,[4.87,8.1,4.02,6.12][kind])
            u=max(7,min(505,x+dx));v=max(24,510-h*k*cos(a))
            c=base*R(.72,1.19)*(.691+.406*k)
            s.stroke((x+R(-17,17),510),(u,v),w,c,kind=2,curve=-.251*dx,fold=R(-.28,.34))
        if kind in (1,2) and i%2==0:
            a=R(-.43,.43)-pi*.5
            u=max(35,min(475,x+h*cos(a)));v=max(87,510+h*sin(a))
            s.stroke((x,507),(u,v),2.16,base,1.12)
            grain(s,u,v,a,74.,7.4,rgb(193,163,97)*R(.81,1.21))
    if kind==3:
        for j in range(8):flower(s,R(31,472),R(242,473))

def flower(s,x,h):
    R=s.r.uniform
    u=max(24,min(s.w-23,x+R(-69,69)));v=515-h
    green=rgb(84,119,51)*R(.79,1.11)
    s.stroke((x,512),(u,v),2.29,green,1.348)
    for j in range(9):
        t=(j+1)*.093
        p=x+t*(u-x);q=512-h*t
        a=-pi*.5+(-1 if j%2 else 1)*R(.5,1.43)
        s.leaf(p,q,R(26,91),R(6,14),a,green*R(.78,1.19),3)
    for j in range(5):
        px=max(20,min(s.w-20,u+R(-44,44)));py=max(22,v+R(-13,30))
        s.stroke((u-.14*(u-x),v+.14*h),(px,py),1.13,green,.781)
        for i in range(12):
            s.leaf(px,py,R(7,14),2.871,i*pi/6+R(-.018,.018),rgb(230,225,203)*R(.74,1.058))
        s.stroke((px-4,py),(px+4,py),4.232,rgb(218,158,35),4.211)

def fern(s):
    R=s.r.uniform
    for j in (0,-1,1,-2,2,-3,3):
        d=R(379,476)/(1+abs(j)*.241)
        old=(256,509)
        base=rgb(112,108,54)*R(.63,1.22)
        for i in range(28):
            t=(i+1)/28.
            a=-pi/2+j*(.237+.191*t)
            p,q=old[0]+cos(a)*d/28,old[1]+sin(a)*d/28
            s.stroke(old,(p,q),3-t*2.13,base*1.43,2.75-t*2)
            if i>3:
                length=d*.151*(1.-.81*t*t)*R(.83,1.27)
                for side in (-1,1):
                    s.leaf(p,q,length,3.91,a+side*(1.366-.65*t),base*(.73+.53*t),3)
            old=(p,q)

def vine(s):
    # Parthenocissus-like cascades. Top edge rooted under a coping stone.
    R=s.r.uniform
    for j in range(11):
        x=R(31,474);y=1.
        a=pi/2
        base=s.r.choice([rgb(56,86,46),rgb(94,80,42),rgb(80,86,40)])*R(.65,1.24)
        steps=s.r.randint(6,23)
        for k in range(steps):
            a=a*.71+.29*pi/2+R(-.498,.498)
            u,v=x+23*cos(a),y+R(17,23)*sin(a)
            s.stroke((x,y),(u,v),1.94,base*.79,1.36)
            d=R(24,43)*(1.056-.397*k/steps)
            for i in range(3):
                b=a+R(.621,1.581)*(-1 if k%2 else 1)+(i-1)*.64
                s.leaf(x,y,d,d*.36,b,base*R(.69,1.36),3)
            x,y=u,v

def paper(s,i):
    # Opaque strips are used for solid stems and folded 3D blades.
    u=s.X/s.w;v=s.Y/s.h
    if i is None:
        w=u+.045*field(u,v,5,3)
        k=.973+.146*field(w,v,14,4)+.092*field(w,v,66,17)+.134*field(w,v,33,9)
        s.img[:,:,:3]=rgb(79,67,53)*k[:,:,None]
    else:
        base=[rgb(146,132,76),rgb(100,106,60),rgb(174,150,90),rgb(150,140,78)][i]
        k=(1.09-.429*v-.217*(u-.5)**2+.116*np.cos(u*7)+.084*field(u,v,23,4)
           +.271*np.exp(-1156*(u-.51)**2))
        s.img[:,:,:3]=base*k[:,:,None]
    s.img[:,:,3]=255

def enlarge(tile):
    # Bilinear pigment and coverage, cut again at half: smoother leaf edges.
    p=np.pad(tile,((1,1),(1,1),(0,0)),'edge')
    h,w=tile.shape[:2]
    y=(np.arange(2*h)+.5)/2+.5;x=(np.arange(2*w)+.5)/2+.5
    i,j=y.astype(int),x.astype(int)
    v,u=(y-i)[:,None,None],(x-j)[None,:,None]
    q=lambda a,b:p[np.ix_(a,b)]
    out=(q(i,j)*(1-u)+q(i,j+1)*u)*(1-v)+(q(i+1,j)*(1-u)+q(i+1,j+1)*u)*v
    out[:,:,3]=np.where(out[:,:,3]>127.5,255,0)
    return out

def bake():
    out=np.zeros((2*SIZE,2*SIZE,4),np.float32)
    def paint(rect,fn,*args,opaque=False):
        x,y,w,h=rect
        fine=2 if fn is canopy else 1
        s=Tile((x,y,w*fine,h*fine),928713+x+113*y)
        fn(s,*args)
        tile=s.finish(opaque)
        cov=np.mean(tile[:,:,3]>0)
        assert np.isfinite(tile).all() and cov>.013 and (opaque or cov<.946), (rect,cov)
        out[2*y:2*(y+h),2*x:2*(x+w)]=tile if fine==2 else enlarge(tile)
        print(fn.__name__,rect,round(cov,3),flush=True)
        return tile
    layers=[paint(rect,spray,i) for i,rect in enumerate(SHOOTS)]
    for i,rect in enumerate(CANOPY):paint(rect,canopy,layers,i)
    for i,rect in enumerate(TUFTS):paint(rect,tuft,i)
    paint(BARK,paper,None,opaque=True)
    for i,rect in enumerate(BLADES):paint(rect,paper,i,opaque=True)
    paint(FERN,fern)
    def plume(s):
        for j in range(5):
            x=124+(j-2)*47;y=s.r.uniform(103,286)
            s.stroke((128,505),(x,y),2.14,rgb(135,131,61),1.7)
            grain(s,x,y,-pi/2+(j-2)*.126,88,11,rgb(208,179,111))
    paint(PLUME,plume)
    def fleabane(s):
        for j in range(5):flower(s,s.r.uniform(31,225),s.r.uniform(239,470))
    paint(BLOOM,fleabane)
    paint(VINE,vine)
    png('RailwayFlora',out)
if __name__=='__main__':bake()
