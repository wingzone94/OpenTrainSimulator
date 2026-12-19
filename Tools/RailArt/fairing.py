"""Sheet sections at the front beam. Units in metres. All coordinates are photo fits."""
from math import sin

# Lateral station, lowest and highest visible edges. The middle recess clears
# both the mechanical and electrical heads. The raised shoulders on Y-7 sit
# outboard of the two dark hose bays.
PILOTS={
    'E235':((0.,.205,.499),(.492,.209,.499),(.679,.216,.695),(.822,.235,.695),
            (1.041,.235,.695),(1.125,.25,.695),(1.227,.326,.695),(1.248,.359,.695)),
    'E217':((0.,.231,.369),(.348,.231,.369),(.759,.231,.687),(.777,.231,.693),
            (.975,.231,.693),(1.014,.231,.704),(1.018,.231,.893),(1.05,.231,1.034),
            (1.077,.233,1.034),(1.174,.277,1.034),(1.252,.406,1.034),(1.266,.431,1.034))
}


def depth(u,z,flat):
    # Two break lines instead of the former single flat polygon. The outer
    # section returns around the side of the frame, just behind the cab edge.
    u=abs(u)
    if flat:return .057+.033*u+.225*max(0.,u-.667)+.26*max(0.,u-1.121)+.029*max(0.,.34-z)
    return .071+.035*u*u+.314*max(0.,u-.99)+.038*max(0.,.651-z)


def apron(m,x,e,modern):
    paint='frame' if modern else 'white'
    stations=PILOTS['E235' if modern else 'E217']
    loops=[]
    for u,lo,hi in stations:
        b,t=depth(u,lo,modern),depth(u,hi,modern)
        # Roll the exposed lower lip back, and bevel the coupler cut-out.
        row=[(.446,lo+.037),(b+.037,lo),(b+.013,lo),(b,lo+.014),
             (b+(t-b)*.35,.65*lo+.35*hi),(t,hi-.012),(t+.015,hi),(t+.051,hi),(.446,hi)]
        if m.lod==2:row=[row[i] for i in (0,2,6,8)]
        loops.append([(x-r,e*u,z) for r,z in row])

    def pigment(pt,k):
        px,u,z=pt
        shade=([.34,.67,.7,1.,1.,1.,.89,.58,.36] if not m.lod==2 else [.36,.73,.9,.39])[k]
        if modern:
            # Steel is charcoal, with the outer panels facing away from the sun.
            return tuple(v*shade for v in (.412,.492,.651))
        # The lower lip collects iron dust. Vary the height across the skirt.
        level=.46+.042*sin(17*u)+.027*sin(23*u+.91)+.053*sin(4*u-.74)
        dirt=min(1.,max(0.,(level-z)*3.94))
        return tuple(shade*(.93-dirt*v) for v in (.269,.382,.476))

    for a,b in zip(loops,loops[1:]):
        for j in range(len(a)):
            k=(j+1)%len(a)
            pts=[a[j],b[j],b[k],a[k]]
            col=[pigment(q,i)+(1.,) for q,i in zip(pts,(j,j,k,k))]
            m.face(pts if e>0 else pts[::-1],paint,ao=col if e>0 else col[::-1])
    # The two halves share the centreline. Close only the outboard end.
    end=loops[-1]
    m.face(end[::-1] if e>0 else end,paint,ao=.61)
    if m.lod:return
    for y,z in ((1.105,.445),(1.171,.445)) if not modern else ((1.085,.366),(1.168,.387)):
        r=x-depth(y,z,modern)
        m.rod((r-.007,e*y,z),(r+.006,e*y,z),.011,'rail',7)
    if not modern:
        for z in (.273,.317):
            for k in range(3):
                y=.573+.219*k
                r=x-depth(y,z,False)
                m.rod((r-.006,e*y,z),(r+.004,e*y,z),.006,'rail',6)
        r=x-depth(0,.253,False)
        if e>0:m.rod((r,0,.256),(r+.004,0,.365),.004,'rail',6)
    else:
        # Small folded stay returning behind the skirt at the outer notch.
        y=.728
        r=x-depth(y,.676,True)
        m.rod((r-.018,e*y,.664),(r-.156,e*(y+.126),.932),.021,'frame',7)
