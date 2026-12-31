"""Other railways running side by side with the lines of city_tables.py.

Which tracks lie left and right of a chain, in the direction it is written, was
read off the named rails of OpenStreetMap (ODbL) on 29 December 2026: 180 m
bins, the usual order between two stations. Lanes count outwards from our own
pair. Ends are placed where the lines part, estimated to about 200 m.
A row: side, first lane, lanes, from, to (metres on the chain).
Stations: side, name -> i one island between lanes 0 and 1, o a platform on
either side of them, f an island in each of the two pairs.
j: two through roads and three Sobu local roads sharing two islands.
"""
WEST=[(-1,0,2,0,9900)]
WESTAT={(-1,n):'i' for n in '三鷹 吉祥寺 西荻窪 荻窪 阿佐ケ谷 高円寺 中野'.split()}
KT=[(1,0,4,0,21300),          # Utsunomiya and Takasaki lines, freight lines
    (-1,0,2,24250,53600),     # Ueno-Tokyo pair stays continuous through Ueno
    (-1,2,2,24250,27200),     # Additional Joban pair clears the full platform
    (1,0,2,35500,37500),      # Yamanote line
    (-1,2,2,48900,52000),     # Tokaido freight line
    (1,0,2,52400,59500),(1,2,2,54000,59500), # Tokaido and Yokosuka lines
    (-1,0,2,57500,58700),     # Keikyu
    (1,0,4,80500,81200)]
KTAT={(1,'大宮'):'f',(1,'さいたま新都心'):'i',(1,'浦和'):'f',(1,'赤羽'):'f',(-1,'日暮里'):'i',(-1,'上野'):'f',(-1,'東京'):'i',(-1,'新橋'):'i',
      (1,'高輪ゲートウェイ'):'i',(1,'品川'):'i',(-1,'品川'):'i',(-1,'川崎'):'i',(1,'横浜'):'f',(1,'大船'):'f'}
def shared(rows,a,b):
    """The same railways seen from the inner pair between a and b: the outer
    pair of the four comes first on both sides. Keep the whole 11-car
    platform and the 220 m taper clear of the boundary. These are estimates,
    not surveyed switch positions."""
    a,b=a-520,b+520
    out=[]
    for side,k,n,u,v in rows:
        if v<=a or u>=b:out.append((side,k,n,u,v));continue
        if u<a:out.append((side,k,n,u,a-300))
        out.append((side,k+1,n,max(u,a),min(v,b)))
        # Overlap the old and new lane numbers for the two 220 m tapers.
        if v>b:out.append((side,k,n,b-440,v))
    return out+[(s,0,1,a,b) for s in (-1,1)]
YAMA=[(-1,0,2,0,1750),(1,0,2,2450,18000),(1,2,2,8000,11300),(-1,0,2,32600,34500)]
YAMAAT={(-1,'大崎'):'i',(1,'恵比寿'):'i',(1,'渋谷'):'i',(1,'新宿'):'f',(1,'池袋'):'i',(-1,'品川'):'i',(-1,'高輪ゲートウェイ'):'i'}
# The same eastern platforms are also visible from the Yamanote roads.
YAMAAT.update({(-1,n):KTAT[-1,n] for n in ('日暮里','上野','東京','新橋')})
off=4600 # Tabata on the Keihin-Tohoku chain less Tabata on the Yamanote's
LOOP=[(s,k,n,u-off,v-off) for s,k,n,u,v in KT if 23000<u<30000]
LOOP=[(s,k,n,u,min(v,32600)) for s,k,n,u,v in LOOP]
CC=[(1,0,4,0,1580),(1,0,2,3000,6750),(-1,0,2,7250,24400)]
CCAT={(1,'神田'):'f',(1,'水道橋'):'o',(1,'飯田橋'):'i',(1,'市ケ谷'):'i',(1,'四ツ谷'):'i',(-1,'代々木'):'o',
      **{(-1,n):'i' for n in '信濃町 千駄ケ谷 新宿 大久保 東中野 中野 高円寺 阿佐ケ谷 荻窪 西荻窪 吉祥寺 三鷹'.split()}}
