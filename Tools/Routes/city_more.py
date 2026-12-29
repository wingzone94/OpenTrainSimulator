"""Lines asked for on 29 December 2026: Odakyu, Chiyoda and Joban lines, the
Shonan Liner and the limited express Shonan. Same method as city.py, whose
tables are kept: the new corridors are written to a folder of their own and
added behind Ogaki - Maibara (merge). Platform layouts from the station
articles of Wikipedia, simplified; provisional limits and running times.
Usage: B=FOLDER city_more.py FOLDER [--tracks | --merge | --land]
"""
import os,re,statistics,sys
from pathlib import Path
here=Path(__file__).resolve().parent;sys.path.insert(0,str(here))
import city,city_beside
S=city.S
CUTS=[('od','OdakyuDown','小田急小田原線','odakyu','od',0,-1,0),
      ('ou','OdakyuUp','小田急小田原線','odakyu','od',0,-1,1),
      ('oe','EnoshimaDown','小田急江ノ島線','odakyu','oe',0,-1,0),
      ('ow','EnoshimaUp','小田急江ノ島線','odakyu','oe',0,-1,1),
      ('of','EnoshimaSea','小田急江ノ島線','odakyu','of',0,-1,0),
      ('oz','EnoshimaBack','小田急江ノ島線','odakyu','of',0,-1,1),
      ('ot','TamaDown','小田急多摩線','odakyu','ot',0,-1,0),
      ('oy','TamaUp','小田急多摩線','odakyu','ot',0,-1,1),
      ('cy','ChiyodaJoban','千代田線・常磐線各駅停車','tokyo_metro','cy',0,-1,0),
      ('cu','JobanChiyoda','常磐線各駅停車・千代田線','jr_east','cy',0,-1,1),
      ('jk','JobanDown','常磐線快速','jr_east','jk',0,-1,0),
      ('jn','JobanUp','常磐線快速','jr_east','jk',0,-1,1),
      ('ln','ShonanShinjuku','東海道貨物線・東海道線','jr_east','ln',0,-1,0),
      ('lu','ShonanShinjukuUp','東海道線・東海道貨物線','jr_east','ln',0,-1,1),
      ('lx','ShonanTokyo','東海道線','jr_east','lt',0,-1,0),
      ('lt','ShonanTokyoUp','東海道線','jr_east','lt',0,-1,1),
      ('lb','ShonanSobuUp','東海道線・東海道貨物線・横須賀線','jr_east','lb',0,-1,1),
      ('qd','ToyokoDown','東横線・みなとみらい線','tokyu','tq',0,-1,0),
      ('qu','ToyokoUp','みなとみらい線・東横線','tokyu','tq',0,-1,1),
      ('qa','ToyokoOldDown','東横線（2004年までの線路）','tokyu','qs',0,-1,0),
      ('qb','ToyokoOldUp','東横線（2004年までの線路）','tokyu','qs',0,-1,1),
      ('qm','MeguroDown','目黒線','tokyu','mg',0,-1,0),
      ('qn','MeguroUp','目黒線','tokyu','mg',0,-1,1)]
