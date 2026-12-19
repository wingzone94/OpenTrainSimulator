"""Offline typesetter for the fleet signs. Supply the pinned OFL font and sign_letters CLI.

Generates one shared mipmapped texture, with 8 indexed destination strips.
All lettering is rasterized from type. No train photographs, font files or runtime
font loader are embedded. The train numbers for the simulation are fictional.
"""
import hashlib
import io
from pathlib import Path
import subprocess
import sys

import numpy as np
from sign_layout import WIDTH, HEIGHT, STEP, RECTS, rect
from surfaces import png

FONT_SHA = '98a528b6b638463041968783cc0f63adaf4cdc26f5398afed68bab712d1113f3'
# Service mapping; keep in sync with Headboard.h. Row zero is an exhibit.
# three gallery views use separate numbers and destinations.
SERVICES = [
    ('', '逗子', 'Zushi', '4412F', '06'),
    ('narita_airport', '成田空港', 'Narita Airport', '1261S', '37'),
    ('kashima_jingu', '鹿島神宮', 'Kashimajingu', '1355S', ''),
    ('kimitsu', '君津', 'Kimitsu', '1537S', ''),
    ('tateyama', '館山', 'Tateyama', '1581S', ''),
    ('kazusa_ichinomiya', '上総一ノ宮', 'Kazusa-Ichinomiya', '1717S', ''),
    ('ohara', '大原', 'Ohara', '1843S', ''),
    ('katsuura', '勝浦', 'Katsuura', '1961S', ''),
]

PORCELAIN = (255,249,222)
WARM = (255,235,195)
AMBER = (255,121,41)
ICE = (227,248,255)
LED_WHITE = (249,249,238)
CRIMSON = (164,43,37)
RED_LED = (255,86,64)
INK = (9,16,23)
GREEN_LED = (129,235,126)

def load_glyphs(exe, font, extra=""):
    if hashlib.sha256(Path(font).read_bytes()).hexdigest() != FONT_SHA:
        raise ValueError('Use the documented BIZ UDGothic Bold font version')
    letters = {c for row in SERVICES for c in ''.join(row)}
    letters.update(''.join(row[2] for row in SERVICES).upper()+'LOCAL')
    letters.update('快速Rapid普通Local横須賀線総武線安房鴨川AWAKAMOGAWAY35F-01J-15Y-47Y-144971027SJO064412FZushi KIMITSU大船Ofuna1201S東京Tokyo1243S')
    letters.update(extra)
    codes = [str(ord(c)) for c in sorted(letters)]
    buf = io.BytesIO(subprocess.check_output([exe, font, *codes]))
    glyphs = {}
    for code in codes:
        cp, w, h, x, top, adv = map(int,buf.readline().split())
        assert cp == int(code)
        glyphs[chr(cp)] = (np.frombuffer(buf.read(w*h),dtype='u1').reshape(h,w), x, -top, adv / 64)
    return glyphs

def rescale(a, n):
    """Box integration, separable, including subpixel strokes and diode footprints."""
    m = len(a)
    bounds = np.linspace(0,m,n+1)
    k = np.minimum(bounds.astype(int),m-1)
    weight = bounds-k
    prefix = np.empty((m+1,a.shape[1]),'f')
    prefix[0] = 0
    np.cumsum(a,axis=0,dtype='f',out=prefix[1:])
    edges = prefix[k] + weight[:,None].astype('f')*a[k]
    return np.diff(edges,axis=0)*(n/m)

def coverage(glyphs, string, w, h, tracking=0):
    run = []
    cursor = 0
    for c in string:
        mask, dx, dy, adv = glyphs[c]
        if mask.size:
            run.append((mask, round(cursor)+dx, dy))
        cursor += adv+tracking
    xmin = min(x for _,x,y in run)
    ymin = min(y for _,x,y in run)
    im = np.zeros((max(y+len(g) for g,x,y in run)-ymin,
                   max(x+g.shape[1] for g,x,y in run)-xmin),'f')
    for g,x,y in run:
        patch = im[y-ymin:y-ymin+g.shape[0],x-xmin:x-xmin+g.shape[1]]
        np.maximum(patch,g,out=patch)
    return np.clip(rescale(rescale(im,h).T,w).T/255.,0,1)

