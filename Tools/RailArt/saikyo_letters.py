"""Small hand-set LED matrix made from the project's licensed BIZ UDGothic."""
import io,sys,hashlib,subprocess,json
from pathlib import Path
chars='各駅停車埼京線10ID-浜東北横大船宮八王子H25384679'
tool,font=map(Path,sys.argv[1:])
from re import search
ref=search(r"""FONT_SHA\s*=\s*['"]([0-9a-f]+)""",Path(__file__).with_name('headboards.py').read_text())
if not ref or hashlib.sha256(font.read_bytes()).hexdigest()!=ref[1]:raise ValueError('BIZ UD font mismatch')
src=io.BytesIO(subprocess.check_output([str(tool),str(font)]+[str(ord(x)) for x in chars]))
out={}
for x in chars:
    cp,w,h,dx,dy,adv=map(int,src.readline().split())
    mask=src.read(w*h)
    assert cp==ord(x)
    n=18 if cp>255 else 11
    cols=n if cp>255 else 6
    rows=[]
    for j in range(n):
        v=0
        for k in range(cols):
            a,b=k*w//cols,(k+1)*w//cols
            u,t=j*h//n,(j+1)*h//n
            s=sum(sum(mask[i*w+a:i*w+b]) for i in range(u,t))
            if s>85*(b-a)*(t-u):v|=1<<k
        rows.append(v)
    out[x]=[cols,rows]
Path(__file__).with_name('saikyo_led.json').write_text(json.dumps(out,ensure_ascii=False)+'\n')
