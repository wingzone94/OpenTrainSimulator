"""Offline verification of the Beta 4 Intel Mac release, without extracting it.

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

ROOT = 'OpenTrain Simulator Beta4/'
MAC = 'OpenTrain Simulator Beta4.app/'
DOC = '検証資料/'
BUILD = DOC+'ビルド/'
VIEWS = 'Exterior Front Quarter Flank Roof Rear Saloon Cab'.split()
SERIES = {52:'gt', 53:'gt211', 54:'gt315', 55:'ng', 57:'day233', 58:'day205',
          59:'uno113', 60:'uno223', 61:'uno', 63:'ab', 64:'uno115'}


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
        require(meta['version'] == '0.5.0-Beta4' and meta['engine'] == '4.27.2'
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
        require(plist['OTSourceRevision'] == meta['commit'] and plist['OTRelease'] == 'Beta4'
                and want[exe]['SHA-256'] == meta['executable_sha256'], 'Release identity')
        checks = json.loads(get(DOC+'検査概要.json'))
        require(checks['source'] == meta['commit'] and
                checks['application_sha256'] == meta['executable_sha256'], 'Evidence identity')
        require(checks['runtime']['selection']['checked'] == 325 and
                checks['runtime']['selection']['sessions'] == 30 and
                checks['new_reset_reports'] == 0, 'Launch checks')
        jobs = table(DOC+'動作確認.csv')
        require(jobs and len(jobs) == len(checks['runtime']) and
                all(t['判定']=='PASS' and int(t['終了値'])==0 for t in jobs), 'Exit checks')
        trips = table(DOC+'運行/ダイヤ別.csv')
        stops = table(DOC+'運行/停車別.csv')
        require(len(trips) == 65 and len(stops) == 848, 'Timetable')
        cars = table(DOC+'車両と運行.csv')
        require(len(cars)==len(SERIES) and {int(c['内部順']) for c in cars}==set(SERIES),
                'Camera coverage')
        for car in cars:
            slot = int(car['内部順'])
            name = SERIES[slot]
            require(car['対向照合マスク'] == car['期待マスク'], name)
            for angle in VIEWS:
                key = '実機画像/'+name+'/'+angle+'.png'
                require(hashlib.sha256(get(key)).hexdigest()==car[angle+' SHA-256'], key)
            if slot != 64:
                require(get('旧版/'+name+'.png').startswith(b'\x89PNG\r\n\x1a\n'), name)
        require(get('遊び方.pdf').startswith(b'%PDF-') and get('走行映像.mp4')[4:8]==b'ftyp',
                'Guide or recording')
        for key in ('車両比較.html','実提示.html','検証結果.md','素材クレジット.html',DOC+'運行/試走記録.html'):
            require(len(get(key).decode('utf-8')) > 100, key)
        print('PASS', meta['commit'], total, 'bytes,',len(want),'bundle files,',
              len(jobs),'runs,',len(cars)*len(VIEWS),'views,',len(trips),'services')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('checksums', type=Path)
    args = parser.parse_args()
    audit(args.archive, args.checksums)
