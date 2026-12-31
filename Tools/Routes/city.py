"""Lines asked for on 28 December 2026, on surveyed N02-25 track.

Nine surveyed chains (city_tables.py, traced by city_trace.py) are cut into
eighteen corridors; a nineteenth turns the Tokaido line round from Maibara to
Ogaki for the JR West sets that worked there. Same method as tokaido.py: tunnels and bridges from
OpenStreetMap rail tags, GSI DEM10B heights, limits from curve radius below a
line maximum, provisional running times. Single and double track is read off
the mapped rails. Platform layouts are simplified, partly inferred, and no
published timetable is reproduced.
Usage: B=FOLDER city.py FOLDER [--land]   (trace-*.json, geo/nav/map, gsi-dem)
"""
import bisect,json,math,os,re,sys
from pathlib import Path
from statistics import median
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
import tokaido as T
from branch_path import bearing,smooth
from city_tables import LINES,stations
import city_beside
S=T.S
# key, enum, title, operator, chain, from, to, turned round, first board of the chain
CUTS=[('kt','KeihinTohoku','京浜東北線・根岸線','jr_east','kt','大宮','大船',0),
      ('kr','KeihinRefresh','京浜東北線（山手線の線路）','jr_east','kt','大宮','大船',0),
      ('mo','YamanoteOuter','山手線（外回り）','jr_east','mo',0,-1,0),
      ('mi','YamanoteInner','山手線（内回り）','jr_east','mo',0,-1,1),
      ('mr','YamanoteRefresh','山手線（京浜東北線の線路）','jr_east','mo',0,-1,0),
      ('yh','YokohamaLine','横浜線','jr_east','yh',0,-1,0),
      ('ch','ChuoRapid','中央線快速','jr_east','cc','東京','高尾',0),
      ('az','ChuoExpress','中央本線','jr_east','cc','東京','松本',0),
      ('ce','ChuoEast','中央本線','jr_east','cc','高尾','甲府',0),
      ('cs','ChuoKofu','中央本線','jr_east','cc','甲府','松本',0),
      ('sh','ShinonoiLine','篠ノ井線','jr_east','cc','塩尻','長野',0),
      ('cw','ChuoWest','中央西線','jr_central','cw','名古屋','中津川',0),
      ('cn','ChuoKiso','中央西線','jr_central','cw','中津川','塩尻',0),
      ('om','OmeLine','青梅線','jr_east','om','立川','青梅',0),
      ('oo','OkutamaLine','青梅線','jr_east','om','青梅','奥多摩',0),
      ('cl','ChuoLocal','中央・総武線各駅停車','jr_east','cl',0,-1,0),
      ('tz','TozaiThrough','東西線・総武線','tokyo_metro','tz',0,-1,0),
      ('nb','NambuBranch','南武線（浜川崎支線）','jr_east','nb',0,-1,0),
      ('ty','ToyoThrough','東西線・東葉高速線','tokyo_metro','ty',0,-1,0),
      ('hc','SagamiHachioji','相模線・横浜線','jr_east','hc',0,-1,0),
      ('ku','KeihinNorth','京浜東北線・根岸線','jr_east','kt','大宮','大船',1)]
