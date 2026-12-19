"""A seamless, fictional lineside light probe. No bitmaps or third-party scenery.
RGB is a filtered radiance proxy, V is (1 - sin(elevation))/2, U is azimuth.
The view and surface normal rotate the reflection in the UE material.
"""
import numpy as np


def panorama(field):
    # Independent synthesis keeps existing sky/paint textures reproducible.
    u,v=np.meshgrid(np.arange(2048,dtype='f')/2048,(np.arange(1024,dtype='f')+.5)/1024)
    z=1-2*v
    phase=u*np.pi*2
    up=np.sqrt(np.maximum(z,.0))
    f=np.zeros_like(z)
    for k in range(6):
        f+=field(u,v,9<<k,5<<k)*(.57**k)
    clouds=np.clip((f-.45)*1.6,0,1)
    sky=(np.array([208,224,233])+(np.array([45,104,162])-[208,224,233])*up[...,None])
    sky=sky+(np.array([238,240,236])-sky)*(clouds*.82)[...,None]
    low=np.clip(-z*3,0,1)
    grade=field(u,v,34,139)*8+field(u,v,75,123)*7
    floor=np.array([82,77,69])+(np.array([124,108,92])-[82,77,69])*low[...,None]+grade[...,None]
    colour=np.where((z<0)[...,None],floor,sky)
    # A low ridge and clumps of foliage with an irregular skyline.
    horizon=(.064+.063*np.sin(3*phase+.3)+.052*np.cos(11*phase)+
             .023*np.sin(17*phase+2.3)+.029*f+.014*field(u,v,144,39)+.007*field(u,v,340,92))
    leaves=field(u,v,181,79)*9+field(u,v,513,268)*7+f*12
    trees=np.array([48,64,52])+leaves[...,None]+15*np.clip(z,.0,.2)[...,None]
    colour=np.where(((z<horizon)&(z>-.062))[...,None],trees,colour)
    # Short pitched-roof rows near the far platform and a pale road surface.
    for i in range(13):
        centre=.384+.018*i+.002*np.sin(i*4)
        x=(u-centre)/(.0066+.0016*np.cos(i))
        top=.041+.041*np.sin(11*i)+.045*(1.-abs(x))
        block=(abs(x)<1.)&(z<top)&(z>-.073)
        wall=np.array([151,149,137])+23*np.cos(i*32)
        face=np.where(((z>top-.012)|((abs(x)<.629)&(z>-.03)&(z<.0)))[...,None],
                      np.array([63,74,75]),wall)
        colour=np.where(block[...,None],face,colour)
    colour=np.where(((z<-.051)&(z>-.139))[...,None],np.array([140,135,124])+grade[...,None],colour)
    # Wires have perspective sag and thin support stays. The circumferential
    # period is exact so the map joins across the atan2 boundary.
    track=u*10+.25
    x=track-np.floor(track)-.5
    span=x*x
    contact=.228+.272*span+.043*np.cos(phase*2)
    arm=(abs(x)>.398)&(abs(z-contact-.057)<.005)
    mast=(abs(x)>.494)&(z<contact+.137)&(z>-.18)
    wire=(abs(z-contact)<.0023)|(abs(z-contact-.046-.053*span)<.0019)
    brace=(abs(x)>.415)&(abs(z-contact-.051+(.49-abs(x))*.842)<.003)
    colour=np.where((mast|arm|wire|brace)[...,None],np.array([54,62,63]),colour)
    return np.clip(colour,0,255)
