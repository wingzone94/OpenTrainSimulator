"""Own low-overhead traffic models for the compressed Yokohama–Tokyo section.
N700 lead and intermediate datums follow Nippon Sharyo. Loft details remain estimates.
See docs/Revision2/Fleet.md. No logos or reference pixels.
"""
from mesh import Mesh, setup, save
from fittings import skin
import traffic

def bullet(m, code, role):
    cab=role!='Coach'
    supreme=code=='N700S'
    half=13.675 if cab else 12.5
    tail=-half+.17
    from bullet_profile import Nose
    from fittings import plane
    nose=Nose(supreme)
    stations=list(nose.cuts(m.lod)) if cab else [tail,tail+.16,12.17,12.33]

    def ring(x):
        sample=x if cab or x<=0 else -13.505+12.33-x
        p=nose.section(sample)
        if m.lod==2:p=[p[j] for j in (0,2,4,6,8,9,11,13,14)]
        return [(x,y,z) for y,z in p[1:][::-1]+[(-y,z) for y,z in p]]
    m.part='formed body and integrated lower cover'
    rings=[ring(x) for x in stations]
    for i,r in enumerate((rings[0],rings[-1])):
        m.face(r if i else r[::-1],'white')
    seam=2 if m.lod==2 else 3
    for a,b in zip(rings,rings[1:]):
        for j in range(len(a)):
            k=(j+1)%len(a)
            mat='alloy' if j<seam or j>=len(a)-1-seam else 'white'
            m.face([a[j],a[k],b[k],b[j]],mat,smooth=True)
    if cab:
        # The panoramic middle screen, its two returns and the lamp bezels
        # follow the same surface as the painted skin. No flat billboard
        # across the front, no vertical bar through the centre of the screen.
        def patch(sg,bounds,coat,gap):
            rows=[]
            for x,u0,u1 in bounds:
                us=[u0]+[k for k in (.28,.48,.62,.735,.83,.90,.962) if u0<k<u1]+[u1]
                rows.append([nose.upper(x,sg*u,gap) for u in us])
            for a,b in zip(rows,rows[1:]):
                # Both edges change width. Walk the two sorted rows without
                # generating degenerate triangles at the corner of a lens.
                ia=ib=0
                while ia<len(a)-1 or ib<len(b)-1:
                    if ib==len(b)-1 or (ia<len(a)-1 and abs(a[ia+1][1])<abs(b[ib+1][1])):
                        tri=[a[ia],b[ib],a[ia+1]];ia+=1
                    else:
                        tri=[a[ia],b[ib],b[ib+1]];ib+=1
                    m.face(tri if sg>0 else tri[::-1],coat,smooth=True)
        for sg in (-1,1):
            m.part='swept windscreen and quarter lights'
            pad=(.016,.027,.052)[m.lod]
            onset=7.46 if supreme else 7.54
            patch(sg,[(onset,.35,.49),(7.62,.31,.56),(7.79,0,.594),(7.96,0,.606),
                      (8.32,0,.598),(8.62,0,.57),(8.97,0,.532),(9.26,0,.456),
                      (9.41,0,.361),(9.515,0,.21),(9.554,0,.04)],'rubber',pad)
            patch(sg,[(7.868,0,.321),(7.96,0,.332),(8.32,0,.351),(8.62,0,.375),
                      (8.97,0,.393),(9.218,0,.396),(9.344,0,.342),(9.44,0,.19),
                      (9.475,0,.035)],'cabglass',pad+.013)
            patch(sg,[(onset+.087,.379,.469),(7.73,.357,.538),(7.96,.369,.579),
                      (8.32,.39,.567),(8.62,.416,.539),(8.97,.434,.501),
                      (9.163,.436,.451)],'darkglass',pad+.013)
            if not m.lod and sg>0:
                a=nose.upper(9.43,.10,.062)
                b=nose.upper(8.29,-.203,.057)
                m.rod(a,b,.014,'ink',6)
                m.rod(nose.upper(8.29,-.296,.075),nose.upper(8.29,-.09,.075),.011,'ink',6)
            m.part='faired front lights'
            if not m.lod:
                # Nippon Sharyo's J-series picture shows two bright apertures
                # inside one dark surround. The G-series has a longer taper.
                # Form a fairing that rises out of the sloping skin; a flat
                # patch almost vanishes in the driver's line of sight.
                from math import sin, cos, tau
                cx=12.77 if supreme else 12.66
                cy=1.066 if supreme else .986
                cz=1.843 if supreme else 1.793
                def rim(x,y,z,ry,rz):
                    return [(x-.25*sg*ry*cos(a),sg*y+ry*cos(a),
                             z+rz*sin(a)+.17*sg*ry*cos(a))
                            for a in (tau*i/20 for i in range(20))]
                width=.184 if supreme else .172
                height=.094 if supreme else .074
                m.shell([rim(cx-.38,cy+.078,cz-.096,width*.64,.045),
                         rim(cx-.12,cy+.025,cz-.022,width*1.08,height*1.04),
                         rim(cx,cy,cz,width,height)],'white',smooth=True)
                m.shell([rim(cx+.002,cy,cz,width,height),
                         rim(cx+.013,cy,cz,width-.012,height-.009)],'frame')
                for delta in ((-.079,.079) if supreme else (0.,)):
                    y=cy+delta
                    z=cz+.17*delta
                    x=cx-.25*delta+.015
                    r=.061 if supreme else .113
                    m.shell([rim(x,y,z,r,.051),rim(x+.012,y,z,r-.009,.044)],'alloy')
                    m.shell([rim(x+.013,y,z,r-.012,.041),
                             rim(x+.019,y,z,r-.022,.033)],
                            'red' if role=='Rear' else 'lamp')
            elif supreme:
                patch(sg,[(12.24,.741,.822),(12.40,.696,.891),(12.62,.683,.923),
                          (12.81,.694,.914),(12.973,.736,.867),(13.043,.799,.84)],'frame',pad)
                for c in (.755,.864):
                    patch(sg,[(12.58,c-.02,c+.02),(12.685,c-.049,c+.049),
                              (12.81,c-.046,c+.046),(12.882,c-.021,c+.021)],
                          'red' if role=='Rear' else 'lamp',pad+.017)
            else:
                patch(sg,[(12.118,.803,.86),(12.24,.724,.906),(12.56,.733,.908),
                          (12.81,.778,.902),(12.98,.843,.863)],'frame',pad)
                patch(sg,[(12.583,.773,.859),(12.56,.768,.873),(12.81,.813,.87),
                          (12.87,.84,.857)],'red' if role=='Rear' else 'lamp',pad+.015)
            if not m.lod:
                m.part='access cover joint'
                path=[nose.upper(x,sg*u,.01) for x,u in
                      [(13.41,0),(13.367,.26),(13.285,.48),(13.182,.675),
                       (13.149,.841),(13.121,.957),(13.11,1.)]]
                path.append((13.11,sg*nose.sample(13.11)[0]*.987,1.08))
                for a,b in zip(path,path[1:]):m.rod(a,b,.007,'trim',5)
    for sg in (-1,1):
        def plate(x,z,b,h,mat,r=.02,off=0.):
            skin(m,'y',sg,(x,sg*(1.68+off),z),b,h,mat,r if m.lod<2 else 0)
        m.part='parallel blue waistlines'
        end=5.025 if cab else 12.13
        start=tail+.20
        # Dark band immediately under the passenger windows. The flying tip
        # on the S breaks upward behind the crew door, not under the lamps.
        for z,h in ((2.166,.202),(1.957,.078)):
            plate((end+start)/2,z,end-start,h,'azure',0.,.009)
        if cab:
            for z,h,reach in ((2.166,.202,6.393 if supreme else 5.994),
                              (1.957,.078,5.349)):
                plane(m,'y',sg,(0,sg*1.694,0),[(end,z-h/2),(reach,z+h*.42),(end,z+h/2)],'azure')
            if supreme:
                m.part='raised belt terminus'
                points=[(5.206,2.31),(6.26,2.283),(7.196,2.217),(8.64,2.081)]
                for (x,z),(xx,zz) in zip(points,points[1:]):
                    def top_side(a,k):return (a,sg*(nose.sample(a)[0]+.012),k)
                    def edge(a):return max(.012,.175*(1-abs(a-6.26)/(1.16 if a<6.26 else 2.46)))
                    quad=[top_side(x,z),top_side(xx,zz),top_side(xx,zz+edge(xx)),top_side(x,z+edge(x))]
                    m.face(quad if sg<0 else quad[::-1],'azure')
            m.part='crew access'
            plate(5.65,2.35,.539,1.823,'trim',.072,.006)
            plate(5.65,2.35,.513,1.78,'white',.068,.008)
            plate(5.65,2.741,.264,.608,'rubber',.078,.02)
            plate(5.65,2.741,.228,.574,'cabglass',.071,.024)
            plate(5.65,2.16,.506,.198 if supreme else .123,'azure',0,.027)
            if not m.lod:
                plate(5.385,2.693,.029,.622,'frame',.011,.024)
                plate(3.33,3.161,.701,.196,'rubber',.019,.003)
                plate(3.33,3.164,.612,.024,'lamp',.005,.006)
        m.part='flush doors'
        for x in ([-12.175,4.696] if cab else [-11.,11.]):
            plate(x,2.365,.789,1.828,'frame',.079,.013)
            plate(x,2.365,.744,1.783,'white',.073,.017)
            plate(x,2.864,.35,.557,'darkglass',.082,.021)
            for z,h in ((2.166,.202),(1.957,.078)):
                plate(x,z,.744,h,'azure',.005,.024)
        m.part='passenger windows'
        for i in range(15 if cab else 20):
            x=(-11.076 if cab else -9.68)+1.016*i
            if m.lod==0:plate(x,2.583,.553,.583,'rubber',.096)
            plate(x,2.583,.513,.544,'darkglass',.091,.006)
            if not m.lod:plate(x,2.782,.47,.048,'skyblue',.017,.01)
        m.part='underfloor skirts'
        for j in range(7 if cab else 8):
            x=tail+1.83+3*j
            skin(m,'y',sg,(x,sg*1.624,.665),2.962,.426,'alloy',.048)
            if not m.lod:
                skin(m,'y',sg,(x,sg*1.641,.697),1.262,.17,'grille',.025)
    for x in (-8.75,8.75):
        for e in (-1,1):
            a=x+1.25*e
            m.rod((a,-.893,.431),(a,.893,.431),.124,'undercar',6)
            for sg in (-1,1):
                m.rod((a,.668*sg,.431),(a,.819*sg,.431),.43,'frame',28 if not m.lod else 7)
                if not m.lod:
                    m.rod((a,.819*sg,.431),(a,.839*sg,.431),.358,'undercar',24)
                    m.rod((a,.839*sg,.431),(a,.903*sg,.431),.142,'frame',16)
    for x in ([-13.58] if cab else [-12.405,12.405]):
        m.panel('x',(x,0,1.932),3.108,2.97,.379,.163,'rubber',.041)
    if m.lod<2:
        m.part='door recesses and continuous sill'
        for sg in (-1,1):
            reach=6.15 if cab else 12.012
            m.box(.5*(reach+tail+.35),sg*1.649,.737,reach-tail-.35,.036,.031,'roof')
            for x in ([-12.175,4.696] if cab else [-11.,11.]):
                for j in (-1,1):
                    m.box(x+j*.405,sg*1.707,2.365,.021,.009,1.819,'roof')
                if not m.lod:
                    m.panel('y',(x,sg*1.693,1.441),.845,.037,.009,.075,'alloy',.002,steps=2)
                else:
                    m.box(x,sg*1.693,1.441,.845,.075,.037,'alloy')
                m.box(x-.514,sg*1.686,3.08,.038,.02,.123,'red')
        if cab:
            m.part='undercarriage fairings and roof seals'
            for sg in (-1,1):
                for j in range(3):
                    m.box(-9.93+j*3.42,sg*1.169,3.399,3.399,.035,.046,'trim')
                for x in [-7.965,-4.589,-1.669]:
                    m.rod((x,sg*1.579,3.084),(x,sg*1.522,3.201),.011,'metal',6)
            m.panel('z',(-4.1,0,3.606),1.69,1.796,.249,.029,'white',.011)
    if not cab:
        for sg in (-1,1):
            m.panel('y',(0,sg*.913,3.619),4.11,.196,.085,.108,'trim',.023)

def commuter(m,code,role):
    from kanagawa import CODES,Regional
    if code in CODES:
        Regional(code,role,m.lod).send(m)
        return
    if code=='E2337000':
        from saikyo import Body
        Body(role,m.lod).send(m)
        return
    d=traffic.spec(code,role)
    traffic.build(m,d)

def assemble(selected=None):
    """Build whole families. Subsets keep deterministic row and column positions."""
    from kanagawa import CODES,roles
    for i,code in enumerate(['N700S','N700A','E2337000','E1311000','Keikyu1000',*CODES]):
        if selected is not None and code not in selected:continue
        for j,role in enumerate(roles(code)):
            for lod in range(3):
                m=Mesh('Opp'+code+'_'+role,lod)
                if i<2:bullet(m,code,role)
                else:commuter(m,code,role)
                obj=m.build()
                obj.location=(-j*2750,-i*488,0)
                obj['prototype']=code
                obj['role']=role
                obj['game_length_m']=(27.35 if role!='Coach' else 25.) if i<2 else 18 if i==4 else 20
                traffic.datums(obj,obj['game_length_m'],code,role)


def generate():
    setup()
    assemble()
    save('TokyoTraffic')
