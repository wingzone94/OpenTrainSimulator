"""Sights named by the navigator as they go by.

Usage: landmarks.py COORDS.json   (add --fetch to refresh it from ja.wikipedia)
Published coordinates (Wikipedia, CC BY-SA 4.0) are projected on the surveyed
axis in NavigationAxis.inl. A sight is kept for a section only when the line
passes within its own limit; nothing is placed by hand except FIXED.
"""
import json,math,re,sys,time,urllib.parse,urllib.request
from pathlib import Path
root=Path(__file__).resolve().parents[2];drive=root/'Source/OTGame/Private/Drive'
# label | English | article | farthest distance from the line, metres
SIGHTS=[l.split('|') for l in '''
久里浜港|Kurihama Port|久里浜港|1200
横須賀港|Yokosuka Port|横須賀港|1500
ヴェルニー公園|Verny Park|ヴェルニー公園|500
鶴岡八幡宮|Tsurugaoka Hachimangu|鶴岡八幡宮|1000
円覚寺|Engaku-ji Temple|円覚寺|350
建長寺|Kencho-ji Temple|建長寺|900
大船観音|Ofuna Kannon|大船観音寺|500
鎌倉車両センター|Kamakura Rail Yard|鎌倉車両センター|500
横浜ランドマークタワー|Yokohama Landmark Tower|横浜ランドマークタワー|700
横浜スタジアム|Yokohama Stadium|横浜スタジアム|500
横浜中華街|Yokohama Chinatown|横浜中華街|700
根岸森林公園|Negishi Forest Park|根岸森林公園|1200
總持寺|Soji-ji Temple|總持寺|900
等々力陸上競技場|Todoroki Stadium|等々力陸上競技場|1400
池上本門寺|Ikegami Honmon-ji|池上本門寺|1500
東京総合車両センター|Tokyo Rail Yard|東京総合車両センター|700
東京タワー|Tokyo Tower|東京タワー|1300
浜離宮恩賜庭園|Hama-rikyu Gardens|浜離宮恩賜庭園|700
皇居|Imperial Palace|皇居|1200
東京スカイツリー|Tokyo Skytree|東京スカイツリー|1800
両国国技館|Ryogoku Kokugikan|両国国技館|500
亀戸天神社|Kameido Tenjin|亀戸天神社|900
江戸川|Edo River|市川橋_(江戸川)|900
幕張車両センター|Makuhari Rail Yard|幕張車両センター|700
千葉城|Chiba Castle|亥鼻城|1300
千葉ポートタワー|Chiba Port Tower|千葉ポートタワー|2000
佐倉城|Sakura Castle|佐倉城|1600
印旛沼|Lake Inba|印旛沼|3500
成田山新勝寺|Naritasan Shinsho-ji|成田山新勝寺|1200
成田国際空港|Narita Airport|成田国際空港|1500
香取神宮|Katori Shrine|香取神宮|2500
鹿島神宮|Kashima Shrine|鹿島神宮|1000
水郷佐原あやめパーク|Sawara Ayame Park|水郷佐原あやめパーク|2500
蘇我スポーツ公園|Soga Sports Park|蘇我スポーツ公園|1500
海ほたる|Umihotaru|海ほたるパーキングエリア|1000
木更津駐屯地|Camp Kisarazu|木更津駐屯地|2500
鋸山|Mt. Nokogiri|鋸山_(千葉県)|2000
東京湾フェリー 金谷港|Tokyo Bay Ferry|金谷港_(千葉県)|800
館山城|Tateyama Castle|館山城|2500
釣ヶ崎海岸|Tsurigasaki Beach|釣ヶ崎海岸|1500
八幡岬|Cape Hachiman|八幡岬|2500
大和スポーツセンター|Yamato Sports Center|大和スポーツセンター|900
厚木海軍飛行場|Naval Air Facility Atsugi|厚木海軍飛行場|2200
相模国分寺跡|Sagami Kokubun-ji Site|相模国分寺|1200
かしわ台車両センター|Kashiwadai Rail Yard|かしわ台車両センター|600
日産スタジアム|Nissan Stadium|横浜国際総合競技場|1800
慶應義塾大学 日吉キャンパス|Keio Univ. Hiyoshi|慶應義塾大学日吉キャンパス|700
多摩川|Tama River|丸子橋|700
代々木公園|Yoyogi Park|代々木公園|700
明治神宮|Meiji Shrine|明治神宮|900
東京都庁|Tokyo Metropolitan Gov.|東京都庁舎|1200
新宿御苑|Shinjuku Gyoen|新宿御苑|900
サンシャイン60|Sunshine 60|サンシャイン60|900
光が丘公園|Hikarigaoka Park|光が丘公園|1500
川越城|Kawagoe Castle|川越城|2500
時の鐘|Toki no Kane|時の鐘_(川越市)|1800
森林公園|Musashi Kyuryo Park|国営武蔵丘陵森林公園|3500
埼玉スタジアム2002|Saitama Stadium 2002|埼玉スタジアム2002|1500
さいたまスーパーアリーナ|Saitama Super Arena|さいたまスーパーアリーナ|500
鉄道博物館|The Railway Museum|鉄道博物館_(さいたま市)|700
氷川神社|Hikawa Shrine|氷川神社|1300
尾久車両センター|Oku Rail Yard|尾久車両センター|500
上野恩賜公園|Ueno Park|上野恩賜公園|600
飛鳥山公園|Asukayama Park|飛鳥山公園|900
さきたま古墳群|Sakitama Tumuli|埼玉古墳群|3500
熊谷スポーツ文化公園|Kumagaya Sports Park|熊谷スポーツ文化公園|1500
籠原運輸区|Kagohara Rail Yard|高崎車両センター籠原派出所|1500
高崎城|Takasaki Castle|高崎城|1300
高崎白衣大観音|Takasaki Kannon|高崎白衣大観音|3500
富岡製糸場|Tomioka Silk Mill|富岡製糸場|1000
妙義山|Mt. Myogi|妙義山|6500
碓氷峠鉄道文化むら|Usui Railway Village|碓氷峠鉄道文化むら|700
浅間山|Mt. Asama|浅間山|9500
懐古園|Kaikoen Garden|小諸城|600
上田城|Ueda Castle|上田城|900
戸倉上山田温泉|Togura-Kamiyamada Onsen|戸倉上山田温泉|2500
姨捨の棚田|Obasute Rice Terraces|姨捨の棚田|4000
川中島古戦場|Kawanakajima Battlefield|川中島古戦場|3500
善光寺|Zenko-ji Temple|善光寺|2000
長野総合車両センター|Nagano Rail Yard|長野総合車両センター|700
黒姫山|Mt. Kurohime|黒姫山_(長野県)|8500
野尻湖|Lake Nojiri|野尻湖|4000
妙高山|Mt. Myoko|妙高山|11000
高田城|Takada Castle|高田城_(越後国)|1600
春日山城|Kasugayama Castle|春日山城|2500
国府津車両基地|Kozu Rail Yard|国府津車両センター|700
曽我梅林|Soga Plum Grove|曽我梅林|1500
酒匂川|Sakawa River|酒匂川|2500
河村城|Kawamura Castle|河村城|1200
富士スピードウェイ|Fuji Speedway|富士スピードウェイ|3500
足柄サービスエリア|Ashigara Service Area|足柄サービスエリア|1200
富士山|Mt. Fuji|富士山|21000
駒門風穴|Komakado Wind Cave|駒門風穴|1500
沼津車両基地|Numazu Rail Yard|静岡車両区#沼津|1000
沼津港|Numazu Port|沼津港|2500
敦賀港|Tsuruga Port|敦賀港|2500
気比神宮|Kehi Shrine|気比神宮|1500
今庄宿|Imajo-juku|今庄宿|700
鯖江市 西山公園|Nishiyama Park|西山公園_(鯖江市)|1500
福井城|Fukui Castle|福井城|700
丸岡城|Maruoka Castle|丸岡城|2500
芦原温泉|Awara Onsen|芦原温泉|1500
岡山城|Okayama Castle|岡山城|2000
岡山操車場跡|Okayama Dome|岡山ドーム|1500
児島湖|Lake Kojima|児島湖|3500
児島湾|Kojima Bay|児島湾|3000
常山城|Tsuneyama Castle|常山城|1500
宇野港|Uno Port|宇野港|900
手賀沼|Lake Teganuma|手賀沼|2500
利根川|Tone River|利根川|2000
房総のむら|Boso no Mura|千葉県立房総のむら|2500
'''.strip().splitlines()]
# Kept where the drawing or the request asks for them.
FIXED=[('su',34400,'めがね橋','Megane-bashi Bridge'),('st',135800,'めがね橋','Megane-bashi Bridge'),
       ('su',31630,'丸山信号場','Maruyama Signal Station'),('st',133030,'丸山信号場','Maruyama Signal Station')]
