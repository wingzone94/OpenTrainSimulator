"""Private Shipping budget and source/Cook inventory. Python 3.9+.

Run with --help. Logical size follows the files visible after expansion.
Unclassified packages remain in the total. Neither storage nor compression
supplies any estimate of runtime memory. No game is launched.
"""
from collections import defaultdict,Counter
from pathlib import Path,PurePosixPath
from statistics import median
import argparse,csv,hashlib,json,os,plistlib,re,sys
from inventory import allocated,BUDGET_GB
from pak_catalog import catalog,MissingCatalog

PROJECT=Path(__file__).resolve().parents[2]
GB=10**9
CATEGORIES=('エンジン・共通システム','車両・運転台・客室','沿線景観・建築物','駅舎・鉄道設備','地形・地理情報','走行音・環境音','予備領域')
PROFILES={'standard':(.5,1.5,2.5,1.5,1,.5,.5),'extended':(.5,2,4,2.5,1.5,1,.5)}
COMMON='共通'
RAW='編集用'
COOK='Cook'
SHIP='Shipping'
UNRESOLVED='内訳未確認'
DENY={'localimports','savegames','saved','.git','godotproject','godotextension','deriveddatacache'}
FLEET={'2090K':'京浜東北線 209系0番台','209500K':'京浜東北線 209系500番台','E2331000':'京浜東北線 E233系1000番台',
       '205Y':'横浜線 205系','E2336000':'横浜線 E233系6000番台','113':'113系','E217':'E217系','E235':'E235系1000番台','E2337000':'E233系7000番台',
       'E1310':'E131系0番台','E1311000':'E131系1000番台','E233Boso':'E233系（房総色）',
       '2092000':'209系2000番台','E2310':'E231系0番台','E231s':'E231系近郊',
       '115':'115系','215':'215系','E2350':'E235系0番台（中央・総武線）','209500':'209系500番台','209900':'209系900番台',
       'E231900':'E231系900番台','E257500':'E257系500番台','Keikyu1000':'京急1000形',
       '285':'285系','373':'373系','E259':'E259系','N700S':'N700S','N700A':'N700A',
       **{'Metro'+n:'東京メトロ'+n+'系' for n in ('05','07','15000','5000')}}
REGIONAL={'T3020':'東急3020系','T3000':'東急3000系（従来塗装）','T3000R':'東急3000系（リニューアル塗装）',
          'T50504000':'東急5050系4000番台','T5080':'東急5080系','J681':'681系','J683':'683系',
          **{'S'+code:'相鉄'+code+'系' for code in ('8000','9000','10000','11000','12000','20000')}}
EXTENSIONS={
    'B3G313':('御殿場線','313系3000番台'),'B3G211':('御殿場線','211系5000番台'),
    'B3G315':('御殿場線','315系3000番台'),'B3MSE':('御殿場線','小田急60000形 MSE'),
    'B3RSE':('御殿場線','小田急20000形 RSE'),'B3Y205':('根岸線',FLEET['205Y']),
    'B3Y233':('根岸線',FLEET['E2336000']),'B3N233':('根岸線',FLEET['E2331000']),
    'B3U113':('宇野みなと線','113系 B編成'),'B3U115':('宇野みなと線','115系 D編成'),
    'B3U223':('宇野みなと線','223系0番台'),
    'B3U227':('宇野みなと線','227系500番台 Urara'),'B3A131':('成田線',FLEET['E1310']),
    'B3P05':('横須賀線・総武線',FLEET['Metro05']),
    'B3P07':('横須賀線・総武線',FLEET['Metro07']),
    'B3P15':('横須賀線・総武線',FLEET['Metro15000']),
    'B3P50':('横須賀線・総武線',FLEET['Metro5000']),
    'B3PKQ':('横須賀線・総武線',FLEET['Keikyu1000']),
    'B3P257':('横須賀線・総武線',FLEET['E257500']),
    'B3P259':('横須賀線・総武線',FLEET['E259']),
    'B3P209':('横須賀線・総武線',FLEET['2090K']),
    'B3P2099':('横須賀線・総武線',FLEET['209900']),
    'B3P2092':('横須賀線・総武線',FLEET['2092000']),
    'B3S231':('横須賀線・総武線',FLEET['E2310']),
    'B3S2095':('横須賀線・総武線',FLEET['209500']),
    'B3K2095':('横須賀線・総武線',FLEET['209500K']),
    'B3H233':('横須賀線・総武線',FLEET['E233Boso']),
    'OdaJoban':('相鉄本線','E233系2000番台'),'OdaOdakyu':('相鉄本線','小田急4000形'),
    'OdaChiyoda':('相鉄本線','東京メトロ16000系')}
