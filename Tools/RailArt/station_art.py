"""Build-time Commons manifest and optional download for the local station number pack.

The distributable records are attribution metadata, not the PNG files. Do not
confuse a contributor's illustration with an official company image. The SHA-1
here checks file identity with MediaWiki's imageinfo, not a trust signature.
"""
import argparse, csv, hashlib, os, re, struct, subprocess, time
from pathlib import Path

folder = Path(__file__).resolve().parent
def sources():
    with (folder/'jo_sources.csv').open(encoding='utf-8',newline='') as source:
        records=list(csv.DictReader(source))
    if len(records) not in (37,56):raise ValueError('incomplete station series')
    labels=['JO%02d'%n for n in range(1,38)]+['JK%d'%n for n in range(13,20)]
    labels+=['JB%d'%n for n in (21,23,24,26,28,29,30,32,34,35,36,38)]
    for i,item in enumerate(records,1):
        code=labels[i-1]
        file='JR_'+code[:2]+'-'+code[2:]+'_station_number.png'
        if (item['id']!=code or
            item['file']!='https://commons.wikimedia.org/wiki/File:'+file or
            not re.fullmatch(r'https://upload\.wikimedia\.org/wikipedia/commons/[a-f0-9]/[a-f0-9]{2}/'+re.escape(file),item['url']) or
            item['licence']!='https://creativecommons.org/licenses/by-sa/4.0/' or
            item['author'] not in ('JR東日本','CrossHatch') or
            item['credit'] not in ('https://www.jreast.co.jp/chiba/news/pdf/pre1801_number.pdf','Own work')):
            raise ValueError(str(item))
    return records

def check_file(path,item):
    data = path.read_bytes()
    if hashlib.sha1(data).hexdigest()!=item['sha1']:
        raise ValueError('Commons revision has changed. Check provenance again: '+item['file'])
    if item['url'].endswith('.svg'):
        return hashlib.sha256(data).hexdigest()
    if (data[:8]!=b'\x89PNG\r\n\x1a\n' or
        struct.unpack('>II',data[16:24])!=(int(item['w']),int(item['h']))):
        raise ValueError('unexpected PNG header: '+path.name)
    return hashlib.sha256(data).hexdigest()

def obtain(cache,item,fetch,last):
    path=cache/(item['id']+Path(item['url']).suffix)
    if fetch and not path.is_file():
        cache.mkdir(parents=True,exist_ok=True)
        # One request at a time, no retries on throttling or an invalid revision.
        tmp=path.with_suffix('.part')
        subprocess.run(['curl','--proto','=https','--proto-redir','=https','--connect-timeout','10',
                        '--max-time','40','--max-filesize','1500000','-fsS','-A',
                        'OpenTrainSimulator/0.1 (personal rail simulation; Wikimedia Commons attributions)',
                        item['url'],'-o',str(tmp)],check=True)
        check_file(tmp,item)
        os.replace(tmp,path)
        if not last:time.sleep(65.)
    return check_file(path,item)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('folder',type=Path)
    p.add_argument('--fetch',action='store_true')
    p.add_argument('--line',choices=('JO','JK','JB'))
    p.add_argument('--pack',type=Path,help='path to number_atlas executable')
    a=p.parse_args()
    records=sources()
    if a.line:
        if a.pack:p.error('never install a partial collection')
        records=[i for i in records if i['id'].startswith(a.line)]
    if not records:p.error('no entries for this line')
    for item in records:print(item['id'],obtain(a.folder,item,a.fetch,item is records[-1]),flush=True)
    if a.pack:
        if len(records)!=56:raise ValueError('incomplete manifest')
        out=folder.parents[1]/'Art/Staging/StationNumbers.png'
        out.parent.mkdir(parents=True,exist_ok=True)
        exe=a.pack.resolve()
        subprocess.run([str(exe),str(out)]+[str(a.folder/(r['id']+'.png')) for r in records],check=True)

# Apply the same checks as all other packaged assets; no review bypass on a
# newly built or changed texture. Keep this per-machine inventory outside git.
def record_inventory():
    root=folder.parents[1]
    asset='Content/OT/Textures/T_OT_StationNumbers.uasset'
    ledger=root/'LocalImports/Numbering/asset_ledger.csv'
    manifest=root/'docs/asset_ledger.csv'
    with manifest.open(encoding='utf8',newline='') as file:
        keys=csv.DictReader(file).fieldnames
    digest=hashlib.sha256((root/asset).read_bytes()).hexdigest()
    if ledger.exists():
        with ledger.open(encoding='utf8',newline='') as file:
            current=list(csv.DictReader(file))
        if len(current)==1 and current[0]['sha256']==digest:return
    ledger.parent.mkdir(parents=True,exist_ok=True)
    with ledger.open('w',encoding='utf8',newline='') as file:
        writer=csv.DictWriter(file,fieldnames=keys)
        writer.writeheader()
        writer.writerow(dict(asset_id='local_commons_numbering',pack_id='local_numbering',
            source_uri=asset,creator='CrossHatch / JR東日本 (as credited on Wikimedia Commons)',
            rights_holder='Per-file credits in Tools/RailArt/jo_sources.csv',
            license='CC BY-SA 4.0',permission_evidence='Tools/RailArt/jo_sources.csv',
            modification_scope='Downsample, pack, compress and crop station number region in renderer',
            redistribution_scope='CC BY-SA 4.0 for adapted station art; private personal installation',
            attribution='素材クレジット.html',sha256=digest,logo_check='pending',status='pending'))


if __name__=='__main__':main()
