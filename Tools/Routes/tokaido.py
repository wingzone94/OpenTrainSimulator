"""Tokaido and San'yo main lines, Tokyo - Shimonoseki, on surveyed N02-25 track.

One polyline (trace-tk.json: shortest rail path through anchor stations, scaled
to commercial kilometres) cut into corridors. Tunnels and long bridges come
from the rail tags of OpenStreetMap tiles, heights from GSI DEM10B with
straight grades through tunnels and across rivers. Limits follow curve radius
under a line maximum; running times come from those limits and are no published
timetable. Usage: B=FOLDER tokaido.py FOLDER   (FOLDER/geo/nav/map tiles)
"""
import bisect,json,math,os,sys
from collections import defaultdict
from pathlib import Path
from statistics import median
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here));sys.path.insert(0,str(here.parent/'Revision2'))
from branch_path import bearing,smooth
from shinetsu import dist

ROMA={}
for row,cs in {'':'aiueo','k':'かきくけこ','s':'さしすせそ','t':'たちつてと','n':'なにぬねの','h':'はひふへほ','m':'まみむめも','r':'らりるれろ',
               'g':'がぎぐげご','z':'ざじずぜぞ','d':'だぢづでど','b':'ばびぶべぼ','p':'ぱぴぷぺぽ'}.items():
    if row:
        for c,v in zip(cs,'aiueo'):ROMA[c]=row+v
ROMA.update(zip('あいうえお','aiueo'));ROMA.update(dict(や='ya',ゆ='yu',よ='yo',わ='wa',ん='n',し='shi',ち='chi',つ='tsu',ふ='fu',じ='ji',ぢ='ji',づ='zu'))
SMALL=dict(ゃ='ya',ゅ='yu',ょ='yo',ぇ='e')
def roman(kana):
    """Hepburn without long vowels, as printed on station signs without macrons."""
    out='';dbl=False
    for i,c in enumerate(kana):
        if c=='っ':dbl=True;continue
        if c in SMALL:
            v=SMALL[c]
            out=out[:-1]+(v[1:] if out.endswith(('shi','chi','ji')) and v[0]=='y' else v);continue
        if c=='ー':continue
        s=ROMA[c]
        if dbl:s=('t' if s[0]=='c' else s[0])+s;dbl=False
        if c=='う' and out[-1:]=='o' or c=='う' and out[-1:]=='u' or c=='お' and out[-1:]=='o':continue
        if out.endswith('n') and kana[i-1]=='ん' and s[0] in 'bmp':out=out[:-1]+'m'
        out+=s
    return out
SPECIAL={'じぇいあーるそうじじ':'jrsojiji','まいばら':'maibara','いわた':'iwata','いのうえ':'inoue'}
def stations():
    rows=[]
    for l in (here/'tokaido_names.txt').read_text(encoding='utf8').splitlines():
        if l and l[0]!='#':
            n,k=l.split();r=SPECIAL.get(k) or roman(k)
            rows.append((n,k,r+'2' if any(q[2]==r for q in rows) else r)) # Iwata, twice
    assert len({r[2] for r in rows})==len(rows),[r for r in rows if sum(q[2]==r[2] for q in rows)>1]
    return rows
# key, enum, title, from, to, company, speed of the line by commercial metre
CUTS=[('ta','TokaidoEast','東海道線','東京','熱海','jr_east'),
      ('tb','TokaidoShizuoka','東海道線','熱海','浜松','jr_central'),
      ('tc','TokaidoNagoya','東海道線','浜松','米原','jr_central'),
      ('td','TokaidoKansai','琵琶湖線・JR京都線・JR神戸線（東海道線）','米原','姫路','jr_west'),
      ('te','SanyoHimeji','山陽本線','姫路','岡山','jr_west'),
      ('tf','SanyoOkayama','山陽本線','岡山','広島','jr_west'),
      ('tg','SanyoHiroshima','山陽本線','広島','下関','jr_west')]
