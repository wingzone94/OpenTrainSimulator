"""Check final-output schematic bounds from test_area, independent of Metal and Slate.
The Japanese em size rounds to 13, 14 or 19 px in the 1280-wide viewport.
This is a geometry check. It cannot prove the actual font or color on screen.
"""
import csv,collections,itertools,math,sys
def overlap(a,b):
    return min(a[2],b[2])-max(a[0],b[0]),min(a[3],b[3])-max(a[1],b[1])
def hit(a,b):
    x,y=overlap(a,b)
    return x>0.5 and y>0.5
def draw(rows):
    rails=[];items=[];dots=[]
    for r in rows:
        x,y,a,b,c=map(float,(r[k] for k in ('x','y','param1','param2','param3')))
        kind,name=r['type'],r['label']
        if kind=='rail':
            if abs(x-a)<.5 or abs(y-b)<.5:
                rails.append((min(x,a)-c/2,min(y,b)-c/2,max(x,a)+c/2,max(y,b)+c/2))
            continue
        if kind not in ('caption','parallel'):
            radius=11 if int(r['call'])>=0 else 4
            dots.append((name,(x-radius,y-radius,x+radius,y+radius)))
        if kind=='dot':continue
        # Literal em-box for Japanese, half for Latin, one px internal bearing.
        em=round(9.6*(a or 1.01))*4/3
        size=em-1
        if kind in ('station','parallel'):
            pad=25 if a>=1.35 else 19.5 if int(r['call'])>=0 else 17
            top=y+pad if b else y-pad-(len(name)-1)*a*13.4
            box=(x-size/2,top-size/2,x+size/2,top+size/2+(len(name)-1)*a*13.4)
        else:
            if kind=='short':
                if name=='蘇我':x-=26
                else:y+=c
            w=em*sum(.53 if ch.isascii() else 1.0 for ch in name)-1
            box=x-w/2,y-size/2,x+w/2,y+size/2
        items.append((name,box))
    return items,rails,dots
def check(rows):
    items,rails,dots=draw(rows)
    for word,box in items:
        if box[0]<14 or box[1]<57 or box[2]>1266 or box[3]>578:
            yield ('margin',word,tuple(round(t) for t in box))
        for rail in rails:
            if hit(box,rail):yield('rail',word,tuple(round(t) for t in rail))
        for other,marker in dots:
            if hit(box,marker):yield('marker',word,other)
    for (a,ba),(b,bb) in itertools.combinations(items,2):
        if hit(ba,bb):yield('label',a,b)
if __name__=='__main__':
    services=collections.defaultdict(list)
    with open(sys.argv[1],encoding='utf-8-sig') as source:
        for row in csv.DictReader(source):services[row['service']].append(row)
    issues=collections.defaultdict(set)
    for name,data in services.items():
        for x in check(data):issues[x].add(name)
    for x,names in issues.items():print(*x,len(names),next(iter(sorted(names))))
    assert len(services)==72 and 'svc_b3_un_uno_115' in services,len(services)
    if issues:raise SystemExit(str(len(issues))+' collisions')
    print('PASS map label clearance across',len(services),'services')
