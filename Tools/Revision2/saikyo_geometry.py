"""Export the exact pre-Blender E233 geometry to a simple inspection stream.

Faces contain material index, AO, vertex count, then signed little-endian
XYZ triples (0.5 mm). This is a tooling format, not a packaged game asset.
"""
import sys
import json
import struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'RailArt'))
from saikyo import Body,TINT
from palette import PALETTE

def export(dest,factory=Body):
    dest.mkdir(parents=True,exist_ok=True)
    swatches={}
    for filename,role,lod in [('Front','Front',0),('Coach','Coach',0),('Rear','Rear',0),('Mid','Front',1),('Far','Front',2)]:
        buf=bytearray()
        mesh=factory(role,lod)
        for part,vertices,key,ao,soft in mesh.faces:
            if key not in swatches:
                base,tint=TINT.get(key,(key,(1.,)*3))
                rgb,rough,metal,light=PALETTE[base]
                swatches[key]=[len(swatches),*[round(int(rgb[i*2:i*2+2],16)*t**(1/2.2)) for i,t in enumerate(tint)],rough,metal,light]
            buf.extend((swatches[key][0],round(ao*180),len(vertices)))
            for p in vertices:buf.extend(struct.pack('<hhh',*(round(x*2000) for x in p)))
        (dest/(filename+'.bin')).write_bytes(buf)
        print(filename,len(mesh.faces),len(buf))
    (dest/'materials.json').write_text(json.dumps(swatches,indent=1))

if __name__=='__main__':export(Path(sys.argv[1]))
