"""Synthesize sRGB, tangent and ORM maps + three seamless panoramas. NumPy only."""
import numpy as np
import struct, zlib
from pathlib import Path
from palette import PALETTE

ROOT=Path(__file__).resolve().parents[2]/'Art'/'Textures'
ROOT.mkdir(exist_ok=True,parents=True)
rng=np.random.default_rng(20261219)
def png(name,data):
    a=np.clip(np.rint(data),0,255).astype(np.uint8)
    h,w,c=a.shape
    def chunk(k,d):
        return struct.pack('!I',len(d))+k+d+struct.pack('!I',zlib.crc32(k+d))
    out=(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!2I5B',w,h,8,{3:2,4:6}[c],0,0,0))+
         chunk(b'IDAT',zlib.compress(b''.join(b'\x00'+row.tobytes() for row in a),7))+chunk(b'IEND',b''))
    (ROOT/(name+'.png')).write_bytes(out)
def field(u,v,cols,rows):
    """Periodic lattice. Cubic interpolation makes the normals continuous."""
    g=rng.standard_normal((rows,cols)).astype(np.float32)
    x=u*cols;y=v*rows
    ix=np.floor(x).astype('i');iy=np.floor(y).astype('i')
    a=x-ix;b=y-iy
    a=a*a*(3-2*a);b=b*b*(3-2*b)
    def p(i,j):return g[(iy+j)%rows,(ix+i)%cols]
    return (p(0,0)*(1-a)+p(1,0)*a)*(1-b)+(p(0,1)*(1-a)+p(1,1)*a)*b

def sky():
    U,V=np.meshgrid(np.arange(2048,dtype='f')/2048,np.arange(1024,dtype='f')/1023)
    alt=(1-V)*1.76-.19
    pos=np.maximum(alt,.025)
    s=U*2*np.pi
    X=.5+np.cos(s)/np.tan(pos)*.048;Y=.5+np.sin(s)/np.tan(pos)*.048
    f=np.zeros_like(U)
    for k in range(8):
        f+=field(X,Y,16<<k,25<<k)*(.56**k)
    edge=np.clip(pos*6,0,1)
    t=np.clip(np.sin(pos)**.58*1.1,0,1)
    for name,horizon,zenith,cloud,threshold in [
        ('SkyClear',[217,231,240],[46,111,184],[255,253,245],.56),
        ('SkyOvercast',[188,201,204],[109,127,143],[201,207,212],-1.05),
        ('SkySunset',[255,167,103],[53,77,124],[251,183,145],.12)]:
        dusk=name=='SkySunset'
        base=np.array(horizon)+(np.array(zenith)-horizon)*t[...,None]
        clouds=np.clip((f-threshold)*1.38,0,1)
        clouds=clouds*clouds*(3-2*clouds)*edge
        shade=np.clip(.865+.063*field(X+.006,Y-.004,38,45)+f*.048,.62,1.04)
        col=base+(np.array(cloud)*shade[...,None]-base)*clouds[...,None]
        if name!='SkyOvercast':
            cosdist=np.sin(alt)*np.sin(.14 if dusk else .68)+np.cos(alt)*np.cos(.14 if dusk else .68)*np.cos(s-.72)
            aura=(np.maximum(cosdist,0)**25*.4+np.maximum(cosdist,0)**850*.78)*(1-.77*clouds)
            col+=aura[...,None]*np.array([255,200,156] if dusk else [245,252,255])
        png(name,col)

DIGITS=['111101101101111','010110010010111','111001111100111','111001111001111',
        '101101111001001','111100111001111','111100111101111','111001001001001',
        '111101111101111','111101111001111']