CHAINS=['od','oe','of','ot','cy','jk','ln','lt','lb','tq','qs','mg']
BOARD=1025
EXPRESS=S('新宿 代々木上原 下北沢 経堂 成城学園前 登戸 向ヶ丘遊園 新百合ヶ丘 町田 相模大野 海老名 本厚木 愛甲石田 伊勢原 鶴巻温泉 東海大学前 秦野 渋沢 新松田 開成 小田原')
RAPID=EXPRESS-S('経堂 成城学園前 向ヶ丘遊園')
ROMANCE=S('新宿 新百合ヶ丘 相模大野 海老名 本厚木 秦野 小田原')
EX=S('相模大野 中央林間 南林間 大和 長後 湘南台 藤沢');RX=S('相模大野 中央林間 大和 湘南台 藤沢')
TX=S('渋谷 中目黒 学芸大学 自由が丘 田園調布 多摩川 武蔵小杉 日吉 綱島 菊名 横浜 みなとみらい 馬車道 日本大通り 元町・中華街')
TL=S('渋谷 中目黒 自由が丘 武蔵小杉 菊名 横浜 みなとみらい 元町・中華街')
MAINS='藤沢 茅ケ崎 平塚 二宮 国府津 小田原'
TO=S('渋谷 中目黒 学芸大学 自由が丘 田園調布 多摩川 武蔵小杉 日吉 綱島 菊名 横浜 桜木町')
MX=S('目黒 武蔵小山 大岡山 田園調布 多摩川 武蔵小杉 日吉')
CALLS={('qm','express'):MX,('qn','express'):MX,('qa','express'):TO,('qb','express'):TO,('qd','express'):TX,('qu','express'):TX,('qd','tokkyu'):TL,('qu','tokkyu'):TL,
       ('od','express'):EXPRESS,('ou','express'):EXPRESS,('od','rapid'):RAPID,('ou','rapid'):RAPID,('od','romance'):ROMANCE,('ou','romance'):ROMANCE,
       ('oe','express'):EX,('ow','express'):EX,('oe','rapid'):RX,('ow','rapid'):RX,
       ('ln','shonan'):S('新宿 渋谷 大崎 '+MAINS),('lu','shonan'):S('新宿 渋谷 大崎 '+MAINS),
       ('ln','liner'):S('新宿 渋谷 '+MAINS),('lu','liner'):S('新宿 渋谷 '+MAINS),
       ('lx','shonan'):S('東京 品川 大船 辻堂 '+MAINS),('lt','shonan'):S('東京 品川 大船 辻堂 '+MAINS),
       ('lx','liner'):S('東京 品川 大船 辻堂 '+MAINS),('lt','liner'):S('東京 品川 大船 辻堂 '+MAINS),
       ('lb','shonan'):S('東京 新橋 品川 '+MAINS),('lb','liner'):S('東京 新橋 品川 '+MAINS)}
city.CUTS=CUTS;city.CHAINS=CHAINS;city.CALLS=CALLS;city.BOARD=BOARD;city.FIRST={};city.SINGLE={}
city.MAJOR|=S('新宿 代々木上原 町田 相模大野 海老名 本厚木 新百合ヶ丘 藤沢 小田原 綾瀬 北千住 松戸 柏 我孫子 取手 上野 大手町')
city.TOP.update(od=[(0,95),(3500,100),(45400,100)],oe=[(0,100)],of=[(0,80)],ot=[(0,100)],cy=[(0,80),(21900,90)],jk=[(0,95),(7400,120)],
                ln=[(0,100),(55500,120)],lt=[(0,110),(6800,120)],lb=[(0,95),(6800,110),(54400,120)],tq=[(0,110),(24200,70)],qs=[(0,110),(23300,65)],mg=[(0,110)])
# Tunnels that the tiles do not show whole. Chiyoda Line: open for 640 m at
# Yoyogi-Uehara and 2.27 km at Ayase. Odakyu: Higashi-Kitazawa to Setagaya-Daita.
# The Yokosuka Line's tunnel ends short of Shinagawa. Ends to about 100 m.
# Freight line: the tunnels of fujisawa.py. True: tunnels off the tiles as well.
HAZAWA=[(27080,32923),(34973,35796),(36575,40281)]
city.BORES.update(cy=([(640,19630)],False),od=([(3950,6000),(11350,12150),(26900,27100),(58925,59225),(66350,66825)],False),jk=([],False),lt=([(35625,35825)],False),
    ln=(HAZAWA,False),lb=([(0,5900)]+[(a-1100,b-1100) for a,b in HAZAWA],False))
# Toyoko: the ends found for the through line (sotokyu.py), then under ground
# from short of Tammachi to the end.
city.BORES.update(tq=([(0,1390),(1689,1850),(8128,8648),(13574,13816),(22500,28300)],False),
    qs=([(1689,1850),(8128,8648),(13574,13816),(23600,23775)],False)) # the last is the Takashimayama tunnel, a path today