def S(t):return set(t.split())
# Stopping patterns. A pattern without a set calls everywhere.
CALLS={('ta','local'):None,
 ('ta','acty'):S('東京 新橋 品川 川崎 横浜 戸塚 大船 藤沢 茅ケ崎 平塚 国府津 小田原 早川 根府川 真鶴 湯河原 熱海'),
 ('ta','odoriko'):S('東京 品川 横浜 大船 小田原 湯河原 熱海'),
 ('tb','local'):None,('tc','local'):None,
 ('tc','rapid'):S('浜松 高塚 舞阪 弁天島 新居町 鷲津 新所原 二川 豊橋 蒲郡 幸田 岡崎 安城 刈谷 大府 金山 名古屋 尾張一宮 岐阜 西岐阜 穂積 大垣 垂井 関ケ原 柏原 近江長岡 醒ケ井 米原'),
 ('tc','special'):S('浜松 高塚 舞阪 弁天島 新居町 鷲津 新所原 二川 豊橋 蒲郡 岡崎 安城 刈谷 大府 金山 名古屋 尾張一宮 岐阜 大垣 垂井 関ケ原 柏原 近江長岡 醒ケ井 米原'),
 ('td','local'):None,
 ('td','rapid'):S('米原 彦根 南彦根 河瀬 稲枝 能登川 安土 近江八幡 篠原 野洲 守山 栗東 草津 南草津 瀬田 石山 膳所 大津 山科 京都 長岡京 高槻 茨木 新大阪 大阪 尼崎 西宮 芦屋 住吉 六甲道 三ノ宮 元町 神戸 兵庫 須磨 垂水 舞子 明石 西明石 大久保 魚住 土山 東加古川 加古川 宝殿 曽根 ひめじ別所 御着 東姫路 姫路'),
 ('td','special'):S('米原 彦根 能登川 近江八幡 野洲 守山 草津 南草津 石山 大津 山科 京都 高槻 新大阪 大阪 尼崎 芦屋 三ノ宮 神戸 明石 西明石 加古川 姫路'),
 ('te','local'):None,('tf','local'):None,('tg','local'):None}
MAJOR=S('東京 品川 横浜 大船 小田原 熱海 沼津 静岡 浜松 豊橋 岡崎 名古屋 岐阜 大垣 米原 草津 京都 新大阪 大阪 三ノ宮 姫路 相生 岡山 倉敷 福山 三原 西条 広島 岩国 柳井 徳山 防府 新山口 厚狭 下関')
# Platform layouts, simplified and partly inferred: F two islands and four
# roads, I one island, O side platforms, T two islands and three roads,
# S side platform and island. Others are S beyond Himeji and F before it.
FORM={}
for k,v in dict(
 I='新橋 川崎 横浜 藤沢 辻堂 茅ケ崎 大磯 二宮 鴨宮 早川 湯河原 函南 片浜 新蒲原 由比 東静岡 安倍川 焼津 西焼津 六合 御厨 豊田町 弁天島 南大高 金山 枇杷島 稲沢 穂積 南彦根 篠原 守山 栗東 西大路 桂川 '
   '島本 摂津富田 千里丘 岸辺 東淀川 塚本 立花 甲子園口 さくら夙川 甲南山手 摂津本山 摩耶 灘 元町 鷹取 須磨海浜公園 塩屋 舞子 朝霧 東加古川 はりま勝原 東姫路 北長瀬 前空',
 O='三河大塚 三河塩津 三ケ根 相見 西岡崎 三河安城 野田新町 逢妻 大高 尾頭橋 垂井 ひめじ別所 西川原 東尾道 東福山 天神川 新白島 新井口 宮内串戸 阿品 和木 安芸中野 中野東 寺家 入野 櫛ケ浜 高島 廿日市 向洋 南岩国 柳井港 新南陽',
 T='国府津 根府川 真鶴',
 S='原 東田子の浦 富士川 蒲原 草薙 金谷 菊川 掛川 袋井 磐田 高塚 新居町 鷲津 新所原 愛知御津 幸田 柏原 近江長岡 醒ケ井 安土 魚住 土山 宝殿 曽根 御着 英賀保',
 F='相生 上郡 和気 東岡山 岡山 倉敷 新倉敷 笠岡 福山 尾道 糸崎 三原 西条 瀬野 海田市 広島 横川 西広島 五日市 宮島口 大野浦 岩国 柳井 光 下松 徳山 防府 新山口 宇部 小野田 厚狭 小月 新下関 幡生 下関').items():
    for n in v.split():FORM[n]=k
