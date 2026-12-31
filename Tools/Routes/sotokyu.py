"""Sotetsu - Tokyu / JR through lines: four corridors on surveyed N02-25 track.

trace-so.json holds shortest rail paths between station centres. Pieces are
joined per working, so every corridor owns one continuous polyline. Distances
are commercial kilometres. Limits follow curve radius under a line maximum;
running times come from those limits and are not a published timetable.
"""
import json,math,sys
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from branch_path import bearing,smooth
from shinetsu import dist

KANJI='''海老名 ebina|かしわ台 kashiwadai|さがみ野 sagamino|相模大塚 sagamiotsuka|大和 yamato|瀬谷 seya|三ツ境 mitsukyo|希望ケ丘 kibogaoka|二俣川 futamatagawa|鶴ケ峰 tsurugamine|西谷 nishiya|羽沢横浜国大 hazawa|新横浜 shinyokohama|新綱島 shintsunashima|日吉 hiyoshi|元住吉 motosumiyoshi|武蔵小杉 musashikosugi|新丸子 shimmaruko|多摩川 tamagawa|田園調布 denenchofu|自由が丘 jiyugaoka|都立大学 toritsudaigaku|学芸大学 gakugeidaigaku|祐天寺 yutenji|中目黒 nakameguro|代官山 daikanyama|渋谷 shibuya|明治神宮前＜原宿＞ meijijingumae|北参道 kitasando|新宿三丁目 shinjukusanchome|東新宿 higashishinjuku|西早稲田 nishiwaseda|雑司が谷 zoshigaya|池袋 ikebukuro|要町 kanamecho|千川 senkawa|小竹向原 kotakemukaihara|氷川台 hikawadai|平和台 heiwadai|地下鉄赤塚 akatsuka|地下鉄成増 narimasu|和光市 wakoshi|朝霞 asaka|朝霞台 asakadai|志木 shiki|柳瀬川 yanasegawa|みずほ台 mizuhodai|鶴瀬 tsuruse|ふじみ野 fujimino|上福岡 kamifukuoka|新河岸 shingashi|川越 kawagoe|川越市 kawagoeshi|霞ケ関 kasumigaseki|鶴ケ島 tsurugashima|若葉 wakaba|坂戸 sakado|北坂戸 kitasakado|高坂 takasaka|東松山 higashimatsuyama|森林公園 shinrinkoen|つきのわ tsukinowa|武蔵嵐山 ranzan|小川町 ogawamachi|湘南台 shonandai|ゆめが丘 yumegaoka|いずみ中央 izumichuo|いずみ野 izumino|弥生台 yayoidai|緑園都市 ryokuentoshi|南万騎が原 minamimakigahara|西大井 nishioi|大崎 osaki|恵比寿 ebisu|新宿 shinjuku|板橋 itabashi|十条 jujo|赤羽 akabane|北赤羽 kitaakabane|浮間舟渡 ukima|戸田公園 todakoen|戸田 toda|北戸田 kitatoda|武蔵浦和 musashiurawa|中浦和 nakaurawa|南与野 minamiyono|与野本町 yonohommachi|北与野 kitayono|大宮 omiya|日進 nisshin|西大宮 nishiomiya|指扇 sashiogi|南古谷 minamifuruya'''
IDS=dict(x.split() for x in KANJI.split('|'))
# Calls. Through trains call everywhere on Sotetsu, run as an express on the
# Toyoko and Fukutoshin lines, and as a rapid beyond Omiya on the JR side.
TOKYU=set('日吉 武蔵小杉 田園調布 自由が丘 学芸大学 中目黒 渋谷 明治神宮前＜原宿＞ 新宿三丁目 池袋 小竹向原 和光市 朝霞台 志木 ふじみ野 川越 川越市'.split())
JR=set('武蔵小杉 西大井 大崎 恵比寿 渋谷 新宿 池袋 板橋 十条 赤羽 武蔵浦和 中浦和 南与野 与野本町 北与野 大宮'.split())
EB=['SM','SN','TN','TY','FK','TJ'];JB=['SN1','JK','SK','KG']
CUTS=[('eo','EbinaOgawa','相鉄・東急直通線','海老名','小川町',['SM','SN','TN','TY','FK','TJ'],TOKYU,'日吉'),
      ('yo','ShonanOgawa','いずみ野線・東急直通線','湘南台','小川町',['IZ','SM2','SN','TN','TY','FK','TJ'],TOKYU,'日吉'),
      ('ek','EbinaKawagoe','相鉄・JR直通線','海老名','川越',['SM','SN1','JK','SK','KG'],JR,'武蔵小杉'),
      ('yk','ShonanKawagoe','いずみ野線・JR直通線','湘南台','川越',['IZ','SM2','SN1','JK','SK','KG'],JR,'武蔵小杉')]
