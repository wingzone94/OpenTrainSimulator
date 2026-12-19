"""Inspect raw notification order without supplying or repairing any timestamps."""
import collections
import csv
import json
import sys
from pathlib import Path

def rows(p):
    with p.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))

def inspect(path):
    obs=rows(path/'callbacks.csv')
    kept=rows(path/'presents.csv')
    reasons=collections.Counter(int(x['disposition']) for x in obs)
    accepted=[s for s in obs if int(s['disposition'])==0]
    assert len(accepted)==len(kept) and len(set(x['acquired'] for x in obs))==len(obs)
    assert all((a['drawable_id'],a['present_ns'])==(b['drawable_id'],b['present_ns']) for a,b in zip(accepted,kept))
    assert all(int(r['present_ns'])==0 for r in obs if r['disposition']=='1')
    displayed=[r for r in obs if int(r['present_ns'])>0]
    def order(a,key):
        return sum(int(x[key])>=int(y[key]) for x,y in zip(a,a[1:]))
    acquired=sorted(displayed,key=lambda x:int(x['acquired']))
    t=[int(x['present_ns']) for x in acquired]
    d=[b-a for a,b in zip(t,t[1:])]
    info=dict(callbacks=len(obs),in_order=reasons[0],unpresented=reasons[1],ties=reasons[2],
              reversed=reasons[3],malformed=reasons[4],notification_order_changes=order(displayed,'acquired'),
              acquisition_drawable_inversions=order(acquired,'drawable_id'),
              acquisition_stamp_inversions=order(acquired,'present_ns'),
              positive_sub_ms=sum(0<dt<1_000_000 for dt in d),min_delta_ns=min(d,default=None),
              first_ns=t[0] if t else None,last_ns=t[-1] if t else None)
    receipt=path/'measurement.csv'
    if receipt.exists():
        m=rows(receipt)[0]
        assert int(m['hardware'])==len(kept) and int(m['unpresented'])==reasons[1]
        assert int(m['dropped'])==reasons[2]+reasons[3]+reasons[4]
        if not int(m['complete']) or int(m['dropped']):assert not int(m['valid'])
    return info
if __name__=='__main__':
    files=[f for folder in sys.argv[1:] for f in Path(folder).rglob('callbacks.csv')]
    if not files:sys.exit('No Metal callbacks')
    for file in files:
        print(file.parent.name)
        print(json.dumps(inspect(file.parent),indent=2))
