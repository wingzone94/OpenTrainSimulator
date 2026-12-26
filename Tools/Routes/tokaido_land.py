"""Mapped surroundings and grade separations of the Tokyo - Shimonoseki chain.
Usage: B=FOLDER tokaido_land.py   (after tokaido.py; same tiles and votes as land_append.py)
Plots without a class in the map take fields, or woods where the ground rises.
"""
import re,sys
from collections import Counter
from pathlib import Path
sys.argv=[sys.argv[0],'.']
import land_append as L
CUTS=[(k,int(m)) for k,m in zip(('ta','tb','tc','td','te','tf','tg'),
      re.search(r'TokaidoMetre\[\]=\{([\d,]+)\}',(L.drive/'TokaidoTrack.inl').read_text()).group(1).split(','))]
END=L.lines['ts'][2][-1][1]
def main():
    old=(L.drive/'GradeSites.inl').read_text();mark='    // Tokyo to Shimonoseki. See Tools/Routes/tokaido_land.py.'
    L.KEYS={'ts':tuple(k for k,_ in CUTS)};L.CUT={k:(m,n) for (k,m),n in zip(CUTS,[m for _,m in CUTS[1:]]+[END])}
    out=L.land();rows=[]
    rel=[tuple(map(int,r)) for r in re.findall(r'\{-?\d+,-?\d+,(-?\d+),(-?\d+)\}',(L.drive/'TokaidoGeography.inl').read_text())]
    cells=out['ts']
    for i,s in enumerate(cells):
        t=list(s)
        for k in range(4):
            if t[k]=='.':
                j=k^1;high=max(rel[min(len(rel)-1,x)][k//2] for x in (i,i+1))
                t[k]='g' if high>70 else t[j] if t[j] in 'rcipg' else 'f'
        # No level crossings are left on the city sections.
        if t[4]=='u' and any(a<=i*25<b for a,b in ((0,46500),(356000,372000),(551000,590000))):t[4]='.'
        cells[i]=''.join(t)
    print('filled',Counter(''.join(s[:4] for s in cells)).most_common())
    # Reuse the crossing finder, but keep everything already in the table.
    L.grades(out);new=(L.drive/'GradeSites.inl').read_text().split(L.__doc__ and '    // Later corridors. See Tools/Routes/land_append.py.')[1]
    body=new.rsplit('};',1)[0].strip('\n')
    (L.drive/'GradeSites.inl').write_text(old.split(mark)[0].rstrip().removesuffix('};').rstrip()+'\n'+mark+'\n'+body+'\n};\n')
    L.emit('TokaidoLand',['ts'],out,[])
if __name__=='__main__':main()
