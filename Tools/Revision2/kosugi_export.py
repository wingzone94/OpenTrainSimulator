"""Convert the Kawasaki LOD1 survey into an offline UE 4.27 placement list."""
import argparse,csv,math,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'Source/OTGame/Private/Drive/KosugiBlocks.inl'
SOURCE='https://www.geospatial.jp/ckan/dataset/plateau-14130-kawasaki-shi-2022'
CREDIT='国土交通省「3D都市モデル（Project PLATEAU）川崎市（2022年度）」を加工して作成'
def convert(rows):
    picked=[]
    log=[]
    # A single station tangent avoids folding the skyline around tight
    # curves in the compressed route. Vertical scale is left unchanged.
    t=math.radians(-12.)
    for r in rows:
        h,z,d=map(float,(r['height'],r['mesh_height'],r['offset']))
        x=y=length=width=yaw=''
        if h<130 or abs(d)>=355:result='対象外（距離または高さ）'
        elif z<130 or (abs(h-z)>=10 and not (r['storeys']=='59' and z/h>.85)):
            result='保留（高さ差・建物部分の疑い）'
        else:
            e,n=float(r['east']),float(r['north'])
            f=e*math.sin(t)+n*math.cos(t)
            x=f/(2.174 if f<0 else 4.07)
            y=.87*(e*math.cos(t)-n*math.sin(t))
            length=.60*float(r['along'])
            width=.65*float(r['across'])
            yaw=float(r['orientation'])+12.
            x,y,length,width,yaw=[round(a,3) for a in (x,y,length,width,yaw)]
            assert y+math.hypot(length,width)*.5 < -90.
            for a,b,c,v,_,_ in picked:
                assert math.hypot(x-a,y-b)>(math.hypot(c,v)+math.hypot(length,width))/2,(x,y,a,b)
            picked.append((x,y,length,width,z,yaw))
            result='概形（高さ差あり）' if abs(h-z)>=10 else '概形'
        log.append([r['gml'],r['tile'],h,z,x,y,length,width,yaw,result])
    assert len(picked)==7 and len({r[0] for r in log})==len(log)
    lines=['// '+CREDIT,'// '+SOURCE,'// Relative to Musashi-Kosugi. Metres and degrees, placement proxies.']
    for x,y,l,w,z,r in picked:
        lines.append('    {%.3f,%.3f,%.3ff,%.3ff,%.3ff,%.3ff},' % (x,y,l,w,z,r))
    return '\n'.join(lines)+'\n',log

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('survey',type=Path)
    p.add_argument('out',type=Path)
    p.add_argument('--write',action='store_true')
    a=p.parse_args()
    with a.survey.open(encoding='utf-8-sig') as file:text,log=convert(csv.DictReader(file))
    if a.write:OUT.write_text(text)
    assert OUT.read_text()==text
    a.out.mkdir(parents=True,exist_ok=True)
    with (a.out/'武蔵小杉の配置.csv').open('w',encoding='utf-8-sig',newline='') as file:
        w=csv.writer(file,lineterminator='\n')
        w.writerow(['建物識別子','出典タイル','属性高m','形状高m','駅から前方m','駅から右方m',
                    '長さm','幅m','回転角度','配置判定','出典','資料URL'])
        w.writerows(r+[CREDIT,SOURCE] for r in log)
    print('PASS',len(log),'candidates, 7 non-overlapping placement envelopes',hashlib.sha256(text.encode()).hexdigest())
if __name__=='__main__':main()
