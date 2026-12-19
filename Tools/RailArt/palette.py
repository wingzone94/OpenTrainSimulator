"""Original surface swatches. Colour (sRGB), roughness, metallic, emitted-light mask."""
PALETTE = {
    'ink':('161c24',.47,.18,0), 'rubber':('202326',.78,.0,0), 'glass':('27404a',.12,.35,0),
    'metal':('a29e95',.29,.63,0), 'alloy':('8e9190',.365,.57,0), 'trim':('cecdc3',.23,.54,0),
    'frame':('525a5c',.55,.51,0), 'undercar':('413b35',.69,.24,0),
    'white':('d4d5d2',.395,.08,0), 'cream':('e3c995',.355,.035,0), 'navy':('152e50',.31,.08,0),
    'blue':('184b9b',.31,.08,0), 'azure':('0938b3',.32,.085,0), 'ivory':('f0dfb3',.32,.1,0),
    'wine':('531725',.79,.0,0), 'cloth':('305173',.86,.0,0),
    'led':('ffeac2',.21,.08,.96),'red':('d03727',.24,.08,.25),'pilot':('96ffd4',.22,.1,.85),
    'amber':('ffb855',.28,.04,.62),'grille':('54595b',.41,.44,0),'bronze':('987341',.33,.54,0),
    'console':('405352',.58,.01,0),'display':('172e38',.36,.09,.38),
    'skyblue':('3781aa',.35,.16,0),'skystripe':('5cbad7',.41,.04,0),'teal':('017489',.29,.12,0),
    'yellow':('efc43a',.50,.03,0),'orange':('dc6b23',.48,.11,0),'green':('378347',.49,.08,0),
    'brown':('6e4a38',.65,.03,0),'turq':('219d9a',.40,.04,0),
    'concrete':('9a9891',.84,0,0),'render':('d5cbbc',.9,0,0),'roof':('525c64',.56,.25,0),
    'sage':('97b5ad',.56,.17,0),'asphalt':('535657',.92,.0,0),'rail':('938d80',.44,.5,0),
    'rust':('694f3e',.77,.2,0),'gravel':('72675d',.95,.0,0),
    'leaf':('4b6235',.87,0,0),'leaf2':('6b843e',.94,0,0),'leaf3':('354e38',.88,0,0),
    'grass':('747c42',.96,0,0),'bark':('534639',.99,0,0),'hedge':('475d38',.78,0,0),
    'facade':('bbbdb6',.73,.08,0),'tiles':('65696b',.56,.34,0),
    'dots':('0938b3',.30,.065,0),'darkglass':('14232b',.11,.33,0),
    'cabglass':('1b3742',.09,.33,0),'varnish':('773521',.28,.08,0),
    'lettering':('232729',.39,.0,.48),'seat':('674f7a',.85,0,0),'carpet':('87484b',.85,0,0),
    'fabric':('495e64',.9,0,0),
    'speed':('111619',.45,.05,.5),'pressure':('e2dec7',.52,.05,.21),
    'lcd':('132734',.33,.0,.65),'lamp':('fbf5e5',.22,.1,.6),
    'lattice':('889699',.56,.5,0),'monitor':('101516',.33,.0,.74),'analogue':('d8d7c5',.44,.0,.21),
    'schedule':('e1ddcc',.75,.0,.06)
}
assert len(PALETTE)==64

def uv(material,u,v):
    i=list(PALETTE).index(material)
    # Use the inner part of each cell to avoid bleeding into the next colour on lower mips.
    return ((i%8+.083+.834*u)/8, 1-(i//8+.917-.834*v)/8)
