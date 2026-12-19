"""Export local typography instructions for the portable atlas rasterizer.

A shared layout drives both the NumPy pipeline and the proof renderer. Keep
the intermediate mask tables private and out of the Content directory.
"""
import json,sys
from pathlib import Path
import headboards as car
import sobu_boards as east
import platform_panels as station

class Slice:
    def __init__(self,parent,bounds):
        self.parent=parent
        self.bounds=bounds
    def __imul__(self,ratio):
        self.parent.ops.append(['multiply',*self.bounds,ratio])
        return self

class Canvas:
    def __init__(self,w,h):
        self.ops=[]
        self.w=w
        self.h=h
        self.light=self
    def label(self,text,color,box,tracking=0,gain=1.,family='board'):
        self.ops.append(['type',*box,family,text,color,tracking,gain])
    def top_shade(self):self.ops.append(['top'])
    def bounds(self,index):
        def limits(i,n):
            if isinstance(i,int):return i,i+1
            a,b,k=i.indices(n)
            assert k==1
            return a,b
        y,x=index if isinstance(index,tuple) else (index,slice(None))
        a,b=limits(x,self.w);c,d=limits(y,self.h)
        return a,c,b-a,d-c
    def __getitem__(self,index):return Slice(self,self.bounds(index))
    def __setitem__(self,index,val):
        if not isinstance(val,Slice):self.ops.append(['fill',*self.bounds(index),val])

def export(tool,font,dest):
    dest.mkdir(exist_ok=True,parents=True)
    station.validate()
    families=station.fonts(tool,font)
    families['board']=car.load_glyphs(str(tool),str(font),east.alphabet())
    bundle={}
    plan={}
    for name,face in families.items():
        metrics={}
        with (dest/(name+'.raw')).open('wb') as f:
            for c,(im,x,y,adv) in face.items():
                metrics[c]=[f.tell(),im.shape[1],im.shape[0],x,y,adv]
                f.write(im.tobytes())
        bundle[name]=metrics
    for kind in ('CarSigns','SobuBoards'):
        panels=[]
        def record(name,row,x,y,w,h,step):
            f=Canvas(w//step,h//step);f[:]=car.INK
            panels.append([name,row,x,y,w,h,step,6,6,f.ops])
            return f
        if kind=='CarSigns':car.make(None,record)
        else:east.paint(None,None,record)
        plan[kind]=panels
    # Keep the same fixed plates on the separate eastern atlas. Other
    # display cells are drawn only when a material actually addresses them.
    plan['SobuBoards']+=[p for p in plan['CarSigns'] if p[2]>=3072 or p[0]=='train113' and p[1]==0]
    platforms=[]
    for i,canvas in station.render(families,Canvas):
        name=station.PANELS[i%32]['ja']
        platforms.append([name,i,(i%4)*1024+16,(i//4)*256+8,992,240,1,16,8,canvas.ops])
    plan['PlatformPanels']=platforms
    for key,table in plan.items():
        assert all(op[6] and all(c in bundle[op[5]] for c in op[6]) for p in table for op in p[-1] if op[0]=='type')
        print(key,len(table))
        (dest/(key+'.json')).write_text(json.dumps(table,ensure_ascii=False,separators=(',',':')))
    (dest/'faces.json').write_text(json.dumps(bundle,ensure_ascii=False,separators=(',',':')))

if __name__=='__main__':
    if len(sys.argv)!=4:raise SystemExit('sign_plan.py LETTERS BIZ_BOLD_TTF OUTPUT')
    export(*(Path(p).resolve() for p in sys.argv[1:]))
