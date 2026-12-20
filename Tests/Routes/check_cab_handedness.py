"""Check asymmetric reference features in the final signed FBX coordinate system.

The reference camera looks towards -X, with +Z up. Screen right is therefore
+Y in a right-handed FBX before UE's single conversion. Use literal features
rather than another export of the same code, which would hide a double flip.
"""
import argparse
from pathlib import Path
from check_saikyo_export import child,use_blender

# (cab detail, Y millimetres, Z millimetres). Part positions in the game
# model, not measurements or a certification of the actual rolling stock.
FEATURES={
    '2090K':('six-door card, lower left',-1002.,1597.),
    '209500K':('unit card, left pane',-775.5,3108.),
    '205Y':('socket on the right',1031.,1054.),
    'E2336000':('right skirt vent',791.,450.),
    'E2331000':('right skirt vent',816.5,324.5),
    'E2337000':('right skirt vent',816.5,324.5),
}

def check(folder,parse):
    for code,(label,y,z) in FEATURES.items():
        name=f'Opp{code}_Front_L0.fbx'
        root,version=parse(str(folder/name))
        assert version==7400
        verts=child(child(child(root,'Objects'),'Geometry'),'Vertices').props[0]
        end={(round(b*10,1),round(c*10,1)) for a,b,c in zip(verts[::3],verts[1::3],verts[2::3]) if a>930}
        assert (y,z) in end and (-y,z) not in end,(name,label,'reversed or missing')
        print('PASS',code,label)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('files',type=Path)
    p.add_argument('--reader',type=Path,default=Path('/Applications/Blender.app/Contents/Resources/4.5/scripts/addons_core/io_scene_fbx'))
    args=p.parse_args()
    check(args.files,use_blender(args.reader))
