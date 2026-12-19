"""Re-typeset the passenger information on both faces of 32 station boards.

The reference photographs in the register are for inspection. This renderer
reads only the local CSV and typefaces, never an image of an existing sign.
All measurements are in board pixels, independent of both output resolutions.
"""
import csv
import hashlib
import io
from pathlib import Path
import re
import subprocess
import sys
from functools import lru_cache
import numpy as np
from headboards import coverage, FONT_SHA
from surfaces import png

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
WHITE=(242,245,239)
BLACK=(14,18,23)
GREEN=(73,143,66)
BLUE=(21,88,181)
RED=(189,53,44)
OTHER=(238,147,17)
YELLOW=(243,192,22)
WIDTH,HEIGHT=992,240
ENGLISH='0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyzŌō- ·'
EXTRA='大崎羽沢横浜国大東千葉南酒々井物井成田第１・２３ターミナル久住下総松崎'
with (HERE/'jo_panels.csv').open(encoding='utf8') as source:
    PANELS=list(csv.DictReader(source))
def validate():
    station=(ROOT/'Source/OTGame/Private/Drive/StationNumbers.h').read_text()
    slots=dict(re.findall(r'\{"(JO\d\d)","([^"]+)"\}',station))
    hubs=dict(re.findall(r'\{"([^"]+)","([A-Z]{3})"\}',station))
    assert len(PANELS)==32 and len({row['ja'] for row in PANELS})==32
    for i,r in zip([*range(1,29),33,35,36,37],PANELS):
        assert r['code']==f'JO{i:02d}' and slots[r['code']]==r['ja']
        assert r['hub']==hubs.get(r['ja'],''),r
        assert r['js']==str(int(6<=i<=16))
        assert r['zone']==('浜' if 10<=i<=13 else '山区' if 17<=i<=19 else '区' if 16<=i<=23 else '')
        assert all(r[key] for key in ('kana','en','photo','ko','zh'))
        assert set(r['en']).issubset(ENGLISH)
    assert [r['hub'] for r in PANELS if r['hub']]==['OFN','TTK','YHM','MKG','SGW','SMB','TYO']
    assert {r['code'] for r in PANELS if r['shape']=='both'}=={'JO06','JO09','JO19'}

def glyphset(tool,font,letters,expected):
    if hashlib.sha256(font.read_bytes()).hexdigest()!=expected:raise ValueError(font)
    cps=[str(ord(c)) for c in sorted(set(letters))]
    inp=io.BytesIO(subprocess.check_output([str(tool),str(font),*cps]))
    glyphs={}
    for key in cps:
        cp,w,h,dx,top,adv=map(int,inp.readline().split())
        assert int(key)==cp
        glyphs[chr(cp)]=(np.frombuffer(inp.read(w*h),'u1').reshape(h,w),dx,-top,adv/64)
    return glyphs

def fonts(tool,font):
    folder=ROOT/'Data/Fonts'
    def characters(key):return ''.join(r[key] for r in PANELS)
    return {
        'jp':glyphset(tool,font,characters('ja')+characters('kana')+characters('zone')+EXTRA,FONT_SHA),
        'roman':glyphset(tool,folder/'Inter-Bold.ttf',ENGLISH,'288316099b1e0a47a4716d159098005eef7c0066921f34e3200393dbdb01947f'),
        'small':glyphset(tool,folder/'Inter-SemiBold.ttf',ENGLISH,'78a843fade9d4612a5567302fb595b56976eb5fcebf4fea5a5912d638bafcde3'),
        'zh':glyphset(tool,font.with_name('NotoSansCJKsc-Regular.otf'),characters('zh'),
            '2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b'),
        'ko':glyphset(tool,font.with_name('NotoSansCJKkr-Regular.otf'),characters('ko'),
            '6bcb2a0703aa137e874fc2dffa85f6c21ba9a67fa329e81b8c801663af7e992a')
    }

