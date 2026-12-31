"""Report the exact departures affected by the Sotetsu service and scene checks."""
import csv
import sys
from pathlib import Path
from collections import Counter
folder=Path('Reports/RegionalExpansion')
tests=Path(sys.argv[1]).read_text()
if 'PASS 322 options' not in tests or 'PASS 1968 mirrored Sotetsu strips' not in tests:
    raise ValueError('test_expansion short evidence missing')
families={
    'p_so_yokohama':'相鉄本線上り', 'p_so_ebina':'相鉄本線下り',
    'p_b3_ek':'海老名→JR','p_b3_yk':'いずみ野線→JR',
    'p_b3_eo':'海老名→東急','p_b3_yo':'いずみ野線→東急',
    'p_b3_fj':'JR貨物線経由・相鉄線内走行なし'}
rows=[]
for r in csv.DictReader((folder/'ROUTE_COVERAGE.csv').open()):
    key=r['経路ID']
    if key not in families: continue
    if key.startswith('p_b3_') and r['列車ID'] not in tests:raise ValueError(r['列車ID'])
    ebina='海老名' in [r['始発'],r['終着']]
    sites=['海老名・小田急並走・留置線'] if ebina else []
    if key in ['p_b3_yo','p_b3_yk']:sites.append('湘南台・いずみ野')
    if key!='p_b3_fj':sites.extend(['二俣川','西谷'])
    if key in ['p_b3_yo','p_b3_eo']:sites.extend(['新横浜','日吉','東急武蔵小杉','中目黒・日比谷線','明治神宮前＜原宿＞'])
    if key in ['p_b3_ek','p_b3_yk','p_b3_fj']:sites.append('JR武蔵小杉')
    rows.append([r['番号'],key,r['列車ID'],families[key],r['始発'],r['終着'],r['両数'],r['停車駅数'],
                 r['乗換案内駅数_始発除く'],'／'.join(sites),'経路別CPU検査・全区間の映像未認定'])
assert len(rows)==50 and len(set(r[0] for r in rows))==50
print(Counter(r[1] for r in rows))
with (folder/'SOTETSU_REVIEW.csv').open('w') as f:
    w=csv.writer(f,lineterminator='\n')
    w.writerow('番号 経路ID 列車ID 系統 始発 終着 両数 停車数 乗換案内駅数_始発除く 優先確認点 判定'.split())
    w.writerows(rows)
