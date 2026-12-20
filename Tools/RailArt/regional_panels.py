"""Typeset the two regional timetables on the station shader's 4 x 16 grid.
Usage: python3 Tools/RailArt/regional_panels.py --proof /tmp/panels
The first eight rows face an approaching train. The other eight are read
from the reverse direction. No input images and no station or route codes.
"""
import re, argparse, csv
from pathlib import Path
from functools import lru_cache
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[2]
data={
    "Sotetsu":"""横浜 よこはま Yokohama
平沼橋 ひらぬまばし Hiranumabashi
西横浜 にしよこはま Nishi-Yokohama
天王町 てんのうちょう Tennōchō
星川 ほしかわ Hoshikawa
和田町 わだまち Wadamachi
上星川 かみほしかわ Kami-Hoshikawa
西谷 にしや Nishiya
鶴ケ峰 つるがみね Tsurugamine
二俣川 ふたまたがわ Futamatagawa
希望ケ丘 きぼうがおか Kibōgaoka
三ツ境 みつきょう Mitsukyō
瀬谷 せや Seya
大和 やまと Yamato
相模大塚 さがみおおつか Sagami-Ōtsuka
さがみ野 さがみの Sagamino
かしわ台 かしわだい Kashiwadai
海老名 えびな Ebina""",
    "Hapi":"""敦賀 つるが Tsuruga
南今庄 みなみいまじょう Minami-Imajō
今庄 いまじょう Imajō
湯尾 ゆのお Yunoo
南条 なんじょう Nanjō
王子保 おうしお Ōshio
しきぶ しきぶ Shikibu
武生 たけふ Takefu
鯖江 さばえ Sabae
北鯖江 きたさばえ Kita-Sabae
大土呂 おおどろ Ōdoro
越前花堂 えちぜんはなんどう Echizen-Hanandō
福井 ふくい Fukui
森田 もりた Morita
春江 はるえ Harue
丸岡 まるおか Maruoka
芦原温泉 あわらおんせん Awara-Onsen
細呂木 ほそろぎ Hosorogi
牛ノ谷 うしのや Ushinoya
大聖寺 だいしょうじ Daishōji"""
}

@lru_cache(None)
def font(roman,sz):
    return ImageFont.truetype(str(root/'Data/Fonts'/('Inter-SemiBold.ttf' if roman else 'MPLUS1p-Bold.ttf')),sz)

def artwork(name,values,ix,reverse):
    blue='#062e59'
    base='#fafafa'
    pink='#d7136b'
    green='#a3c721'
    dark='#121c28'
    hp=name=='Hapi'
    # Personal layout with a line-specific palette and no badges.
    ground=base if hp else blue
    foreground=dark if hp else base
    image=Image.new('RGB',(1024,256),ground)
    draw=ImageDraw.Draw(image)
    def text(x,y,word,size,width,colour,roman=False):
        for pt in range(size,10,-1):
            f=font(roman,pt)
            a,b,c,d=draw.textbbox((0,0),word,font=f)
            if c-a<=width:break
        assert c-a<=width and 16<=x-(c-a)*.5<=x+(c-a)*.5<=1008,(ix,word)
        draw.text((round(x-(a+c)*.5),round(y-(b+d)*.5)),word,font=f,fill=colour)
    ja,kana,latin=values[ix]
    if hp:
        draw.rectangle((0,154,1024,211),fill=pink)
        for x,dir in [(64,1),(960,-1)]:
            for k,(y,color) in enumerate([(44,pink),(93,green),(105,pink)]):
                u=x+dir*(k%2)*45
                s=(22,33,15)[k]
                draw.polygon([(u-s*.7,y),(u,y-s),(u+s*.7,y),(u,y+s)],fill=color)
        draw.polygon([(512,165),(526,182),(512,200),(498,182)],fill=base)
        text(512,31,kana,36,608,dark)
        text(512,99,ja,90,610,dark)
        text(512,229,latin,31,351,dark,True)
    else:
        text(512,31,kana,34,533,base)
        text(512,92,ja,87,530,base)
        text(512,154,latin,33,455,base,True)
        draw.rectangle((0,179,1024,188),fill='#ed8d22')
    for side in (-1,1):
        j=ix+side*(-1 if reverse else 1)
        if not 0<=j<len(values):continue
        other,reading,romaji=values[j]
        x=512+side*276
        arrow=512+side*453
        if hp:
            draw.polygon([(arrow-10*side,166),(arrow+10*side,182),(arrow-10*side,198)],fill=base)
            text(x,181,reading,34,306,base)
            text(x,229,romaji,25,272,dark,True)
        else:
            draw.polygon([(arrow-13*side,200),(arrow+12*side,216),(arrow-13*side,232)],fill=base)
            text(x,211,other,30,301,foreground)
            text(x,237,romaji,18,304,base,True)
    return image

def generate(out):
    meta=[]
    for name,lines in data.items():
        values=[r.split() for r in lines.splitlines()]
        definition=(root/'Source/OTGame/Private/Drive'/(name+'.h')).read_text()
        stops=re.findall(r'\{"(?:so|hp)_\w+","([^"]+)",\d+\}',definition)
        assert [t[0] for t in values]==stops and len(stops)==(18 if name=="Sotetsu" else 20),(values,stops)
        atlas=Image.new('RGB',(4096,4096))
        for rev in [0,1]:
            for j,row in enumerate(values):
                face=artwork(name,values,j,rev)
                slot=j+32*rev
                atlas.paste(face,((slot%4)*1024,(slot//4)*256))
                names=['' if x<0 or x>=len(stops) else stops[x] for x in (j-1,j+1)]
                if rev:names.reverse()
                meta.append([name,slot,names[0],*row,names[1]])
                if out:
                    face.save(out/(name+'_'+str(j).zfill(2)+'_'+str(rev)+'.png'),compress_level=2)
        atlas.save(root/'Art/Textures'/(name+'Panels.png'),compress_level=2)
    assert len(meta)==76
    if out:
        with (out/'stations.csv').open('w',newline='',encoding='utf-8-sig') as f:
            w=csv.writer(f)
            w.writerow(['路線','素材内の位置','左の駅','駅名','よみ','ローマ字','右の駅'])
            w.writerows(meta)
    print('PASS',len(meta),'panels in route order')
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--proof',type=Path)
    folder=parser.parse_args().proof
    if folder:folder.mkdir(exist_ok=True,parents=True)
    generate(folder)
