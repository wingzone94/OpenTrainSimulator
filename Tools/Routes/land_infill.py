"""Fill only unclassified surroundings from MLIT L03-b-21 (CC BY 4.0).
Source archives in the local geo/land directory. Use branch_land.py first.
A 100 m cell indicates broad land use only. Never infer an individual building,
crossing, water surface at the rail centre, track geometry or a railway signal.
"""
from collections import Counter,defaultdict
from pathlib import Path
from zipfile import ZipFile
import csv,math,struct
from branch_survey import coordinates,marks
from nfetch import lines
root=Path(__file__).resolve().parents[2]
folder=Path('../land')

def grid(lon,lat):
    # Each primary mesh spans 1 degree longitude by 2/3 degree latitude.
    # 8 x 8 secondary, 10 x 10 tertiary and 10 x 10 tenth-mesh divisions.
    x=math.floor((lon-100)*800)
    y=math.floor(lat*1200)
    return (y//800)*100+x//800, (y//100%8)*100000 + (x//100%8)*10000 + (y//10%10)*1000 + (x//10%10)*100 + (y%10)*10 + (x%10)

def read_cells(nums):
    known={1:'f',2:'f',5:'g',6:'p',7:'r',16:'p'}
    results={}
    for num,requested in sorted(nums.items()):
        archive=folder/f'L03-b-21_{num}-jgd2011_GML.zip'
        assert archive.is_file(),num
        table=bytearray(780000)
        with ZipFile(archive) as z:
            dbf=z.read(f'L03-b-21_{num}.dbf')
        n,h,stride=struct.unpack_from('<IHH',dbf,4)
        assert h==129 and stride==23 and dbf[32:40]==b'L03b_001' and dbf[64:72]==b'L03b_002'
        assert n<=640000 and len(dbf)>=h+n*stride
        for pos in range(h,h+n*stride,stride):
            if dbf[pos]!=32:continue
            idx=int(dbf[pos+5:pos+11])
            if idx not in requested:continue
            category=int(dbf[pos+11:pos+15])
            table[idx]=ord(known.get(category//100,'.'))
        results[num]=table
        print(num,n,'cells, queried',len(requested),flush=True)
    return results

def apply():
    with open('../land-use.csv',newline='') as f: data=list(csv.DictReader(f))
    points={k:coordinates(marks(lines[k][2])) for k in {r['line'] for r in data}}
    obs={}
    required=defaultdict(set)
    cols=['left_near','left_far','right_near','right_far']
    for row in data:
        key=row['line']
        for i,col in enumerate(cols):
            if row[col]!='.': continue
            side=-1 if i<2 else 1
            back=(21,35,49) if not i%2 else (72,99,131)
            refs=[]
            for dm in (6.,19.):
                for d in back:
                    ident=grid(*points[key](int(row['m'])+dm,d*side))
                    required[ident[0]].add(ident[1])
                    refs.append(ident)
            obs[key,row['m'],col]=refs
    grids=read_cells(required)
    changed=defaultdict(Counter)
    codes=defaultdict(list)
    rec=[]
    for row in data:
        key=row['line']
        for col in cols:
            if row[col]!='.': continue
            at=obs[key,row['m'],col]
            v,c=Counter(chr(grids[g][i] or 46) for g,i in at).most_common(1)[0]
            if c<4 or v=='.':continue
            row[col]=v
            rec.append([key,row['m'],col,v,c])
            changed[key][v]+=1
        codes[key].append(''.join(row[k] for k in cols+['centre']))
    linesout=['// OSM via OpenFreeMap + MLIT N02. Unknown plots supplemented from L03-b 2021.',
              '// See docs/Navigation.md. Five bytes per 25 m. No building outlines inferred.']
    by_code=[]
    for key,group in codes.items():
        print(key,len(group),dict(changed[key]),flush=True)
        linesout.append(f'inline constexpr char cover_{key}[]=')
        for j in range(0,len(group),22):linesout.append('    "'+''.join(group[j:j+22])+'"')
        linesout[-1]+=';'
        by_code.append('    {"'+key+'",cover_'+key+','+str(len(group))+'},')
    linesout+=['inline constexpr Surrounding CoverTable[]={',*by_code,'};']
    assert len(data)==11876 and len(rec)>0
    (root/'Source/OTGame/Private/Drive/BranchLand.inl').write_text('\n'.join(linesout)+'\n')
    with open('../land-infill.csv','w',newline='') as f:
        w=csv.writer(f)
        w.writerow(['line','m','side','class','observations_of_six'])
        w.writerows(rec)
    print(len(data),'rows,',len(rec),'infilled plots of',len(obs),'unclassified')
if __name__=='__main__':apply()
