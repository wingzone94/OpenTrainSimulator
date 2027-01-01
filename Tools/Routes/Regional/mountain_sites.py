"""RC4 visual structures. Distances are estimates on existing chart geometry."""

# Measured lengths where available. Portal locations are provisional. These
# 18 visual cuts must not change the surveyed plan or the smoothed grades.
HIME = [
    (3115,385,'立山'), (4325,178,'池原'), (4875,400,'袖ノ山'),
    (5620,380,'滝ノ口'), (6150,1563,'外沢'), (8825,50,'下寺'),
    (9275,380,'李平'), (10175,3125,'真那板山'), (15900,158,'達磨山'),
    (16753,1647,'鎌倉山'), (19500,476,'江尻'), (20025,48,'第2西山'),
    (22525,135,'大前'), (23700,307,'唐沢'), (25625,80,'根小屋'),
    (26675,400,'中山'), (28175,694,'大野'), (33175,463,'水前'),
]


def rendering(key, tag, p, bores, emit):
    """Keep legacy bore inputs to the terrain calculation unchanged."""
    shown=[]
    def cut(origin, toward, offset, length, name):
        side=1 if p[toward]>p[origin] else -1
        a=p[origin]+side*offset
        b=a+side*length
        shown.append((min(a,b),max(a,b),name+'トンネル'))
    for a,b,name in bores:
        if name not in ('赤倉トンネル','十日町・まつだい間','まつだい・ほくほく大島間','頸城トンネル'):
            shown.append((a,b,name))
    if key in ('zs','zt','zu','zv'):
        cut('久々野','飛騨一ノ宮',1800,2080,'宮')
        side=1 if p['岐阜']<p['富山'] else -1
        for site,name in [(47150,'飛水峡'),(57600,'鷲原'),(70225,'福来'),(86450,'少ヶ野')]:
            emit('HidaLoops','{Route::%s,%d,%d,"%s信号場"},'%(tag,p['岐阜']+side*site,side,name))
    if key in ('q0','q1','q2','q3','q4','q5'):
        # Longest tunnel: 10,472 m. Leave the Shinzā stop in the open.
        cut('魚沼丘陵','しんざ',125,10472,'赤倉')
        # Do not join the six bores across the Shinano or Shibumi.
        for start,length,name in [(250,1695,'十日町'),(2450,6199,'薬師峠'),
                (8750,667,'犬伏'),(9500,125,'第一田沢'),(9775,1934,'第二田沢'),
                (12500,295,'松代')]:
            cut('十日町','まつだい',start,length,name)
        cut('まつだい','ほくほく大島',200,9130,'鍋立山')
        cut('ほくほく大島','虫川大杉',250,1585,'深沢')
        cut('ほくほく大島','虫川大杉',2075,3733,'霧ヶ岳')
        cut('虫川大杉','うらがわら',550,698,'有島')
        cut('うらがわら','大池いこいの森',525,3287,'第一飯室')
        cut('うらがわら','大池いこいの森',4050,272,'第二飯室')
        cut('大池いこいの森','くびき',625,250,'中島')
    if key in ('zw','zx','zy','zz','q4','q5'):
        # The previous portal extended beyond Nadachi's stop marker.
        cut('名立','能生',250,11353,'頸城')
    if key in ('zw','zx','zy','zz'):
        # Existing FukuiBores in RegionalBores.h, relative to the Tsuruga datum.
        cut('敦賀','大聖寺',17288,850,'今庄')
        cut('敦賀','大聖寺',20616,696,'湯尾付近の')
        cut('敦賀','大聖寺',79086,852,'牛ノ谷付近の')
    if key in ('q8','q9'):
        for offset,length,name in HIME:
            cut('南小谷','糸魚川',offset,length,name)
    shown.sort()
    assert all(a[1]<=b[0] for a,b in zip(shown,shown[1:]))
    return shown