STATION_PREFIX={'hp':'ハピラインふくい','so':'相鉄本線','gt':'御殿場線','ng':'根岸線',
                'un':'宇野みなと線','ab':'成田線','na':'総武本線・成田線'}
PA_PREFIX=('SayF_','SayM_','OnceNext_','OnceAuto_','OnceCrew_','OnceApproach_')
COLUMNS=['stage','path','group','category','route','series','kind','common','logical_bytes',
         'uncompressed_bytes','package','codec','duplicate_of','digest_type','digest','note']

def source_key(name):
    for suffix in ('.uasset','.uexp','.ubulk','.uptnl','.umap'):
        if name.endswith(suffix):return name[:-len(suffix)]
    return name

def retired(name):
    s=name.lower()
    return ('t_ot_stationnumbers.' in s or s.endswith('.oticons') or '/transit/' in s)

# Derived texture names survive a recook. These payloads belong to the
# superseded Mac build even if someone removes its companion icon sheet.
OBSOLETE_BOARDS=frozenset((
    'd1decb7ad6ebf7011ed631335d62f6db6160f92b',
    'cc0887d0e96813f81f4e5cc7ec17b9d7d9dc9873',
    'f57213af862ba44e34cacc8a7aa5a9f48eb0ecc88b86239ad86f72235261aa29',
    '27a9d713fd1743d8b1ee7daec740e88adcb0ada6ed010091dce53e95f6120dd7',
    'be83f1e9bdac19124865871e9e7d741ec527663f77baf16799e6b0ed3afb4f8f',
    'ce21a1f2db61274d39c0227a73bcab12214c9f417679f24c20dfcc71e8aeca36',
))
BOARD_TEXTURES=('t_ot_carsigns','t_ot_sobuboards','t_ot_platformpanels',
                't_ot_eastpanels','t_ot_westpanels','t_ot_sotetsupanels','t_ot_hapipanels')
def board_issues(rows):
    names=set()
    stale=[]
    for r in rows:
        fn=PurePosixPath(r['path'].lower())
        if fn.stem not in BOARD_TEXTURES:continue
        if fn.suffix in ('.uasset','.uexp','.ubulk') and r['logical_bytes']>0:
            names.add(fn.name)
            if r['digest'] in OBSOLETE_BOARDS:
                r['note']='差替前の行先画像・出荷不可'
                stale.append(r['path'])
    if not names and not any('/ot/fleet/' in ('/'+r['path']).lower() for r in rows):
        return [] # Engine-only or isolated asset diagnostics.
    for name in BOARD_TEXTURES:
        if name+'.uasset' not in names or not {name+'.uexp',name+'.ubulk'}&names:
            stale.append('missing: '+name)
    return sorted(stale)

