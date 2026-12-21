"""Require coverage of every packed tangent basis in a fresh read-only UE load."""
import argparse, csv, json, re
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
MATCH=re.compile(r'OTBasis SM_OT_(\w+) L(\d+) pass=(\d+) vertices=(\d+) bad=(\d+) first=(.*)$')
SUMMARY=re.compile(r'OTBasis vehicles=(\d+) repaired=(\d+) failures=(\d+)')

def parse(folder, imported=False):
    assert json.loads((folder/'exit.json').read_text())['code']==0, folder
    assert not list(folder.glob('*stop.json')),folder
    result={}
    built=set()
    summaries=[]
    for line in (folder/'console.log').read_text(errors='replace').splitlines():
        match=MATCH.search(line)
        if match:
            k,i,n,v,b,first=match.groups()
            key=(k,int(i),int(n))
            assert key not in result,key
            result[key]=(int(v),int(b),first)
        saved=re.search(r'OTArt built (\w+) min=',line)
        if saved:built.add(saved[1])
        summary=SUMMARY.search(line)
        if summary:summaries.append(tuple(map(int,summary.groups())))
    if imported:
        assert built and not summaries,folder
        assert {(k,i,0) for k in built for i in range(3)}=={k for k in result if k[2]==0},folder
        bad={k for (k,_,n),(_,count,_) in result.items() if n==0 and count}
        assert {(k,i,1) for k in bad for i in range(3)}=={k for k in result if k[2]},folder
        return (len(built),len(bad),0),result
    assert len(summaries)==1 and not summaries[0][2], summaries
    assert len({key[0] for key in result})==summaries[0][0],folder
    return summaries[0],result

def main():
    p=argparse.ArgumentParser()
    p.add_argument('fresh',type=Path,help='Audited with -OTFleetBasis -OTRegionalBasis, no repair flag')
    p.add_argument('--history',nargs='*',type=Path,default=[])
    p.add_argument('--imported',nargs='+',type=Path,default=[],
                   help='Import logs from the last write of each changed model')
    p.add_argument('--out',type=Path)
    args=p.parse_args()
    meshes=json.loads((ROOT/'Art/Regional.json').read_text())['meshes']
    assert len(meshes)==230 and all(len(v)==3 for v in meshes.values())
    expected={(k,n,0) for k in meshes for n in range(3)}
    old={}
    saved={}
    for folder in args.history+args.imported:
        imported=folder in args.imported
        summary,hist=parse(folder,imported)
        if imported:
            for (k,i,n),v in hist.items():
                if n==0 and (k,i,1) in hist:continue
                assert v[1]==0,(k,i,n)
                assert (k,i,0) not in saved,(k,i)
                saved[k,i,0]=v[0]
        fixed=set()
        for key,(vertices,bad,where) in hist.items():
            if not bad:continue
            k,i,n=key
            assert key in expected and n==0 and (k,i,1) in hist,key
            assert hist[k,i,1][1]==0
            fixed.add(k)
            old.setdefault(key,[]).append((folder.name,vertices,bad,where))
        assert len(fixed)==summary[1],(fixed,summary)
    summary,final=parse(args.fresh)
    assert summary==(len(meshes),0,0)
    assert set(final)==expected, (expected-set(final),set(final)-expected)
    for key,vertices in saved.items():
        assert vertices==final[key][0],(key,vertices,final[key][0])
    if saved:print('Imported and reread',len(saved)//3,'meshes including all LODs')
    rows=[]
    for key in sorted(expected):
        k,i,n=key
        vertices,bad,where=final[key]
        assert not bad and vertices>0,key
        assert (ROOT/'Content/OT/Fleet'/('SM_OT_'+k+'.uasset')).is_file()
        fixes=old.get(key,[])
        rows.append((k,i,vertices,bad,sum(s[2] for s in fixes),','.join(s[0] for s in fixes),
                     ' / '.join(s[3] for s in fixes),args.fresh.name))
    if args.out:
        with args.out.open('w',encoding='utf-8-sig',newline='') as f:
            w=csv.writer(f)
            w.writerow(('識別名','距離段階','再読込の頂点数','異常頂点数','修正前の異常頂点数','修正記録','先頭の異常位置 cm','再検査'))
            w.writerows(rows)
    print('PASS',len(meshes),'meshes',len(final),'LODs',sum(x[2] for x in rows),'vertices',
          'fixed',len({key[0] for key in old}),'meshes',sum(x[4] for x in rows),'bad frames')

if __name__=='__main__':main()
