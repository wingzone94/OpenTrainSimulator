"""Kansai infrastructure on existing RC4 path chainages, in game metres.

The extra boundaries are infrastructure, not new station or save vertices.
Sources and limits are listed in REVIEW_KANSAI_OPERATIONS.md.
"""
RAPID = '名古屋 桑名 四日市 南四日市 河原田 河曲 加佐登 井田川 亀山'
# Minutes from the terminal. At stations with only a departure time in
# the reference use a provisional 25 seconds of dwell before departure.
KASUGA = {
    'zm': [('名古屋',0,0),('桑名',19,25),('四日市',29,25),('亀山',50,120),
           ('柘植',75,25),('伊賀上野',88,25),('奈良',128,0)],
    'zn': [('奈良',0,0),('伊賀上野',42,25),('柘植',55,25),('亀山',77,60),
           ('四日市',95,60),('桑名',105,25),('名古屋',130,0)],
}
TRANSFERS = {
    '名古屋':'東海道線 中央線 東海道新幹線 名鉄名古屋本線 近鉄名古屋線 あおなみ線 地下鉄東山線 地下鉄桜通線',
    '八田':'地下鉄東山線 近鉄名古屋線（近鉄八田）',
    '弥富':'名鉄尾西線 近鉄名古屋線（近鉄弥富）',
    '長島':'近鉄名古屋線（近鉄長島）',
    '桑名':'近鉄名古屋線 養老線 三岐鉄道北勢線（西桑名）',
    '王寺':'和歌山線 近鉄生駒線 近鉄田原本線（新王寺）',
    '柏原':'近鉄道明寺線',
    '加美':'おおさか東線（新加美）',
    '天王寺':'大阪環状線 阪和線 地下鉄御堂筋線 地下鉄谷町線 近鉄南大阪線（大阪阿部野橋） 阪堺電車上町線',
    '新今宮':'大阪環状線 南海線 地下鉄御堂筋線（動物園前） 地下鉄堺筋線（動物園前） 阪堺線',
    'JR難波':'地下鉄四つ橋線 地下鉄御堂筋線 地下鉄千日前線 近鉄難波線（大阪難波） 阪神なんば線（大阪難波）',
}

def calls(key):
    if key not in KASUGA:
        return None
    return {name:(minute*60-dwell,minute*60) for name,minute,dwell in KASUGA[key]}

def tunnels(p):
    result=[]
    for a,b,left,right,name in [('加太','柘植',6050,6980,'加太トンネル'),
                                ('JR難波','今宮',-400,775,'JR難波地下区間')]:
        if a not in p or b not in p:
            continue
        sign=1 if p[b]>p[a] else -1
        x,y=sorted((p[a]+sign*left,p[a]+sign*right))
        result.append((x,y,name))
    return sorted(result)

def blocks(section,a,b,start,end):
    """Keep each partial double-track section referenced to its physical end."""
    def edge(u,v):return {a,b}=={u,v}
    def oriented(origin,cuts):
        points=[0]+[d for d,_ in cuts]
        assert points[-1]==end-start and all(l<r for l,r in zip(points,points[1:]))
        return sorted((start+x,start+y,single) if a==origin else (end-y,end-x,single)
                      for x,(y,single) in zip(points,cuts))
    if section=='ka':
        size=end-start
        if edge('名古屋','八田'):
            return oriented('名古屋',[(1850,False),(size,True)])  # Sasashima
        if edge('永和','弥富'):
            return oriented('永和',[(1450,True),(2150,False),(size,True)])  # Shiratori
        if edge('桑名','朝日'):
            return oriented('桑名',[(1600,True),(size,False)])  # Asake
        if edge('南四日市','河原田'):
            return oriented('南四日市',[(2800,False),(size,True)])  # Ise split
        double=edge('弥富','長島') or edge('長島','桑名') or edge('朝日','富田') or edge('富田浜','四日市')
        return [(start,end,not double)]
    return [(start,end,section=='kb' or edge('加茂','木津'))]

def limits(p):
    # Game running bands. Preserve the existing conservative 85 km/h
    # on the mountain section and through Yamatoji territory.
    if '名古屋' not in p:
        return []
    points=[(p['名古屋'],120),(p['河原田'],95),(p['亀山'],85)]
    if '奈良' in p:
        points.append((p['奈良'],0))
    return sorted((min(a,b),v) for (a,v),(b,_) in zip(points,points[1:]))

def speed_rows(tag,p):
    return ['inline constexpr Band '+tag+'Limits[]={']+[
        '{%d,%d},'%pair for pair in limits(p)]+['};']