def digits(c,x,y,val,colour,size=2):
    text=str(val)
    for n,d in enumerate(text):
        for j,a in enumerate(DIGITS[int(d)]):
            if a=='1':
                X=int(x+(n*4+j%3-2*len(text))*size);Y=int(y+(j//3-2.5)*size)
                c[Y:Y+size,X:X+size]=colour
def atlas():
    N=256
    U,V=np.meshgrid((np.arange(N)+.5)/N,(np.arange(N)+.5)/N)
    bc=np.zeros((8*N,8*N,4),dtype=np.uint8)
    normal=np.zeros((8*N,8*N,3),dtype=np.uint8)
    orm=np.zeros_like(normal)
    x=(U-.083)/.834; y=(V-.083)/.834
    for i,(m,(hexcol,r,met,em)) in enumerate(PALETTE.items()):
        px=np.array(list(bytes.fromhex(hexcol)),float)
        grain=rng.standard_normal((N,N))
        small=field(U,V,12,14)
        broad=field(U,V,3,4)
        h=grain*.009+small*.008
        delta=grain*1.2+small*1.2+broad*.95
        ao=np.ones_like(U)
        if m in ('metal','alloy','trim','frame','roof','rail','undercar','lattice'):
            # Subtle anisotropic brushed metal and mild rain streaks.
            brushed=field(U,V,3,208)
            delta+=brushed*4.1+field(U,V,58,5)*1.6+13*(.5-y)
            h+=brushed*.035
            r+=brushed*.024
        if m in ('ink','rubber','cloth','seat','fabric','carpet','wine','varnish'):
            weave=np.sin(470*U)*np.sin(450*V)
            delta+=grain*2+weave*3
            h+=weave*.05
        if m in ('concrete','render','asphalt','rust','gravel','bark','leaf','leaf2','leaf3','hedge','grass'):
            delta+=grain*7+12*small+10*broad+field(U,V,47,50)*9
            h+=grain*.05+small*.24
            if m=='gravel':
                chips=field(U,V,28,45)
                delta+=chips*26;h+=chips*.78
        if m=='grille':
            a=(np.sin(V*163.36)>.0)
            delta+=a*27.-20;h+=a*.8
        if m=='tiles':
            a=(np.sin(U*113.1)>.76)|(np.sin(V*75.4)>.8)
            delta+=a*22.-7;h+=a*.55
        if m=='facade':
            ledge=y*7%1; bay=x*5%1
            a=(ledge<.56)&(bay<.8)
            delta-=a*(88+18*ledge)
            h-=a*.31;met+=a*.16
        if m in ('glass','cabglass','darkglass'):
            delta=25*(.5-y)+np.maximum(0,field(U,V,2,3))*9+np.sin(17*U+8*V)*4
            h*=.12
        col=px+delta[...,None]
        if m=='dots':
            # Independently generated halftone fade from ivory to deep blue.
            t=np.clip((y-.1)*1.22,0,1)
            d=np.hypot((x*46+y*12)%1-.5,(y*12-x*46)%1-.5)
            mix=np.clip((t*.755-d)*18+.32,0,1)*.65+.35*t
            col=np.array([244,229,192])*(1-mix[...,None])+px*mix[...,None]
        if m in ('speed','pressure'):
            a=np.arctan2(x-.5,.5-y);d=np.hypot(x-.5,y-.5)
            turns=(a+2.33)/4.66
            fg=(239,236,216) if m=='speed' else (35,39,37)
            col[((d>=.38)&(d<.458)&(abs(turns*28-np.round(turns*28))<.052)&(abs(a)<2.35)) |
                ((d>=.417)&(d<.456)&(abs(turns*70-np.round(turns*70))<.07)&(abs(a)<2.35))]=fg
            col[(d>.46)&(d<.471)]=fg
            for j in range(8):
                angle=-2.33+4.66*j/7
                digits(col,128+68*np.sin(angle),128-68*np.cos(angle),j*(20 if m=='speed' else 1),fg,3)
            col[(d>.47)]=[26,31,34]
        if m=='lcd':
            line=(y>.1)&(y<.875)&(x>.075)&(x<.925)
            col[line & ((y*10%1)<.033)]=[110,151,166]
            col[line & ((x*4%1)<.021)]=[102,139,150]
            col[line & (y>.8)]=[61,169,161]
            for k in range(6):
                digits(col,75,59+21*k,(k+1)*10,[183,214,226])
                col[56+k*21:61+k*21,106:111+(k*29)%103]=[96,207,143] if k!=3 else [222,163,82]
        # Bake slight recess shadows into the texture per swatch.
        edge=np.clip(np.minimum.reduce([x,1-x,y,1-y])/.085,0,1)
        if m not in ('speed','pressure','lcd','dots','glass','darkglass','cabglass'):
            ao*=.87+.13*edge; col*=ao[...,None]; h+=edge*.18
        sel=np.s_[i//8*N:(i//8+1)*N,i%8*N:(i%8+1)*N]
        bc[sel][:,:,:3]=np.clip(col,0,255)
        bc[sel][:,:,3]=int(em*255)
        orm[sel][:,:,0]=ao*255
        orm[sel][:,:,1]=np.clip((r+grain*.018)*255,0,255)
        orm[sel][:,:,2]=np.clip(met*255,0,255)
        dy,dx=np.gradient(h)
        n=np.stack((-dx,-dy,np.ones_like(dx)),axis=2)
        normal[sel]=np.clip((n/np.linalg.norm(n,axis=2,keepdims=True)+1)*127.5,0,255)
    for name,a in [('BC',bc),('N',normal),('ORM',orm)]:png('Fleet_'+name,a)
if __name__=='__main__':
    atlas()
    sky()
    print("Wrote three 2048px atlas maps and three 2048 x 1024 panoramas.")