def classify(name):
    """Use ownership, never apportion a shared asset multiple times."""
    name=name.removeprefix('OpenTrainSimulator/')
    path=PurePosixPath(name)
    key=path.stem
    ext=path.suffix.lower()
    category=0
    route=COMMON
    fleet=COMMON
    note=''
    kind='共通ファイル'
    if name.startswith('Content/OT/'):
        prefix=key.split('_OT_')[0]
        part=key.partition('_OT_')[2]
        kind={'T':'テクスチャ','SM':'メッシュ','M':'マテリアル','MI':'マテリアル','S':'音源'}.get(prefix,'その他素材')
        if '/Audio/' in name or kind=='音源':
            category=5
            kind='音源'
            if part.startswith(PA_PREFIX):note='車内放送'
            elif part.startswith('FleetFX'):
                note='共用警笛' if part.startswith('FleetFXHorn') else 'ドア開閉音（形式グループ別）'
            elif part.startswith('OnceLink_'):
                # One payload per ordered pair. Never charge it to both cars.
                codes=part.split('_')
                if len(codes)==4 and codes[3] in ('Hard','Lock'):
                    first=EXTENSIONS.get('B3'+codes[1])
                    second=EXTENSIONS.get('B3'+codes[2])
                    if first and second and first[0]==second[0]:
                        route=first[0]
                        fleet=first[1]+' → '+second[1]
                        note='連結音・'+('強い接触' if codes[3]=='Hard' else '成功')
        elif part.startswith(('LandSub','LandPlatform','LandStation','LandWayGate','LandGantry','LandWayMast','LandLine',
               'LandBore','LandPortal','LandSignal','LandPole','LandTarget','LandWayStop','LandBench','Station',
               'LandWayWire','LandBoard','LandWayTrack','LandTrack','LandWayMotor','LandWayWing','LandWayBed','LandWayShaft',
               'LandPSD','LandShelter','LandFence','TrackBed','Ballast','RailProfile','Sleeper','Tunnel','Tactile',
               'SteelRail','PlatformPanels','Sign','LandBridge','LandWayDeck','LandWayFlyover')):category=3
        elif part.startswith(('Terrain','Hill','LandHill','LandWayBank','LandWayCrest','LandTamaBed','LandTamaShore')):category=4
        elif part.startswith(('Cab','R113','RE217','RE235','Opp','Car','SobuBoards','Bogie','Fleet','Enamel',
                              'Glass','Coachwork','Headboard','PaintedBody','StainlessBody')):category=1
        elif part.startswith(('Land','Tree','House','Building','Rain','Sky','Panorama','River','Leaf','Roof','RailwayFlora')):category=2
        elif part.startswith(('Calibration','Test','Validation')):note='要調査・検証用候補'
        m=re.match(r'(?:R|Cab|Crawl|Drive|Run|CarNose_)(E217|E235|113)(?:_|$)',part)
        if m:fleet=FLEET[m[1]]
        if part.startswith('Opp') and not part.startswith('OppRoof'):
            code=part[3:].split('_')[0]
            fleet=FLEET.get(code,code or COMMON)
            if code not in FLEET:note='形式名を確認'
        regional=re.match(r'(?:RSO_|Meet)([A-Za-z0-9]+)_',part)
        if regional and regional[1] in EXTENSIONS:
            category=1
            route,fleet=EXTENSIONS[regional[1]]
            if regional[1] in ('B3MSE','B3RSE') or regional[1].startswith('Oda'):note='すれ違い専用'
            elif part.endswith('_Desk'):note='運転台'
        elif regional and regional[1] in REGIONAL:
            category=1
            fleet=REGIONAL[regional[1]]
            route='ハピラインふくい' if regional[1].startswith('J') else '相鉄本線'
        elif part.startswith(('RSO_EbinaBlue_','RSO_EbinaRed_')):
            category=1
            fleet='海老名・青帯留置車' if part.startswith('RSO_EbinaBlue_') else '海老名・展望留置車'
            route='相鉄本線'
            note='留置線専用'
        elif part in ('EastPanels','WestPanels'):
            category=3
            note='駅名標・'+('根岸線と成田線' if part=='EastPanels' else '御殿場線と宇野みなと線')
        elif part in ('HapiPanels','SotetsuPanels'):
            category=3
            route='ハピラインふくい' if part=='HapiPanels' else '相鉄本線'
            note='駅名標'
        elif part=='Cab521' or part.startswith(('HF_','R521_','IR521_','JR521_')):
            category=1
            fleet='521系'
            route='ハピラインふくい'
        elif part=='Regional' or part.startswith('Regional_'):
            category=1
            note='相鉄本線・ハピラインふくい・追加車両共用'
        if part.startswith(('LandTama','LandTokyo')):route='横須賀線'
        if part.startswith(('LandSubTokyo','LandSubHall','LandSubIsland','LandSubStair')):route='東京地下区間'
        if part.startswith('LandPSDSlide'):route='総武快速線'
        if part.startswith('LandPSDRope'):route='成田線'
        if part=='SobuBoards':route='久里浜～千葉'
        if part.startswith(PA_PREFIX):
            dest=part.partition('_')[2].removesuffix('_final')
            group=dest.partition('_')[0]
            if group in STATION_PREFIX:route=STATION_PREFIX[group]
            elif dest in WEST:route='横須賀線'
            elif dest in EAST:route='総武快速線'
            elif dest in AIR:route='総武本線・成田線'
            elif dest in BAYS:route='内房線'
            elif dest in OUTER:route='外房線'
            elif dest=='kashima_jingu':route='鹿島線'
    elif name.startswith(('Data/Routes/','Data/Slice/')):
        kind='運行・地理データ';category=4
        route={'kurihama_zushi_slice':'久里浜～逗子','yokosuka_local':'横須賀線','yokosuka_sobu_network':'広域共通'}.get(key,COMMON)
    elif ext in ('.ttf','.otf'):kind='フォント'
    elif ext in ('.metallib','.metalmap','.ushaderbytecode'):kind='シェーダー'
    elif ext in ('.dylib','.dll','.exe') or '/MacOS/' in name:kind='実行体'
    elif name.startswith('Engine/'):kind='UEランタイム'
    if retired(name):
        kind='旧表示素材';category=3;note='旧版のみ・新規出荷不可'
    return CATEGORIES[category],route,fleet,kind,note

