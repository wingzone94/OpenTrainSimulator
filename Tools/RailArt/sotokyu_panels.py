"""Station name boards for the Sotetsu through lines.

Three 4096 px sheets, 32 stations each, with approach and return faces.
One plain layout with the colour of each operator; no logo is reproduced.
Station order and ids come from Tools/Routes/sotokyu.py.
"""
import sys
from pathlib import Path
from PIL import Image,ImageDraw
from regional_panels import root
from shinetsu_panels import text,BLACK,WHITE
sys.path.insert(0,str(root/'Tools/Routes'))
from sotokyu import IDS
NAMES=[r.split('\t')[1:] for r in (root/'Tools/RailArt/sotokyu_names.tsv').read_text(encoding='utf8').splitlines() if r and r[0]!='#']
def colours(i):
    # foot, accent
    if i<=11 or 64<=i<=70:return '#172b50','#d8762a'       # Sotetsu
    if i<=26:return '#c6202b','#3a3f45'                      # Tokyu
    if i<=41:return '#8a5a2b','#4a4d50'                      # Fukutoshin
    if i<=63:return '#1d3f8b','#d63a45'                      # Tobu
    return '#2f8f4f','#3a3f45'                               # JR
def neighbours(i):
    """Previous and following stop on the corridor that owns the board."""
    order=[(*range(0,64),),(*range(64,71),8),(16,*range(71,74),26,74,33,*range(75,93),51)]
    for row in order:
        if i in row and (row is not order[1] or i!=8):
            k=row.index(i);return (row[k-1] if k else None),(row[k+1] if k+1<len(row) else None)
def make(e,i,rev):
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im)
    rail,accent=colours(i);ja,kana,en=e[i]
    d.rectangle((0,0,1023,13),fill=rail)
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,74,660,82)
    text(d,kana,512,137,560,25);text(d,en,512,167,460,25,latin=True)
    d.rectangle((0,189,1023,255),fill=rail);d.rectangle((0,184,1023,189),fill=accent)
    prev,after=neighbours(i)
    for s,n in((-1,prev),(1,after)):
        if n is None:continue
        text(d,e[n][0],512+262*s,209,330,29,WHITE);text(d,e[n][2],512+262*s,237,330,18,WHITE,True)
        if (s>0)!=rev:
            x=512+472*s;d.polygon([(x-12*s,203),(x+14*s,222),(x-12*s,241)],fill=WHITE)
    return im
def main(out,sheets=range(3)):
    e=NAMES;assert [r[0] for r in e]==list(IDS)
    out.mkdir(parents=True,exist_ok=True)
    for sheet in sheets:
        buf=Image.new('RGB',(4096,4096),WHITE)
        for ix,i in enumerate(range(sheet*32,min(93,sheet*32+32))):
            for rev in (0,1):
                s=ix+32*rev;buf.paste(make(e,i,bool(rev)),(s%4*1024,s//4*256))
        buf.save(root/'Art/Textures'/f'Sotokyu{sheet}Panels.png',compress_level=2)
        buf.crop((0,0,4096,2048)).resize((1024,512)).save(out/f'q{sheet}.png')
if __name__=='__main__':main(Path(sys.argv[1]),[0] if sys.argv[2:]==['--meiji-panel'] else range(3))
