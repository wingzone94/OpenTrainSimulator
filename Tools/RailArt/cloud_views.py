"""Fixed-light source comparisons. No FBX export, production AO, UE or GPU acceptance."""
from pathlib import Path
import tempfile,subprocess,sys,json,csv
import numpy as np
from PIL import Image,ImageDraw
from quality_compare import snapshot,W,H

# sys.argv[:3] supplies root and rasterizer to the shared comparison module.
out=Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=False)
tool=Path('Tools/RailArt')
names=list(dict.fromkeys((tool/'quality_modules.txt').read_text().split()+[
    'RSO_B3'+family+'_'+role for family in ['Y115','KE5'] for role in ['End','Rear','Mid','Pan']]+['RSO_B3KE5_Desk']))
part,count=map(int,sys.argv[3:5])
directions=[(1,0,0),(-1,0,0),(0,-1,0),(0,1,0),(1,-1,.18),(1,1,.18),(-1,-1,.18),(-1,1,.18),
            (0,0,1),(0,0,-1),(1,-.42,.19),(-1,.42,.19)]
def source(n):
    if sys.argv[5:6]==['--regional']:
        return n.replace('B3KE5_PanSpare','B3KE5_Pan')
    return n.replace('B3Y115','B3Y113').replace('B3KE5','B3N233')
def draw_pair(name,before,after,baseline="e645dd5",candidate="RC4",regional=False):
    meshes=[np.fromfile(f,dtype='f').reshape(-1,9) for f in (before,after)]
    for data in meshes:
        if not (len(data)>0 and len(data)%3==0 and np.isfinite(data).all()):raise ValueError(name)
    xyz=np.concatenate([d[:,:3] for d in meshes])
    lo,hi=xyz.min(axis=0),xyz.max(axis=0)
    center=(lo+hi)/2
    sheet=Image.new('RGB',(W*4,(H+25)*6),'#102036')
    pen=ImageDraw.Draw(sheet)
    delta=[]
    for j,v in enumerate(directions):
        normal=np.array(v,dtype=float)
        normal/=np.linalg.norm(normal)
        right=np.cross([0,0,1] if abs(normal[2])<.999 else [0,1,0],normal)
        right/=np.linalg.norm(right)
        up=np.cross(normal,right)
        width=1.1*max(abs(right)@(hi-lo),abs(up)@(hi-lo)*W/H,.05)
        point=center.copy()
        if j>=10:
            point[0]+=(hi[0]-lo[0])*(.39 if j==10 else -.39)
            width=min(width,max((hi[0]-lo[0])*.42,(hi[2]-lo[2])*2.05,(hi[1]-lo[1])*1.45))
        frames=[]
        for i,mesh in enumerate(meshes):
            if regional:
                # RegionalBody emits flat-shaded pairs with opposite winding for
                # double-sided panels. Drawing both at equal depth causes speckle.
                faces=mesh.reshape(-1,3,9)
                mesh=faces[(faces[:,0,3:6] @ normal)>0].reshape(-1,9)
            frame=snapshot(mesh,v,point,width)
            x=(j%2*2+i)*W;y=j//2*(H+25)
            pen.text((x+7,y+5),'%02d    %s   |   %s'%(j+1,source(name) if i==0 else name,baseline if i==0 else candidate),fill='white')
            sheet.paste(Image.fromarray(frame),(x,y+25))
            frames.append(frame)
        delta.append(int(np.any(frames[0]!=frames[1],axis=2).sum()))
    sheet.save(out/(name+'.jpg'),quality=88,subsampling=0)
    return [name,source(name),len(meshes[0])//3,len(meshes[1])//3,*delta]
with (out/'measurements.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow(['candidate','comparison','before_L0','after_L0']+['pixels_%02d'%(i+1) for i in range(12)])
    if sys.argv[5:6]==['--regional']:
        import time
        before,after,base_label,new_label=sys.argv[6:]
        old={p.stem:p for p in Path(before).glob('*.bin')}
        new={p.stem:p for p in Path(after).glob('*.bin')}
        if not old or old.keys()!=new.keys():
            raise ValueError('Regional model sets differ or are empty')
        for name in sorted(old):
            w.writerow(draw_pair(name,old[name],new[name],base_label,new_label,regional=True))
            f.flush()
            time.sleep(.5)
        sys.exit(0)
    if sys.argv[5:]==['--exported']:
        from extra_views import comparisons
        with tempfile.TemporaryDirectory() as cache:
            w.writerows(comparisons(Path(cache),draw_pair))
        sys.exit(0)
    subset=names[part::count]
    for first in range(0,len(subset),15):
        batch=subset[first:first+15]
        with tempfile.TemporaryDirectory() as cache:
            a=Path(cache)/'before'
            b=Path(cache)/'after'
            for dest,folder,assets in [(a,Path('previous')/tool,list(map(source,batch))),(b,tool,batch)]:
                dest.mkdir()
                subprocess.run(['node',tool/'quality_stream.cjs',folder/'PhotoFleet',dest,*assets],check=True)
            for n in batch:w.writerow(draw_pair(n,a/(source(n)+'.bin'),b/(n+'.bin')))
        print(first,len(batch),flush=True)
        f.flush()
