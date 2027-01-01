"""Hash a packaged RC5 once. Check file identities again before each probe and video."""
import argparse
import hashlib
import json
import plistlib
from pathlib import Path

BINARY = 'MacOS/OpenTrainSimulator-Mac-Shipping'
GAME = 'UE4/OpenTrainSimulator'
PAK = GAME + '/Content/Paks/OpenTrainSimulator-MacNoEditor.pak'


def manifest(contents):
    meta = plistlib.loads((contents/'Info.plist').read_bytes())
    if (meta.get('OTReleaseTag'), meta.get('CFBundleVersion'), meta.get('CFBundleExecutable')) != (
            'v0.9.0-rc.5', '0.9.9', Path(BINARY).name):
        raise ValueError('expected a packaged RC5')
    names = {'Info.plist', BINARY, PAK}
    for directory in ('Content/Paks', 'Data'):
        root = contents / GAME / directory
        names.update(p.relative_to(contents).as_posix() for p in root.rglob('*') if p.is_file())
    return sorted(names)


def stamp(path):
    st = path.stat()
    if path.is_symlink() or not path.is_file() or not st.st_size:
        raise ValueError('missing or empty build file: ' + str(path))
    return [st.st_dev, st.st_ino, st.st_size, st.st_mtime_ns, st.st_ctime_ns]


def identify(contents, prior=None):
    files = {}
    for name in manifest(contents):
        path = contents / name
        before = stamp(path)
        if prior is None:
            digest = hashlib.sha256()
            with path.open('rb') as stream:
                for block in iter(lambda: stream.read(1024 * 1024), b''):
                    digest.update(block)
            value = digest.hexdigest()
        else:
            old = prior['files'].get(name)
            if not old or before != old['stamp']:
                raise ValueError('build changed: ' + name)
            value = old['sha256']
            if len(value) != 64 or len(bytes.fromhex(value)) != 32:
                raise ValueError('invalid SHA-256')
        files[name] = dict(stamp=before, sha256=value)
    index = {k: v['sha256'] for k, v in files.items()}
    summary = hashlib.sha256(json.dumps(index, sort_keys=True).encode()).hexdigest()
    result = dict(contents=str(contents.resolve()), files=files, build_sha256=summary)
    if prior is not None and result != prior:
        raise ValueError('different build or removed asset')
    if manifest(contents) != list(files) or any(stamp(contents/k) != v['stamp'] for k, v in files.items()):
        raise ValueError('build changed during scan')
    return result


def verify(binary, record):
    if binary.parent.name != 'MacOS' or binary.name != Path(BINARY).name:
        raise ValueError('wrong executable')
    return identify(binary.parent.parent, json.loads(record.read_text()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('app', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    if args.out.exists() or args.app.resolve() in args.out.resolve().parents:
        parser.error('use a fresh output outside the app')
    data = identify(args.app.resolve()/'Contents')
    with args.out.open('x') as stream:
        json.dump(data, stream, indent=2, sort_keys=True)
    print(len(data['files']), data['build_sha256'])
