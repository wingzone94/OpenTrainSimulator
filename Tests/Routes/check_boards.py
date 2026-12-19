"""Validate an actual packaged run of the 28 headboard shots.
Tests the assembly, scheduled page, visible ink, light colors and the optional
number pack. The small color samples are not text recognition or artistic review.
"""
from pathlib import Path
import argparse
import hashlib
import json
from check_cabride import png_info,rows


def region(png, box):
    w,h,n,_=png
    x0,y0,x1,y1=(round(v*k) for v,k in zip(box,(w,h,w,h)))
    for y,line in enumerate(rows(png,y1)):
        if y>=y0:
            for x in range(x0*n,x1*n,n):
                yield tuple(line[x:x+3])


def sample(png, box):
    data=list(region(png,box))
    def fraction(predicate):
        return round(sum(predicate(*px) for px in data)/len(data),4)
    return dict(light=fraction(lambda r,g,b:min(r,g,b)>151),
                ink=fraction(lambda r,g,b:max(r,g,b)<95),
                amber=fraction(lambda r,g,b:r>156 and 65<g<232 and b<128 and r>b+70),
                blue=fraction(lambda r,g,b:b>107 and b>r+45 and b>g+20),
                red=fraction(lambda r,g,b:r>120 and r>b+60 and r>g+51))

def inspect(folder, numbers=True):
    def read(name):
        return json.loads((folder/name).read_text(encoding='utf-8-sig'))
    report=read('headboards_report.json')
    if read('exit.json')['code'] or report['build_config']!='Shipping' or report['test_mode']!='headboards':
        raise ValueError('expected clean packaged headboards run')
    assets=[e for e in report['events'] if e.get('event')=='assetCheck']
    if len(assets)!=1 or assets[0]['meshesMissing'] or assets[0]['wavesMissing']:
        raise ValueError('missing meshes or sounds')
    pack=[e['loaded'] for e in report['events'] if e.get('event')=='stationNumbers']
    if pack!=[numbers]:
        raise ValueError('unexpected station number pack state '+repr(pack))
    views=[e for e in report['events'] if 'shot' in e]
    if len(views)!=30 or len({e['shot'] for e in views})!=30:
        raise ValueError('incomplete shot list')
    if not 0 < report['presented_frames'] or report['present_dropped']!=0:
        raise ValueError('incomplete presentation capture')
    results=[]
    for index,view in enumerate(views):
        pick=-1 if index<12 else (index-12)//2
        car=index%3 if pick<0 else [0,1,0,2,0,1,2,0,2][pick]
        page=0 if pick<0 else (8 if pick==0 else 9 if pick==8 else pick)
        camera=index//3 if pick<0 else (0 if index%2==0 else 4)
        key=(view['pick'],view['page'],view['series'],view['camera'])
        if key!=(pick,page,car,camera):
            raise ValueError(str((index,key,pick,page,car,camera)))
        path=folder/view['shot']
        if path.parent!=folder or path.stat().st_size<15000:
            raise ValueError('missing view '+path.name)
        png=png_info(path)
        if index==0:size=png[:2]
        if size!=png[:2] or size[0]*9!=size[1]*16:raise ValueError('different framing '+path.name)
        proof=dict(view,sha256=hashlib.sha256(path.read_bytes()).hexdigest())
        if camera==0:
            if car==0:
                panel=sample(png,(.385,.241,.615,.343))
                number=sample(png,(.428,.50,.572,.581))
                if panel['light']<.36 or panel['ink']<.047 or panel['red']>.05 or number['light']<.23 or number['ink']<.06 or number['amber']>.05:
                    raise ValueError((path.name,panel,number))
            elif car==1:
                panel=sample(png,(.667,.386,.868,.467))
                number=sample(png,(.126,.386,.329,.467))
                if panel['light']<.037 or panel['ink']<.13 or number['amber']<.038:
                    raise ValueError((path.name,panel,number))
            else:
                panel=sample(png,(.296,.261,.714,.387))
                number=sample(png,(.058,.50,.225,.579))
                if panel['light']<.04 or (panel['red']<.016 if pick!=8 else panel['red']>.008) or number['light']<.04:
                    raise ValueError((path.name,panel,number))
                badge=sample(png,(.386,.27,.452,.377))
                proof['badge']=badge
                if numbers and (pick<0 or pick==8) and min(badge['light'],badge['blue'],badge['ink'])<.065:
                    raise ValueError(('missing original numeral or border',badge))
                if pick in (3,6) and badge['blue']>.085:
                    raise ValueError('invented station number')
            proof.update(panel=panel,number=number)
        elif camera==4:
            side=sample(png,(.24,.388,.76,.592))
            if side['light']+side['amber']<.03:
                raise ValueError(('empty side display',path.name,side))
            if car in (1,2):
                # The product and its English name have distinct lines. The
                # rapid badge is left of the sample and cannot fill the result.
                latin=sample(png,(.354,.529,.685,.585))
                kana=sample(png,(.344,.405,.690,.487))
                for band in (latin,kana):
                    if band['light']+band['amber']<.025 or band['ink']<.08:
                        raise ValueError(('missing line in bilingual panel',path.name,band))
                proof.update(latin=latin,jp=kana)
            proof['side']=side
        results.append(proof)
    return dict(size=list(size),presented=report['presented_frames'],station_icons=pack[0],views=results)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('folder',type=Path)
    cli.add_argument('--out',type=Path)
    cli.add_argument('--no-numbers',action='store_true',help='explicit check of an installation with no local CC pack')
    opt=cli.parse_args()
    result=inspect(opt.folder,not opt.no_numbers)
    if opt.out:opt.out.write_text(json.dumps(result,indent=2)+'\n')
    print('PASS',len(result['views']),result['size'],'station icons',result['station_icons'])