WEST=set('kurihama kinugasa yokosuka taura higashi_zushi zushi kamakura kita_kamakura ofuna totsuka higashi_totsuka hodogaya yokohama shin_kawasaki musashi_kosugi nishi_oi shinagawa shimbashi'.split())
EAST=set('shin_nihombashi bakurocho kinshicho shin_koiwa ichikawa funabashi tsudanuma inage chiba'.split())
AIR=set('sakura narita narita_airport sawara katori'.split())
BAYS=set('goi kisarazu kimitsu hamakanaya tateyama'.split())
OUTER=set('oami kazusa_ichinomiya ohara katsuura'.split())

def row(stage,name,size,raw=None,package='',codec='',digest='',digest_type='',override=None):
    category,route,series,kind,note=override or classify(name)
    name=name.removeprefix('OpenTrainSimulator/')
    return dict(stage=stage,path=name,group=source_key(name),category=category,route=route,series=series,kind=kind,
                common=int(series==COMMON and route==COMMON),logical_bytes=size,uncompressed_bytes=size if raw is None else raw,
                package=package,codec=codec,duplicate_of='',digest_type=digest_type,digest=digest,note=note)

def regular(root,check_names=True):
    if not root.is_dir() or root.is_symlink():raise ValueError('directory required: '+str(root))
    for p in sorted(root.rglob('*')):
        name=p.relative_to(root).as_posix()
        st=p.lstat()
        if p.is_symlink() or getattr(st,'st_file_attributes',0)&0x400:raise ValueError('linked entry: '+name)
        if check_names and set(name.lower().split('/'))&DENY:raise ValueError('local content: '+name)
        if p.is_dir():continue
        if not p.is_file():raise ValueError('special file: '+name)
        yield p,name,st

def stable(p,st):
    end=p.stat()
    if (st.st_size,st.st_mtime_ns,st.st_ino)!=(end.st_size,end.st_mtime_ns,end.st_ino):
        raise ValueError('changed during audit '+str(p))

