"""Station name boards for the Tokaido and San'yo main lines.

Nine 4096 px sheets, 32 stations each, with approach and return faces.
Band colours follow the operating company; no logo is reproduced.
Order and readings come from Tools/Routes/tokaido_names.txt.
"""
import sys
from pathlib import Path
from PIL import Image,ImageDraw
from regional_panels import root
from shinetsu_panels import text,BLACK,WHITE
sys.path.insert(0,str(root/'Tools/Routes'))
from tokaido import stations
def english(r):
    r=r.rstrip('2')
    for p in ('higashi','nishi','minami','shin','sanyo'):
        # Compound names are printed with a hyphen only after these words.
        if r.startswith(p) and r not in ('shinagawa','shinjohara','nishinomiya','nishiachi','nishigawara') and len(r)-len(p)>3 and not r.startswith(('shinohara','shinosaka')):
            return p.capitalize()+'-'+r[len(p):].capitalize()
    return {'shinosaka':'Shin-Osaka','jrsojiji':'JR-Sojiji','himejibessho':'Himeji-Bessho'}.get(r,r.capitalize())
def company(i,names):
    order=[n for n,_,_ in names]
    return 0 if i<=order.index('熱海') else 1 if i<order.index('米原') else 2
def make(e,i,rev):
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im);who=company(i,e);ja,kana,r=e[i]
    band,mark=[('#1d8a4b','#f28c1e'),('#f28c1e','#f28c1e'),('#1769b5','#1769b5')][who]
    if who==2 and i>[n for n,_,_ in e].index('姫路'):mark='#3f8f5a'
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,66,660,82)
    text(d,kana.replace('じぇいあーる','ＪＲ'),512,128,560,25);text(d,english(r),512,157,460,24,latin=True)
    if who==1:d.rectangle((0,176,1023,188),fill=band)
    else:
        d.rectangle((0,176,1023,206 if who==0 else 255),fill=band)
        if who==0:d.rectangle((492,172,532,210),fill=mark)
    ink=WHITE if who==2 else BLACK;y=(222,245) if who!=2 else (203,232)
    for s,n in((-1,i-1),(1,i+1)):
        if not 0<=n<len(e):continue
        text(d,e[n][0],512+262*s,y[0],330,27,ink);text(d,english(e[n][2]),512+262*s,y[1],330,16,ink,True)
        if (s>0)!=rev:
            x=512+472*s;c=sum(y)/2;d.polygon([(x-12*s,c-17),(x+14*s,c),(x-12*s,c+17)],fill=ink)
    return im
def local_stations():
    """One sheet (slots 288-319 after the Tokaido) for Sagami and Tsurumi."""
    import sagami
    out=[]
    for key,_,_,_,_,t in sagami.LINES:
        e=[(n,k,__import__('tokaido').roman(k)) for n,k,_ in sagami.rows(t)]
        for i in range(5 if key=='tu' else 0,len(e)):out.append((key,e,i))
    return out
PLAIN={'kitachigasaki':'Kita-Chigasaki','minamihashimoto':'Minami-Hashimoto','kadosawabashi':'Kadosawabashi','sobudaishita':'Sobudaishita',
       'tsurumiono':'Tsurumi-Ono','musashishiraishi':'Musashi-Shiraishi','hamakawasaki':'Hama-Kawasaki','shinshibaura':'Shin-Shibaura','umishibaura':'Umi-Shibaura'}
def make_local(key,e,i,rev):
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im);ja,kana,r=e[i]
    name=lambda r:PLAIN.get(r,r.capitalize())
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,66,660,82);text(d,kana,512,128,560,25);text(d,name(r),512,157,460,24,latin=True)
    d.rectangle((0,176,1023,206),fill='#009793' if key=='sm' else '#ffd400');d.rectangle((492,172,532,210),fill='#1d8a4b')
    for s,n in((-1,i-1),(1,i+1)):
        if not 0<=n<len(e):continue
        text(d,e[n][0],512+262*s,222,330,27,BLACK);text(d,name(e[n][2]),512+262*s,245,330,16,BLACK,True)
        if (s>0)!=rev:
            x=512+472*s;c=233;d.polygon([(x-12*s,c-17),(x+14*s,c),(x-12*s,c+17)],fill=BLACK)
    return im
