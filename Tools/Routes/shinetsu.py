"""Ueno - Naoetsu: one surveyed chain from N02-25, cut into five corridors.

trace.json comes from shortest paths between station centres on the N02 rail
sections. Yokokawa - Karuizawa closed in 1997 and is absent there: supply
usui.json ([[lon,lat],...]) from N05 or the control points below are used.
Station distances are commercial kilometres; limits follow curve radius under
the published line maximum, and running times are derived from those limits.
"""
import json,math,sys
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here))
from branch_path import bearing,smooth,limit

IDS=dict(zip('上野 尾久 赤羽 浦和 さいたま新都心 大宮 宮原 上尾 北上尾 桶川 北本 鴻巣 北鴻巣 吹上 行田 熊谷 籠原 深谷 岡部 本庄 神保原 新町 倉賀野 高崎 北高崎 群馬八幡 安中 磯部 松井田 西松井田 横川 軽井沢 中軽井沢 信濃追分 御代田 平原 小諸 滋野 田中 大屋 信濃国分寺 上田 西上田 テクノさかき 坂城 戸倉 千曲 屋代 屋代高校前 篠ノ井 今井 川中島 安茂里 長野 北長野 三才 豊野 牟礼 古間 黒姫 妙高高原 関山 二本木 新井 北新井 上越妙高 南高田 高田 春日山 直江津'.split(),
 'ueno oku akabane urawa shintoshin omiya miyahara ageo kitaageo okegawa kitamoto konosu kitakonosu fukiage gyoda kumagaya kagohara fukaya okabe honjo jimbohara shimmachi kuragano takasaki kitatakasaki gummayawata annaka isobe matsuida nishimatsuida yokokawa karuizawa nakakaruizawa shinanooiwake miyota hirahara komoro shigeno tanaka oya shinanokokubunji ueda nishiueda technosakaki sakaki togura chikuma yashiro yashirokokomae shinonoi imai kawanakajima amori nagano kitanagano sansai toyono mure furuma kurohime myokokogen sekiyama nihongi arai kitaarai joetsumyoko minamitakada takada kasugayama naoetsu'.split()))
EXPRESS=set('上野 赤羽 大宮 熊谷 高崎 横川 軽井沢 小諸 上田 戸倉 篠ノ井 長野 黒姫 妙高高原 新井 高田 直江津'.split())
CUTS=[('tk','Takasaki','高崎線','上野','高崎','jr_east'),('su','Usui','信越本線','高崎','軽井沢','jr_east'),
      ('sn','Shinano','信越本線（しなの鉄道線）','軽井沢','長野','shinano_railway'),
      ('my','Myoko','信越本線（えちごトキめき鉄道線）','長野','直江津','echigo_tokimeki'),
      ('st','Shinetsu','信越本線','上野','直江津','jr_east')]
USUI=[(138.7398,36.3357),(138.7330,36.3366),(138.7240,36.3392),(138.7150,36.3440),(138.7060,36.3478),(138.6990,36.3500),
      (138.6920,36.3535),(138.6850,36.3552),(138.6770,36.3560),(138.6690,36.3540),(138.6600,36.3515),(138.6510,36.3480),(138.6430,36.3455),(138.6352,36.3427)]
# Rounded station elevations, metres. Only used until relief-se.csv exists
# (GSI DEM cross-sections from branch_survey.py); not surveyed rail heights.
METRES=dict(zip(IDS,(6,8,10,15,12,15,16,16,17,18,20,18,17,17,18,27,42,40,52,56,62,72,85,97,104,123,143,211,274,290,387,939,935,955,818,737,663,541,517,479,460,447,420,405,398,377,368,361,360,356,354,355,357,361,345,338,335,488,611,672,510,338,194,65,48,32,20,19,7,5)))
# Hills are only pierced where the line really has tunnels: the Usui Pass,
# Mure - Furuma and Myokokogen - Sekiyama. Elsewhere the rails follow the ground.
# Usui Pass, metres from Yokokawa. Fitted to a cab video of train 3003M (1997),
# whose captions time every tunnel, at the steady 40 km/h of the upper section.
# The numbers are the real ones of the down line; lengths are within some 50 m.
USUI_BORES=[(2930,3040),(3480,4650),(4750,5930),(6270,6375),(6405,6605),(6635,6825),(6860,7115),(7150,7355),(7390,7800),
            (7835,8120),(8155,8450),(8485,8695),(8730,8935),(8970,9150),(9190,9310),(9345,9565),(9600,9900),(9935,10290)]
ZONES=[(129500,142200),(230000,234000),(254000,260000)]
def relief(parts,cache):
    from dem_profile import sections,profile
    rows,lost=sections(parts,cache);n=len(rows)
    inside=[any(a<=i*25<=b for a,b in ZONES) for i in range(n)]
    level,side,bores=profile(rows,[.0667 if 129500<i*25<143000 else .026 for i in range(n)],[14 if k else 3 for k in inside])
    bores=[(a,b) for a,b in bores if any(u<=a and b<=v for u,v in ZONES)]
    bores=[(131100+a,131100+b) for a,b in USUI_BORES]+[b for b in bores if b[0]>143000]
    print('DEM sections',n,'missing tiles',len(lost),'tunnels',len(bores),sum(b-a for a,b in bores),'m')
    return level,side,bores