TOP=dict(SM=100,SM2=100,IZ=100,SN=100,SN1=100,TN=80,TY=110,FK=80,TJ=105,JK=110,SK=100,KG=95)
# Rail height, rounded metres above sea level by station, from published
# ground levels and station depths. Replaced once a DEM survey is available.
LEVEL=dict(ebina=20,kashiwadai=48,sagamino=62,sagamiotsuka=64,yamato=44,seya=57,mitsukyo=73,kibogaoka=56,futamatagawa=50,tsurugamine=34,nishiya=26,hazawa=18,shinyokohama=-20,shintsunashima=-28,hiyoshi=24,motosumiyoshi=17,musashikosugi=16,shimmaruko=15,tamagawa=18,denenchofu=24,jiyugaoka=33,toritsudaigaku=34,gakugeidaigaku=38,yutenji=34,nakameguro=17,daikanyama=22,shibuya=-9,meijijingumae=6,kitasando=8,shinjukusanchome=17,higashishinjuku=-8,nishiwaseda=-1,zoshigaya=-3,ikebukuro=16,kanamecho=18,senkawa=20,kotakemukaihara=22,hikawadai=16,heiwadai=20,akatsuka=24,narimasu=18,wakoshi=36,asaka=32,asakadai=20,shiki=12,yanasegawa=14,mizuhodai=22,tsuruse=22,fujimino=20,kamifukuoka=18,shingashi=17,kawagoe=18,kawagoeshi=17,kasumigaseki=25,tsurugashima=36,wakaba=37,sakado=32,kitasakado=26,takasaka=32,higashimatsuyama=32,shinrinkoen=36,tsukinowa=54,ranzan=60,ogawamachi=88,shonandai=24,yumegaoka=32,izumichuo=32,izumino=50,yayoidai=62,ryokuentoshi=50,minamimakigahara=58,nishioi=16,osaki=7,ebisu=16,shinjuku=38,itabashi=24,jujo=23,akabane=16,kitaakabane=14,ukima=14,todakoen=13,toda=13,kitatoda=13,musashiurawa=14,nakaurawa=15,minamiyono=17,yonohommachi=18,kitayono=18,omiya=-2,nisshin=16,nishiomiya=16,sashiogi=14,minamifuruya=9)
LEVEL_JR=dict(musashikosugi=9,shibuya=17,ikebukuro=30)
# Covered sections between station pairs: (from,to,start fraction,end fraction).
BORES=[('湘南台','ゆめが丘',-.2,.6,'湘南台駅付近のトンネル'),('いずみ野','弥生台',.2,.75,'弥生台付近のトンネル'),
       ('弥生台','緑園都市',.022,.105,'弥生台付近のトンネル'),('弥生台','緑園都市',.44,.8,'緑園都市付近のトンネル'),
       ('緑園都市','南万騎が原',.093,.84,'南万騎が原付近のトンネル'),('南万騎が原','二俣川',.24,.35,'二俣川付近のトンネル'),
       ('相模大塚','大和',.788,1,'大和トンネル'),('大和','瀬谷',0,.342,'大和トンネル'),
       ('西谷','羽沢横浜国大',.10,1,'西谷トンネル'),('羽沢横浜国大','新横浜',0,.015,'羽沢横浜国大駅'),('羽沢横浜国大','新横浜',.035,1,'羽沢トンネル'),('新横浜','日吉',0,.943,'新横浜トンネル・綱島トンネル'),
       # Read off cab videos: Hiyoshi lies under a deck, Den-en-chofu underground.
       ('新綱島','日吉',.902,1,'日吉駅'),('日吉','元住吉',0,.017,'日吉駅'),
       ('多摩川','田園調布',.44,1,'田園調布トンネル'),('田園調布','自由が丘',0,.06,'田園調布トンネル'),('中目黒','代官山',.5,.73,'代官山付近のトンネル'),
       ('代官山','渋谷',.073,1,'渋谷トンネル'),('渋谷','和光市',0,.936,'副都心線・有楽町線のトンネル'),
       ('羽沢横浜国大','武蔵小杉',0,.0038,'羽沢横浜国大駅'),
       ('羽沢横浜国大','武蔵小杉',.095,.447,'横浜羽沢付近のトンネル'),
       ('赤羽','北赤羽',.48,.735,'赤羽台トンネル'),('北与野','大宮',.75,1,'大宮駅の地下ホーム'),('大宮','日進',0,.31,'大宮駅の地下ホーム')]