RAPID='錦糸町 新小岩 市川 船橋 津田沼 稲毛 千葉'.split()
CL=[(-1,0,2,0,16850),(1,0,2,17100,21100),(1,0,2,13100,14900),(-1,0,2,25000,60200),(1,0,4,41000,42050),(1,0,2,50700,52000)]
CLAT={**WESTAT,(-1,'新宿'):'i',(1,'新宿'):'i',(1,'四ツ谷'):'i',(1,'西船橋'):'f',**{(-1,n):'i' for n in RAPID}}
TZEND=[(-1,0,2,39500,46300),(-1,2,3,39500,40650)]
ROWS={'kt':KT,'kr':shared(KT,23200,34900),'mo':YAMA+shared(LOOP,18600,30300)+[(-1,2,2,30900,32600)],
      'mr':YAMA+LOOP+[(-1,2,2,30900,32600)],
      'yh':[(-1,0,4,0,900)],'cc':CC,'cl':CL,'tz':WEST+TZEND,'ty':WEST+[(-1,0,5,39500,40650)]}
AT={'kt':KTAT,'mo':YAMAAT,'cc':CCAT,'cl':CLAT,'tz':{**WESTAT,(-1,'西船橋'):'j',(-1,'船橋'):'i',(-1,'津田沼'):'i'},
    'ty':{**WESTAT,(-1,'西船橋'):'j'}}
# Four tracks with the two directions paired: inner and outer pair stay level.
QUAD={'kt':(23150,35050),'mr':(18550,30450)}
# Stations drawn with two islands before; the second belongs to the other line.
OWN={'cc':'四ツ谷 新宿 中野 高円寺 阿佐ケ谷 荻窪 西荻窪 吉祥寺 三鷹'.split(),'cl':'三鷹 吉祥寺 西荻窪 荻窪 阿佐ケ谷 高円寺 中野 新宿 四ツ谷 西船橋 津田沼 千葉'.split()}
OWN['tz']=OWN['ty']=[n for n in OWN['cl'] if n!='西船橋']
# Tokyo to Odawara on the Tokaido Line (its own chain, tokaido.py), read off the
# same rails every 500 m. Beyond Hiratsuka the freight pair is carried on to
# Odawara without survey. Keihin-Tohoku and Yamanote, then the Yokosuka and the
# freight lines keep to the right; between Totsuka and Ofuna the Yokosuka
# line's two roads lie outside ours.
TM=[(1,0,2,0,23100),(1,2,2,0,7700),(-1,0,2,19000,22400),(1,2,2,20700,23000),(-1,0,2,23300,29300),
    (1,0,2,23400,35000),(1,0,4,36600,40400),(-1,0,1,40300,44600),(1,0,3,40300,46200),(-1,0,4,44500,46900),
    (1,0,2,46300,83600)]
