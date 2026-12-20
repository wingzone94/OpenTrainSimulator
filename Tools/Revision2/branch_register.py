"""Append the regional import and operating-car sheets to a private fleet audit.
Part numbers and dimensions are keyed to the in-game consist. Missing evidence
can never be used to promote a car to real-car conformity.
"""
from pathlib import Path
import argparse
import csv
import re
from collections import defaultdict

root=Path(__file__).resolve().parents[2]
drive=root/'Source/OTGame/Private/Drive'

def export(dest,mesh_csv):
    groups=defaultdict(list)
    with mesh_csv.open(encoding='utf-8-sig') as f:
        for row in csv.DictReader(f):groups[row['形式']].append(row)
    with (dest/'07_地域車両の形状と読込.csv').open('w',encoding='utf-8-sig',newline='') as out:
        w=csv.writer(out)
        w.writerow(['形状・塗装の集計名','部品数','近景三角形','中景三角形','遠景三角形','インポート済みパッケージ B','実車照合','備考'])
        for label,items in groups.items():
            names={r['識別名']for r in items}
            sums=[sum(int(r['読込三角形']) for r in items if r['距離段階']==str(i))for i in range(3)]
            assert len(names)*3==len(items) and min(sums)>0
            assert all({r['距離段階']for r in items if r['識別名']==n}=={'0','1','2'}for n in names)
            w.writerow([label,len(names),*sums,sum(int(r['UE パッケージ バイト'] or 0)for r in items),
                '未確認','部品の合計。共通部材・留置車両を含み、同時表示数や形式数を表さない'])
    pattern=r'\{data::TrainSeries::\w+,"[^"]+","([^"]+)",(\d+),[\d.]+,[\d.]+,([\d.]+),(\d+),"(\w+)",(\d+)\}'
    stocks=re.findall(pattern,(drive/'BranchStock.h').read_text())
    assert len(stocks)==10
    stocks+=[('小田急60000形 MSE','6','20','','MSE',''),('小田急20000形 RSE','7','20','','RSE','')]
    source=(root/'docs/Beta3RollingStock.md').read_text()
    references=[l.split('|')[1:4] for l in source.splitlines()if l.startswith('|') and re.search(r' \d+両\|',l)]
    assert len(references)==len(stocks)==12
    fields=['車番','実際の向き','実寸','客扉位置','窓割り','帯と表示器','台車・床下','屋根','車内','運転台','基準年月','実編成','完全準拠']
    rows=[]
    for (name,number,spacing,doors,key,pans),(title,role,desc) in zip(stocks,references):
        cars=int(number)
        assert str(cars)+'両' in title and re.search(r'\d+',name)[0]==re.search(r'\d+',title)[0],(title,name)
        sources=' ・ '.join(re.findall(r'\((https?://[^)]+)\)',desc))
        assert sources
        assert any(r['識別名'].startswith('RSO_B3'+key+'_')for items in groups.values()for r in items)
        for i in range(cars):
            pitch=float(spacing)
            body='先頭' if i==0 else '最後尾' if i==cars-1 else '中間'
            if key=='MSE' and i==5:pitch=20.22
            if key=='RSE':
                if i==0 or i==6:pitch=20.9
                if i in (3,4):
                    pitch=20.25
                    body='2階建て中間'
            rows.append([name,key,role,'すれ違い専用' if key in ('MSE','RSE') else '運転可',cars,i+1,
                body,f'{pitch:.2f}',doors or '開閉演出なし',sources,'参照のみ。転載許可は未確認',
                *(['未確認']*(len(fields)-1)),'判定保留'])
    with (dest/'08_追加車両の号車別.csv').open('w',encoding='utf-8-sig',newline='') as out:
        w=csv.writer(out)
        w.writerow(['形式','形状キー','収録内容','運用','編成両数','描画順（実車号車番号とは別）','車体区分',
                    'ゲーム内の連結面間 m','運転車の片側扉数','参考資料','条件',*fields])
        w.writerows(rows)
    for key,length in [('MSE',120.22),('RSE',142.30)]:
        assert abs(sum(float(r[7]) for r in rows if r[1]==key)-length)<1.e-5
    print(len(groups),'regional part groups,',len(stocks),'additional trains,',len(rows),'cars, none certified')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output',type=Path)
    parser.add_argument('meshes',type=Path)
    args=parser.parse_args()
    args.output.mkdir(exist_ok=True,parents=True)
    export(args.output,args.meshes)