# Articles without machine-readable coordinates; approximate map positions.
BY_HAND={'富士山':[35.3606,138.7274],'成田山新勝寺':[35.7861,140.3184],'川中島古戦場':[36.5903,138.1861],
         '春日山城':[37.1489,138.2050],'高田城_(越後国)':[37.1103,138.2556],'河村城':[35.3605,139.0806],'浜離宮恩賜庭園':[35.6597,139.7634]}
TOMEI='東名高速道路'
def fetch(path):
    out={};names=[t for _,_,t,_ in SIGHTS]
    for i in range(0,len(names),40):
        q=urllib.parse.urlencode(dict(action='query',prop='coordinates',redirects=1,format='json',colimit=500,titles='|'.join(n.replace('_',' ') for n in names[i:i+40])))
        r=json.load(urllib.request.urlopen(urllib.request.Request('https://ja.wikipedia.org/w/api.php?'+q,headers={'User-Agent':'Mozilla/5.0'}),timeout=30))['query']
        to={}
        for k in ('normalized','redirects'):
            for x in r.get(k,[]):to[x['from']]=x['to']
        at={p['title']:p['coordinates'][0] for p in r['pages'].values() if p.get('coordinates')}
        for n in names[i:i+40]:
            t=n.replace('_',' ')
            while t in to:t=to[t]
            if t in at:out[n]=[at[t]['lat'],at[t]['lon']]
        time.sleep(1)
    path.write_text(json.dumps(out,ensure_ascii=False,indent=0))
