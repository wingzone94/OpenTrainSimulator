"""Station name boards, Ueno - Naoetsu. Same typography as branch_panels.py.

Three 4096 px sheets, 32 stations each, with approach and return faces.
Colours follow the operator of each station; no logo is reproduced.
"""
import csv,sys
from pathlib import Path
from PIL import Image,ImageDraw
import branch_panels as bp
from regional_panels import font,root
BLACK,WHITE='#121815','#f6f7ef'
def entries():
    return [tuple(r[1:]) for r in csv.reader((bp.HERE/'shinetsu_names.tsv').open(encoding='utf8'),delimiter='\t')]
def text(d,s,x,y,w,h,c=BLACK,latin=False):
    for pt in range(h+10,9,-1):
        f=font(latin,pt);l,t,r,b=d.textbbox((0,0),s,font=f)
        # Latin names share one size and one baseline, with or without descenders.
        if latin:t,b=d.textbbox((0,0),'Hg',font=f)[1::2];b=t+(b-t)/1.22
        if r-l<=w and b-t<=h:break
    assert x-w/2>=16 and x+w/2<=1008,s
    d.text((round(x-(r+l)/2),round(y-(b+t)/2)),s,fill=c,font=f)
def third(e,i,rev,rail,accent):
    """Shinano Railway / Echigo Tokimeki: coloured foot with neighbours."""
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im)
    ja,kana,en=e[i]
    d.rectangle((0,0,1023,15),fill=rail)
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,75,640,80)
    text(d,kana,512,136,520,25);text(d,en,512,166,420,25,latin=True)
    d.rectangle((0,189,1023,255),fill=rail);d.rectangle((0,184,1023,189),fill=accent)
    for s,n in ((-1,i-1),(1,i+1)):
        if not 0<=n<len(e):continue
        text(d,e[n][0],512+276*s,209,330,29,WHITE);text(d,e[n][2],512+276*s,237,330,18,WHITE,True)
        if (s>0)!=rev:
            x=512+468*s;d.polygon([(x-12*s,203),(x+14*s,222),(x-12*s,241)],fill=WHITE)
    return im
def make(e,i,rev):
    at=[r[0] for r in e].index
    if at('軽井沢')<=i<at('篠ノ井') or at('長野')<i<at('妙高高原'):return third(e,i,rev,'#a8242c','#d9b45a')
    if i>=at('妙高高原'):return third(e,i,rev,'#1b4f9c','#e06a9a')
    return bp.board('se',e,i,rev)
def main(out):
    e=entries();assert len(e)==70
    out.mkdir(parents=True,exist_ok=True)
    for sheet in range(3):
        buf=Image.new('RGB',(4096,4096),WHITE)
        for ix,i in enumerate(range(sheet*32,min(70,sheet*32+32))):
            for rev in (0,1):
                s=ix+32*rev;buf.paste(make(e,i,rev),(s%4*1024,s//4*256))
        buf.save(root/'Art/Textures'/f'Shinetsu{sheet}Panels.png',compress_level=2)
        if sheet!=2:buf.crop((0,0,4096,1024) if sheet==0 else (0,1024,4096,2048)).resize((2048,512)).save(out/f'p{sheet}.png')
if __name__=='__main__':main(Path(sys.argv[1]))