# Meguro: below ground at Meguro, from beyond Fudomae to beyond Senzoku, at
# Ookayama and at Den-en-chofu (as on the Toyoko Line). Ends to about 100 m.
city.BORES.update(mg=([(0,430),(1330,3700),(4020,4800),(6428,6948)],True))
city.BORENAME.update(cy='千代田線のトンネル')
city.NAMED.update({('東白楽','反町'):'東横線・みなとみらい線のトンネル',('武蔵小杉','藤沢'):'横浜羽沢付近のトンネル',('東京','新橋'):'東京・品川間のトンネル',('祖師ヶ谷大蔵','成城学園前'):'成城学園前の地下区間'})
city.DEEP.update(tq=1e9,mg=1e9,cy=1000,lb=100) # those that start before this metre lie deep
city.STEEP.update(qs=.0352,mg=.0352,tq=.0352,od=.0275,oe=.0252,of=.0202,ot=.0302,cy=.0352,jk=.0202,ln=.0252,lt=.0152,lb=.0342)
city_beside.ROWS.clear();city_beside.AT.clear();city_beside.QUAD.clear();city_beside.MORE=[];city_beside.OWN.clear()
# Read off the map tiles and the platforms of Kameari, Kita-Matsudo and
# Minami-Kashiwa: the rapid pair lies right of the local one as far as Matsudo
# and left of it from there. The change of sides is placed at Matsudo. Four
# tracks of the Odakyu Line from Umegaoka to Noborito, paired by direction; the
# stations of local trains alone have islands here where the real ones have
# platforms outside the four tracks.
city_beside.ROWS.update(
    cy=[(-1,0,1,0,520),(1,0,1,0,520),(1,0,2,19900,28700),(-1,0,2,29500,51600)],
    jk=[(-1,0,4,0,2000),(-1,0,2,7900,16700),(1,0,2,17500,39600)],
    ot=[(1,0,2,5700,9500)],
    ln=[(1,0,2,0,6300),(-1,0,2,6350,8250),(-1,0,2,50800,62700),(1,0,2,63400,88000)],
    lb=[(-1,0,2,49700,61600),(1,0,2,62300,86900)],
    lt=[(s,k,n,u,min(v,83600)) for s,k,n,u,v in city_beside.TM])
city_beside.AT.update(cy={(-1,n):'i' for n in '松戸 柏 我孫子 天王台 取手'.split()},
    jk={(1,n):'i' for n in '松戸 柏 我孫子 天王台 取手'.split()}|{(-1,'日暮里'):'f',(-1,'上野'):'f'},
    ot={(1,'小田急永山'):'o',(1,'小田急多摩センター'):'f'},
    ln={(1,n):'i' for n in '新宿 渋谷 恵比寿'.split()}|{(-1,'藤沢'):'i'},lb={(-1,'藤沢'):'i'},
    lt=dict(city_beside.TMAT))