CHAINS=['kt','mo','yh','cc','cw','om','cl','tz','nb','ty','hc']
BOARD=640
# Stations joined to a chain later keep their boards after all the others.
FIRST={'kt':36}
KTALL=S('大宮 さいたま新都心 与野 北浦和 浦和 南浦和 蕨 西川口 川口 赤羽 東十条 王子 上中里 田端')
KTSOUTH=S('品川 大井町 大森 蒲田 川崎 鶴見 新子安 東神奈川 横浜 桜木町 関内 石川町 山手 根岸 磯子 新杉田 洋光台 港南台 本郷台 大船')
CHWEST=S('中野 高円寺 阿佐ケ谷 荻窪 西荻窪 吉祥寺 三鷹 武蔵境 東小金井 武蔵小金井 国分寺 西国分寺 国立 立川 日野 豊田 八王子 西八王子 高尾')
# Stopping patterns beside the one that calls everywhere. "old" leaves out
# Takanawa Gateway, opened on 14 March 2020.
NOT=lambda key,out:{s[0] for s in stations(key)}-S(out)
CALLS={('kt','old'):NOT('kt','高輪ゲートウェイ'),
       ('kt','rapid'):KTALL|KTSOUTH|S('上野 秋葉原 神田 東京 浜松町 田町 高輪ゲートウェイ'),
       ('kt','rapid1988'):KTALL|KTSOUTH|S('上野 秋葉原 東京 田町'),
       ('ku','old'):NOT('kt','高輪ゲートウェイ'),
       ('ku','rapid'):KTALL|KTSOUTH|S('上野 秋葉原 神田 東京 浜松町 田町 高輪ゲートウェイ'),
       ('ku','rapid1988'):KTALL|KTSOUTH|S('上野 秋葉原 東京 田町'),
       ('mo','old'):NOT('mo','高輪ゲートウェイ'),('mi','old'):NOT('mo','高輪ゲートウェイ'),('mr','old'):NOT('mo','高輪ゲートウェイ'),
       ('yh','rapid'):S('東神奈川 菊名 新横浜 鴨居 中山 長津田 町田 相模原 橋本 相原 八王子みなみ野 片倉 八王子'),
       ('ch','rapid'):S('東京 神田 御茶ノ水 四ツ谷 新宿')|CHWEST,
       ('ch','special'):S('東京 神田 御茶ノ水 四ツ谷 新宿 中野 三鷹 国分寺 立川 日野 豊田 八王子 西八王子 高尾'),
       ('az','azusa'):S('東京 新宿 立川 八王子 大月 塩山 山梨市 石和温泉 甲府 韮崎 小淵沢 富士見 茅野 上諏訪 下諏訪 岡谷 塩尻 松本'),
       ('az','superazusa'):S('東京 新宿 立川 八王子 甲府 茅野 上諏訪 塩尻 松本'),
       ('tz','rapid'):NOT('tz','南砂町 西葛西 葛西 南行徳 行徳 妙典 原木中山'),('ty','rapid'):NOT('ty','南砂町 西葛西 葛西 南行徳 行徳 妙典 原木中山'),
       ('cw','rapid'):S('名古屋 金山 鶴舞 千種 大曽根 勝川 春日井 高蔵寺 多治見 土岐市 瑞浪 釜戸 武並 恵那 美乃坂本 中津川'),
       ('cw','shinano'):S('名古屋 千種 多治見 恵那 中津川'),
       ('cn','shinano'):S('中津川 南木曽 上松 木曽福島 塩尻'),
       ('sh','shinano'):S('塩尻 松本 明科 聖高原 篠ノ井 長野')}
MAJOR=S('大宮 赤羽 上野 東京 品川 川崎 横浜 新宿 池袋 渋谷 中野 三鷹 立川 八王子 高尾 大月 甲府 小淵沢 茅野 上諏訪 岡谷 塩尻 松本 篠ノ井 長野 名古屋 多治見 中津川 木曽福島 青梅 拝島 千葉 西船橋 津田沼 町田 新横浜')
def top(key,m):
    if key=='cc':return 100 if m<53100 else 130 if m<235400 else 110
    if key=='cw':return 130 if m<79900 else 110
    if key=='tz':return 95 if m<9400 or m>40200 else 80 if m<27400 else 100
    if key=='ty':return 95 if m<9400 else 80 if m<27400 else 100
    if key=='hc':return 85 if m<33300 else 95
    if key in TOP:return next(v for m0,v in reversed(TOP[key]) if m>=m0)
    return dict(kt=90,mo=90,yh=95,om=85,cl=95,nb=85)[key]
# Set by city_more.py: line maxima, tunnels given by hand, tunnels with stations.
TOP={};BORES={};DEEP={}
STEEP=dict(cc=.0252,cw=.0252,om=.0252,yh=.0222,tz=.0352,ty=.0352,hc=.0222)
BORENAME={}
NAMED={('高尾','相模湖'):'小仏トンネル',('笹子','甲斐大和'):'笹子トンネル',('甲斐大和','勝沼ぶどう郷'):'新大日影トンネル',('岡谷','みどり湖'):'塩嶺トンネル',
       ('冠着','姨捨'):'冠着トンネル',('明科','西条'):'第三白坂トンネル',('藪原','奈良井'):'鳥居トンネル'}
