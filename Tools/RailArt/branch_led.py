"""Rasterise just the destination text for the small train LED displays."""
from pathlib import Path
from PIL import ImageFont,ImageDraw,Image
import json
root=Path(__file__).resolve().parents[2]
font=ImageFont.truetype(str(root/'Data/Fonts/MPLUS1p-Bold.ttf'),128)
out={}
for c in dict.fromkeys('沼津大宮南浦和八王子宇野成田御殿場松新宿あさぎりふじさん岡山横浜国府大船我孫千葉'):
    im=Image.new('L',(144,144))
    draw=ImageDraw.Draw(im)
    l,t,r,b=draw.textbbox((0,0),c,font)
    draw.text((round(72-(l+r)*.5),round(72-(t+b)*.5)),c,font=font,fill=255)
    im=im.resize((16,16),Image.Resampling.BOX)
    pixels=im.load()
    rows=[sum(1<<(15-x) for x in range(16) if pixels[x,y]>=94)for y in range(16)]
    assert any(rows)
    out[c]=' '.join('%04x'%r for r in rows)
s='// Type set in M PLUS 1p Bold. See Data/Fonts/MPLUS1p-OFL.txt.\n'
s+='const branchKanji='+json.dumps(out,indent=1,ensure_ascii=False)+';\n'
(root/'Tools/RailArt/PhotoFleet/branchKanji.js').write_text(s)
print(len(out),'glyphs')