TMAT={(1,'東京'):'f',(1,'新橋'):'f',(1,'品川'):'f',(1,'川崎'):'i',(1,'横浜'):'i',(-1,'横浜'):'i',(-1,'大船'):'f',(1,'藤沢'):'i',(1,'茅ケ崎'):'i'}
TMSTOPS='東京 新橋 品川 川崎 横浜 戸塚 大船 藤沢 辻堂 茅ケ崎 平塚 大磯 二宮 国府津 鴨宮 小田原 早川 根府川 真鶴 湯河原 熱海'.split()
# The Yamanote Line beside the Saikyo Line, and Seibu Shinjuku beyond Shinjuku,
# from the same survey: Osaki to Ikebukuro, and turned round to Fujisawa.
def saikyo(osaki):return [(1,0,2,osaki+350,osaki+2200),(-1,0,2,osaki+2250,osaki+14300),(1,0,2,osaki+9300,osaki+11200)]
SAIKYOAT={(-1,n):'i' for n in '恵比寿 渋谷 新宿 池袋'.split()}
REST='羽沢横浜国大 武蔵小杉 西大井 大崎 恵比寿 渋谷 新宿 池袋 板橋 十条 赤羽 北赤羽 浮間舟渡 戸田公園 戸田 北戸田 武蔵浦和 中浦和 南与野 与野本町 北与野 大宮 日進 西大宮 指扇 南古谷 川越'
# name, rows, station signs, stations; in the order of laneIndex, BranchLines.h.
MORE=[('tm',TM,TMAT,TMSTOPS),
      ('ek',saikyo(45700),SAIKYOAT,('海老名 かしわ台 さがみ野 相模大塚 大和 瀬谷 三ツ境 希望ケ丘 二俣川 鶴ケ峰 西谷 '+REST).split()),
      ('yk',saikyo(42900),SAIKYOAT,('湘南台 ゆめが丘 いずみ中央 いずみ野 弥生台 緑園都市 南万騎が原 二俣川 鶴ケ峰 西谷 '+REST).split()),
      ('fj',[(1,0,2,0,6300),(-1,0,2,6350,8250)],{(1,n):'i' for n in '新宿 渋谷 恵比寿'.split()},'新宿 渋谷 恵比寿 大崎 西大井 武蔵小杉 藤沢'.split())]
def emit(cuts,data,cut):
    """C++ tables for the corridors, turned round where a corridor is."""
    rows=[];at=[];quad=[]
    for no,c in enumerate(cuts):
        key,ch=c[0],c[4];names,_=data[ch];a,b=cut(names,c);s,e=names[a][1],names[b][1]
        use=ROWS.get(key) or ROWS.get(ch,[]);marks=AT.get(ch,{})
        turn=(lambda u,v:(e-v,e-u)) if c[7] else (lambda u,v:(u-s,v-s));f=-1 if c[7] else 1
        for side,k,n,u,v in use:
            u,v=max(u,s),min(v,e)
            # A lane that starts or ends with the corridor runs on past it.
            p,q=turn(u,v)
            if q-p<400:continue
            if p==0:p=-5000
            if q==e-s:q+=5000
            rows.append(f'    {{{no},{side*f},{k},{n},{p},{q}}}, // {key}')
        take=names[a:b+1][::-1] if c[7] else names[a:b+1]
        for side in(-1,1):at.append((no,side,''.join(marks.get((side*f,r[0]),'.') for r in take)))
        q=QUAD.get(key) or (QUAD.get(ch) if key not in('kr','mo','mi') else None)
        if q:quad.append('    {%d,%d,%d}, // %s'%(no,*turn(*q),key))
    no=len(cuts)
    rows+=[f'    {{{no+i},{side},{k},{n},{u or -5000},{v}}}, // {key}' for i,(key,own,_,_) in enumerate(MORE) for side,k,n,u,v in own]
    # Rows by corridor number: those without neighbours are blank.
    at={(n,s):x for n,s,x in at}
    at=[(n,s,at.get((n,s)) or '.'*120) for n in range(no) for s in(-1,1)]
    at+=[(no+i,s,''.join(marks.get((s,n),'.') for n in stops)) for i,(_,_,marks,stops) in enumerate(MORE) for s in(-1,1)]
    out=['// Railways side by side with ours. See Tools/Routes/city_beside.py.','struct CityLane {int part,side,first,count,from,to;};','inline constexpr CityLane CityLanes[]={',*rows,'};',
         '// Platforms of those railways at our stations, left and right of the driver.','inline constexpr const char* CityLaneStops[][2]={']
    out+=['    {"%s","%s"},'%(at[i][2],at[i+1][2]) for i in range(0,len(at),2)]
    return out+['};','struct CityQuad {int part,from,to;};','inline constexpr CityQuad CityQuads[]={',*quad,'};']
