"""Station name boards for the lines added on 28 December 2026.

Slots follow Tools/Routes/city.py: 32 stations to a 4096 px sheet, each with
an approach and a return face. Colours follow the operators' line colours; no
logo is reproduced and the layout is this game's own.
"""
import re,sys
from pathlib import Path
from PIL import Image,ImageDraw
from regional_panels import root
from shinetsu_panels import text,BLACK,WHITE
sys.path.insert(0,str(root/'Tools/Routes'))
import city,city_tables
ENGLISH=dict(re.findall(r'\{"([^"]+)","([^"]+)"\}',(root/'Source/OTGame/Private/Drive/EnglishNames.inl').read_text()))
GREEN='#1d8a4b'
def line(key,i,names):
    """Who runs the station, its band and the marker on it."""
    at=lambda n:names.index(n)
    if key in('tz','ty'):
        if i<=at('中野'):return 'east','#ffd400',GREEN
        if key=='ty' and i>at('西船橋'):return 'toyo','#e8593a','#f08a1c'
        return ('metro','#009bbf','#009bbf') if key=='ty' or i<=at('西船橋') else ('east','#ffd400',GREEN)
    if key=='cc':return 'east','#f15a22' if i<=at('高尾') else '#0074be',GREEN
    if key=='cw':return 'central','#f28c1e','#f28c1e'
    if key in('od','oe','of','ot'):return 'odakyu','#1f7fcd','#1f7fcd'
    if key=='mg':return 'metro','#009cd2','#009cd2'
    if key=='qs':return 'metro','#da0442','#da0442'
    if key=='tq':return ('metro','#da0442','#da0442') if i<=at('横浜') else ('metro','#09357f','#09357f')
    if key=='cy':return ('metro','#00a650','#00a650') if i<=at('綾瀬') else ('east','#8c9296',GREEN)
    if key=='jk':return 'east','#00b48d',GREEN
    if key in('ln','lt','lb'):return 'east','#0067c0' if names[i] in('西大井','武蔵小杉') else '#f0862b',GREEN
    return 'east',dict(kt='#00b2e5',mo='#9acd32',yh='#7fc342',om='#f15a22',cl='#ffd400',nb='#ffd400',hc='#009793')[key],GREEN
def make(key,e,i,rev):
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im);ja,kana=e[i]
    who,band,mark=line(key,i,[n for n,_ in e])
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,66,660,82);text(d,kana,512,128,560,25);text(d,ENGLISH[ja],512,157,460,24,latin=True)
    if who=='odakyu':d.rectangle((0,178,1023,198),fill=band)
    elif who=='central':d.rectangle((0,176,1023,188),fill=band)
    else:
        d.rectangle((0,176,1023,206),fill=band)
        if who=='east':d.rectangle((492,172,532,210),fill=mark)
        elif who=='toyo':d.rectangle((0,198,1023,206),fill=mark)
        else:d.ellipse((490,169,534,213),fill=WHITE,outline=band,width=9)
    for s,n in((-1,i-1),(1,i+1)):
        if not 0<=n<len(e):continue
        text(d,e[n][0],512+262*s,222,330,27,BLACK);text(d,ENGLISH[e[n][0]],512+262*s,245,330,16,BLACK,True)
        if (s>0)!=rev:
            x=512+472*s;c=233;d.polygon([(x-12*s,c-17),(x+14*s,c),(x-12*s,c+17)],fill=BLACK)
    return im
def main(out):
    out.mkdir(parents=True,exist_ok=True);rows=[];late=[]
    for key in city.CHAINS:
        e=[(n,k) for n,k,_,_ in city_tables.stations(key)];first=city.FIRST.get(key,len(e))
        rows+=[(key,e,i) for i in range(first)];late+=[(key,e,i) for i in range(first,len(e))]
    rows+=late;first=city.BOARD
    import city_more # Odakyu, Chiyoda, Joban and Shonan follow at once
    assert city_more.BOARD==first+len(rows)
    for key in city_more.CHAINS:
        e=[(n,k) for n,k,_,_ in city_tables.stations(key)];rows+=[(key,e,i) for i in range(len(e))]
    lost=sorted({r[1][r[2]][0] for r in rows}-set(ENGLISH));assert not lost,lost
    first=(first-256)//32;sheets=-(-len(rows)//32)
    for sheet in range(sheets):
        if sheet+first<int(sys.argv[2] if len(sys.argv)>2 else 0):continue
        buf=Image.new('RGB',(4096,4096),WHITE)
        for ix,row in enumerate(rows[sheet*32:sheet*32+32]):
            for rev in (0,1):
                s=ix+32*rev;buf.paste(make(*row,bool(rev)),(s%4*1024,s//4*256))
        buf.save(root/'Art/Textures'/f'Tokaido{first+sheet}Panels.png',compress_level=2);buf.crop((0,0,4096,2048)).resize((1600,800)).save(out/f'q{first+sheet}.png')
    print('PASS',len(rows),'boards on sheets',first,'to',first+sheets-1)
if __name__=='__main__':main(Path(sys.argv[1]))
