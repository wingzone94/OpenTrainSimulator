"""Rail level, side relief and covered hills from cached GSI DEM10B tiles.
国土地理院「地理院タイル（標高タイル）」を加工して作成。 Offline; no network access.
"""
import sys
from pathlib import Path
from statistics import median
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Revision2'))
from ground_sections import coordinates,tile
from branch_path import smooth,limit
WIDTHS=(-330,-165,-55,0,55,165,330)
def sections(parts,cache,step=25):
    pos=coordinates([[m,*p] for m,n,p,q in parts]+[[parts[-1][1],*parts[-1][-1]]]);tiles={};out=[];lost=set()
    n=round(parts[-1][1])//step+1
    for i in range(n):
        row=[]
        for w in WIDTHS:
            k,(x,y)=tile(*pos(i*step,w))
            if k not in tiles:
                f=cache/f'{k[0]}_{k[1]}.txt';tiles[k]=[r.split(',') for r in f.read_text().splitlines()] if f.exists() else None
                if tiles[k] is None:lost.add(k)
            v=None if tiles[k] is None else tiles[k][y][x]
            row.append(None if v in(None,'e') else float(v))
        out.append(row)
    return out,lost
def window(v,k,f):
    # k may be a list, for narrow windows outside the tunnel sections.
    K=k if isinstance(k,list) else [k]*len(v)
    return [f(v[max(0,i-K[i]):i+K[i]+1]) for i in range(len(v))]
def profile(rows,grade=.025,hill=14,fallback=None):
    """grade: steepest rail, or a list per sample; hill: half width in samples of ridges to pass under."""
    raw=[];last=None
    for i,r in enumerate(rows):
        z=[v for v in r[2:5] if v is not None];z=min(z) if z else None
        if z is None:z=last if last is not None else (fallback[i] if fallback else 0.)
        raw.append(z);last=z
    low=window(window(raw,hill,min),hill,max)                # ridges go, valleys stay
    fill=window(window(low,8,max),8,min)                    # short valleys are bridged
    base=smooth([median(fill[max(0,i-4):i+5]) for i in range(len(fill))],8)
    g=[grade]*len(base) if not isinstance(grade,list) else grade
    lo=base[:];hi=base[:]
    for k in (range(1,len(lo)),range(len(lo)-2,-1,-1)):
        for i in k:
            j=i-1 if k.step>0 else i+1
            lo[i]=min(lo[i],lo[j]+25*g[i]);hi[i]=max(hi[i],hi[j]-25*g[i])
    level=smooth([.5*(a+b) for a,b in zip(lo,hi)],5)
    side=[]
    for cols in ((0,1,2),(4,5,6)):
        side.append(smooth([max(0.,max([r[c] for c in cols if r[c] is not None] or [level[i]])-level[i]) for i,r in enumerate(rows)],2))
    centre=[r[3] if r[3] is not None else level[i] for i,r in enumerate(rows)]
    deep=[c-z>13. for c,z in zip(centre,level)];bores=[];i=0
    while i<len(deep):
        if deep[i]:
            j=i
            while j+1<len(deep) and any(deep[j+1:j+4]):j+=1
            if (j-i)*25>=75:bores.append((i*25,j*25))
            i=j
        i+=1
    return level,side,bores