def top(m):
    if m<18200:return 110
    if m<104600:return 120
    if m<445900:return 120
    if m<644300:return 130
    return 120 if m<894200 else 110
def despike(pts):
    q=[]
    for m,p in pts:
        if q and (dist(q[-1][1],p)<.05 or m<=q[-1][0]+.01):continue
        q.append((m,p))
        while len(q)>2:
            a,b,c=[x[1] for x in q[-3:]];u=((b[0]-a[0])*.81,b[1]-a[1]);v=((c[0]-b[0])*.81,c[1]-b[1])
            n=math.hypot(*u)*math.hypot(*v)
            if n==0 or (u[0]*v[0]+u[1]*v[1])/n<-.5:q.pop(-2)
            else:break
    return q
def chain(folder,names):
    t=json.loads((folder/'trace-tk.json').read_text());km={n:k for n,_,k in t['stations']}
    pts=despike([(k*1000,tuple(p)) for k,p in zip(t['km'],t['line'])])
    # Shimata near Hikari shares its characters with Shimada in Shizuoka.
    stops=[];seen=set()
    for n,k,r in names:
        m=round(km[n]*10)*100
        if r=='shimata':m=984700
        stops.append((n,m,r))
    assert all(a[1]<b[1] for a,b in zip(stops,stops[1:])),[a for a,b in zip(stops,stops[1:]) if a[1]>=b[1]]
    parts=[(a[0],b[0],a[1],b[1]) for a,b in zip(pts,pts[1:])]
    parts[0]=(0.,*parts[0][1:]);last=stops[-1][1];parts[-1]=(parts[-1][0],float(last),*parts[-1][2:])
    return stops,parts
