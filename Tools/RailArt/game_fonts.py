"""Stage pinned, unmodified static fonts from the authors' releases. No OS install."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
from urllib.request import urlopen
from zipfile import ZipFile

OUT = Path(__file__).resolve().parents[2]/'Data/Fonts'
SOURCES = {
    "Inter-4.1.zip": [
        "https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip",
        "9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e"
    ],
    "MPLUS1p-Bold.ttf": [
        "https://raw.githubusercontent.com/google/fonts/main/ofl/mplus1p/MPLUS1p-Bold.ttf",
        "76eb077b0a31ca33ca40238e47da5a17e2786741607cec09678d7d2e5ab1afc1"
    ],
    "MPLUS1p-OFL.txt": [
        "https://raw.githubusercontent.com/google/fonts/main/ofl/mplus1p/OFL.txt",
        "da15da6b1496d4de18f97e2ad1b722ef8a1c121149c2c93b2cf7eac6ac27b35c"
    ],
    "NotoSansJP-Medium.otf": [
        "https://raw.githubusercontent.com/notofonts/noto-cjk/main/Sans/SubsetOTF/JP/NotoSansJP-Medium.otf",
        "f396a3b57256e4515be9cb41f7aac54766d654890082a9f1b5c2451b5c093d8a"
    ],
    "NotoSansJP-Bold.otf": [
        "https://raw.githubusercontent.com/notofonts/noto-cjk/main/Sans/SubsetOTF/JP/NotoSansJP-Bold.otf",
        "57a3c947fcf6264e71b82ce9ac6b011083260d6152261612b2529bc3758e95b9"
    ],
    "NotoSansJP-OFL.txt": [
        "https://raw.githubusercontent.com/notofonts/noto-cjk/main/Sans/LICENSE",
        "6a73f9541c2de74158c0e7cf6b0a58ef774f5a780bf191f2d7ec9cc53efe2bf2"
    ]
}
PACK = ('Inter-Bold.ttf','Inter-SemiBold.ttf','Inter-OFL.txt',
        'NotoSansJP-Medium.otf','NotoSansJP-Bold.otf','NotoSansJP-OFL.txt','MPLUS1p-Bold.ttf','MPLUS1p-OFL.txt')


def install(cache, fetch=False, check=False):
    items = {}
    for key, (url, digest) in SOURCES.items():
        path = cache/key
        if not path.is_file() and fetch and not check:
            with urlopen(url, timeout=120) as response:
                body = response.read(50*1024*1024)
            if sha256(body).hexdigest() != digest:
                raise ValueError(key+' download changed')
            cache.mkdir(exist_ok=True, parents=True)
            path.write_bytes(body)
        buf=path.read_bytes()
        if sha256(buf).hexdigest()!=digest:
            raise ValueError(key+' differs from pinned font release')
        if key.endswith('.zip'):
            with ZipFile(BytesIO(buf)) as z:
                for name in PACK[:2]:
                    items[name]=z.read('extras/ttf/'+name)
                items['Inter-OFL.txt']=z.read('LICENSE.txt')
        else:
            items[key]=buf
    if not check:
        OUT.mkdir(exist_ok=True,parents=True)
    for name in PACK:
        data=items[name]
        if name.endswith('.txt'):
            if b'SIL OPEN FONT LICENSE' not in data.upper():
                raise ValueError('license missing '+name)
        elif data[:4] not in (b'OTTO',b'\x00\x01\x00\x00'):
            raise ValueError('not static sfnt '+name)
        target=OUT/name
        if not check:
            target.write_bytes(data)
        if target.read_bytes()!=data:
            raise ValueError(str(target))
        print(sha256(data).hexdigest(),name)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('cache',type=Path)
    p.add_argument('--fetch',action='store_true')
    p.add_argument('--check',action='store_true')
    o=p.parse_args()
    install(o.cache,o.fetch,o.check)
