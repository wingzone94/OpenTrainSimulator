"""Short-range visibility bake on actual geometry, independent of sun position.
Linear AO at corners keeps blind recesses dark even with CSM turned off. Blender
vertices have already been converted to centimetres. No lightmaps or textures
are written by this pass.
"""
from math import pi,cos,sin,sqrt
from mathutils import Vector
from mathutils.bvhtree import BVHTree


def visibility(vertices, faces, weights, reach=24., samples=9):
    rays=[]
    for i in range(samples):
        r=sqrt((i+.5)/samples)
        theta=pi*(3-sqrt(5))*i
        rays.append((cos(theta)*r,sin(theta)*r,sqrt(1.-r*r)))
    loc=[Vector(p) for p in vertices]
    scene=BVHTree.FromPolygons(loc,faces)
    memo={}
    out=[]
    for face in faces:
        normal=(loc[face[1]]-loc[face[0]]).cross(loc[face[2]]-loc[face[0]])
        normal.normalize()
        if normal.length_squared<.5:
            out.extend(weights[len(out):len(out)+len(face)])
            continue
        axis=Vector((0,0,1) if abs(normal.z)<.83 else (1,0,0)).cross(normal).normalized()
        other=normal.cross(axis)
        directions=[axis*x+other*y+normal*z for x,y,z in rays]
        grid=tuple(round(a*20) for a in normal)
        for vid in face:
            key=(vid,grid)
            if key not in memo:
                p=loc[vid]+normal*.105
                vis=0.
                for direction in directions:
                    distance=scene.ray_cast(p,direction,reach)[3]
                    if distance is not None:vis+=1.-distance/reach
                memo[key]=.18+.82*(1.-vis/samples)**1.54
            v=weights[len(out)]
            out.append(v*memo[key])
    assert len(out)==len(weights)
    return out
