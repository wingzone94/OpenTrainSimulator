"""Compare route and stock data with the static encounter schedule.
Independent numerical checks of source inputs, not a game run or C++ test.
"""
import argparse,json,csv,re
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
DRIVE=ROOT/'Source/OTGame/Private/Drive'
IDS=dict(Keihin209='2090K',KeihinWide='209500K',Keihin233='E2331000',Yokohama205='205Y',Yokohama233='E2336000')
ZONES={'Ofuna':('大船〜戸塚',19500,21070),'Yokohama':('横浜〜新子安',25500,26990),
       'Keihin':('横浜〜品川',25500,33500)}
def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('directory',type=Path)
    directory=ap.parse_args().directory
    directory.mkdir(exist_ok=True,parents=True)
    spec=(DRIVE/'KanagawaTraffic.h').read_text()
    types=(DRIVE/'TrafficPlan.h').read_text()
    guide=(DRIVE/'RouteGuide.h').read_text()
    form=json.loads((ROOT/'docs/Revision2/formations.json').read_text())
    schedule=re.findall(r'{Zone::(\w+),(\w+),(\d+)\.,[\d.]+f}',spec)
    assert len(schedule)==8 and {name for zone,name,x in schedule}==IDS.keys()
    for edge in ('e_09','e_09a'):assert '{"'+edge+'",1490,"新子安"' in guide
    assert '{"e_08",1570,"戸塚"' in guide
    for graph in ('yokosuka_local','yokosuka_sobu_network'):
        data=json.loads((ROOT/'Data/Routes'/(graph+'.json')).read_text())
        edges={e['id']:e for e in data['edges']}
        for path in data['paths']:
            distance=0
            for key in path['edgeIds']:
                e=edges[key]
                if key in ('e_08a','e_08','e_09a','e_09'):
                    assert distance==(19500 if '08' in key else 25500)
                    assert 'edge=="'+key+'" && std::abs(span-'+str(e['lengthM'])+'.)' in spec
                distance+=e['lengthM']
    assert 'down?-2.32:2.32' in spec and 'gap>680.f' in spec and '<-224.' in spec
    assert 'distance<=480.f' in types and 'distance+length>=-185.f' in types
    assert 'DownOrigin=60000.-245.' in (ROOT/'Source/OTCore/Public/Sim/OfunaProfile.h').read_text()
    assert 'span-6000.' in spec and 'CommuterLine.Update(Additional' in (DRIVE/'OTWorld.cpp').read_text()
    records=[]
    assert {n for z,n,x in schedule if z=='Keihin'}=={n for z,n,x in schedule if z=='Ofuna'}==set(list(IDS)[:3])
    assert {n for z,n,x in schedule if z=='Yokohama'}==set(list(IDS)[3:])
    for down in (False,True):
        used=set()
        shown=set()
        for zone,name,x in (schedule[::-1] if down else schedule):
            k=IDS[name];tag=ZONES[zone];base=tag[1];centre=base+int(x)
            title,n,alt=re.search(r'{"'+k+r'","([^"]+)",(\d+),\d+,(\d+)}',types).groups()
            assert len(form[k]['ids'])==int(n)==(8 if name.startswith('Yokohama') else 10)
            assert int(alt)=={'205Y':2,'2090K':6}.get(k,0)
            slots=[];visible=[]
            for m in range(centre-300,centre+301):
                if m<base or m>=tag[2]:continue
                gap=(centre-m)*(-2.32 if down else 2.32)
                if gap>680 or gap+int(n)*20<-224:continue
                assert m not in used,(m,k)
                used.add(m)
                slots.append(m)
                if gap>480 or gap+int(n)*20<-185:continue
                assert m not in shown
                shown.add(m)
                if zone=='Keihin':assert m>=26990
                if zone=='Yokohama':assert m<26990
                for axis in (0,20*int(n)):
                    p=m-(245 if down else 0)+(-1 if down else 1)*(gap+axis)
                    assert 19000<=p<21500 or 25000<=p<28500 or 32000<=p<33500,(m,p,k)
                visible.append(m)
            assert centre in visible and len(slots)>len(visible)
            lead=max(slots)-max(visible) if down else min(visible)-min(slots)
            assert lead>=65
            records.append(['千葉→久里浜' if down else '久里浜→千葉',tag[0],title,form[k]['train'],n,
                alt if alt!='0' else 'なし',int(x),60000-centre if down else centre,lead,min(visible)-base,
                max(visible)-base,'設定値照合済','未実施'])
    with (directory/'すれ違い.csv').open('w',encoding='utf-8-sig',newline='') as stream:
        w=csv.writer(stream,lineterminator='\n')
        w.writerow(['自列車','区間','対向車','参照編成','両数','6扉車の号車','区間起点からの交差位置m',
                    '自列車の始発駅からの交差位置m','描画前の先読み区間m','表示域下端m','表示域上端m','資料間の照合','UE実走'])
        w.writerows(records)
    print('PASS 2 graphs, 16 directed crossings, disjoint asset reservations, indexed bounds and train sizes')
    print('NOT TESTED C++ executable, UE import, rendered appearance and frame time')
if __name__=='__main__':main()