def brunnels(parts,folder):
    """Rail in tunnels and on bridges: tagged tile lines running along ours."""
    from vtiles import vector,paths
    from nfetch import merc
    cell=defaultdict(list)
    for m,n,p,q in parts:
        steps=max(1,math.ceil((n-m)/12.5))
        for i in range(steps):
            f=i/steps;x,y=merc((p[0]+(q[0]-p[0])*f,p[1]+(q[1]-p[1])*f));cell[int(x*256/9),int(y*256/9)].append((x*256,y*256,m+(n-m)*f))
    hits={'tunnel':set(),'bridge':set()};plain=set()
    for tile in sorted(Path('map').glob('*_*')):
        tx,ty=map(int,tile.name.split('_'))
        for layer,d,typ,raw,size in vector(tile,{'transportation'}):
            if d.get('class')!='rail' or d.get('service'):continue
            kind=d.get('brunnel')
            for line in paths(raw,size):
                for (a,b),(c,e) in zip(line,line[1:]):
                    L=math.hypot(c-a,e-b);k=max(1,math.ceil(L/1.4))
                    for i in range(k+1):
                        x=tx*512+a+(c-a)*i/k;y=ty*512+b+(e-b)*i/k;near=9. if kind=='tunnel' else 2.2;best=(near,None)
                        for dx in(-1,0,1):
                            for dy in(-1,0,1):
                                for u,v,m in cell.get((int(x/9)+dx,int(y/9)+dy),()):
                                    h=math.hypot(u-x,v-y)
                                    if h<best[0]:best=(h,m)
                        if best[1] is None:continue
                        s=int(best[1]//25)
                        (hits[kind] if kind in hits else plain).add(s)
    out={}
    for kind,cells in hits.items():
        # Where a plain track runs there too, the tag belongs to a neighbour.
        c=sorted(s for s in cells if kind=='tunnel' and s not in plain or kind=='bridge');spans=[]
        for s in c:
            if spans and s-spans[-1][1]<=3:spans[-1][1]=s
            else:spans.append([s,s])
        out[kind]=[(a*25,b*25+25) for a,b in spans if b-a>=(3 if kind=='tunnel' else 1)]
    return out
def heights(parts,cache,tunnels,bridges):
    from dem_profile import sections
    rows,lost=sections(parts,cache);n=len(rows)
    raw=[];last=5.
    for r in rows:
        z=[v for v in r[2:5] if v is not None];last=median(z) if z else last;raw.append(last)
    z=[median(raw[max(0,i-5):i+6]) for i in range(n)]
    def straight(a,b):
        i,j=max(0,int(a//25)-1),min(n-1,int(b//25)+1)
        for k in range(i,j+1):z[k]=z[i]+(z[j]-z[i])*(k-i)/max(1,j-i)
    for a,b in bridges:
        if b-a>=75:straight(a-50,b+50)
    for a,b in tunnels:straight(a,b)
    z=smooth(z,10)
    # Seno - Hachihommatsu climbs at 22.6 per mille; nowhere else beyond ten.
    grade=[.0225 if 867500<=i*25<879500 else .0101 for i in range(n)]
    lo=z[:];hi=z[:]
    for order in(range(1,n),range(n-2,-1,-1)):
        for i in order:
            j=i-1 if order.step>0 else i+1
            g=grade[i];lo[i]=min(lo[i],lo[j]+25*g);hi[i]=max(hi[i],hi[j]-25*g)
    z=smooth([.5*(a+b) for a,b in zip(lo,hi)],8);side=[]
    for cols in((0,1,2),(4,5,6)):
        side.append(smooth([max(0.,max([r[c] for c in cols if r[c] is not None] or [z[i]])-z[i]) for i,r in enumerate(rows)],2))
    return z,side,len(lost)
def limits(az,a,b):
    want=[]
    for i in range(a//25,b//25):
        lo,hi=max(0,i-3),min(len(az)-1,i+3)
        turn=abs(math.radians(az[hi]-az[lo]))/((hi-lo)*25)
        want.append(max(55,int(min(top(i*25),4.1*math.sqrt(1/turn) if turn>1e-6 else 999)/5)*5))
    n=32;blocks=[(j*25,sorted(want[j:j+n])[len(want[j:j+n])//6]) for j in range(0,len(want),n)]
    blocks[0]=(0,50);blocks=[x for x in blocks if x[0]<b-a-500]+[(b-a-500,50)];out=[]
    for m,v in blocks:
        if not out or out[-1][1]!=v:out.append((m,v))
    return out
def timetable(stops,bands,calls):
    at=[m for m,_ in bands]
    def limit(m):return bands[bisect.bisect_right(at,m)-1][1]
    t=0;rows=[];prev=0;length=stops[-1][1]
    for i,(name,m,_) in enumerate(stops):
        if i==0:rows.append((0,0));continue
        call=calls is None or name in calls
        # A 1980s local runs up to 100 or 110 km/h whatever the line allows.
        cap=110 if calls is None else 130
        t+=sum(25/(min(cap,limit(x))/3.6*.86) for x in range(prev,m,25));prev=m
        if not call:rows.append((-1,-1));continue
        t+=36;arrive=math.ceil(t/15)*15
        dwell=0 if m==length else 120 if name in MAJOR and calls is None else 60 if name in MAJOR else 30
        t=arrive+dwell;rows.append((arrive,t))
    return rows
# Approximate local metres from the conventional line, checked against
# Iwakuni -> Hiroshima cab footage. Keep the third bore after Kuba (15:10).
HIROSHIMA_BORES=((23793,23903),(24253,24313),(30610,30705),(33456,33553),(38761,38820))

def main(folder):
    names=stations();stops,parts=chain(folder,names);total=stops[-1][1]
    (folder/'geo/lines.json').write_text(json.dumps({'ts':['東京','下関',parts]},ensure_ascii=False))
    os.environ['B']=str(folder);spans=brunnels(parts,folder)
    tunnels,bridges=spans['tunnel'],spans['bridge']
    gone=[(n,a,b) for n,m,_ in stops for a,b in tunnels if a<m<b or a<m-200<b];print('stations inside tunnels',gone)
    # Yokosuka line below Shimbashi and Hanshin below Motomachi,
    # nor the freight line below Osaka, not ours.
    # The surveyed centreline is straightened inside long bores, hence the wide reach.
    tunnels=[(a,b) for a,b in tunnels if b>6500 and not 586000<a<588200 and not 555900<a<557000]
    tunnels=[(a,b) for a,b in tunnels if not any(a<m+60 and b>m-420 for _,m,_ in stops) or b-a>900]
    origin=next(m for name,m,_ in stops if name=='広島')
    surveyed=[(origin+a,origin+b) for a,b in HIROSHIMA_BORES]
    tunnels=sorted([(a,b) for a,b in tunnels if not any(a<v and b>u for u,v in surveyed)]+surveyed)
    az=bearing(parts);z,side,lost=heights(parts,folder/'gsi-dem',tunnels,bridges);n=total//25+1
    print('samples',n,len(az),len(z),'missing DEM tiles',lost,'tunnels',len(tunnels),sum(b-a for a,b in tunnels),'m; bridges',len(bridges),'steepest',round(max(abs(b-a) for a,b in zip(z,z[1:]))/.025,1))
    d=here.parents[1]/'Source/OTGame/Private/Drive'
    head='// Generated by Tools/Routes/tokaido.py. '
    geo=[head+'N02-25 headings; heights fitted to GSI DEM10B.','inline constexpr SectionMark path_ts[]={']
    for i in range(0,n,8):geo.append('    '+''.join('{%d,%d,%d,%d},'%(round(az[k]*1000),round((z[k]-z[0])*1000),round(min(900,side[0][k]*10)),round(min(900,side[1][k]*10))) for k in range(i,min(n,i+8))))
    (d/'TokaidoGeography.inl').write_text('\n'.join(geo+['};'])+'\n')
    pos={k:m for k,m,_ in stops};order=[k for k,_,_ in stops]
    text=[head+'Limits and times are provisional.'];reg=[];bore=[head+'Rail tags of OpenStreetMap (ODbL).'];pat=[];metre=[];first=[]
    for key,enum,title,a,b,op in CUTS:
        s,e=pos[a],pos[b];rows=[(k,m-s,r) for k,m,r in stops if s<=m<=e];bands=limits(az,s,e)
        text.append(f'inline constexpr Band {enum}Limits[]={{')
        text+=['    '+''.join('{%d,%d},'%x for x in bands[i:i+10]) for i in range(0,len(bands),10)]+['};']
        for (k,tag),calls in CALLS.items():
            if k!=key:continue
            assert calls is None or calls<={r[0] for r in rows},calls-{r[0] for r in rows}
            t=timetable(rows,bands,calls);name=f'{enum}{"" if tag=="local" else tag.capitalize()}Stops'
            text.append(f'inline constexpr Stop {name}[]={{')
            text+=[f'    {{"tm_{r}","{n}",{m},{x},{y}}},' for (n,m,r),(x,y) in zip(rows,t)]+['};']
            if tag!='local':pat.append(f'    {{Route::{enum},"{tag}",{name}}},')
            print(key,tag,len(rows),'stops',sum(x>=0 for x,_ in t),'calls',t[-1][0]//60,'min',len(bands),'bands')
        reg.append(f'    {{Route::{enum},"{key}","{title}","{op}",{enum}Stops,int(std::size({enum}Stops)),{enum}Limits,int(std::size({enum}Limits))}},')
        metre.append(s);first.append(order.index(a))
        for u,v in tunnels:
            u,v=max(u,s),min(v,e)
            if v-u>=75 or (u,v) in surveyed:
                j=max(i for i,(_,m,_) in enumerate(stops) if m<=u) if u else 0
                bore.append(f'    {{BranchRoute::{enum},{u-s},{v-s},"{stops[j][0]}・{stops[min(j+1,len(stops)-1)][0]}間のトンネル"}},')
    text+=['struct Pattern {Route route;const char* tag;const Stop* stops;};','inline constexpr Pattern Patterns[]={',*pat,'};']
    track=[head+'Order of tokaido_names.txt.','inline constexpr int TokaidoMetre[]={'+','.join(map(str,metre))+'};','inline constexpr int TokaidoFirst[]={'+','.join(map(str,first))+'};',
           'inline constexpr char TokaidoShape[]="'+''.join(FORM.get(k,'S' if m>650000 else 'F') for k,m,_ in stops)+'";']
    for name,rows in(('TokaidoStops',text),('TokaidoCorridors',reg),('TokaidoTunnels',bore),('TokaidoTrack',track)):(d/(name+'.inl')).write_text('\n'.join(rows)+'\n',encoding='utf8')
    (folder/'stops-ts.json').write_text(json.dumps([(k,m,r) for k,m,r in stops],ensure_ascii=False))
if __name__=='__main__':main(Path(sys.argv[1]).resolve())
