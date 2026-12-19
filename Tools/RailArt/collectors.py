"""Independent roof parts located by vehicle, carried by each rigid bogie frame."""
from mesh import Mesh,setup,save
from fittings import skin

def collector(m,kind):
    lowered=kind.startswith('Fold')
    diamond=kind.endswith('Diamond')
    fast=kind=='ExpressArm'
    floor=3.625
    top=4.014 if lowered else 4.975
    base=floor+.095
    foot=base+.079
    knuckle=foot+.48*(top-foot)
    reach=1.256 if lowered else 1.055
    m.part='mountings'
    if fast:
        m.panel('z',(0.,0.,floor+.013),4.327,2.709,.342,.13,'white',.032)
        for s in (-1,1):
            m.prism('y',1.003*s-.078,1.003*s+.078,
                    [(-2.04,floor),(-1.42,3.956),(1.092,3.966),(2.,floor)],'white')
    m.box(0,0,base-.063,1.936,1.209,.129,'roof')
    for s in (-1,1):
        m.box(0,s*.422,foot-.027,1.798,.104,.075,'frame')
        for u in (-1,1):
            if m.lod<2:
                m.rod((u*.701,s*.419,base-.014),(u*.701,s*.419,foot+.017),.056,'trim',5)
                if not m.lod:
                    for i in range(3):
                        m.rod((u*.701,s*.419,base+i*.025),(u*.701,s*.419,base+i*.025+.012),.087,'white',6)
        m.part='articulated arms'
        if diamond:
            for u in (-1,1):
                m.tube([(u*.138,s*.345,foot),(u*reach,s*.312,knuckle),(u*.09,s*.257,top)],.033,'frame',5)
        else:
            m.tube([(-.739,s*.193,foot),(.623 if not lowered else .86,s*.235,knuckle),
                    (-.351 if not lowered else -.654,s*.279,top)],.041,'frame',5)
            if not m.lod:
                m.tube([(-.541,s*.18,foot),(.733 if not lowered else .89,s*.214,knuckle-.054),
                        (-.21 if not lowered else -.565,s*.27,top-.028)],.017,'alloy',5)
    m.part='bow and contact strips'
    x=0 if diamond else -.654 if lowered else -.351
    for side in (-1,1):
        k=x+side*.104
        m.tube([(k,-1.015,top-.119),(k,-.823,top),(k,.823,top),(k,1.015,top-.119)],.024,'frame',5)
        m.box(k,0,top+.036,.067,1.403,.02,'bronze')
    m.box(x,0,top-.039,.423,.649,.057,'ink')

def generate():
    setup()
    for j,part in enumerate(('Single','Diamond','FoldSingle','FoldDiamond','ExpressArm')):
        for lod in range(3):
            m=Mesh('OppRoof_'+part,lod)
            collector(m,part)
            obj=m.build()
            obj.location=(0,j*361,0)
            obj['role']=part
            obj['datum_m']=3.625
    save('CurrentCollection')