UNDER=[(10250,26950)] # Tozai line, Ochiai to beyond Minami-Sunamachi
TOYO=[(40900,45600),(47200,49300),(55300,56400)] # Toyo Rapid, ends estimated from the stations
SPECIAL={'たかなわげーとうぇい':'takanawagateway'}
ALIEN=dict(ゃ='ya')
def latin(k):return SPECIAL.get(k) or T.roman(k)
def limits(az,key,a,b):
    want=[]
    for i in range(a//25,b//25):
        lo,hi=max(0,i-3),min(len(az)-1,i+3);turn=abs(math.radians(az[hi]-az[lo]))/((hi-lo)*25)
        want.append(max(45,int(min(top(key,i*25),4.1*math.sqrt(1/turn) if turn>1e-6 else 999)/5)*5))
    n=24;blocks=[(j*25,sorted(want[j:j+n])[len(want[j:j+n])//6]) for j in range(0,len(want),n)]
    blocks[0]=(0,50);blocks=[x for x in blocks if x[0]<b-a-400]+[(b-a-400,45)];out=[]
    for m,v in blocks:
        if not out or out[-1][1]!=v:out.append((m,v))
    return out
def timetable(stops,bands,calls,limited):
    at=[m for m,_ in bands]
    def limit(m):return bands[bisect.bisect_right(at,m)-1][1]
    t=prev=0;rows=[];length=stops[-1][1]
    for i,(name,m,_) in enumerate(stops):
        if i==0:rows.append((0,0));continue
        cap=130 if limited else 110;t+=sum(25/(min(cap,limit(x))/3.6*.88) for x in range(prev,m,25));prev=m
        if calls is not None and name not in calls:rows.append((-1,-1));continue
        t+=32;arrive=math.ceil(t/15)*15;t=arrive+(0 if m==length else 60 if name in MAJOR else 30);rows.append((arrive,t))
    return rows
def heights(parts,cache,key,tunnels,bridges):
    from dem_profile import sections
    rows,lost=sections(parts,cache);n=len(rows);raw=[];last=5.
    for r in rows:
        v=[x for x in r[2:5] if x is not None];last=median(v) if v else last;raw.append(last)
    z=[median(raw[max(0,i-5):i+6]) for i in range(n)]
    def straight(a,b):
        i,j=max(0,int(a//25)-1),min(n-1,int(b//25)+1)
        for k in range(i,j+1):z[k]=z[i]+(z[j]-z[i])*(k-i)/max(1,j-i)
    for a,b in bridges:
        if b-a>=75:straight(a-50,b+50)
    for a,b in tunnels:straight(a,b)
    if key=='kt':
        # Sakuragicho to Ishikawacho on a viaduct by the harbour, then short
        # tunnels under the bluff; the hills above are not the railway's.
        for i in range(60300//25,66300//25):z[i]=min(z[i],9. if i*25<63100 else 14.)
    if key in('tz','ty') or key in DEEP:
        # Stations some sixteen metres down; the river is crossed on a bridge.
        for a,b in [x for x in tunnels if x[1]-x[0]>900 and x[0]<DEEP.get(key,1e9)]:
            for i in range(n):
                f=min(1,max(0,(i*25-a+350)/620),max(0,1e9));g=min(1,max(0,(b+350-i*25)/620));z[i]-=16*min(f,g)
    z=smooth(z,10);g=STEEP.get(key,.0101);lo=z[:];hi=z[:]
    for order in(range(1,n),range(n-2,-1,-1)):
        for i in order:
            j=i-1 if order.step>0 else i+1;lo[i]=min(lo[i],lo[j]+25*g);hi[i]=max(hi[i],hi[j]-25*g)
    z=smooth([.5*(a+b) for a,b in zip(lo,hi)],8);side=[]
    for cols in((0,1,2),(4,5,6)):side.append(smooth([max(0.,max([r[c] for c in cols if r[c] is not None] or [z[i]])-z[i]) for i,r in enumerate(rows)],2))
    return z,side,raw,len(lost)
def tracks(parts):
    """How many mapped rails lie side by side, per 25 m, and where tunnels hide that."""
    from collections import defaultdict
    from vtiles import vector,paths
    from nfetch import merc
    cell=defaultdict(list);side=defaultdict(set)
    for m,n,p,q in parts:
        a,b=[tuple(v*256 for v in merc(z)) for z in (p,q)];unit=math.hypot(b[0]-a[0],b[1]-a[1])/max(.1,n-m)
        for i in range(int(min(a[0],b[0])/40)-1,2+int(max(a[0],b[0])/40)):
            for j in range(int(min(a[1],b[1])/40)-1,2+int(max(a[1],b[1])/40)):cell[i,j].append((m,n,a,b,unit))
    for tile in sorted(Path('map').glob('*_*')):
        tx,ty=map(int,tile.name.split('_'))
        for layer,d,typ,raw,size in vector(tile,{'transportation'}):
            if d.get('class')!='rail' or d.get('service'):continue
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
                            if not 0<=t<1:continue
                            off=(ex*(y-p[1])-ey*(x-p[0]))/e/unit
                            if abs(off)<26:side[int((m+t*(n-m))//25)].add(round(off,1))
    out=[]
    for i in range(int(parts[-1][1]//25)+1):
        v=sorted(side.get(i,()));groups=[]
        for y in v:
            if groups and y-groups[-1][-1]<2.2:groups[-1].append(y)
            else:groups.append([y])
        out.append(len(groups))
    return out
def singles(count,stops,tunnels,length):
    """Whole legs between stations count as single where one rail is mapped."""
    legs=[]
    for (a,m,_),(b,n,_) in zip(stops,stops[1:]):
        inner=[count[i] for i in range((m+350)//25,max((m+350)//25+1,(n-450)//25)) if not any(u<=i*25<=v for u,v in tunnels)]
        if not inner:legs.append((m,n,None,0,0));continue
        one=sum(c==1 for c in inner)/len(inner);legs.append((m,n,one,len(inner),a+'-'+b))
    return legs
def chain(folder,key):
    t=json.loads((folder/f'trace-{key}.json').read_text());names=stations(key);rows=[];seen=set()
    for (n,k,_,shape),(tn,_,km) in zip(names,t['stations']):
        assert n==tn;r=latin(k)
        if r in seen:r+='end'
        seen.add(r);rows.append((n,round(km*10)*100,f'{key}_{r}',shape,k))
    pts=T.despike([(k*1000,tuple(p)) for k,p in zip(t['km'],t['line'])])
    parts=[[a[0],b[0],a[1],b[1]] for a,b in zip(pts,pts[1:])];parts[0][0]=0.;parts[-1][1]=float(rows[-1][1])
    return rows,parts
def cut(rows,c):
    names=[r[0] for r in rows];a=0 if c[5]==0 else names.index(c[5]);b=len(names)-1 if c[6]==-1 else names.index(c[6])
    return a,b
def main(folder,out=None):
    """out: a folder of its own for the corridors of city_more.py."""
    os.environ['B']=str(folder);d=here.parents[1]/'Source/OTGame/Private/Drive';head='// Generated by Tools/Routes/city.py. '
    data={k:chain(folder,k) for k in CHAINS};(folder/'geo/lines.json').write_text(json.dumps({k:['','',v[1]] for k,v in data.items()}))
    geo=[head+'N02-25 headings; heights fitted to GSI DEM10B.'];survey={};boards=[];at=BOARD
    for key in CHAINS:
        rows,parts=data[key];stops=[r[:3] for r in rows];spans=T.brunnels(parts,folder);tun=spans['tunnel']
        if key in('mo','cl'):tun=[]
        if key=='kt':tun=[s for s in tun if s[0]>59100]
        if key=='tz':tun=list(UNDER)
        if key=='ty':tun=UNDER+TOYO
        if key=='cc':tun=[s for s in tun if s[0]>53000]
        if key in BORES:
            own,more=BORES[key];tun=sorted(own+[t for t in tun if more and not any(t[0]<b+150 and t[1]>a-150 for a,b in own)])
        tun=[(a,b) for a,b in tun if not any(a<m+60 and b>m-300 for _,m,_ in stops) or b-a>900 or key in('tz','ty') or key in BORES]
        az=bearing(parts);z,side,raw,lost=heights(parts,folder/'gsi-dem',key,tun,spans['bridge']);n=stops[-1][1]//25+1
        worst=max(range(n-1),key=lambda i:abs(z[i+1]-z[i]))
        print(key,'samples',n,len(az),len(z),'missing',lost,'tunnels',len(tun),sum(b-a for a,b in tun),'steepest %.1f at %d'%(abs(z[worst+1]-z[worst])*40,worst*25))
        print('  ',' '.join(f'{r[0]}{z[min(n-1,r[1]//25)]:.0f}' for r in rows))
        legs=singles(tracks(parts),stops,tun,stops[-1][1])
        if key in('cc','cw','om','nb','yh','hc'):print('   single?',' '.join(f'{l[4]}:{l[2]:.2f}' for l in legs if l[2] is not None and l[2]>.3),'| hidden',[(l[0],l[1]) for l in legs if l[2] is None])
        if key=='cc':
            cnt=tracks(parts);print('   Fumonji',''.join(str(min(9,x)) for x in cnt[195200//25:201900//25]))
        survey[key]=dict(tunnels=tun,az=az,z=z,legs=legs)
        geo.append(f'inline constexpr SectionMark path_c_{key}[]={{')
        for i in range(0,n,8):geo.append('    '+''.join('{%d,%d,%d,%d},'%(round(az[k]*1000),round((z[k]-z[0])*1000),round(min(900,side[0][k]*10)),round(min(900,side[1][k]*10))) for k in range(i,min(n,i+8))))
        geo.append('};');survey[key]['board']=at;at+=FIRST.get(key,len(rows))
    late=at;at+=sum(len(data[k][0])-n for k,n in FIRST.items())
    print('boards',BOARD,'to',at-1,'late from',late)
    text=[head+'Limits and times are provisional.'];reg=[];pat=[];bore=[head+'Rail tags of OpenStreetMap (ODbL).'];parts_=[]
    shape=[head+'Metre and first station of each corridor on its chain.','struct CityPart {const char* chain;int metre,station,board,length;bool turned;const char* shapes;};','inline constexpr CityPart CityParts[]={']
    single=['// Single track, read off the mapped rails between stations.','struct CitySingle {int part,from,to;};','inline constexpr CitySingle CitySingles[]={']
    prof=['inline constexpr const SectionMark* CityPaths[]={']
    for no,c in enumerate(CUTS):
        key,enum,title,op,ch=c[:5];rows,_=data[ch];a,b=cut(rows,c);s,e=rows[a][1],rows[b][1];L=e-s;sv=survey[ch]
        bands=limits(sv['az'],ch,s,e);take=rows[a:b+1]
        if c[7]:
            take=[(n,L-m,r,q,k) for n,m,r,q,k in take[::-1]];ends=[x for x,_ in bands[1:]]+[L]
            bands=[(L-u,v) for (_,v),u in zip(bands[::-1],ends[::-1])]
        else:take=[(n,m-s,r,q,k) for n,m,r,q,k in take]
        stops=[r[:3] for r in take]
        if key in('kr','mr'):
            # Points at both ends of the shared section.
            for name in('田端','田町'):
                m=dict((n,m) for n,m,_ in stops)[name];lo,hi=(m-650,m-150) if name=='田端' else (m+250,m+750)
                def lim(x):return [v for u,v in bands if u<=x][-1]
                after=lim(hi);bands=[x for x in bands if not lo<=x[0]<=hi]+[(lo,45),(hi,after)];bands.sort()
        shapes=''.join(r[3] for r in take)
        if key=='kr':shapes=''.join('Q' if S('西日暮里 日暮里 鶯谷 上野 御徒町 秋葉原 神田 東京 有楽町 新橋 浜松町 田町 田端')&{r[0]} else q for r,q in zip(take,shapes))
        if key in ('tz','ty'):
            sides=dict.fromkeys('高田馬場 早稲田 竹橋 門前仲町 西葛西'.split(),'O')
            sides['茅場町']='I'
            sides['神楽坂']='L'  # eastbound platform on B2
            shapes=''.join(sides.get(row[0],form) for row,form in zip(take,shapes))
        if key=='mr':shapes=shapes.replace('Q','F')
        shapes=''.join('I' if r[0] in city_beside.OWN.get(ch,()) and q=='F' else q for r,q in zip(take,shapes))
        assert all(x[0]<y[0] for x,y in zip(bands,bands[1:])),bands
        text.append(f'inline constexpr Band {enum}Limits[]={{');text+=['    '+''.join('{%d,%d},'%x for x in bands[i:i+10]) for i in range(0,len(bands),10)]+['};']
        for tag,calls in [('',None)]+[(t,v) for (k,t),v in CALLS.items() if k==key]:
            assert calls is None or calls<={x[0] for x in stops},(key,tag,calls-{x[0] for x in stops})
            times=timetable(stops,bands,calls,tag in('azusa','superazusa','shinano'));name=enum+tag.capitalize()+'Stops'
            text.append(f'inline constexpr Stop {name}[]={{');text+=[f'    {{"{r}","{n}",{m},{x},{y}}},' for (n,m,r),(x,y) in zip(stops,times)]+['};']
            if tag:pat.append(f'    {{Route::{enum},"{tag}",{name}}},')
            print(key,title,tag or 'all',f'{L/1000} km',times[-1][0]//60,'min',len(bands),'bands')
        reg.append(f'    {{Route::{enum},"{key}","{title}","{op}",{enum}Stops,int(std::size({enum}Stops)),{enum}Limits,int(std::size({enum}Limits))}},')
        shape.append(f'    {{"{ch}",{s},{a},{sv["board"]},{L},{str(bool(c[7])).lower()},"{shapes}"}}, // {key}')
        prof.append(f'    path_c_{ch},')
        for u,v in sv['tunnels']:
            u,v=max(u,s),min(v,e)
            if v-u<75:continue
            lo,hi=(e-v,e-u) if c[7] else (u-s,v-s)
            j=max([i for i,r in enumerate(rows) if r[1]<=u+60] or [0]);pair=(rows[j][0],rows[min(j+1,len(rows)-1)][0])
            name=BORENAME[ch] if ch in BORENAME else '東西線のトンネル' if ch in('tz','ty') and u<40000 else NAMED[pair] if pair in NAMED and v-u>1500 else '・'.join(pair)+'間のトンネル'
            # Use the shared corridor coordinate, not the route-local origin.
            # Keep the existing ChuoEast naming on the overlapping express route.
            if ch=='cc' and pair==('甲斐大和','勝沼ぶどう郷') and v-u>1500:
                name='新深沢第二トンネル' if u<110500 else '新大日影第二トンネル'
            bore.append(f'    {{BranchRoute::{enum},{lo},{hi},"{name}"}},')
        # Northbound only: short underpass beyond Tabata. It falls below
        # the general 75 m threshold. Chainage estimated from the rail tile.
        if key=='ku' and not any(L-v<=58460<L-u for u,v in sv['tunnels'] if v-u>=75):
            bore.append('    {BranchRoute::KeihinNorth,58430,58494,"田端・上中里間のトンネル"},')
        where={r[0]:r[1] for r in rows[::-1]};where['普門寺']=FUMONJI
        if key=='nb':
            single.extend([f'    {{{no},0,1450}}, // 尻手から貨物線接続部まで', f'    {{{no},3700,4100}}, // 浜川崎の旅客線'])
        for u,v in (() if key=='nb' else SINGLE.get(ch,())):
            m,n,name=max(where[u],s),min(where[v],e),u+'-'+v
            if n>m:single.append(f'    {{{no},{m-s},{n-s}}}, // {name}')
    if out:
        write(out,geo+prof+['};'],text+['inline constexpr Pattern CityPatterns[]={',*pat,'};'],reg,shape+['};']+single+['};']+city_beside.emit(CUTS,data,cut),bore);return
    # Maibara to Ogaki: the last part of the Hamamatsu - Maibara corridor turned round.
    src=(d/'TokaidoStops.inl').read_text();trk=(d/'TokaidoTrack.inl').read_text()
    at=lambda n:[int(x) for x in re.search(n+r'\[\]=\{([\d,]+)\}',trk).group(1).split(',')]
    rows=[(n,int(m),k) for k,n,m in re.findall(r'\{"(\w+)","([^"]+)",(\d+),',src.split(' TokaidoNagoyaStops[]={')[1].split('};')[0])]
    a=[r[0] for r in rows].index('大垣');s,L=rows[a][1],rows[-1][1]-rows[a][1];first=at('TokaidoFirst')[2]+a
    band=[(int(x),int(y)) for x,y in re.findall(r'\{(\d+),(\d+)\}',src.split(' TokaidoNagoyaLimits[]={')[1].split('};')[0])]
    band=[(max(0,m-s),v) for (m,v),n in zip(band,[x for x,_ in band[1:]]+[s+L]) if n>s];ends=[x for x,_ in band[1:]]+[L]
    band=[(L-u,v) for (_,v),u in zip(band[::-1],ends[::-1])];stops=[(n,L-(m-s),k) for n,m,k in rows[a:][::-1]]
    text.append('inline constexpr Band OgakiUpLimits[]={');text+=['    '+''.join('{%d,%d},'%x for x in band[i:i+10]) for i in range(0,len(band),10)]+['};','inline constexpr Stop OgakiUpStops[]={']
    times=timetable(stops,band,None,False);text+=[f'    {{"{r}","{n}",{m},{x},{y}}},' for (n,m,r),(x,y) in zip(stops,times)]+['};']
    reg.append('    {Route::OgakiUp,"og","東海道線","jr_central",OgakiUpStops,int(std::size(OgakiUpStops)),OgakiUpLimits,int(std::size(OgakiUpLimits))},')
    letters=re.search(r'TokaidoShape\[\]="([^"]+)"',trk).group(1)[first:first+len(stops)][::-1]
    shape.append(f'    {{"ts",{at("TokaidoMetre")[2]+s},{first},{256+first},{L},true,"{letters}"}}, // og');prof.append('    path_ts,')
    for u,v,n in re.findall(r'TokaidoNagoya,(\d+),(\d+),"([^"]+)"',(d/'TokaidoTunnels.inl').read_text()):
        if int(v)>s:bore.append(f'    {{BranchRoute::OgakiUp,{L-(int(v)-s)},{L-max(0,int(u)-s)},"{n}"}},')
    print('og',L,times[-1][0]//60,'min',letters,[x[0] for x in stops])
    text+=['inline constexpr Pattern CityPatterns[]={',*pat,'};']
    write(d,geo+prof+['};'],text,reg,shape+['};','// Boards of the stations joined to the Keihin-Tohoku chain later.',f'inline constexpr int LateStation={FIRST["kt"]},LateBoard={late};']+single+['};']+city_beside.emit(CUTS,data,cut),bore)
def write(d,*bodies):
    for name,body in zip(('CityGeography','CityStops','CityCorridors','CityShapes','CityTunnels'),bodies):(d/(name+'.inl')).write_text('\n'.join(body)+'\n',encoding='utf8')
# Chain, from, to: whole legs between stations. Read off the mapped rails.
# Fumonji is a signal station between Chino and Kami-Suwa.
SINGLE={'cc':[('普門寺','岡谷'),('松本','田沢'),('明科','篠ノ井')],
        'cw':[('十二兼','倉本'),('原野','宮ノ越'),('奈良井','贄川')],
        'om':[('東青梅','奥多摩')],'nb':[('尻手','八丁畷')],'hc':[('茅ケ崎','橋本')]}
FUMONJI=198900
def corridors(data):
    """Surveyed pieces of every corridor in its own metres and direction."""
    out={}
    for c in CUTS:
        rows,parts=data[c[4]];a,b=cut(rows,c);s,e=rows[a][1],rows[b][1];mine=[]
        for m,n,p,q in parts:
            if n<=s or m>=e:continue
            f=max(0,(s-m)/(n-m));g=min(1,(e-m)/(n-m));mix=lambda t:[p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t]
            mine.append([max(m,s)-s,min(n,e)-s,mix(f),mix(g)])
        if c[7]:mine=[[e-s-n,e-s-m,q,p] for m,n,p,q in mine[::-1]]
        out[c[0]]=mine
    return out
def ogaki(d):
    """Maibara to Ogaki: every table of the other direction, turned round."""
    src=(d/'TokaidoStops.inl').read_text();s=int(re.search(r'"tm_ogaki","大垣",(\d+)',src.split(' TokaidoNagoyaStops[]={')[1]).group(1));e=188800
    turn=lambda m:e-m
    f=d/'GradeSites.inl';t=f.read_text();t=re.sub(r'^    \{"og",.*\n','',t,flags=re.M)
    rows=[(turn(int(m)),r) for m,r in re.findall(r'^    \{"tc",(\d+),(.*)$',t,re.M) if s<=int(m)<e]
    f.write_text(t.rstrip().removesuffix('};').rstrip()+'\n'+'\n'.join(f'    {{"og",{m},{r}' for m,r in sorted(rows))+'\n};\n');print('og grade sites',len(rows))
    f=d/'RoadCrossings.inl';t=f.read_text();t=re.sub(r'^    \{"og",.*\n','',t,flags=re.M)
    rows=[(turn(int(m)),r) for m,r in re.findall(r'^    \{"tc",(\d+)\.,(.*)$',t,re.M) if s<=int(m)<e]
    f.write_text(t.rstrip().removesuffix('};').rstrip()+'\n'+'\n'.join(f'    {{"og",{m}.,{r}' for m,r in sorted(rows))+'\n};\n');print('og road crossings',len(rows))
    f=d/'NavigationAxis.inl';t=f.read_text();head,rest=t.split('inline constexpr RasterEdge RasterSections[]={')
    knots=re.findall(r'^    \{([-\d.]+),([-\d.]+),([-\d.]+)\},$',head,re.M);edges=re.findall(r'\{"(\w+)",(\d+),(\d+)\}',rest)
    if not any(k=='og' for k,_,_ in edges):
        a,b=next((int(a),int(b)) for k,a,b in edges if k=='tc');k=[tuple(map(float,x)) for x in knots[a:b]];out=[]
        for (m,x,y),(n,u,v) in zip(k,k[1:]):
            if m<s<n:g=(s-m)/(n-m);out.append((s,x+(u-x)*g,y+(v-y)*g))
            if n>=s:out.append((n,u,v))
        out=[(max(0.,k[-1][0]-m),x,y) for m,x,y in out[::-1]]
        n=len(knots);rows=[f'    {{{m:.3f},{x:.4f},{y:.4f}}},' for m,x,y in out]
        f.write_text(head.rstrip().removesuffix('};').rstrip()+'\n'+'\n'.join(rows)+'\n};\ninline constexpr RasterEdge RasterSections[]={\n'+'\n'.join('    {"%s",%s,%s},'%x for x in edges)+f'\n    {{"og",{n},{n+len(rows)}}},\n}};\n');print('og axis',len(rows),out[0],out[-1])
def land(folder):
    d=here.parents[1]/'Source/OTGame/Private/Drive';data={k:chain(folder,k) for k in CHAINS}
    store=folder/'geo/lines.json';store.write_text(json.dumps({k:['','',v[1]] for k,v in data.items()}))
    os.environ['B']=str(folder);sys.argv=[sys.argv[0],'.']
    import land_append as L
    mark='    // Kanto and Chuo lines. See Tools/Routes/city.py.';old=re.sub(r'^    \{"og",.*\n','',(d/'GradeSites.inl').read_text(),flags=re.M)
    L.KEYS={k:(k,) for k in CHAINS};L.CUT={};out=L.land();geo=(d/'CityGeography.inl').read_text()
    for key in CHAINS:
        rel=[tuple(map(int,r)) for r in re.findall(r'\{-?\d+,-?\d+,(-?\d+),(-?\d+)\}',geo.split(f'path_c_{key}[]')[1].split('};')[0])]
        for i,s in enumerate(out[key]):
            t=list(s);m=i*25
            for k in range(4):
                if t[k]=='.':
                    high=max(rel[min(len(rel)-1,x)][k//2] for x in (i,i+1));j=k^1
                    t[k]='g' if high>70 else t[j] if t[j] in 'rcipg' else 'f'
            # Lines without a level crossing: all but one of the Yamanote's are gone too.
            if t[4]=='u' and (key in('kt','cl','tz','ty') or key=='cc' and m<42000 or key=='mo' and not 15000<m<16800):t[4]='.'
            if key in('tz','ty') and any(a<=m<b for a,b in UNDER+(TOYO if key=='ty' else [])):t[4]='.'
            # Viaducts the map does not tag: Minami-Sunamachi to Nishi-Funabashi, and the end of the Toyo line.
            elif t[4] not in 'w' and (key in('tz','ty') and 27600<=m<39700 or key=='ty' and 51100<=m<55200):t[4]='v'
            out[key][i]=''.join(t)
    shapes=corridors(data);cut_={}
    for c in CUTS:
        rows,_=data[c[4]];a,b=cut(rows,c);part=out[c[4]][rows[a][1]//25:rows[b][1]//25]
        cut_[c[0]]=[x[2:4]+x[:2]+x[4] for x in part[::-1]] if c[7] else part
    L.lines.clear();L.lines.update({k:['','',v] for k,v in shapes.items()});store.write_text(json.dumps(L.lines))
    L.KEYS={k:(k,) for k in shapes};L.grades(cut_)
    new=(d/'GradeSites.inl').read_text().split('    // Later corridors. See Tools/Routes/land_append.py.')[1]
    (d/'GradeSites.inl').write_text(old.split(mark)[0].rstrip().removesuffix('};').rstrip()+'\n'+mark+'\n'+new.rsplit('};',1)[0].strip('\n')+'\n};\n')
    L.emit('CityLand',CHAINS,out,['inline constexpr Surrounding CityCover[]={',*[f'    {{"{k}",cover_{k},{len(out[k])}}},' for k in CHAINS],'};'])
    ogaki(d)
if __name__=='__main__' and '--land' in sys.argv:land(Path(sys.argv[1]).resolve())
elif __name__=='__main__' and '--ogaki' in sys.argv:ogaki(here.parents[1]/'Source/OTGame/Private/Drive')
elif __name__=='__main__':main(Path(sys.argv[1]).resolve())
