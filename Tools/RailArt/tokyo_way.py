"""Original 25 m modules, local origin at track centre and rail base."""
from mesh import Mesh,setup,save

def deck(m):
    m.part='prestressed girder'
    m.box(12.5,0,-.39,25.03,10.13,.73,'concrete')
    for s in (-1,1):
        m.box(12.5,s*2.52,-1.084,25.02,1.63,.84,'frame')
        m.box(12.5,s*4.94,.46,25,.18,1.31,'render')
        m.box(12.5,s*4.94,1.151,25,.238,.091,'trim')
        for t in (-1,1):
            m.box(12.5,s*2.3+t*.75,.183,25,.076,.118,'rail')
        m.box(12.5,s*2.3,.046,25,2.672,.162,'gravel')
        m.box(12.5,s*2.3,5.327,25,.026,.027,'bronze')
        m.box(12.5,s*4.54,3.052,.198,.204,6.30,'lattice')
        if m.lod<2:
            for j in range(10):m.box(j*2.5,s*5.05,.49,.084,.063,1.176,'alloy')
            for j in range(3):m.box(4.18+j*8.32,s*2.3,.132,8.15,2.31,.06,'concrete')
            m.rod((12.5,s*4.55,5.43),(12.5,s*3.3,6.23),.05,'frame',5)
    m.box(12.5,0,6.192,.143,9.31,.134,'frame')

def pier(m):
    m.part='capped pier'
    m.box(0,0,-5.72,1.55,1.03,8.34,'concrete')
    m.box(0,0,-1.769,2.092,8.54,.525,'concrete')
    for s in (-1,1):
        m.rod((0,s*.22,-4.27),(0,s*3.75,-1.98),.371,'alloy',6)
        m.box(0,s*.51,-5.21,1.272,.027,5.15,'facade')

def generate():
    setup()
    for i,(name,func) in enumerate([('Deck',deck),('Pier',pier)]):
        for lod in range(3):
            m=Mesh('LandTokyo'+name,lod)
            func(m)
            obj=m.build()
            obj.location=(0,-1500*i,0)
    save('TokyoStructures')