def lake_stations():
    """Two sheets (slots 320-383) for the Kosei, Yamatoji and Johoku lines."""
    import kosei,johoku
    return [(key,[(n,k,m.latin(k)) for n,k,_ in m.rows(t)],i) for m in (kosei,johoku) for key,_,_,_,_,t in m.LINES for i in range(len(m.rows(t)))]
LAKE={'owarihoshinomiya':'Owari-Hoshinomiya','hieizansakamoto':'Hieizan-Sakamoto','ogotonsen':'Ogoto-Onsen','omimaiko':'Omi-Maiko','kitakomatsu':'Kita-Komatsu','omitakashima':'Omi-Takashima','shinasahi':'Shin-Asahi','omiimazu':'Omi-Imazu','ominakasho':'Omi-Nakasho','omishiotsu':'Omi-Shiotsu',
      'yamatokoizumi':'Yamato-Koizumi','kawachikatakami':'Kawachi-Katakami','tobushijomae':'Tobu-shijo-mae','shinimamiya':'Shin-Imamiya','jrnamba':'JR-Namba'}
def make_lake(key,e,i,rev):
    im=Image.new('RGB',(1024,256),WHITE);d=ImageDraw.Draw(im);ja,kana,r=e[i];name=lambda r:LAKE.get(r,r.capitalize())
    text(d,'\u2009'.join(ja) if len(ja)==2 else ja,512,66,660,82);text(d,kana.replace('じぇいあーる','ＪＲ'),512,128,560,25);text(d,name(r),512,157,460,24,latin=True)
    own=key=='jh';ink=BLACK if own else WHITE
    if own:
        for y in (182,198):d.rectangle((0,y,1023,y+7),fill='#f08300')
    else:d.rectangle((0,176,1023,255),fill='#1f9fc4' if key=='ks' else '#2f9e54')
    for s,n in((-1,i-1),(1,i+1)):
        if not 0<=n<len(e):continue
        text(d,e[n][0],512+262*s,221 if own else 203,330,26 if own else 27,ink);text(d,name(e[n][2]),512+262*s,244 if own else 232,330,16,ink,True)
        if (s>0)!=rev:
            x=512+472*s;c=232 if own else 217;d.polygon([(x-12*s,c-17),(x+14*s,c),(x-12*s,c+17)],fill=ink)
    return im
def lake(out):
    e=lake_stations();out.mkdir(parents=True,exist_ok=True)
    for sheet in (0,1):
        buf=Image.new('RGB',(4096,4096),WHITE)
        for ix,row in enumerate(e[sheet*32:sheet*32+32]):
            for rev in (0,1):
                s=ix+32*rev;buf.paste(make_lake(*row,bool(rev)),(s%4*1024,s//4*256))
        buf.save(root/'Art/Textures'/f'Tokaido{10+sheet}Panels.png',compress_level=2);buf.crop((0,0,4096,2048)).resize((1600,800)).save(out/f'q{10+sheet}.png')
def main(out):
    e=stations();out.mkdir(parents=True,exist_ok=True)
    for sheet in range((len(e)+31)//32):
        buf=Image.new('RGB',(4096,4096),WHITE)
        for ix,i in enumerate(range(sheet*32,min(len(e),sheet*32+32))):
            for rev in (0,1):
                s=ix+32*rev;buf.paste(make(e,i,bool(rev)),(s%4*1024,s//4*256))
        buf.save(root/'Art/Textures'/f'Tokaido{sheet}Panels.png',compress_level=2)
        buf.crop((0,0,4096,2048)).resize((1024,512)).save(out/f'q{sheet}.png')
    buf=Image.new('RGB',(4096,4096),WHITE)
    for ix,(key,e,i) in enumerate(local_stations()):
        for rev in (0,1):
            s=ix+32*rev;buf.paste(make_local(key,e,i,bool(rev)),(s%4*1024,s//4*256))
    buf.save(root/'Art/Textures/Tokaido9Panels.png',compress_level=2);buf.crop((0,0,4096,2048)).resize((1024,512)).save(out/'q9.png')
if __name__=='__main__':(lake if '--lake' in sys.argv else main)(Path(sys.argv[1]))