def render(faces):
    @lru_cache(maxsize=1152)
    def mask(family,word,w,h,space):
        return coverage(faces[family],word,w,h,space)
    def typ(word,x,y,w,h,face='jp',ink=BLACK,space=0,gain=1.):
        assert x>=0 and y>=0 and x+w<=WIDTH and y+h<=HEIGHT,(word,x,y,w,h)
        a=np.clip(mask(face,word,w,h,space)*gain,0,1)[:,:,None]
        target=sheet[y:y+h,x:x+w]
        target+=(np.asarray(ink,'f')-target)*a
    def centre(word,x,y,w,h,*args,**kwargs):
        typ(word,x-w//2,y,w,h,*args,**kwargs)
    def roundbox(x,y,w,h,r,color):
        assert min(x,y)>=0 and x+w<=WIDTH and y+h<=HEIGHT
        yy,xx=np.ogrid[:h,:w]
        dx=np.maximum(0,np.abs(xx+.5-w*.5)-(w*.5-r))
        dy=np.maximum(0,np.abs(yy+.5-h*.5)-(h*.5-r))
        alpha=np.clip(float(r)+.5-np.hypot(dx,dy),0,1)[:,:,None]
        box=sheet[y:y+h,x:x+w]
        box+=(np.asarray(color,'f')-box)*alpha
    def icon(r,x,y,side,*,force_js=False):
        badge=r.get('hub','')
        lines=['JS'] if force_js else ['JO','JS'] if r['js']=='1' else ['JO']
        n=len(lines)
        gap=max(2,round(side*.059))
        head=0
        if badge:
            head=round(side*.29)
            roundbox(x-4,y-3,n*side+(n-1)*gap+8,side+head+7,round(side*.142),BLACK)
            centre(badge,x+(n*side+(n-1)*gap)//2,y,round(side*.595),max(6,head-4),'roman',WHITE,6)
        for j,letters in enumerate(lines):
            left=x+j*(side+gap)
            top=y+head
            rim=max(3,round(side*.092))
            roundbox(left,top,side,side,rim+1,BLUE if letters=='JO' else RED)
            roundbox(left+rim,top+rim,side-2*rim,side-2*rim,2,WHITE)
            centre(letters,left+side//2,top+round(side*.15),round(side*.46),round(side*.257),'roman',BLACK,2)
            digits=r['code'][-2:]
            centre(digits,left+side//2,top+round(side*.459),round(side*.605),round(side*.388),'roman',BLACK,1)
    def latin_width(word,ht,cap,bold):
        # Respect the actual sidebearings. Ō and descending glyphs share the
        # same cap height as their neighbours.
        f=faces['roman' if bold else 'small']
        return min(cap,max(1,round(sum(f[c][3] for c in word)*ht/185)))
    def main(r):
        name,reading,roman=r['ja'],r['kana'],r['en']
        n=len(name)
        if r['shape'] in ('airport','terminal'):
            terminus=r['shape']=='terminal'
            icon(r,109,23,86)
            w=273 if terminus else 363
            centre(name,474,9,w,54,'jp',BLACK,23,1.09)
            centre('成田第１ターミナル' if terminus else '成田第２・第３ターミナル',
                   474,70,242 if terminus else 325,22,'jp')
            centre(reading,474,102,len(reading)*22,21,'jp',BLACK,6)
            typ(r['zh'],711,25,len(r['zh'])*24,23,'zh')
            typ(r['ko'],711,64,len(r['ko'])*24,23,'ko')
            centre(roman,496,195,latin_width(roman,28,360,True),30,'roman',BLACK,0,1.04)
            return
        extent=[0,0,236,291,327][n]
        centre(name,496,16,extent,69,'jp',BLACK,178 if n==2 else 62 if n==3 else 12,1.08)
        centre(reading,496,98,max(100,len(reading)*27+4),25,'jp',BLACK,24 if len(reading)<4 else 1,1.04)
        paired=r['js']=='1'
        sz=59 if r['shape']=='hazawa' else 70 if paired else 72
        width=sz*(2 if paired else 1)+(4 if paired else 0)
        icon(r,496-extent//2-width-34,14 if r['hub'] else 15,sz)
        left=496+extent//2+36
        typ(r['zh'],left,20,len(r['zh'])*26+3,24,'zh')
        typ(r['ko'],left,57,min(211,len(r['ko'])*24),23,'ko')
        for i,zone in enumerate(r['zone'][::-1]):
            zx=930-i*49
            roundbox(zx,18,41,41,3,BLACK)
            if zone=='山':
                roundbox(zx+3,21,35,35,2,WHITE)
                typ(zone,zx+6,24,29,29,'jp',BLACK)
            else:typ(zone,zx+5,23,31,31,'jp',WHITE)
        height=34 if any(ch in roman for ch in 'Ōōgy') else 29
        centre(roman,496,193,latin_width(roman,29,274 if r['shape'] in ('osaki','hazawa') else 359,True),
               height,'roman',BLACK,0,1.04)

    def strip(side,lo,hi,arrow,color=GREEN,offset=0):
        y=np.arange(lo,hi)
        mid=(lo+hi)*.5
        for k in y:
            tip=round(31+abs(k+.5-mid)*1.97) if arrow else 0
            a,b=(tip,496-offset) if side<0 else (496+offset,WIDTH-tip)
            sheet[k,a:b]=color
    def neighbour(q,side,arrow):
        strip(side,135,184,arrow)
        if not q:return
        name=q['ja']
        h=37 if arrow else 32
        width=min(282,int((h+5)*len(name)))
        inset=112 if arrow else 31
        typ(name,inset if side<0 else WIDTH-inset-width,141+(37-h)//2,width,h,'jp',WHITE,44 if len(name)==2 else 7)
        en=q['en']
        individual=(q['js']=='0')
        sz=31 if q['hub'] else 33
        if arrow and q['code']:
            bw=sz if individual else 2*sz+2
            icon(q,50 if side<0 else WIDTH-50-bw,190 if q['hub'] else 195,sz)
            inset=50+bw+10
        else:inset=30
        ht=27 if any(c in en for c in 'ōŌgy') else 24
        w=latin_width(en,23,303-inset,False)
        typ(en,inset if side<0 else WIDTH-inset-w,199,w,ht,'small',BLACK)
    def fork(side,active,high,low,second=GREEN):
        # Two continuous chevrons. The coloured branches stop at their own
        # arrowheads so the change of destination can be followed from a cab.
        for x in range(496):
            distance=round(min(1.,max(0.,(x-163)/31))*26)
            for sign,color in ((-1,GREEN),(1,second)):
                u=x+496 if side>0 else 495-x
                mid=159+sign*(12+distance)
                half=12+int(4*distance/26)
                if active and x>=439:half=min(half,int((475-x)*.5))
                if half>0:sheet[mid-half:mid+half,u]=color
        for j,q in enumerate([high,low]):
            ja,en=q['ja'],q['en']
            inset=72 if active else 23
            w=min(247,len(ja)*32+10)
            typ(ja,inset if side<0 else WIDTH-inset-w,108+j*76,w,26,'jp',WHITE,19)
            y=143+j*75
            if active and q.get('code'):
                icon(q,31 if side<0 else WIDTH-53,139 if not j else 213,18,force_js=q['code'].startswith('JS'))
                inset=81 if q['js']=='1' and q['code'].startswith('JO') else 66
            w=latin_width(en,17,294-inset,False)
            typ(en,inset if side<0 else WIDTH-w-inset,y,w,17,'small',BLACK)
    for reverse in (False,True):
        for index,r in enumerate(PANELS):
            sheet=np.empty((HEIGHT,WIDTH,3),'f')
            sheet[:]=WHITE
            main(r)
            shape=r['shape']
            previous=PANELS[index-1] if index else None
            following=PANELS[index+1] if index+1<len(PANELS) else None
            if shape=='chiba':
                following=dict(ja='東千葉',en='Higashi-Chiba',code='',js='0',hub='')
            if shape=='sakura':
                previous=dict(ja='物井',en='Monoi',code='JO32',js='0',hub='')
            if shape=='narita':
                previous=dict(ja='酒々井',en='Shisui',code='JO34',js='0',hub='')
            both=shape in ('chiba','both','airport')
            if shape=='hazawa':
                fork(-1,reverse,previous,dict(ja='羽沢横浜国大',en='Hazawa yokohama-kokudai'),BLUE)
            else:neighbour(previous,-1,(bool(previous) and reverse) or both or shape=='terminal')
            if shape=='osaki':
                fork(1,not reverse,dict(ja='大崎',en='Ōsaki',code='JS17',js='1',hub='OSK'),following)
            elif shape=='sakura':
                fork(1,not reverse,dict(ja='酒々井',en='Shisui',code='JO34',js='0',hub=''),
                     dict(ja='南酒々井',en='Minami-Shisui'))
            elif shape=='narita':
                fork(1,not reverse,following,dict(ja='久住',en='Kuzumi'))
            else:neighbour(following,1,shape!='terminal' and (not reverse or both or shape=='origin'))
            split=shape in ('chiba','hazawa')
            sheet[135:184,470:522]=BLUE
            if split:
                if shape=='chiba':sheet[135:159,470:522]=YELLOW
                else:sheet[159:184,470:522]=OTHER
            # Slight fall-off behind the gasket, without dark bars over the text.
            u=np.linspace(-1,1,WIDTH)[None,:]
            v=np.linspace(-1,1,HEIGHT)[:,None]
            falloff=1.-.065*np.abs(u)**18-.061*np.abs(v)**12
            data=np.round(sheet*falloff[:,:,None]).clip(0,255).astype('u1')
            yield index+int(reverse)*len(PANELS), data

def make(tool,font,proof=None):
    validate()
    pages=np.zeros((4096,4096,3),'u1')
    if proof:proof.mkdir(parents=True,exist_ok=True)
    n=0
    for index,panel in render(fonts(tool,font)):
        x,y=(index%4)*1024,(index//4)*256
        pages[y:y+256,x:x+1024]=np.pad(panel,((8,8),(16,16),(0,0)),mode='edge')
        if proof:png(str(proof/(PANELS[index%len(PANELS)]['code']+('_rev' if index>=len(PANELS) else '_fwd'))),panel)
        n+=1
    assert n==64
    png('PlatformPanels',pages)
    print('PASS 32 JO stations, four scripts, 64 faces, 7 hub tabs',hashlib.sha256(pages).hexdigest())
if __name__=='__main__':
    if len(sys.argv) not in (3,4):
        raise SystemExit('platform_panels.py SIGN_LETTERS_EXE BIZ_BOLD_TTF [PROOF_PATH]')
    make(*(Path(v).resolve() for v in sys.argv[1:]))
