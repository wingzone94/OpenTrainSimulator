"""Build two sign sheets and a checked slot table for the branch corridors.

This tool draws the typography and symbols from scratch. It does not read any
photos or logos. Each surface has a separate approach and return face.
"""
import csv, json, re, sys
from pathlib import Path
from collections import defaultdict
from PIL import Image,ImageDraw
from regional_panels import font,root
HERE=Path(__file__).resolve().parent
DRIVE=root/'Source/OTGame/Private/Drive'
def read():
    values=defaultdict(list)
    for row in csv.reader((HERE/'branch_names.tsv').open(encoding='utf-8'),delimiter='\t'):
        if not row or row[0].startswith('#'):continue
        code,name,reading,latin=row
        assert reading and latin and not re.search('[0-9A-Z]{2,}',latin.replace('2・3',''))
        values[code].append((name,reading,latin))
    table=json.loads((HERE.parent/'Routes/corridors.json').read_text())
    for key,row in table.items():
        actual=values[key][:-1] if key=='ng' else values[key]
        assert [r[0] for r in actual]==[s[1].replace('第2ビル','第２ビル') for s in row['stops']],(key,actual,row['stops'])
    return values

def board(code,entries,i,rev):
    white='#f6f7ef'
    black='#121815'
    green='#46873e'
    color={'lc':'#efbc18','ng':'#009fcb','ab':'#179475','na':'#18559f','un':'#45b9d7','gt':'#ef6b20','se':'#ee7b1a'}[code]
    image=Image.new('RGB',(1024,256),white)
    dr=ImageDraw.Draw(image)
    def label(txt,x,y,width,height,c=black,latin=False,size=None):
        for pt in range(size or height+10,9,-1):
            f=font(latin,pt)
            l,t,r,b=dr.textbbox((0,0),txt,font=f)
            if r-l<=width and b-t<=height:break
        assert r-l<=width and b-t<=height and x-width/2>=16 and x+width/2<=1008,(code,txt)
        dr.text((round(x-(r+l)*.5),round(y-(b+t)*.5)),txt,fill=c,font=f)
    def marker(x,y,side,w,h,ink):
        dr.polygon([(x-side*w,y-h),(x,y-h),(x+side*w,y),(x,y+h),(x-side*w,y+h),(x,y)],fill=ink)
    name,kana,latin=entries[i]
    spaced='\u2009'.join(name) if len(name)==2 else name
    outside=entries[i-1] if i else None
    ahead=entries[i+1] if i+1<len(entries) else None
    if code=='gt':
        # White central field, orange horizontal rule and the smaller
        # neighbouring names at either end of the board.
        label(kana,512,31,470,32)
        label(spaced,512,97,602,88)
        dr.rectangle((0,151,1023,171),fill=color)
        label(latin,512,208,430,44,latin=True)
        for s,other in [(-1,outside),(1,ahead)]:
            if not other:continue
            ja,hira,en=other
            a=512+364*s
            label(hira,a,129,241,25)
            if (s>0)!=rev:
                marker(512+397*s,81,s,19,14,black)
            label(en,a,205,245,29,latin=True)
    elif code=='un':
        label(kana,512,36,556,36)
        label(spaced,512,102,680,84)
        dr.rectangle((0,154,1023,254),fill=color)
        label(latin,512,193,344,43,white,True)
        for s,other in [(-1,outside),(1,ahead)]:
            if not other:continue
            ja,hira,en=other
            a=512+331*s
            if (s>0)!=rev:marker(512+452*s,184,s,12,16,white)
            label(hira,a,184,217,29,white)
            label(en,a,223,283,27,white,True)
    else:
        label(spaced,512,60,615,89)
        label(kana,512,124,530,31)
        dr.rectangle((0,147,1023,198),fill=green)
        dr.rectangle((486,147,538,198),fill=color)
        label(latin,512,220,375,39,latin=True)
        for s,other in [(-1,outside),(1,ahead)]:
            a=512+431*s
            if (s>0)!=rev:
                dr.rectangle((a if s==1 else 0,147,1023 if s==1 else a,198),fill=white)
                if other:dr.polygon([(a-s,147),(a+36*s,172),(a-s,198)],fill=green)
            if not other:continue
            ja,hira,en=other
            label(ja,512+279*s,172,278,39,white)
            label(en,512+344*s,221,288,27,black,True)
    # UVs select the centre 992x240 of each 1024x256 tile. Keep the
    # entire outside strip the colour of the neighbouring background.
    return image

def emit(folder):
    dataset=read()
    # The primary atlas already contains Chiba, Sakura, Narita and both
    # airport terminals. The two outlying Tokai stops use free East slots.
    plan={
        'East':[('lc',k) for k in (1,2,3,5)]+[('ng',k) for k in range(12)]+
               [('ab',k) for k in range(9)]+[('na',k) for k in (1,2,3,4,6)]+[('gt',0),('gt',18)],
        'West':[('gt',k) for k in range(1,18)]+[('un',k) for k in range(15)]
    }
    assert sum(map(len,plan.values()))==len(set(plan['East']+plan['West']))==64
    fields=[]
    folder.mkdir(parents=True,exist_ok=True)
    for atlas,positions in plan.items():
        assert len(positions)==32
        buffer=Image.new('RGB',(4096,4096))
        for ix,(code,n) in enumerate(positions):
            entries=dataset[code]
            ja,hir,roman=entries[n]
            for rev in (0,1):
                s=ix+32*rev
                image=board(code,entries,n,rev)
                fields.append([atlas,s,code,n,entries[n-1][0] if n else '',ja,hir,roman,
                               entries[n+1][0] if n+1<len(entries) else '',rev])
                buffer.paste(image,(s%4*1024,s//4*256))
                image.save(folder/(f'{code}_{n:02}_{rev}.png'),compress_level=1)
        buffer.save(root/'Art/Textures'/(atlas+'Panels.png'),compress_level=2)
        print(atlas,'32 stations 64 sides',flush=True)
    with (folder/'stations.csv').open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.writer(f)
        w.writerow(['素材','位置','線区','順序','前駅','駅名','かな','英字','次駅','反対面'])
        w.writerows(fields)
    ids=['// Generated by Tools/RailArt/branch_panels.py. East slots are zero-based.',
         '// West uses slots 32..63, primary atlas slot n is encoded as -1-n.']
    for code,count in [('lc',4),('ng',12),('ab',10),('na',10),('gt',19),('un',15)]:
        seq=[]
        for k in range(count):
            key=(code,[1,2,3,5][k] if code=='lc' else k)
            if key in plan['East']:pos=plan['East'].index(key)
            elif key in plan['West']:pos=32+plan['West'].index(key)
            else:pos=-1-{'千葉':27,'佐倉':28,'成田':29,'空港第２ビル':30,'成田空港':31}[dataset[code][k][0]]
            seq.append(str(pos))
        ids.append('inline constexpr int Board_'+code+'[]={'+','.join(seq)+'};')
    (DRIVE/'BranchBoardSlots.inl').write_text('\n'.join(ids)+'\n')
    print('PASS',len(fields),'new faces, 6 tables')
if __name__=='__main__':emit(Path(sys.argv[1]))
