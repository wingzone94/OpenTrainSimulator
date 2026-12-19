"""Offline crushed stone texture. All dimensions below are cell coordinates."""
import numpy as np

def ballast(u,v,rng):
    x,y=u*39.,v*33.
    i=np.floor(x).astype(int);j=np.floor(y).astype(int)
    p=rng.random((33,39,7))
    closest=np.full_like(u,1.e10)
    second=closest.copy()
    light=np.zeros_like(x)
    slope=light.copy()
    for b in (-1,0,1):
        for a in (-1,0,1):
            q=p[(j+b)%33,(i+a)%39]
            dx=x-i-a-.05-.89*q[:,:,0]
            dy=y-j-b-.05-.89*q[:,:,1]
            m=dx*np.cos(q[:,:,2]*6.28)+dy*np.sin(q[:,:,2]*6.28)
            n=dy*np.cos(q[:,:,2]*6.28)-dx*np.sin(q[:,:,2]*6.28)
            d=np.maximum(np.maximum(np.abs(m)*.89,np.abs(n)*1.25),(.81*np.abs(m+n)+.18*np.abs(m-n)))
            near=d<closest
            second=np.minimum(second,np.maximum(d,closest))
            closest=np.minimum(closest,d)
            slope[near]=((q[:,:,4]-.5)*dx+(q[:,:,5]-.5)*dy+.21*np.abs(m))[near]
            light[near]=(90.*(q[:,:,3]-.55)+37.*(q[:,:,6]-.5))[near]
    edge=np.clip((second-closest)*4.6,0,1)
    return (light+33.*slope+63.*(edge-.97),1.6*edge+1.15*slope,.43+.57*edge)
