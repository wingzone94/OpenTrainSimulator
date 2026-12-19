"""Archive the two short unscored Metal traces and graph their actual values."""
import argparse,csv,math,shutil,sys
from pathlib import Path
from statistics import median
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Benchmark'))
from metal_observations import inspect,rows
from asset_budget import write_table

def summarize(directory,out):
    rows_out=[];events=[];traces=[]
    for label,key,name in [('ネイティブTAA','KosugiNative01','prime_taa_1'),('TAAU 80%','KosugiTemporal01','prime_taau_1')]:
        folders=list((directory/key/'Performance').glob('*/'+name))
        if len(folders)!=1:raise ValueError('select one trace '+key)
        p=folders[0]
        info=inspect(p)
        r=rows(p/'measurement.csv')[0]
        if r['complete']!='0' or r['valid']!='0' or r['photo']!='0' or r['output_x']!='1920' or r['output_y']!='1080':
            raise ValueError('requires existing unscored 1080p diagnostic')
        dest=out/name;dest.mkdir(parents=True,exist_ok=True)
        for target in ('callbacks.csv','presents.csv','measurement.csv','render_frames.csv','host.csv'):
            shutil.copy2(p/target,dest/target)
        shutil.copy2(p.parent/'invalid.txt',dest/'invalid.txt')
        frames=rows(p/'render_frames.csv')
        prs=rows(p/'presents.csv')
        delta=[((int(b['present_ns'])-int(prs[0]['present_ns']))/1e9,
                (int(b['present_ns'])-int(a['present_ns']))/1e6,b['path_m']) for a,b in zip(prs,prs[1:])]
        if not all(t[1]>0 for t in delta):raise ValueError('non-monotonic presentation')
        for sec,ms,place in delta:
            if ms>33.3 or ms<1:
                events.append(dict(mode=label,seconds=round(sec,6),path_m=place,interval_ms=round(ms,6),
                                   reason='over 100' if ms>100 else 'over 33.3' if ms>33.3 else 'below 1'))
        frame_series=[(float(f['elapsed_s']),float(f['gpu_ms']),f['path_m']) for f in frames]
        traces.append((label,frame_series,delta))
        vals=dict(mode=label,status='INVALID',output='1920x1080',internal=r['inner_x']+'x'+r['inner_y'],
                  frames=len(frames),presents=len(prs),unpresented=info['unpresented'],sub_ms=info['positive_sub_ms'],
                  over_33_3=sum(m>33.3 for _,m,_ in delta),over_100=sum(m>100 for _,m,_ in delta))
        for key in ('gt_ms','rt_ms','gpu_ms','draw_calls','triangles','physical_mib','frame_ms','interval_ms'):
            d=sorted(t[1] for t in delta) if key=='interval_ms' else sorted(float(x[key]) for x in frames)
            for suf,x in [('median',median(d)),('p95',d[math.ceil(.95*len(d))-1]),('p99',d[math.ceil(.99*len(d))-1]),('max',max(d))]:
                vals[key+'_'+suf]=round(x,5)
        rows_out.append(vals)
    write_table(out/'diagnostic.csv',rows_out)
    write_table(out/'presentation_events.csv',events)
    chart(out/'frame_times.svg',traces)

def chart(path,traces):
    parts=['<svg viewBox="0 0 1200 800" width="1200" height="800" xmlns="http://www.w3.org/2000/svg">',
    '<title>武蔵小杉発の短時間診断　1920×1080　両条件とも採点対象外</title>',
    '<style>text{font-family:"Hiragino Sans","Yu Gothic",sans-serif;fill:#122e40;font-size:16px}.sub{fill:#4e6270;font-size:15px}.axis{font-family:sans-serif;font-size:13px;fill:#4e6270}</style>',
    '<rect width="1200" height="800" fill="#f9fbfb"/>',
    '<text x="54" y="54" style="font-size:29px;font-weight:700">武蔵小杉を発車した直後の描画時間と実提示間隔</text>',
    '<text x="54" y="86" class="sub">Mac Shipping 03　・　Intel Iris Plus　・　Metal　・　1920 × 1080　・　昼、晴天、運転席</text>',
    '<rect x="948" y="25" width="202" height="44" rx="6" fill="#fbe3d9"/>',
    '<text x="1049" y="53" text-anchor="middle" style="fill:#963917;font-size:17px;font-weight:700">短時間診断・無効</text>']
    def text(x,y,t,extra=''):
        parts.append(f'<text x="{x}" y="{y}" {extra}>{t}</text>')
    for j,(name,gpu,pr) in enumerate(traces):
        x0=97+559*j;w=470
        color=['#135c9e','#087364'][j]
        text(x0,140,name+('　1920 × 1080' if j==0 else '　1536 × 864'),f'style="font-weight:bold;fill:{color};font-size:20px"')
        for i,(values,maximum,title) in enumerate([(gpu,40,'GPU 時間'),(pr,130,'実提示間隔')]):
            base=384+288*i;h=176
            text(x0,189+i*288,title+'（ms）')
            text(x0+w,189+i*288,('中央値 %.2f ms'%median(m for s,m,_ in values) if not i else '最大 %.2f ms'%max(m for s,m,_ in values)),'text-anchor="end" class="sub"')
            inside=lambda y:base-h*y/maximum
            for y in ([0,10,20,30,40] if not i else [0,33.3,66.7,100,130]):
                cy=inside(y)
                parts.append(f'<path d="M{x0} {cy}h{w}" stroke="#d9e0e4"/>')
                text(x0-10,cy+4,str(y),'text-anchor="end" class="axis"')
            line=' '.join('%.2f,%.2f'%(x0+s*w/6.1,inside(m)) for s,m,_ in values)
            parts.append(f'<polyline points="{line}" fill="none" stroke="{color}" stroke-width="1.7" stroke-linejoin="round"/>')
            parts.append(f'<path d="M{x0} {inside(16.67)}h{w}" stroke="#ae471e" stroke-width="1.4" stroke-dasharray="6 4"/>')
            for s,ms,_ in values:
                if ms>100:parts.append(f'<circle r="4" cx="{x0+s*w/6.1}" cy="{inside(ms)}" fill="#ae471e"/>')
            for t in range(7):text(x0+t*w/6.1,base+21,str(t)+' s','text-anchor="middle" class="axis"')
    text(54,738,'破線は60 fpsの目安 16.67 ms。横軸は各記録の開始からの秒数。下段は最初に確認できた実提示を起点としています。','class="sub"')
    text(54,766,'各条件とも約6秒の途中終了。提示されなかったフレームがあり、成績と推薦は出していません。','class="sub"')
    path.write_text('\n'.join(parts+['</svg>'])+'\n',encoding='utf8')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('runs',type=Path);p.add_argument('out',type=Path)
    a=p.parse_args()
    summarize(a.runs,a.out)
