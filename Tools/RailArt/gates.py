"""Platform equipment in metres, with an origin on the walking surface.
Original procedural geometry. No texture or shape from a photograph is used.
The two moving sub-panels nest behind a fixed cabinet. A second type has
vertically travelling ropes and a telescopic guide with separate fixed base.
"""
from mesh import Mesh,setup,save

def case(m):
    m.part='brushed skirt and pale cabinet'
    m.box(0,0,.098,.993,.228,.196,'frame',.74)
    m.box(0,0,.656,1,.253,1.079,'white',.945)
    m.box(0,0,1.228,1,.263,.092,'trim')
    m.box(0,0,1.279,.993,.244,.021,'white')
    for s in (-1,1):
        m.box(0,.128*s,.936,1,.012,.126,'blue')
        m.box(0,.128*s,1.028,1,.012,.039,'skystripe')
    if m.lod==2:return
    for s in (-1,1):
        m.box(.482*s,0,.681,.029,.29,1.18,'alloy')
        m.box(.47*s,0,1.289,.051,.227,.021,'amber')
        m.box(0,.13*s,.204,.894,.012,.024,'trim')
        if not m.lod:
            m.box(0,.135*s,.663,.153,.016,.083,'frame')
            m.box(.013,.146*s,.673,.081,.008,.042,'pilot')
            m.box(.373,.131*s,.503,.003,.009,.682,'alloy')
            for dx in (-.402,.402):
                m.box(dx,.132*s,.331,.033,.01,.078,'trim')
                m.box(dx,.14*s,.331,.011,.006,.034,'ink')

def leaf(m):
    # Width of one of four telescoping panels. Two on each side.
    m.part='sliding light alloy gate'
    m.box(0,0,.345,.697,.046,.463,'white')
    m.box(0,0,.594,.697,.055,.076,'blue')
    m.box(0,0,1.105,.698,.056,.072,'alloy')
    m.box(0,0,1.15,.699,.053,.031,'yellow')
    if m.lod==2:
        m.box(0,0,.843,.697,.03,.457,'glass')
        return
    m.box(0,0,.849,.634,.015,.454,'Glass')
    for e in [-1.,1.]:
        m.box(.327*e,0,.838,.036,.05,.51,'trim')
        m.box(.346*e,0,.637,.008,.047,1.043,'rubber')
    if not m.lod:
        m.box(0,0,.145,.684,.055,.062,'frame')
        for s in (-1,1):
            m.box(0,s*.014,.84,.619,.005,.021,'skystripe')
            m.box(0,s*.026,.445,.104,.009,.089,'ivory')
            m.box(0,s*.032,.469,.087,.006,.018,'red')
            m.box(0,s*.032,.423,.054,.005,.012,'grille')

def tower(m):
    m.part='airport white hoist cabinet'
    m.box(0,0,.069,.738,.34,.139,'alloy',.714)
    m.box(0,0,.676,.789,.354,1.196,'white')
    m.box(0,0,1.29,.792,.363,.05,'yellow')
    for s in (-1,1):
        m.box(0,s*.179,1.1,.789,.012,.084,'green')
        m.box(s*.359,0,.617,.056,.39,1.206,'trim')
        m.box(s*.392,0,.674,.016,.082,1.184,'rubber')
        if m.lod<2:
            m.box(0,s*.183,.817,.264,.018,.141,'display')
            m.box(.054,s*.199,.841,.068,.016,.027,'pilot')
            m.box(-.068,s*.186,.187,.017,.018,.214,'frame')
            for x in (-.309,.309):m.box(x,s*.181,.516,.014,.025,.964,'alloy')
        if not m.lod:
            for x in (-.272,.272):
                m.box(x,s*.198,1.285,.122,.052,.038,'amber')
                m.box(x,s*.183,.776,.072,.018,.152,'navy')
                m.box(x,s*.194,.802,.034,.014,.046,'white')
                for j in range(5):m.box(x,s*.182,.341-.024*j,.062,.01,.01,'frame')

def slider(m):
    m.part='lifting head, warning collar and guide'
    m.box(0,0,.595,.309,.234,1.19,'alloy')
    m.box(0,0,1.208,.346,.265,.083,'yellow')
    for s in (-1,1):
        m.box(.139*s,0,.609,.024,.246,1.122,'frame')
        m.box(0,.121*s,.761,.117,.014,.713,'white')
        if not m.lod:
            for i in range(4):m.box(0,s*.133,1.042-.066*i,.112,.023,.032,'orange')

def ropes(m):
    # Reference span is 20 m. Sag and droppers are authored in local space.
    # The whole assembly translates upward and bunches near the lift head.
    m.part='six warning ropes'
    n=[8,4,2][m.lod]
    for i in range(6):
        color='red' if i in (0,5) else 'yellow'
        def pt(j):
            f=2*j/n-1
            return (9.97*f,0,.209+.189*i-.064*(1-f*f))
        for k in range(n):
            m.rod(pt(k),pt(k+1),[.015,.021,.028][m.lod],color,6 if not m.lod else 4,caps=False)
    for j in range(-3,4):
        x=j*2.5
        m.box(x,0,.681-.064*(1-(x/10)**2),.022,.028,.979,'yellow')
        if not m.lod:
            for i in range(6):m.box(x,0,.209+.189*i-.064*(1-(x/10)**2),.052,.047,.043,'orange')

def generate():
    setup()
    for i,(name,create) in enumerate((('Case',case),('Leaf',leaf),('Tower',tower),('Lift',slider),('Rope',ropes))):
        for lod in range(3):
            mesh=Mesh('LandPSD'+name,lod)
            create(mesh)
            obj=mesh.build()
            obj.location=(0,-480*i,0)
    save('PlatformDoors')