city_beside.QUAD.update(od=(6150,15100),tq=(8080,13800),qs=(8080,13800))
city_beside.ROWS.update(qs=[(-1,0,2,24000,26300)]) # the Negishi Line
# Oimachi Line outside ours at Ookayama, Toyoko Line outside from Den-en-chofu.
city_beside.ROWS.update(mg=[(s,0,1,a,b) for s in(-1,1) for a,b in((4000,4650),(6380,12100))])
city_beside.AT.update(qs={(-1,'桜木町'):'i',(-1,'横浜'):'i'})
def tracks(folder):
    """Rails left and right of ours by legs, off the map tiles."""
    import json,math
    data={k:city.chain(folder,k) for k in CHAINS};(folder/'geo/lines.json').write_text(json.dumps({k:['','',v[1]] for k,v in data.items()}));os.environ['B']=str(folder)
    from collections import defaultdict
    from vtiles import vector,paths
    from nfetch import merc
    for key in CHAINS:
        rows,parts=data[key];cell=defaultdict(list);seen=defaultdict(set)
        for m,n,p,q in parts:
            a,b=[tuple(v*256 for v in merc(z)) for z in(p,q)];unit=math.hypot(b[0]-a[0],b[1]-a[1])/max(.1,n-m)
            for i in range(int(min(a[0],b[0])/40)-1,2+int(max(a[0],b[0])/40)):
                for j in range(int(min(a[1],b[1])/40)-1,2+int(max(a[1],b[1])/40)):cell[i,j].append((m,n,a,b,unit))
        for tile in sorted(Path('map').glob('*_*')):
            tx,ty=map(int,tile.name.split('_'))
            for layer,d,typ,raw,size in vector(tile,{'transportation'}):
                if d.get('class')!='rail' or d.get('service') or d.get('brunnel')=='tunnel':continue
                for line in paths(raw,size):
                    poly=[(tx*512+x,ty*512+y) for x,y in line]
                    for u,v in zip(poly,poly[1:]):
                        l=math.hypot(v[0]-u[0],v[1]-u[1]);k=max(1,math.ceil(l/3))
                        for s in range(k):
                            x=u[0]+(v[0]-u[0])*(s+.5)/k;y=u[1]+(v[1]-u[1])*(s+.5)/k
                            for m,n,p,q,unit in cell.get((int(x/40),int(y/40)),()):
                                ex,ey=q[0]-p[0],q[1]-p[1];e=math.hypot(ex,ey)
                                if e<.01 or l<.01 or abs(ex*(v[0]-u[0])+ey*(v[1]-u[1]))/(e*l)<.95:continue
                                t=((x-p[0])*ex+(y-p[1])*ey)/e**2
                                if 0<=t<1 and abs(off:=(ex*(y-p[1])-ey*(x-p[0]))/e/unit)<34:seen[int((m+t*(n-m))//25)].add(round(off,1))
        print(key)
        for (a,m,*_),(b,n,*_) in zip(rows,rows[1:]):
            got=[]
            for i in range((m+200)//25,(n-200)//25,2):
                g=[]
                for y in sorted(seen.get(i,())):
                    if g and y-g[-1][-1]<2.2:g[-1].append(y)
                    else:g.append([y])
                got.append(tuple(round(statistics.mean(x)) for x in g))
            if got:print('  ',m,a+'-'+b,'n',statistics.mode(len(x) for x in got),'typical',got[len(got)//3],got[2*len(got)//3])
TAG=' //+'
FIRST=22   # corridors of city.py with Ogaki - Maibara; the lines of city_beside.MORE follow ours
DRIVE=here.parents[1]/'Source/OTGame/Private/Drive'
def merge(out):
    """Rows of the new corridors behind those of city.py. Every added line is tagged and replaced on the next run."""
    def plain(n):return [l for l in (DRIVE/n).read_text().splitlines() if not l.endswith(TAG)]
    def tag(ls):return [l+TAG for l in ls]
    def split(ls,head):
        i=next(i for i,l in enumerate(ls) if l.startswith(head));j=next(j for j in range(i,len(ls)) if ls[j].startswith('};'));return i,j
    def put(n,ls):(DRIVE/n).write_text('\n'.join(ls)+'\n',encoding='utf8')
    for name,heads in dict(CityGeography=['inline constexpr const SectionMark* CityPaths'],CityStops=['inline constexpr Pattern CityPatterns'],
        CityShapes=['inline constexpr CityPart CityParts','inline constexpr CitySingle CitySingles','inline constexpr CityLane CityLanes','inline constexpr const char* CityLaneStops','inline constexpr CityQuad CityQuads']).items():
        n=name+'.inl';old=plain(n);new=(out/n).read_text().splitlines()
        for h in heads:
            a,b=split(old,h);u,v=split(new,h);rows=new[u+1:v]
            if 'CityLanes' in h or 'CityQuads' in h or 'CitySingles' in h:
                rows=[re.sub(r'\{(\d+),',lambda m:'{%d,'%(int(m[1])+FIRST),r,1) for r in rows]
            if 'CityLanes' in h:
                for i in range(a+1,b):
                    k=re.search(r'// (tm|ek|yk|fj)$',old[i])
                    if k:old[i]=re.sub(r'\{\d+,','{%d,'%(FIRST+len(CUTS)+['tm','ek','yk','fj'].index(k[1])),old[i],1)
            at=b-4 if 'LaneStops' in h else b
            old[at:at]=tag(rows)
        if name!='CityShapes':
            u,_=split(new,heads[0]);a,_=split(old,heads[0]);old[a:a]=tag([l for l in new[:u] if not l.startswith('//')])
        put(n,old)
    for n in('CityCorridors.inl','CityTunnels.inl'):
        put(n,plain(n)+tag([l for l in (out/n).read_text().splitlines() if not l.startswith('//')]))
MARK='    // Odakyu, Chiyoda, Joban and Shonan lines. See Tools/Routes/city_more.py.'
def land(folder):
    """Strips beside the tracks and separated crossings; city.land for these chains."""
    import json
    data={k:city.chain(folder,k) for k in CHAINS};store=folder/'geo/lines.json'
    store.write_text(json.dumps({k:['','',v[1]] for k,v in data.items()}));sys.argv=[sys.argv[0],'.']
    import land_append as L
    old=(DRIVE/'GradeSites.inl').read_text();L.KEYS={k:(k,) for k in CHAINS};L.CUT={};out=L.land();geo=(DRIVE/'CityGeography.inl').read_text()
    for key in CHAINS:
        rel=[tuple(map(int,r)) for r in re.findall(r'\{-?\d+,-?\d+,(-?\d+),(-?\d+)\}',geo.split(f'path_c_{key}[]')[1].split('};')[0])]
        own=city.BORES.get(key,([],False))[0]
        for i,s in enumerate(out[key]):
            t=list(s);m=i*25
            for k in range(4):
                if t[k]=='.':
                    high=max(rel[min(len(rel)-1,x)][k//2] for x in(i,i+1));j=k^1
                    t[k]='g' if high>70 else t[j] if t[j] in 'rcipg' else 'f'
            # No level crossing on the four tracks of the Odakyu Line from
            # Yoyogi-Uehara, on the Joban and Chiyoda lines (all gone since the
            # tracks were doubled), on the viaducts of the Toyoko Line or under ground.
            if t[4]=='u' and (key in('cy','jk') or key=='od' and 3300<m<15900 or key=='ln' and m<55500 or key=='lb' and m<54400 or key in('tq','qs') and (m<5900 or 8000<m<16400 or m>22100) or key=='mg' and not 4800<m<6420 or any(a<=m<b for a,b in own)):t[4]='.'
            # The old viaducts of the Toyoko Line are gone from the map.
            if key=='qs' and (m<1300 or 22050<=m<22350 or m>=23850):t[4]='v'
            out[key][i]=''.join(t)
    shapes=city.corridors(data);part={}
    for c in CUTS:
        rows,_=data[c[4]];a,b=city.cut(rows,c);p=out[c[4]][rows[a][1]//25:rows[b][1]//25];part[c[0]]=[x[2:4]+x[:2]+x[4] for x in p[::-1]] if c[7] else p
    L.lines.clear();L.lines.update({k:['','',v] for k,v in shapes.items()});store.write_text(json.dumps(L.lines))
    L.KEYS={k:(k,) for k in shapes};L.grades(part)
    new=(DRIVE/'GradeSites.inl').read_text().split('    // Later corridors. See Tools/Routes/land_append.py.')[1]
    (DRIVE/'GradeSites.inl').write_text(old.split(MARK)[0].rstrip().removesuffix('};').rstrip()+'\n'+MARK+'\n'+new.rsplit('};',1)[0].strip('\n')+'\n};\n')
    L.emit('CityMoreLand',CHAINS,out,['inline constexpr Surrounding CityMoreCover[]={',*[f'    {{"{k}",cover_{k},{len(out[k])}}},' for k in CHAINS],'};'])
if __name__=='__main__':
    folder=Path(sys.argv[1]).resolve();out=folder/'out';out.mkdir(exist_ok=True)
    os.environ['B']=str(folder)
    if '--tracks' in sys.argv:
        (folder/'geo').mkdir(exist_ok=True)
        import json
        if not (folder/'geo/lines.json').exists():(folder/'geo/lines.json').write_text('{}')
        os.chdir(folder);tracks(folder)
    elif '--merge' in sys.argv:merge(out)
    elif '--land' in sys.argv:os.chdir(folder);land(folder)
    else:city.main(folder,out)
