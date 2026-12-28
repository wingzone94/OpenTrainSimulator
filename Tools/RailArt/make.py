"""blender -b -t 1 --factory-startup --python-exit-code 1 --python Tools/RailArt/make.py -- base"""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from mesh import Mesh, setup, save, pi, sin, cos
import bpy
def base():
    setup()
    m=Mesh('Gauge')
    m.box(.5,.30,.175,1,.60,.35,'metal')
    m.panel('x',(.98,.45,.18),.18,.18,.03,.01,'Glass')
    m.build()
    m=Mesh('Sky')
    n=64;h=28
    def pt(i,j):
        a=2*pi*i/n;p=1.57-1.76*j/h
        return (100*cos(a)*cos(p),100*sin(a)*cos(p),100*sin(p))
    for i in range(n):
        for j in range(h):
            ij=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
            m.face([pt(a,b) for a,b in ij],'white',[(a/n,1-b/h) for a,b in ij])
    m.build()
    save('Calibration')
if __name__=='__main__':
    for arg in sys.argv[sys.argv.index('--')+1:]:
        if arg=='base':base()
        elif arg in ('113','E217','E235'):
            import cars
            cars.generate(arg)
        elif arg=='shonan':
            import cars
            cars.generate_shonan()
        elif arg=='tokaidogreen':
            import cars
            cars.generate_tokaido()
        elif arg=='regional':
            import regional
            regional.generate()
        elif arg=='route':
            import scenery
            scenery.generate()
        elif arg=='peaks':
            import peaks
            peaks.generate()
        elif arg=='tama':
            import tama
            tama.generate()
        elif arg=='gates':
            import gates
            gates.generate()
        elif arg=='metro':
            import metro
            metro.generate()
        elif arg=='tokyoway':
            import tokyo_way
            tokyo_way.generate()
        elif arg=='town':
            import town
            town.generate()
        elif arg=='tokyo':
            import tokyo
            tokyo.generate()
        elif arg=='collectors':
            import collectors
            collectors.generate()
        elif arg=='limited':
            import limited
            limited.generate()
        elif arg=='traffic':
            import traffic
            traffic.generate()
        elif arg=='canary':
            import canary
            canary.generate()
        elif arg=='cabs':
            import cabs
            cabs.generate()
        else:raise SystemExit('Unknown family '+arg)