def geography(parts,stations,folder):
    az=bearing(parts);n=len(az);xs=[m for _,m in stations];ys=[METRES[k] for k,_ in stations]
    z=[];j=0
    for i in range(n):
        m=i*25
        while j+2<len(xs) and m>xs[j+1]:j+=1
        z.append(ys[j]+(ys[j+1]-ys[j])*(m-xs[j])/(xs[j+1]-xs[j]))
    z=smooth(z,14);side=[[0.]*n]*2;bores=[]
    cache=folder/'gsi-dem'
    if cache.exists():
        z,side,bores=relief(parts,cache)
        worst=max((abs(z[min(n-1,m//25)]-METRES[k]),k) for k,m in stations);print('largest station difference',worst)
        assert len(z)>=n and worst[0]<45
    z=[v-z[0] for v in z][:n]
    assert max(abs(b-a) for a,b in zip(z,z[1:]))<1.71
    at=dict(stations);tunnels=['// Tunnel spans inferred from GSI DEM10B along N02-25; not surveyed portals.']
    for key,enum,title,a,b,operator in CUTS:
        for u,v in bores:
            u,v=max(u,at[a]+60),min(v,at[b]-60)
            name=next(('碓氷峠 第%dトンネル'%(k+1) for k,(x,_) in enumerate(USUI_BORES) if abs(u-(131100+x))<1),None)
            if v-u>=60:tunnels.append('    {BranchRoute::%s,%d,%d,"%s"},'%(enum,u-at[a],v-at[a],name if name else '牟礼・古間間のトンネル' if u<240000 else '妙高高原・関山間のトンネル'))
    (here.parents[1]/'Source/OTGame/Private/Drive/ShinetsuTunnels.inl').write_text('\n'.join(tunnels)+'\n',encoding='utf8')
    out=['// Generated by Tools/Routes/shinetsu.py. N02-25 headings; levels are',
         '// fitted to GSI DEM10B sections (dem_profile.py), or station heights without them.',
         'inline constexpr SectionMark path_st[]={']
    for i in range(0,n,6):out.append('    '+''.join('{%d,%d,%d,%d},'%(round(az[k]*1000),round(z[k]*1000),round(side[0][k]*10),round(side[1][k]*10)) for k in range(i,min(n,i+6))))
    return out+['};']
def cover(stations,total):
    """Plausible land classes by region. Replaced by branch_land.py output."""
    out=[]
    for i in range(math.ceil(total/25)):
        m=i*25+12;near=min(abs(m-x) for _,x in stations);h=(i//5*7919)%11;g=(i//7*104729)%13
        def side(k,f):
            if m<27500:return 'c' if near<350 and not f else 'r'
            if m<101500:reach,wild=1500,'f'
            elif m<129500:reach,wild=700,'f'
            elif m<143000:reach,wild=250,'g'
            elif m<218500:reach,wild=1000,'f'
            elif m<266000:reach,wild=350,'g'
            else:reach,wild=900,'f'
            if near<reach*(.6 if f else 1):return 'c' if near<120 and h<4 else 'r'
            if wild=='f' and (h+k)%11<2:return 'r'
            if wild=='f' and (g+k)%13<2:return 'g'
            return 'g' if wild=='g' and (g+k)%13<11 else 'f'
        out.append(side(0,0)+side(3,1)+side(5,0)+side(8,1)+'.')
    return ['// Generated by Tools/Routes/shinetsu.py. Provisional classes by region.',
            'inline constexpr char cover_st[]=',*['    "'+''.join(out[j:j+22])+'"' for j in range(0,len(out),22)],';',
            f'inline constexpr Surrounding ShinetsuCover{{"st",cover_st,{len(out)}}};']
def dist(a,b):
    k=math.cos(math.radians((a[1]+b[1])/2));return 111195*math.hypot((a[0]-b[0])*k,a[1]-b[1])
def top(m):
    if m<26700:return 100
    if m<101400:return 120
    if m<131100:return 100
    if m<133200:return 60      # EF63 pushing, Yokokawa - Maruyama
    if m<142800:return 40      # and up the steep part to Karuizawa
    if m<207900:return 85
    if m<217200:return 110
    return 85 if m<254500 else 95
def chain(trace,folder):
    parts=[];usui=folder/'usui.json'
    legs=[]
    for l in trace:
        if l['a']=='さいたま新都心':l=dict(l,pts=[l['pts'][0],None])
        if l['a']=='軽井沢':
            u=json.loads(usui.read_text()) if usui.exists() else USUI
            legs.append(dict(a='横川',b='軽井沢',m0=131100,m1=142800,pts=[legs[-1]['pts'][-1],*u[1:-1],l['pts'][0]]))
        legs.append(l)
    for i,l in enumerate(legs):
        if l['pts'][-1] is None:l['pts'][-1]=legs[i+1]['pts'][0]
        if i and dist(legs[i-1]['pts'][-1],l['pts'][0])>.01:l['pts']=[legs[i-1]['pts'][-1],*l['pts'][1:]]
        pts=[l['pts'][0]]
        for p in l['pts'][1:]:
            if dist(pts[-1],p)>.02:pts.append(p)
        pts[-1]=l['pts'][-1]
        run=[0.]
        for a,b in zip(pts,pts[1:]):run.append(run[-1]+dist(a,b))
        r=(l['m1']-l['m0'])/run[-1];m=[l['m0']+x*r for x in run];m[-1]=float(l['m1'])
        parts.extend([a,b,p,q] for a,b,p,q in zip(m,m[1:],pts,pts[1:]))
    return legs,parts
def limits(parts,a,b):
    # Radius from the smoothed heading over 100 m; a band is at least 600 m.
    az=bearing(parts);out=[]
    want=[]
    for i in range(a//25,b//25):
        lo,hi=max(0,i-2),min(len(az)-1,i+2)
        turn=abs(math.radians(az[hi]-az[lo]))/((hi-lo)*25)
        v=min(top(i*25),3.9*math.sqrt(1/turn) if turn>1e-6 else 999)
        want.append(max(min(45,top(i*25)),int(v/5)*5))
    n=24;blocks=[(j*25,sorted(want[j:j+n])[max(0,len(want[j:j+n])//8)]) for j in range(0,len(want),n)]
    blocks[0]=(0,45);blocks.append(((len(want)*25)-450,45))
    for m,v in blocks:
        if out and out[-1][1]==v:continue
        if out and m<=out[-1][0]:continue
        out.append((m,v))
    return out
def timetable(stops,bands,length,express):
    def limit(m):
        v=bands[0][1]
        for a,k in bands:
            if m>=a:v=k
        return v
    t=0;rows=[];prev=0
    for i,(name,m) in enumerate(stops):
        if i==0:rows.append((name,m,0,0));continue
        call=not express or name in EXPRESS
        t+=sum(25/(limit(x)/3.6*(.95 if limit(x)<=40 else .84)) for x in range(prev,m,25));prev=m
        if not call:rows.append((name,m,-1,-1));continue
        t+=34;arrive=math.ceil(t/15)*15
        dwell=0 if m==length else 300 if name in('横川','軽井沢') and express else 120 if name in('大宮','熊谷','高崎','篠ノ井','長野') else 30
        t=arrive+dwell;rows.append((name,m,arrive,t))
    return rows
def main(folder):
    legs,parts=chain(json.loads((folder/'trace.json').read_text()),folder)
    all_=[(legs[0]['a'],0)]+[(l['b'],l['m1']) for l in legs]
    assert [n for n,_ in all_]==list(IDS),'station order'
    text=['// Generated by Tools/Routes/shinetsu.py. Limits and times are provisional.'];reg=[];out={}
    for key,enum,title,a,b,operator in CUTS:
        s,e=dict(all_)[a],dict(all_)[b]
        stops=[(n,m-s) for n,m in all_ if s<=m<=e];bands=limits(parts,s,e)
        rows=timetable(stops,bands,e-s,key=='st')
        text.append(f'inline constexpr Stop {enum}Stops[]={{')
        text+=[f'    {{"se_{IDS[n]}","{n}",{m},{x},{y}}},' for n,m,x,y in rows]+['};']
        text.append(f'inline constexpr Band {enum}Limits[]={{')
        for i in range(0,len(bands),8):text.append('    '+''.join('{%d,%d},'%x for x in bands[i:i+8]))
        text.append('};')
        reg.append(f'    {{Route::{enum},"{key}","{title}","{operator}",{enum}Stops,int(std::size({enum}Stops)),{enum}Limits,int(std::size({enum}Limits))}},')
        out[key]=(a,b,[[x-s,y-s,p,q] for x,y,p,q in parts if s<=x and y<=e+.001])
        assert abs(out[key][2][0][0])<1e-6 and abs(out[key][2][-1][1]-(e-s))<.01
        print(key,title,len(stops),'stops',len(bands),'bands',(e-s)/1000,'km',rows[-1][2]//60,'min')
    d=here.parents[1]/'Source/OTGame/Private/Drive'
    (d/'ShinetsuStops.inl').write_text('\n'.join(text)+'\n',encoding='utf8')
    (d/'ShinetsuCorridors.inl').write_text('\n'.join(reg)+'\n',encoding='utf8')
    (d/'ShinetsuGeography.inl').write_text('\n'.join(geography(parts,all_,folder))+'\n',encoding='utf8')
    if not (folder/'cover-se.done').exists():(d/'ShinetsuLand.inl').write_text('\n'.join(cover(all_,parts[-1][1]))+'\n',encoding='utf8')
    (folder/'corridors-se.json').write_text(json.dumps(out,ensure_ascii=False))
if __name__=='__main__':main(Path(sys.argv[1]))