def sha(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for block in iter(lambda:f.read(262144),b''):h.update(block)
    return h.hexdigest()

def paths(rows,items):
    # An identical payload necessarily has the same size. Hashing only
    # colliding sizes bounds file I/O even for large uncompressed builds.
    sizes=Counter(st.st_size for p,n,st in items)
    for p,r,st in items:
        if (sizes[st.st_size]>1 or p.stem.lower() in BOARD_TEXTURES) and st.st_size>0:
            r.update(digest=sha(p),digest_type='SHA-256')
        stable(p,st)
        rows.append(r)

def label_duplicates(rows):
    unique={}
    for r in rows:
        if not r['digest'] or not r['logical_bytes']:continue
        k=r['stage'],r['digest_type'],r['logical_bytes'],r['digest']
        here=(r['package']+'::' if r['package'] else '')+r['path']
        if k in unique:r['duplicate_of']=unique[k]
        else:unique[k]=here

def content(root,stage):
    items=[]
    for f,n,s in regular(root):
        if not n.endswith(('.uasset','.uexp','.ubulk','.uptnl','.umap')):continue
        items.append((f,row(stage,'Content/OT/'+n,s.st_size),s))
    if not items:raise ValueError('no assets '+str(root))
    rows=[]
    paths(rows,items)
    return rows

def budget(scope,total):
    rec,cap=BUDGET_GB[scope]
    return dict(scope=scope,logical_bytes=total,recommended_bytes=rec*GB,maximum_bytes=cap*GB,
                recommended_pct=round(100*total/(rec*GB),6),maximum_pct=round(100*total/(cap*GB),6),
                limit_exceeded=total>cap*GB,status='OVER LIMIT' if total>cap*GB else 'REVIEW' if total>rec*GB else 'WITHIN')

def read_candidate(root,scope):
    rows=[];loose=[];problems=[];raw=0;disk=0;seen=Counter();members=0
    files=[]
    for p,n,s in regular(root):
        raw+=s.st_size
        key=s.st_dev,s.st_ino
        if key not in seen:
            seen[key]=s.st_nlink
            disk+=allocated(p,s)
        seen[key]-=1
        files.append(dict(path=n,logical_bytes=s.st_size,allocated_bytes=allocated(p,s)))
        if p.suffix.lower()!='.pak':
            loose.append((p,row(SHIP,n,s.st_size),s));continue
        try:
            mount,parts=catalog(p)
            if mount!='../../../':raise MissingCatalog('nonstandard mount')
        except (MissingCatalog,UnicodeError) as e:
            problems.append(n+' '+str(e))
            rows.append(row(SHIP,n,s.st_size,override=(UNRESOLVED,UNRESOLVED,UNRESOLVED,'Pak','内訳不明')))
            continue
        members+=len(parts)
        payload=0
        with p.open('rb') as stream:
            for path,r in sorted(parts.items()):
                if set(path.lower().split('/'))&DENY:raise ValueError('unwanted Pak entry '+path)
                payload+=r['stored']
                audio=''
                if '/Audio/S_OT_' in path and path.endswith(('.uexp','.ubulk')) and not r['method']:
                    stream.seek(r['payload_offset'])
                    hdr=stream.read(min(r['stored'],16384))
                    audio='Ogg Vorbis' if b'OggS' in hdr and b'\x01vorbis' in hdr else '未確認'
                rows.append(row(SHIP,path,r['stored'],r['raw'],n,audio,r['recorded_sha1'],'Pak SHA-1'))
        if payload>s.st_size:raise ValueError('Pak total')
        rows.append(row(SHIP,n+'#metadata',s.st_size-payload,package=n,
                    override=(CATEGORIES[0],COMMON,COMMON,'Pak索引・ヘッダ・余白','内包分との重複なし')))
        stable(p,s)
    if not files or any(seen.values()):raise ValueError('empty candidate or external hard links')
    paths(rows,loose)
    # Beta 4 reuses the cooked package paths to keep existing references valid.
    # Label earlier payloads from the shipped metadata, never a CLI display name.
    plist=root/'Contents/Info.plist'
    if plist.is_file() and plistlib.loads(plist.read_bytes()).get('OTRelease')=='Beta3':
        for r in rows:
            if '/SM_OT_RSO_B3U223_' in r['path']:
                r['series']='223系5000番台'
            if '/SM_OT_RSO_B3U113_' in r['path']:
                r['series']='113系 岡山'
    label_duplicates(rows)
    if sum(r['logical_bytes'] for r in rows)!=raw:raise ValueError('payload does not reconcile')
    collisions=Counter(r['path'] for r in rows if r['package'])
    summary=dict(**budget(scope,raw),board_issues=board_issues(rows),allocated_bytes=disk,files=len(files),members=members,issues=problems,
                 duplicate_paths=sorted(k for k,v in collisions.items() if v>1),old_files=sum(retired(r['path']) for r in rows),
                 vorbis_groups=len({r['group'] for r in rows if r['codec']=='Ogg Vorbis'}))
    return summary,rows,files

def logs(run):
    mem=run/'health.jsonl'
    if not mem.is_file():raise ValueError('no health log '+str(run))
    samples=[json.loads(line) for line in mem.read_text().splitlines() if line]
    active=[s for s in samples if s.get('group_rss_kib',0)>0]
    last=run/'exit.json'
    state=json.loads(last.read_text()) if last.exists() else {}
    def metric(field,op):
        v=[s[field] for s in samples if isinstance(s.get(field),(int,float))]
        return op(v) if v else ''
    rss=[s['group_rss_kib']/1024 for s in active]
    out=dict(run=run.name,exit=state.get('code',''),guard_samples=len(samples),memory_samples=len(active),
             group_rss_median_mib=round(median(rss),3) if rss else '',group_rss_peak_mib=round(max(rss),3) if rss else '',
             min_speed_pct=metric('cpu_speed_limit',min),min_free_pct=metric('memory_free_pct',min),
             max_pressure=metric('pressure',max),max_thermal=metric('thermal',max),
             status='OBSERVED' if rss else 'NOT TESTED')
    return out

def aggregate(rows,scope):
    data=defaultdict(lambda:[0,0,set(),0])
    for r in rows:
        for dim in ('category','route','series','kind','common','total'):
            val='合計' if dim=='total' else r[dim]
            if dim=='common':val='共通' if val else '個別'
            if dim=='series' and r['series']==COMMON:val='共通・対象外'
            if dim=='series' and r['series']!=COMMON:val=r['series']
            a=data[(r['stage'],dim,val)]
            a[0]+=r['logical_bytes'];a[1]+=1;a[2].add(r['group'])
            if r['duplicate_of']:a[3]+=r['logical_bytes']
    for cat in CATEGORIES:data[(SHIP,'category',cat)]
    for name in FLEET.values():data[(SHIP,'series',name)]
    for nm in ('横須賀線','総武快速線','総武本線・成田線','鹿島線','内房線','外房線','成田線','久里浜～逗子','久里浜～千葉','東京地下区間','広域共通'):
        data[(SHIP,'route',nm)]
    for (stage,dim,item),(size,count,groups,dup) in sorted(data.items()):
        bgt=''
        if stage==SHIP and dim=='category' and scope in PROFILES and item in CATEGORIES:
            bgt=int(PROFILES[scope][CATEGORIES.index(item)]*GB)
        if stage==SHIP and dim=='total':bgt=BUDGET_GB[scope][0]*GB
        yield dict(stage=stage,dimension=dim,item=item,files=count,groups=len(groups),logical_bytes=size,
                   duplicate_bytes=dup,guideline_bytes=bgt,guideline_pct=round(size*100/bgt,5) if bgt else '')

def content_groups(rows):
    groups=defaultdict(lambda:defaultdict(list))
    for r in rows:
        if r['path'].startswith('Content/OT/'):groups[r['group']][r['stage']].append(r)
    for group,stages in sorted(groups.items()):
        base=next(iter(stages.values()))[0]
        props={k:base[k] for k in ('group','category','series','route','kind')}
        def total(s):return sum(p['logical_bytes'] for p in stages.get(s,[]))
        def sizes(s):return sorted((p['path'],p['uncompressed_bytes']) for p in stages.get(s,[]))
        state='MATCH LENGTHS' if sizes(COOK)==sizes(SHIP) else 'SIZE OR FILE DIFFERENCE'
        if SHIP not in stages:state='NOT IN PAK'
        elif COOK not in stages:state='NO LOOSE COOK'
        if RAW not in stages:state+=' / NO CURRENT SOURCE'
        yield dict(**props,editor_bytes=total(RAW),cook_bytes=total(COOK),shipping_bytes=total(SHIP),
                   cook_check=state,note=base['note'])

def write_table(out,records,columns=None):
    records=list(records)
    with out.open('w',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=columns or list(records[0]),lineterminator='\n')
        w.writeheader()
        w.writerows(records)

def named(text):
    key,sep,path=text.partition('=')
    if not sep or not key or any(c in key for c in '/\\<>') or not path:raise argparse.ArgumentTypeError('label=directory')
    return key,Path(path)

def audit(opts):
    if len({x[0] for x in opts.build})!=len(opts.build):raise ValueError('duplicate build name')
    records=[];summary=[];totals=[];history=[];changes=[];previous=None
    out=opts.out
    out.mkdir(parents=True,exist_ok=True)
    for label,root in opts.build:
        report,current,files=read_candidate(root,opts.scope)
        report.update(build=label)
        summary.append(report)
        history.extend(dict(build=label,**r) for r in files)
        totals.extend(dict(build=label,**r) for r in aggregate(current,opts.scope))
        if previous:
            for idx,rows in enumerate((previous,current)):
                if idx==0:delta=Counter()
                for r in rows:
                    k=r['category'],r['group']
                    delta[k]+=r['logical_bytes']*(1 if idx else -1)
            for (category,group),value in sorted(delta.items()):
                if value:changes.append(dict(before=summary[-2]['build'],after=label,category=category,group=group,change_bytes=value))
        previous=current
    records.extend(content(opts.content,RAW))
    records.extend(content(opts.cooked,COOK))
    records.extend(current)
    label_duplicates(records)
    totals.extend(dict(build=summary[-1]['build'],**r) for r in aggregate(records,opts.scope) if r['stage']!=SHIP)
    memory=[logs(p) for p in opts.run]
    groups=list(content_groups(records))
    for stage in [RAW,COOK,SHIP]:
        s=[r for r in records if r['stage']==stage and r['path'].startswith('Content/OT/')]
        print(stage,'OT',len(s),sum(r['logical_bytes'] for r in s))
    print('Cook comparison',dict(Counter(g['cook_check'] for g in groups)))
    print('Shipping',[(r['build'],r['logical_bytes'],r['status'],r['old_files']) for r in summary])
    write_table(out/'asset_inventory.csv',records,COLUMNS)
    write_table(out/'asset_groups.csv',groups)
    write_table(out/'breakdown.csv',totals)
    write_table(out/'shipping_files.csv',history)
    write_table(out/'shipping_changes.csv',changes,['before','after','category','group','change_bytes'])
    write_table(out/'duplicates.csv',[r for r in records if r['duplicate_of']],COLUMNS)
    if memory:write_table(out/'runtime_memory.csv',memory)
    else:
        (out/'runtime_memory.csv').write_text('status\nNOT TESTED\n',encoding='utf-8-sig')
    (out/'budget.json').write_text(json.dumps(dict(builds=summary,
        inventory_build=summary[-1]['build'],runtime_runs=len(memory),
        memory_status='OBSERVED' if any(m['memory_samples'] for m in memory) else 'NOT TESTED'),
        ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    if any(r['limit_exceeded'] for r in summary):
        print('OVER LIMIT: '+', '.join(r['build'] for r in summary if r['limit_exceeded']),file=sys.stderr)
        return 2
    if any(r['issues'] for r in summary):print('Partial catalogue',file=sys.stderr);return 3
    if opts.candidate and (summary[-1]['old_files'] or summary[-1]['duplicate_paths'] or summary[-1]['board_issues']):
        print('REJECT: legacy or incomplete display resources or overlapping Pak entries',summary[-1]['board_issues'],file=sys.stderr)
        return 4
    return 0

def parser():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--build',type=named,action='append',required=True,metavar='LABEL=DIR',
                   help='Expanded Shipping app/tree. Repeat oldest first, current last.')
    p.add_argument('--scope',choices=list(BUDGET_GB),default='extended')
    p.add_argument('--content',type=Path,default=PROJECT/'Content/OT')
    p.add_argument('--cooked',type=Path,default=PROJECT/'Saved/Cooked/MacNoEditor/OpenTrainSimulator/Content/OT')
    p.add_argument('--run',type=Path,action='append',default=[],help='Guarded game run directory. Repeat as needed.')
    p.add_argument('--candidate',action='store_true',help='Reject a latest candidate with retired assets.')
    p.add_argument('--out',type=Path,default=PROJECT/'Reports/AssetBudget')
    return p
if __name__=='__main__':raise SystemExit(audit(parser().parse_args()))
