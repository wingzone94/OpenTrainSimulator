"""Offline verification of the Beta 5 Intel Mac release, without extracting it.

Pass the ZIP and the checksums file obtained from the private release. For an
independent integrity check, use the copy of SHA256SUMS.txt in the release tag.
"""
import argparse
import csv
import hashlib
import io
import json
import plistlib
import re
import stat
import zipfile
from pathlib import Path, PurePosixPath

from mac_bundle import check_runtime_dirs

ROOT = 'OpenTrain Simulator Beta5/'
MAC = 'OpenTrain Simulator Beta5.app/'
DOC = '検証資料/'
BUILD = DOC+'ビルド/'
VIEWS = ('正面', '斜め前', '運転台側面', '側面全景')


def require(ok, why):
    if not ok:
        raise ValueError(why)


def digest(f):
    h = hashlib.sha256()
    for block in iter(lambda: f.read(1 << 20), b''):
        h.update(block)
    return h.hexdigest()


def audit(archive, sums):
    match = re.fullmatch(r'([0-9a-f]{64})  ([^\r\n/]+)', sums.read_text().strip())
    require(match and match[2] == archive.name, 'Unexpected release file')
    with archive.open('rb') as stream:
        require(digest(stream) == match[1], 'Package digest mismatch')
    with zipfile.ZipFile(archive) as z:
        check_runtime_dirs(z, ROOT + MAC)
        files = {}
        for entry in z.infolist():
            if entry.is_dir():
                continue
            name = entry.filename
            path = PurePosixPath(name)
            require(name.startswith(ROOT) and name == path.as_posix()
                    and '..' not in path.parts and '\\' not in name, 'Unexpected path')
            require(stat.S_ISREG(entry.external_attr >> 16), 'Expected regular files')
            key = name[len(ROOT):]
            require(key and key not in files, 'Repeated or empty name')
            files[key] = entry

        def get(key):
            return z.read(files[key])

        def table(key):
            return list(csv.DictReader(io.StringIO(get(key).decode('utf-8-sig'))))

        meta = json.loads(get(BUILD+'bundle.json'))
        require(meta['version'] == '0.6.0-Beta5' and meta['engine'] == '4.27.2'
                and 'x86_64' in meta['architecture'], 'Version or architecture')
        manifest = BUILD+'mac_manifest.csv'
        require(hashlib.sha256(get(manifest)).hexdigest() == meta['manifest_sha256'], 'Manifest')
        want = {MAC+r['アプリ内パス']:r for r in table(manifest)}
        require(len(want) == meta['regular_files']
                and set(want) == {k for k in files if k.startswith(MAC)}, 'Bundle entries')
        total = 0
        for k, row in want.items():
            entry = files[k]
            require(entry.file_size == int(row['バイト'])
                    and stat.S_IMODE(entry.external_attr >> 16) == int(row['モード'], 8), k)
            total += entry.file_size
            with z.open(entry) as f:
                require(digest(f) == row['SHA-256'], k)
        require(0 < total == meta['regular_bytes'] <= 16000000000, 'Expanded size')
        plist = plistlib.loads(get(MAC+'Contents/Info.plist'))
        exe = MAC+'Contents/MacOS/'+plist['CFBundleExecutable']
        require(files[exe].external_attr >> 16 & 0o111, 'Missing execute bit')
        require(plist['OTSourceRevision'] == meta['commit'] and plist['OTRelease'] == 'Beta5'
                and want[exe]['SHA-256'] == meta['executable_sha256'], 'Release identity')
        require(plist['CFBundleVersion']=='4.27.2' and plist['CFBundleShortVersionString']=='0.6.0',
                'Bundle version')
        require(get('遊び方.pdf').startswith(b'%PDF-'), 'Guide')
        for k in ('素材クレジット.html','はじめに.md','車両比較.html','車両照合表.md'):
            require(len(get(k).decode('utf-8'))>100,k)
        guide=get('車両比較.html').decode('utf-8')
        shots=table('撮影記録.csv')
        by_car={}
        for row in shots:
            name, angle, img=row['識別子'],row['画角'],row['画像']
            require(angle in VIEWS and img.startswith('車両写真/') and img in guide,img)
            require(row['出力幅']=='1280' and row['出力高さ']=='720',img)
            require(angle not in by_car.setdefault(name,set()),name)
            by_car[name].add(angle)
            data=get(img)
            require(data.startswith(b'\x89PNG\r\n\x1a\n') and
                    hashlib.sha256(data).hexdigest()==row['SHA-256'],img)
        require(len(by_car)==65 and len(shots)==260 and all(a==set(VIEWS) for a in by_car.values()),
                'Gallery coverage')
        require(len({r['画像'] for r in shots})==260,'Duplicate view')
        require({'U113','U115','U227','G313','G211','G315','E2337000','285','373','E259',
                 'HF01','JR521','IR521','T3020','T3000','T3000R'}<=set(by_car),'Stock coverage')
        for file,count in [('regional.csv',690),('east.csv',360)]:
            bases=table(DOC+file)
            require(len(bases)==count and all(r['異常頂点数']=='0' for r in bases),file)
        cases=table(DOC+'動作確認.csv')
        require(cases and all(r['結果'] in ('PASS','FAIL','STOP','NOT TESTED') for r in cases),'Acceptance rows')
        require('連結' in get('はじめに.md').decode('utf-8'),'Instructions')
        print('PASS',meta['commit'],total,'bytes,',len(want),'bundle files,',
              len(by_car),'models,',len(shots),'views')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('checksums', type=Path)
    args = parser.parse_args()
    audit(args.archive, args.checksums)
