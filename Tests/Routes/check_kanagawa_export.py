"""Cross-check individual FBX geometry, names, import bounds and glTF faces."""
import argparse,csv,time
from pathlib import Path
from check_saikyo_export import check,child,use_blender
FLEET={'2090K':(280,True),'209500K':(295,False),'E2331000':(295,False),
       '205Y':(280,True),'E2336000':(295,False)}
def main():
    p=argparse.ArgumentParser()
    p.add_argument('files',type=Path)
    p.add_argument('report',type=Path)
    p.add_argument('--glb',type=Path)
    p.add_argument('--reader',type=Path,default=Path('/Applications/Blender.app/Contents/Resources/4.5/scripts/addons_core/io_scene_fbx'))
    p.add_argument('--delay',type=float,default=.05)
    args=p.parse_args()
    parse=use_blender(args.reader)
    def named(path):
        raw,version=parse(path)
        for kind in ('Geometry','Model'):
            obj=child(child(raw,'Objects'),kind)
            assert obj.props[1]==Path(path).stem.encode()+b'\x00\x01'+kind.encode(),(path,kind,obj.props[:2])
        return raw,version
    rows=[]
    for code,(width,six) in FLEET.items():
        for role in ['Front','Rear','Coach']+(['Six'] if six else []):
            prev=2**32
            for level in range(3):
                stem=f'Opp{code}_{role}_L{level}'
                card=args.glb/(stem+'.glb') if args.glb and not level else None
                row=check(args.files/(stem+'.fbx'),named,card,width)
                assert 0<row[2]<prev
                prev=row[2]
                rows.append(row)
                print(*row[:7],flush=True)
                time.sleep(args.delay)
    assert len(rows)==len(set(row[-1] for row in rows))==51
    args.report.parent.mkdir(parents=True,exist_ok=True)
    with args.report.open('w',encoding='utf-8-sig',newline='') as stream:
        csv.writer(stream,lineterminator='\n').writerows([['file','vertices','triangles','width_mm','height_mm',
            'Blender_FBX_parser','GLB_faces','UE4_import','sha256']]+rows)
    print('PASS 5 trains, 17 body variants, 51 distinct FBX files')
if __name__=='__main__':main()
