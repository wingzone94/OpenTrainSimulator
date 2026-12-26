"""Add newer corridors to the cab map: axis, crossings of numbered roads, map tiles.
Usage: nav_append.py FOLDER (geo/nav after mapmake.py vector) GENERATED_AXIS.inl
Existing rows and tiles are kept byte for byte; only colour tiles are added.
"""
import csv,json,re,struct,sys,zlib
from pathlib import Path
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parents[2];drive=root/'Source/OTGame/Private/Drive'
folder,axis=map(Path,sys.argv[1:3])
def split(text):
    head,rest=text.split('inline constexpr RasterEdge RasterSections[]={')
    knots=re.findall(r'^    \{[-\d.]+,[-\d.]+,[-\d.]+\},$',head,re.M)
    return head[:head.index('{\n')+2],knots,re.findall(r'\{"(\w+)",(\d+),(\d+)\}',rest)
head,knots,edges=split((drive/'NavigationAxis.inl').read_text());_,more,new=split(axis.read_text())
keys={k for k,_,_ in new};keep=[e for e in edges if e[0] not in keys];last=max(int(e[2]) for e in keep)
knots=knots[:last]+more
rows=['    {"%s",%s,%s},'%e for e in keep]+['    {"%s",%d,%d},'%(k,last+int(a),last+int(b)) for k,a,b in new]
(drive/'NavigationAxis.inl').write_text(head+'\n'.join(knots)+'\n};\ninline constexpr RasterEdge RasterSections[]={\n'+'\n'.join(rows)+'\n};\n')
mark='    // Newer corridors. See Tools/Routes/nav_append.py.'
f=drive/'RoadCrossings.inl';base,_,was=f.read_text().partition(mark);base=base.rstrip().removesuffix('};').rstrip()
# Rows of corridors that are not in this run stay as they are.
out=[mark]+[r for r in re.findall(r'^    \{"\w+",.*$',was,re.M) if r.split('"')[1] not in keys];seen={}
for r in sorted(csv.DictReader((folder/'pref.csv').open(encoding='utf-8-sig')),key=lambda r:(r['edge'],int(r['mark']))):
    k,m,n=r['edge'],int(r['mark']),int(r['ref'])
    # Tokyo's own roads are not prefectural ones; leave those unlabelled.
    lon,lat=float(r['lng']),float(r['lat'])
    if lat>35.60 and lat<35.79 and lon>139.56:continue
    if m-seen.get((k,n),-1000)<=60:continue
    seen[k,n]=m;out.append('    {"%s",%d.,"県道%d号",false,%d,true},'%(k,m,n,n))
f.write_text(base+'\n'+'\n'.join(out)+'\n};\n')
dest=root/'Data/Routes/CabMap.bin';old=dest.read_bytes();count=struct.unpack_from('<I',old,4)[0]
bank=[]
for i in range(count):
    x,y,at,c,a=struct.unpack_from('<HHIII',old,8+16*i);bank.append((x,y,old[at:at+c],old[at+c:at+c+a]))
have={b[:2] for b in bank};added=0
for x,y in map(tuple,json.loads((folder/'cells.json').read_text())):
    if (x,y) in have:continue
    img=np.asarray(Image.open(folder/'render'/f'{x//2}_{y//2}.png').convert('RGB'),dtype=np.uint16)
    a=img[y%2*256:y%2*256+256,x%2*256:x%2*256+256];v=((a[:,:,0]>>3)<<11)|((a[:,:,1]>>2)<<5)|(a[:,:,2]>>3)
    bank.append((x,y,zlib.compress(v.astype('<u2').tobytes(),2),b''));added+=1
part=dest.with_suffix('.tmp');at=8+16*len(bank)
with part.open('wb') as o:
    o.write(struct.pack('<4sI',b'OTM2',len(bank)))
    for x,y,c,a in bank:o.write(struct.pack('<HHIII',x,y,at,len(c),len(a)));at+=len(c)+len(a)
    for x,y,c,a in bank:o.write(c);o.write(a)
part.replace(dest)
print('knots',len(knots),'sections',len(rows),'crossings',len(out)-1,'tiles',count,'+',added,dest.stat().st_size//1000000,'MB')