# Platform layouts. Simplified and partly inferred; F is two islands with four
# roads, I one island, O two side platforms, T two islands with three roads.
# The Kawagoe line is single beyond Nisshin, the Tojo line near Ogawamachi.
FORM=dict(kashiwadai='F',sagamino='O',mitsukyo='O',kibogaoka='O',tsurugamine='O',hazawa='O',shinyokohama='T',toritsudaigaku='O',yutenji='O',daikanyama='O',kitasando='I',yanasegawa='O',izumichuo='I',yayoidai='O',ryokuentoshi='O',minamimakigahara='O',nishioi='O',jujo='O',nisshin='O',nishiomiya='O',sashiogi='O',minamifuruya='O',tsukinowa='O',kasumigaseki='O')
for k in 'seya futamatagawa nishiya hiyoshi motosumiyoshi musashikosugi shimmaruko tamagawa denenchofu jiyugaoka nakameguro shibuya kotakemukaihara wakoshi asaka asakadai shiki kamifukuoka kawagoe kawagoeshi sakado shinrinkoen ogawamachi izumino osaki ebisu shinjuku akabane todakoen musashiurawa minamiyono omiya'.split():FORM[k]='F'
def despike(p):
    q=[]
    for x in p:
        if q and dist(q[-1],x)<.05:continue
        q.append(x)
        while len(q)>2:
            a,b,c=q[-3:];u=((b[0]-a[0])*.81,b[1]-a[1]);v=((c[0]-b[0])*.81,c[1]-b[1])
            n=math.hypot(*u)*math.hypot(*v)
            if n==0 or (u[0]*v[0]+u[1]*v[1])/n<-.5:q.pop(-2)
            else:break
    return q
def pick(trace,cut):
    legs=[]
    for code in cut[5]:
        base={'SM2':'SM','SN1':'SN'}.get(code,code)
        rows=[dict(l,code=code) for l in trace if l['line']==base]
        if code=='SM2':rows=[l for l in rows if l['a'] in('二俣川','鶴ケ峰')]
        if code=='SN1':rows=rows[:1]
        legs+=rows
    return legs
def join(legs):
    """Whole polyline first, spurs removed, then stations on their kilometres."""
    line=[]
    for l in legs:line+=[tuple(p) for p in l['pts']]
    line=despike(line)
    run=[0.]
    for a,b in zip(line,line[1:]):run.append(run[-1]+dist(a,b))
    marks=[(legs[0]['a'],0,0.)];m=0;at=0
    for l in legs:
        m+=l['m1']-l['m0'];end=l['pts'][-1]
        # A station lies near its commercial distance after the last one.
        want=marks[-1][2]+(l['m1']-l['m0'])
        near=min(range(at+1,len(line)),key=lambda i:dist(line[i],end)+.12*abs(run[i]-want))
        if l is legs[-1]:near=len(line)-1
        assert dist(line[near],end)<260,(l['b'],round(dist(line[near],end)))
        marks.append((l['b'],m,run[near]));at=near
    parts=[];j=0
    for i in range(len(line)-1):
        while j+2<len(marks) and run[i]>=marks[j+1][2]-1e-6:j+=1
        a,b=marks[j],marks[j+1];r=(b[1]-a[1])/(b[2]-a[2])
        parts.append([a[1]+(run[i]-a[2])*r,a[1]+(run[i+1]-a[2])*r,line[i],line[i+1]])
    for i in range(1,len(parts)):parts[i][0]=parts[i-1][1]
    stretch=[(b[1]-a[1])/(b[2]-a[2]) for a,b in zip(marks,marks[1:])]
    return [(n,m) for n,m,_ in marks],[tuple(p) for p in parts],min(stretch),max(stretch)
