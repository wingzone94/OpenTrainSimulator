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
    return 'east',dict(kt='#00b2e5',mo='#9acd32',yh='#7fc342',om='#f15a22',cl='#ffd400',nb='#ffd400',hc='#009793')[key],GREEN
def make(key,e,i,rev):
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im);ja,kana=e[i]
    who,band,mark=line(key,i,[n for n,_ in e])
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,66,660,82);text(d,kana,512,128,560,25);text(d,ENGLISH[ja],512,157,460,24,latin=True)
    if who=='central':d.rectangle((0,176,1023,188),fill=band)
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
    out.mkdir(parents=True,exist_ok=True);rows=[]
    for key in city.CHAINS:
        e=[(n,k) for n,k,_,_ in city_tables.stations(key)];rows+=[(key,e,i) for i in range(len(e))]
    lost=sorted({r[1][r[2]][0] for r in rows}-set(ENGLISH));assert not lost,lost
    first=(city.BOARD-256)//32;sheets=-(-len(rows)//32)
    for sheet in range(sheets):
        buf=Image.new('RGB',(4096,4096),WHITE)
        for ix,row in enumerate(rows[sheet*32:sheet*32+32]):
            for rev in (0,1):
                s=ix+32*rev;buf.paste(make(*row,bool(rev)),(s%4*1024,s//4*256))
        buf.save(root/'Art/Textures'/f'Tokaido{first+sheet}Panels.png',compress_level=2);buf.crop((0,0,4096,2048)).resize((1600,800)).save(out/f'q{first+sheet}.png')
    print('PASS',len(rows),'boards on sheets',first,'to',first+sheets-1)
if __name__=='__main__':main(Path(sys.argv[1]))
