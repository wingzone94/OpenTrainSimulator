"""Write an offline cab-navigation demonstration from the compiled map tables."""
from pathlib import Path
import argparse
import re
import json
from diagram_for_guide import DRIVE,figures

def tables():
    text=(DRIVE/'RailMapData.inl').read_text()
    data={}
    for typ,name,dim in [('Knot','Route',3),('Edge','Context',4),('unsigned short','Starts',1),('unsigned short','Edges',1)]:
        body=re.search(r'inline constexpr '+typ+' '+name+r'\[\]=\{(.*?)\};',text,re.S)[1]
        vals=list(map(int,re.findall(r'-?\d+',body)))
        data[name]=[vals[j:j+dim] for j in range(0,len(vals),dim)] if dim>1 else vals
    assert len(data['Route'])==1369 and data['Route'][-1][0]==6000000
    assert len(data['Starts'])==121 and data['Starts'][-1]==len(data['Edges'])
    assert all(0<=i<len(data['Context']) for i in data['Edges'])
    assert all(b[0]>a[0] for a,b in zip(data['Route'],data['Route'][1:]))
    return data

def render(dest):
    data=tables()
    services=figures()
    data['calls']=[services[k]['calls'] for k in ['svc_chiba_e235','svc_down_e235']]
    assert all(a[0]==b[0] and a[1]+b[1]==60000 for a,b in zip(data['calls'][0],reversed(data['calls'][1])))
    page=Path(__file__).with_name('nav_guide.html').read_text()
    assert page.count('__NAV_DATA__')==1
    dest.write_text(page.replace('__NAV_DATA__',json.dumps(data,separators=(',',':'),ensure_ascii=False)),encoding='utf-8')
    print('2 directions,',len(data['calls'][0]),'stops,',len(data['Context']),'neighbouring rail segments,',dest.stat().st_size,'bytes')
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('html',type=Path)
    render(ap.parse_args().html)