def limits(az,legs,length):
    top=[];m=0
    for l in legs:
        k=(l['m1']-l['m0']);top.append((m,m+k,TOP[l['code']]));m+=k
    def cap(x):return next((v for a,b,v in top if x<b),top[-1][2])
    want=[]
    for i in range(length//25):
        lo,hi=max(0,i-2),min(len(az)-1,i+2)
        turn=abs(math.radians(az[hi]-az[lo]))/((hi-lo)*25)
        v=min(cap(i*25),3.9*math.sqrt(1/turn) if turn>1e-6 else 999)
        want.append(max(40,int(v/5)*5))
    n=20;out=[]
    blocks=[(j*25,sorted(want[j:j+n])[max(0,len(want[j:j+n])//8)]) for j in range(0,len(want),n)]
    blocks[0]=(0,45);blocks=[b for b in blocks if b[0]<length-450]+[(length-450,45)]
    for m,v in blocks:
        if not out or out[-1][1]!=v:out.append((m,v))
    return out
def timetable(stops,bands,calls,first):
    def limit(m):return next(v for a,v in reversed(bands) if m>=a)
    t=prev=0;rows=[];fast=False
    for i,(name,m) in enumerate(stops):
        if i==0:rows.append((name,m,0,0));continue
        fast|=name==first
        call=not fast or name in calls or m>=stops[-1][1]-(34000 if calls is TOKYU else 17000)
        t+=sum(25/(limit(x)/3.6*.86) for x in range(prev,m,25));prev=m
        if not call:rows.append((name,m,-1,-1));continue
        t+=30;arrive=math.ceil(t/15)*15
        dwell=0 if i+1==len(stops) else 120 if name in('西谷','新横浜','羽沢横浜国大','大宮') else 45 if name in('渋谷','池袋','新宿','和光市','日吉','二俣川','大和') else 30
        t=arrive+dwell;rows.append((name,m,arrive,t))
    return rows
def levels(stops,n,jr):
    ys=[(LEVEL_JR.get(IDS[k]) if jr and IDS[k] in LEVEL_JR else LEVEL[IDS[k]]) for k,_ in stops];xs=[m for _,m in stops]
    out=[];j=0
    for i in range(n):
        m=i*25
        while j+2<len(xs) and m>xs[j+1]:j+=1
        t=min(1,max(0,(m-xs[j])/(xs[j+1]-xs[j])))
        # Level through the platforms, one even grade between them.
        lead=min(.3,250/(xs[j+1]-xs[j]));t=min(1,max(0,(t-lead)/(1-2*lead)))
        out.append(ys[j]+(ys[j+1]-ys[j])*t)
    out=smooth(out,8);out=[v-out[0] for v in out]
    steep=max(abs(b-a) for a,b in zip(out,out[1:]))/25*1000
    assert steep<40,steep
    return out,steep
def relief(parts,n,cache):
    # Side hills only: rail heights stay with the station levels, most of the line being underground or raised.
    from dem_profile import sections
    rows,lost=sections(parts,cache);out=[]
    for cols in((0,1,2),(4,5,6)):
        v=[]
        for r in rows:
            z=[r[c] for c in cols if r[c] is not None];v.append(max(0.,max(z)-r[3]) if z and r[3] is not None else 0.)
        v=smooth(v,3);out.append((v+[0.]*n)[:n])
    return out,len(lost)
def cover(stops,length):
    out=[]
    pos=dict(stops)
    outer=pos.get('坂戸',pos.get('大宮',length))
    for i in range(math.ceil(length/25)):
        m=i*25+12;near=min(abs(m-x) for _,x in stops);h=(i//5*7919)%11;g=(i//7*104729)%13
        def side(k,f):
            core=any(a in pos and b in pos and pos[a]-900<m<pos[b]+900 for a,b in(('大崎','板橋'),('中目黒','中目黒'),('武蔵小杉','武蔵小杉'),('大宮','大宮'),('大和','大和'),('海老名','海老名')))
            if core:return 'c' if (h+k)%11<7 else 'r'
            if near<260:return 'c' if h<5 else 'r'
            if m<outer:return 'g' if (g+k)%13<1 else 'r'
            if near<900 and not f:return 'r'
            return 'r' if (h+k)%11<4 else 'g' if (g+k)%13<4 else 'f'
        out.append(side(0,0)+side(3,1)+side(5,0)+side(8,1)+'.')
    return out
def main(folder):
    trace=json.loads((folder/'trace-so.json').read_text())
    text=['// Generated by Tools/Routes/sotokyu.py. Limits and times are provisional.'];reg=[];geo=['// Generated by Tools/Routes/sotokyu.py. N02-25 headings; rounded station levels, GSI DEM10B relief.']
    land=['// Generated by Tools/Routes/sotokyu.py. Provisional classes by region.'];tunnels=['// Approximate covered sections between stations.'];out={}
    track=['// Generated by Tools/Routes/sotokyu.py. Sign numbers follow KANJI order.'];table=[];covers=[];order=list(IDS)
    for cut in CUTS:
        key,enum,title,a,b,_,calls,first=cut
        legs=pick(trace,cut);stops,parts,lo,hi=join(legs);length=stops[-1][1]
        assert stops[0][0]==a and stops[-1][0]==b
        az=bearing(parts);n=len(az);z,steep=levels(stops,n,calls is JR);side,lost=relief(parts,n,folder/'gsi-dem') if (folder/'gsi-dem').exists() else ([[0.]*n]*2,0);print(key,'relief to',round(max(map(max,side))),'m, missing tiles',lost);bands=limits(az,legs,length);rows=timetable(stops,bands,calls,first)
        text.append(f'inline constexpr Stop {enum}Stops[]={{')
        text+=[f'    {{"sk_{IDS[k]}","{k}",{m},{x},{y}}},' for k,m,x,y in rows]+['};',f'inline constexpr Band {enum}Limits[]={{']
        text+=['    '+''.join('{%d,%d},'%x for x in bands[i:i+8]) for i in range(0,len(bands),8)]+['};']
        reg.append(f'    {{Route::{enum},"{key}","{title}","sotetsu",{enum}Stops,int(std::size({enum}Stops)),{enum}Limits,int(std::size({enum}Limits))}},')
        geo.append(f'inline constexpr SectionMark path_{key}[]={{')
        for i in range(0,n,6):geo.append('    '+''.join('{%d,%d,%d,%d},'%(round(az[k]*1000),round(z[k]*1000),round(side[0][k]*10),round(side[1][k]*10)) for k in range(i,min(n,i+6))))
        geo.append('};');table.append(f'    {{"{key}",path_{key},int(std::size(path_{key}))}},')
        track.append(f'inline constexpr int Board_{key}[]={{'+','.join(str(160+order.index(k)) for k,*_ in rows)+'};')
        track.append(f'inline constexpr char Shape_{key}[]="'+''.join(FORM.get(IDS[k],'I') for k,*_ in rows)+'";')
        end=dict(stops)['日進' if calls is JR else '武蔵嵐山']+(150 if calls is JR else 2600)
        track.append(f'inline constexpr int Single_{key}={end};')
        c=cover(stops,length)
        land+=[f'inline constexpr char cover_{key}[]=',*['    "'+''.join(c[j:j+22])+'"' for j in range(0,len(c),22)],';']
        covers.append(f'    {{"{key}",cover_{key},{len(c)}}},')
        pos=dict(stops);spans=[]
        for f,t,u,v,name in BORES:
            if f in pos and t in pos and pos[f]<pos[t]:
                if f=='羽沢横浜国大' and t=='武蔵小杉' and calls is not JR:continue
                d=pos[t]-pos[f];spans.append((round(pos[f]+u*d),round(pos[f]+v*d),name))
        tunnels+=[f'    {{BranchRoute::{enum},{u},{v},"{name}"}},' for u,v,name in spans]
        out[key]=(a,b,[[x,y,p,q] for x,y,p,q in parts])
        kink=max(abs((q-p+180)%360-180) for p,q in zip(az,az[1:]))
        print(key,title,len(stops),'stops',length/1000,'km',rows[-1][2]//60,'min; stretch %.2f-%.2f; steepest %.0f permil; largest bend %.1f deg/25 m'%(lo,hi,steep,kink),len(spans),'bores')
    geo+=['inline constexpr TrackProfile SotokyuProfiles[]={',*table,'};']
    land+=['inline constexpr Surrounding SotokyuCover[]={',*covers,'};']
    d=here.parents[1]/'Source/OTGame/Private/Drive'
    for name,rows in(('SotokyuStops',text),('SotokyuCorridors',reg),('SotokyuGeography',geo),('SotokyuLand',land),('SotokyuTunnels',tunnels),('SotokyuTrack',track)):
        (d/(name+'.inl')).write_text('\n'.join(rows)+'\n',encoding='utf8')
    (folder/'corridors-so.json').write_text(json.dumps(out,ensure_ascii=False))
if __name__=='__main__':main(Path(sys.argv[1]))