class Face:
    def __init__(self,glyphs,w,h,base=INK,pitch=1):
        assert not (w%pitch or h%pitch)
        self.glyphs = glyphs
        self.light = np.empty((h//pitch,w//pitch,3),'f')
        self.light[:] = base
        self.pitch = pitch

    def label(self,value,color,box,tracking=0,gain=1.):
        x,y,w,h = box
        part = self.light[y:y+h,x:x+w]
        assert part.shape[:2] == (h,w), (value,box)
        opacity = coverage(self.glyphs,value,w,h,tracking)
        if self.pitch>1:
            # Charge the whole emitter according to glyph coverage, retaining
            # thin horizontal strokes when the image is mip-filtered.
            opacity = opacity**.69
        alpha = np.minimum(opacity*gain,1)[:,:,None]
        part += (np.asarray(color,'f')-part)*alpha

    def finish(self):
        pitch = self.pitch
        if pitch == 1:
            h,w = self.light.shape[:2]
            u = np.linspace(-1,1,w)[None,:]
            v = np.linspace(-1,1,h)[:,None]
            # The roll catches less light under the upper and lower lip.
            shade = 1.04-.29*abs(v)**7-.13*abs(u)**6 + .009*np.cos(140*v)
            return self.light*shade[:,:,None]
        a = self.light
        # Unlit dot wells remain slightly visible. Warm off-axis bleed into
        # black surrounds stops distant letters from breaking into speckles.
        g = np.pad(a,((1,1),(1,1),(0,0)),mode='edge')
        halo = .25*(g[:-2,1:-1]+g[2:,1:-1]+g[1:-1,:-2]+g[1:-1,2:])
        q = (np.arange(pitch,dtype='f')+.5)/pitch-.5
        r = np.sqrt(q[None,:]**2+q[:,None]**2)
        pattern = .2+1.21*np.clip((.532-r)*pitch,0,1)
        value = a[:,None,:,None,:]*pattern[None,:,None,:,None]+halo[:,None,:,None,:]*.16
        return value.reshape(a.shape[0]*pitch,a.shape[1]*pitch,3)

def destination(f, jp, en, station, local=False):
    # Independent red service badge, blue JO station square and bilingual name.
    f.light[2:33,4:47] = (38,65,86) if local else (102,42,35)
    f.label('普通' if local else '快速',PORCELAIN,(8,5,34,14),21,1.1)
    f.label('Local' if local else 'Rapid',PORCELAIN,(10,22,31,9),8,1.06)
    x = 51
    if station:
        f.light[2:33,51:81] = (29,64,126)
        f.label('JO',ICE,(57,5,18,10),10,1.04)
        f.label(station,ICE,(57,18,18,12),15,1.06)
        x = 86
    w = 207-x
    mid = x+w//2
    jp_w = min(w-7, len(jp)*23+(32 if len(jp)==2 else 10))
    f.label(jp,LED_WHITE,(mid-jp_w//2,2,jp_w,18),245 if len(jp)==2 else 27,1.15)
    en_w = min(w-5,len(en)*9+8)
    f.label(en,ICE,(mid-en_w//2,22,en_w,11),23,1.09)

def curtain(f, page, jp, en):
    if not page:
        jp,en = '安房鴨川','Awakamogawa'
    f.light[:] = (22,66,129) if page in (3,4) else (26,104,71) if page in (1,2) else CRIMSON
    name_w = min(723,180*len(jp)+100)
    f.label(jp,PORCELAIN,((812-name_w)//2,27,name_w,130),190 if len(jp)==2 else 27)
    width = min(722,36*len(en))
    f.label(en.upper(),WARM,((812-width)//2,174,width,36),31)

def roller(f, service):
    """Five individual counter drums behind a recessed metal frame.
    The fleet's running number is distinct from the full service identifier.
    """
    f.light[:]=(53,60,62)
    number='97' if not service else SERVICES[service][3][-3:-1]
    for j in range(5):
        x=5+54*j
        f.light[4:84,x:x+53] = (113,122,121)
        f.light[8:81,x+2:x+51] = (221,223,210)
        f.light[9:12,x+3:x+50] = (192,196,186)
        f.light[78:81,x+4:x+50] = (205,203,190)
        if j in (2,3):
            f.label(number[j-2],(19,27,32),(x+8,11,34,66),gain=1.13)
        # White-painted separator strips and fasteners.
        f.light[6:80,x-3:x+1]=(111,124,122)
        f.light[16:20,x+1:x+4]=(64,68,63)
    f.light[:7]*=.71
    f.light[77:]*=.85


def yokosuka_roll(f):
    """Late-1990s white through-service curtain. Letter sizes estimated
    from the Shinagawa picture cited in docs/Headboards.md. Common baseline
    for all seven kanji, raised rule and a shaded eave below the glazing."""
    route='横須賀線－総武線'
    left,right=route.split('－')
    f.light[:] = (239,238,224)
    blue=(15,35,64)
    # 812 x 232 pixels. Strong, tall initial kanji. The other five characters
    # only reach around halfway up and are letterspaced close to the initials.
    f.label(left[0],blue,(29,32,148,168),gain=1.16)
    f.label(left[1:],blue,(185,106,207,94),25,gain=1.13)
    f.light[92:112,401:463]=blue
    f.label(right[0],blue,(474,32,150,168),gain=1.16)
    f.label(right[1:],blue,(633,106,143,94),18,gain=1.13)
    t=np.arange(232)[:,None,None]
    f.light*=.54+.46*np.clip((t-1)/53,0.,1.)


def make(glyphs):
    atlas = np.zeros((HEIGHT,WIDTH,3),dtype='u1')
    def put(key,page,paint,pitch=1):
        x,y,w,h = rect(key,page)
        f = Face(glyphs,w,h,pitch=pitch)
        paint(f)
        panel = np.clip(np.rint(f.finish()),0,255).astype('u1')
        atlas[y-6:y+h+6,x-6:x+w+6] = np.pad(panel,((6,6),(6,6),(0,0)),mode='edge')
    for page,(_,jp,en,number,station) in enumerate(SERVICES):
        put('rapid',page,lambda f: destination(f,jp,en,station),6)
        put('curtain',page,lambda f: curtain(f,page,jp,en),1)
        def side(f):
            # Keep both rows inside the 788 x 124 mm recess. The Latin
            # line is a separate emitter band with space for long names.
            extent = min(285,len(jp)*35+17)
            f.label(jp,AMBER,((310-extent)//2,2,extent,24),164 if len(jp)==2 else 28,1.08)
            eng = min(284,len(en)*12+10)
            f.label(en,(255,150,58),((310-eng)//2,29,eng,13),18,1.1)
        put('side217',page,side,3)
        put('train113',page,lambda f: roller(f,page))
        put('ledrun',page,lambda f: f.label(number if page else '1027S',AMBER,(6,3,69,14),38,1.08),4)
        put('run',page,lambda f: f.label(number,ICE,(5,2,62,14),31,1.03),4)
    def line(f):
        f.label('横',PORCELAIN,(30,28,146,146))
        f.label('須賀線',WARM,(184,67,265,103),10)
        f.light[105:118,464:536] = WARM
        f.label('総',PORCELAIN,(550,28,146,146))
        f.label('武線',WARM,(713,67,222,103),12)
    def vintage(f):
        f.light[:] = (247,211,76)
        f.label('Y35',INK,(91,51,272,148),27)
        f.light[35:43,38:46]=(65,65,57)
        f.light[35:43,418:426]=(65,65,57)
        f.light[175:198,391:410]=(66,57,29)
    def white(f, jp, en):
        f.light[:] = (221,219,201)
        f.label(jp,INK,(157,28,498,128),192)
        f.label(en,INK,(276,173,260,37),48)
    put('tokyo',0,lambda f: destination(f,'東京','Tokyo','19',True),4)
    put('tokyo_run',0,lambda f: f.label('1243S',ICE,(5,2,62,14),31,1.03),4)
    put('ofuna',0,lambda f: destination(f,'大船','Ofuna','09',True),4)
    put('ofuna_run',0,lambda f: f.label('1201S',ICE,(5,2,62,14),31,1.03),4)
    put('route113',0,yokosuka_roll)
    put('side113',0,lambda f: white(f,'逗子','ZUSHI'))
    put('zushi',0,lambda f: white(f,'逗子','ZUSHI'))
    put('line217',0,line)
    put('set113',0,vintage)
    put('set235',0,lambda f: f.label('F-01',LED_WHITE,(39,35,480,130),19))
    put('unit',0,lambda f: f.label('Y-47',PORCELAIN,(22,32,328,120),19))
    put('unit4',0,lambda f: f.label('Y-144',PORCELAIN,(28,12,378,74),17))
    put('set4',0,lambda f: f.label('J-15',LED_WHITE,(29,17,376,108),19))
    return atlas

if __name__=='__main__':
    if len(sys.argv) != 3:
        raise SystemExit('headboards.py /path/to/sign_letters /path/to/BIZUDGothic-Bold.ttf')
    import sobu_boards
    glyphs=load_glyphs(*sys.argv[1:],sobu_boards.alphabet())
    sheet = make(glyphs)
    sobu_boards.paint(glyphs,sheet)
    png('CarSigns',sheet)
    print('CarSigns',sheet.shape,hashlib.sha256(sheet).hexdigest())