def sections():
    t=(drive/'NavigationAxis.inl').read_text();a,b=t.split('RasterSections')
    k=[tuple(map(float,x)) for x in re.findall(r'^    \{([-\d.]+),([-\d.]+),([-\d.]+)\},$',a,re.M)]
    return {e:k[int(i):int(j)] for e,i,j in re.findall(r'\{"(\w+)",(\d+),(\d+)\}',b)}
def pixel(lat,lon):
    s=256*2**14;return (lon+180)/360*s,(1-math.asinh(math.tan(math.radians(lat)))/math.pi)/2*s
def nearest(track,p,scale):
    best=(1e18,0.)
    for (m,x,y),(n,u,v) in zip(track,track[1:]):
        dx,dy=u-x,v-y;l=dx*dx+dy*dy
        t=0. if l==0 else min(1,max(0,((p[0]-x)*dx+(p[1]-y)*dy)/l))
        d=math.hypot(x+t*dx-p[0],y+t*dy-p[1])*scale
        if d<best[0]:best=(d,m+t*(n-m))
    return best
def main():
    path=Path(sys.argv[1])
    if '--fetch' in sys.argv:fetch(path)
    at={**BY_HAND,**json.loads(path.read_text())};rows=[(*r,0.) for r in FIXED];lost=[];unused=[]
    tracks=sections()
    for label,en,title,reach in SIGHTS:
        if title not in at:lost.append(label);continue
        lat,lon=at[title];p=pixel(lat,lon);scale=40075016.7/(256*2**14)*math.cos(math.radians(lat));n=0
        for e,track in tracks.items():
            d,m=nearest(track,p,scale)
            # The closest point must be abreast, not the end of the section.
            if d<=float(reach) and track[0][0]+1<m<track[-1][0]-150:rows.append((e,round(m),label,en,d));n+=1
        if not n:unused.append(label)
    # The motorway is a sight of its own on the Gotemba line.
    last=-999
    for m in re.findall(r'\{"gt",(\d+)\.,"%s"'%TOMEI,(drive/'RoadCrossings.inl').read_text()):
        if int(m)-last>400:rows.append(('gt',int(m),TOMEI,'Tomei Expressway',0.))
        last=int(m)
    # Uno -> Okayama is the same line turned round, 32.8 km.
    rows+=[('uo',32800-m,a,b,d) for e,m,a,b,d in rows if e=='un']
    order=[*tracks,'uo'];rows.sort(key=lambda r:(order.index(r[0]),r[1]))
    out=['// Generated by Tools/Routes/landmarks.py. Coordinates: ja.wikipedia (CC BY-SA 4.0),','// projected on the N02-25 axis; the last column is the distance from the line.',
         'inline constexpr Landmark LandmarkTable[]={']+['    {"%s",%d.,"%s","%s"}, // %d m'%(e,m,a,b,d) for e,m,a,b,d in rows]+['};']
    (drive/'LandmarkTable.inl').write_text('\n'.join(out)+'\n',encoding='utf8')
    print(len(rows),'rows; no coordinates:',lost,'; out of reach:',unused)
if __name__=='__main__':main()
