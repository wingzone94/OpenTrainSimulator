"""Leaf coverage for layered trackside root, branch and crown cards.
All four species, road edge and canopy strips are drawn from seeded branch
systems and directional leaf clusters. No photographs, fonts or external data.
"""
import math
import random
import numpy as np
from surfaces import png
rng=random.Random(17891)
noise=np.random.default_rng(2581)

class Sheet:
    def __init__(self,w=1024,h=1024):
        self.w=w;self.h=h
        self.v=np.zeros((h,w,4),np.float32)
        self.v[:,:,:3]=[54.,69.,31.]
        self.x,self.y=np.meshgrid(np.arange(w,dtype=np.float32),np.arange(h,dtype=np.float32))
        self.detail=noise.standard_normal((h,w),dtype=np.float32)
        k=self.detail
        for a in [3,5,11,23,41]:
            q=noise.standard_normal((h//a+1,w//a+1),dtype=np.float32)
            k=k+q.repeat(a,axis=0).repeat(a,axis=1)[:h,:w]*.45
        self.blend=k
    def shape(self,x,y,r,w,col,angle=0.,chop=False):
        a=math.cos(angle);b=math.sin(angle)
        dx,dy=abs(a)*r+abs(b)*w+1,abs(b)*r+abs(a)*w+1
        l,t=max(0,int(x-dx)),max(0,int(y-dy));right,bottom=min(self.w,int(x+dx+1)),min(self.h,int(y+dy+1))
        if right<=l or bottom<=t:return
        z=np.s_[t:bottom,l:right]
        X,Y=self.x[z]-x,self.y[z]-y
        u=(a*X+b*Y)/r;v=(a*Y-b*X)/w
        dist=u*u+v*v
        if chop:
            # Groups of shaded leaflets carry different highlights. The dense
            # centre blocks light without producing an elliptical silhouette.
            shade=self.blend[z]
            mask=dist+.28*shade+.07*self.detail[z]<.86
            if not mask.any():return
            base=(1-.30*Y/max(w,dy)-.216*X/max(r,dx)-.239*dist+shade*.16)
            dest=self.v[z]
            dest[mask,:3]=np.maximum(.46,base[mask,None])*col
            dest[mask,3]=255
        else:
            mask=dist<1
            dest=self.v[z]
            dest[mask,:3]=col;dest[mask,3]=255
    def branch(self,x,y,u,v,w,c):
        d=math.hypot(u-x,v-y)
        self.shape(.5*(x+u),.5*(y+v),.63*d+.1,w,c,math.atan2(v-y,u-x))
    def leaves(self,x,y,r,base):
        # Individually tilted highlights around a dark, broken silhouette.
        R=rng.uniform
        self.shape(x,y,r,r*.882,base*.711,.12,True)
        for i in range(29):
            a=i*2.39996
            s=math.sqrt(R(0.,1.))
            px,py=s*math.cos(a),s*.78*math.sin(a)
            tint=(1.-.292*py-.153*px-.235*s*s)*R(.73,1.361)
            col=base*tint
            u=x+r*px;v=y+r*py
            self.shape(u,v,r*R(.148,.367),r*R(.117,.283),col,R(-1.1,1.1),True)
            for j in range(4):
                self.shape(u+R(-.237,.214)*r,v+R(-.224,.169)*r,R(.025,.081)*r,
                           R(.013,.053)*r,col*R(.801,1.58),R(-1.527,1.23))
    def finish(self):
        self.v[:,:,:3]*=np.clip((1.+self.detail*.078)[...,None],.64,1.35)
        return self.v

def broadleaf(w,h,seed):
    r=random.Random(516+seed)
    s=Sheet(w,h);D=w/1024
    trunk=np.array([78,65,48])
    foliage=np.array([[71,103,42],[52,90,51],[92,111,48],[60,83,33]][seed])
    buds=[]
    def offshoot(x,y,l,angle,w,level):
        u=x+l*math.cos(angle);v=y+l*math.sin(angle)
        col=trunk*r.uniform(.71,1.21)
        s.branch(x,y,u,v,w,col)
        if level>1:s.branch(x-w*.48,y,u-w*.41,v,w*.39,col*1.21)
        if level==0:
            if 62<u<s.w-62 and 47<v<s.h*.682:buds.append((u,v,r.uniform(25,74)*D))
            return
        for i in range(3):
            theta=angle+r.uniform(-.278,.281)+.611*(i-1)
            theta=theta*.91-.153
            offshoot(u,v,l*r.uniform(.476,.798),theta,w*.565,level-1)
    x=.492*w;y=.992*h
    for k in range(6):
        u=x+r.uniform(-.028,.03)*w;v=y-h*.108
        s.branch(x,y,u,v,16*D*(1.-.098*k),trunk*.724)
        if k>1:
            for e in (-1,1):
                offshoot(u,v,w*r.uniform(.102,.158),-.5*math.pi+e*r.uniform(.39,1.12),
                         r.uniform(4.3,9.4)*D,3)
        x,y=u,v
    offshoot(x,y,.125*h,-1.56,7*D,3)
    # Fill out the top and leave notches between grouped branches.
    for i in range(15):
        t=i*2.4;d=r.uniform(.042,.214)
        buds.append(((.5+d*math.cos(t))*w,(.249+.73*d*math.sin(t))*h,r.uniform(42,83)*D))
    for x,y,radius in buds:
        z=min(1.,max(0.,(y/h-.06)/.62))
        brightness=(1.337-z*.602-.299*x/w)*r.uniform(.793,1.36)
        radius=min(radius,(w-x)*.654,x*.675,y*.691)
        if radius>3:s.leaves(x,y,radius,foliage*brightness)
    return s.finish()

def brush():
    s=Sheet(1024,512)
    for j in range(140):
        x=rng.randrange(68,959);t=(x-512)/462
        y=rng.uniform(139+215*t*t,442)
        radius=rng.uniform(23,90)
        s.leaves(x,y,radius,rng.choice([np.array([89.,118.,49.]),np.array([78.,103.,36.]),
                                        np.array([77.,104.,64.])])*rng.uniform(.45,1.32)*(1.34-.0016*y))
    return s.finish()

def grasses():
    s=Sheet(1024,512)
    for j in range(134):
        x=rng.uniform(47,977)
        h=rng.uniform(71,289)*(1.4+.197*math.cos(x/79.))
        base=np.array(rng.choice([[76,96,31],[115,130,54],[80,118,54],[157,139,68]]),dtype='f')
        for i in range(21):
            a=rng.uniform(-.57,.57)
            length=h*rng.uniform(.431,1.01)
            ox=x+rng.uniform(-21,21);oy=509.
            size=rng.uniform(1.,3.84)
            brightness=rng.uniform(.77,1.24)
            for j in range(1,5):
                t=j/4
                u=ox+math.sin(a*t)*length*.31
                v=509-t*length
                s.branch(ox,oy,u,v,size*(1.14-t*.62),base*brightness*(.38+t*.739))
                ox,oy=u,v
            if rng.random()<.072:
                s.shape(ox,oy,16,2.15,[189.,169.,95.],a-1.57)
    return s.finish()

if __name__=='__main__':
    out=np.empty((2048,2048,4),np.float32)
    for i in range(2):out[:1024,i*1024:i*1024+1024]=broadleaf(1024,1024,i)
    for i in range(2):out[1024:1536,i*512:i*512+512]=broadleaf(512,512,i+2)
    out[1024:1536,1024:]=brush()
    out[1536:,:1024]=grasses()
    out[1536:,1024:]=brush()
    png('RailwayFlora',out)
    print('coverage',round(float(np.mean(out[...,3]>100)),4))
