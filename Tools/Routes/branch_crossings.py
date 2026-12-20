"""Merge station-normalised MLIT intersections with checked OSM route names.
Input: navigation_crossings.py and mapmake.py intermediate tables. Never infer
a national route number from an unrelated nearby (e.g. parallel) road.
"""
from pathlib import Path
import argparse,csv,io,re
root=Path(__file__).resolve().parents[2]
drive=root/'Source/OTGame/Private/Drive'
refs=root/'docs/NavigationRoads.csv'
inl=drive/'RoadCrossings.inl'
header='    // Branch road labels. See Tools/Routes/branch_crossings.py.'
corridors={'gt':('国府津','沼津'),'ng':('大船','横浜'),'un':('岡山','宇野'),
           'ab':('我孫子','成田'),'na':('千葉','成田空港')}
# Each key is (corridor, local metres). A single notice groups the
# carriageways of one road, never distinct crossings of that road.
labels={
 'ab':[(3208,356),(13544,None),(15174,356,'印西バイパス'),((29366,29386),464,'北千葉道路')],
 'gt':[(1845,'小田原厚木道路'),(7270,255),(14728,246),(18695,None),
       ((19350,19351),'東名高速道路'),((20513,20531,20559),'東名高速道路'),
       ((27159,27175,27179),'東名高速道路'),((27313,27314),'東名高速道路'),
       ((32307,32309),'東名高速道路'),(34646,138,'御殿場バイパス'),
       ((37166,37167),'東名高速道路'),((53261,53262),'伊豆縦貫自動車道'),
       (57145,1,'沼津バイパス'),(59742,414)],
 'na':[(916,126),((2596,2638),16,'東京環状'),((2617,2628),'京葉道路'),
       ((11453,11454),'東関東自動車道'),(18498,51),(21248,296),(26221,409),
       (27347,51,'成田街道'),(31277,408,'空港通り'),(33586,51,'佐原街道'),
       ((34811,34816),'東関東自動車道'),(39288,None),((39650,39661,39670),'新空港自動車道')],
 'ng':[(7225,'横浜横須賀道路'),(10569,16),
       ((18283,18286,18291),'首都高速 狩場線'),
       ((18507,18531),'首都高速 横羽線'),((18691,18707),'首都高速 横羽線'),
       (19236,16),((19755,19773),'首都高速 横羽線'),((19770,19793),16),
       (19857,None),((21320,21325),1)],
 'un':[(4670,2),(24224,30)]}
def load(path):
    with path.open(encoding='utf-8-sig') as fp:return list(csv.DictReader(fp))
def generate(folder):
    entries=[x for x in load(refs) if x['区間軸'] not in corridors]
    assert len(entries)==149 and int(entries[-1]['ID'])==148
    base=inl.read_text().split(header)[0].rstrip().removesuffix('};').rstrip()
    assert base.endswith(',') and '    {"ab",' not in base
    sections={}
    for line,groups in labels.items():
        for loc,name,*extra in groups:
            whole=(loc,) if type(loc)==int else loc
            for m in whole:
                assert (line,m) not in sections
                sections[line,m]=whole[0],name,'' if not extra else extra[0]
    placed={}
    rows=[]
    def add(axis,m,group,ref,hint,category,origin,c,x,y,pref=False):
        i=149+len(rows)
        motor=isinstance(ref,str)
        label='' if ref is None else ref if motor else ('県道' if pref else '国道')+str(ref)+'号'
        if hint and hint!=label:label+=' '+hint
        if ref is None:
            note='保留・特定不足'
            uid=''
        else:
            key=(axis,group)
            uid=placed.setdefault(key,(i,label,ref,motor,pref))[0]
            assert placed[key][1]==label
            note='使用・概算' if uid==i else '統合'
        rows.append([i,note,uid,label,axis,m,category,origin,c,x,y,
            f'https://maps.gsi.go.jp/#15/{y}/{x}/&base=std',*corridors[axis]])
    for row in load(folder/'new_roads.csv'):
        k,m=row['route'],int(row['m'])
        if k not in corridors:continue
        group,ref,hint=sections.pop((k,m))
        add(k,m,group,ref,hint,row['road'],row['source'],row['state'],row['lon'],row['lat'])
    assert not sections,sections
    last={}
    for r in load(folder/'nav/pref.csv'):
        k,m=r['edge'],int(r['mark'])
        if k not in corridors:continue
        num=int(r['ref'])
        group=last.get((k,num),-1000)
        if abs(m-group)>40:group=m
        last[k,num]=group
        add(k,m,group,num,r['name'],'prefectural','OSM',r['class'],r['lng'],r['lat'],True)
    additions=[header]
    for (axis,m),(i,name,ref,motor,pref) in sorted(placed.items()):
        assert not any(ch in name for ch in '\n"\\')
        suffix='true' if motor else 'false,'+str(ref)+(',true' if pref else '')
        additions.append('    {"%s",%d.,"%s",%s}, // %d'%(axis,m,name,suffix,i))
    csvtext=refs.read_text(encoding='utf-8-sig').splitlines()[:150]
    buf=io.StringIO()
    writer=csv.writer(buf,quoting=csv.QUOTE_ALL,lineterminator='\n')
    writer.writerows(rows)
    refs.write_text('\n'.join(csvtext)+'\n'+buf.getvalue(),encoding='utf-8-sig')
    inl.write_text(base+'\n'+'\n'.join(additions)+'\n};\n')
    print('PASS',len(rows),'candidates',len(placed),'events',sum(not t[3] for t in rows),'unresolved')
if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    generate(cli.parse_args().folder)
