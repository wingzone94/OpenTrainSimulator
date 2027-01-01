"""Read the literal data dependencies of OTGame.Build.cs without running UBT."""
from pathlib import Path
import re

RULES='Source/OTGame/OTGame.Build.cs'
# Recognise only the two literal foreach arrays and the flat forms used here.
# A new staging expression must not silently disappear from the preflight.
ADD=re.compile(r'RuntimeDependencies\.Add\(\s*"\$\(ProjectDir\)/(Data/[^"]+)"'
               r'(?:\s*\+\s*(\w+)(?:\s*\+\s*"([^"]*)")?)?'
               r'\s*,\s*StagedFileType\.(NonUFS|UFS)\s*\);')
ARRAY=re.compile(r'foreach\s*\(var\s+(\w+)\s+in\s+new\s+(?:string)?\[\]\s*'
                 r'\{([\s\S]*?)\}\s*\)\s*$')

def dependencies(root):
    source=(root/RULES).read_text(encoding='utf-8')
    matches=list(ADD.finditer(source))
    if not matches or len(matches)!=len(re.findall(r'RuntimeDependencies\s*\.\s*Add\s*\(',source)):
        raise ValueError('Review runtime dependency syntax in '+RULES)
    entries={}
    for m in matches:
        prefix,var,suffix,mode=m.groups()
        if var:
            loop=ARRAY.search(source[:m.start()].split(';')[-1])
            if not loop or loop[1]!=var or not re.fullmatch(r'\s*"[\w.-]+"(?:\s*,\s*"[\w.-]+")*\s*',loop[2]):
                raise ValueError('Unsupported array '+var)
            keys=[prefix+item+(suffix or '') for item in re.findall(r'"([^"]+)"',loop[2])]
        elif prefix=='Data/Coastal/*.otm':
            keys=sorted(p.relative_to(root).as_posix() for p in (root/'Data/Coastal').glob('*.otm'))
            if len(keys)!=72:raise ValueError('Expected 72 Coastal OTM files, found '+str(len(keys)))
        else:
            keys=[prefix]
        for key in keys:
            file=root/key
            if key in entries or not file.resolve().is_relative_to((root/'Data').resolve()) or '..' in Path(key).parts:
                raise ValueError('Duplicate or invalid runtime path '+key)
            if not file.is_file() or not file.stat().st_size:
                raise ValueError('Missing or empty runtime file '+key)
            entries[key]=mode
    return entries

def runtime_record(path):
    # A change invalidates any prior review. Use distinct IDs for names such as
    # End.otm that occur in multiple families.
    entry=dict(asset_id='ot_runtime_'+re.sub('[^a-z0-9]+','_',path.lower()),source_uri=path,
               pack_id='ot_runtime',creator='OpenTrainSimulator',rights_holder='Pending source review',
               license='Pending review',permission_evidence=RULES,modification_scope='Pending review',
               redistribution_scope='Pending review',status='pending',logo_check='pending')
    if path.startswith('Data/Coastal/'):
        entry.update(permission_evidence='Tools/RailArt/PhotoFleet/coastal.cjs',pack_id='ot_coastal')
    elif path.startswith('Data/Fonts/'):
        prefix=Path(path).name.split('-')[0]
        entry.update(creator=prefix+' project',license='SIL OFL 1.1 (see bundled notice)',
                     permission_evidence='Data/Fonts/'+prefix+'-OFL.txt',pack_id='ot_fonts')
    elif path=='Data/Haptics/PadBank.bin':
        entry.update(permission_evidence='Tools/RailArt/pad_bank.py (check underlying sound sources)')
    return entry


def check_loose(root, staged):
    """Compare the actual NonUFS payload to both the source and its recorded hash."""
    import csv
    from hashlib import sha256
    with (root/'docs/asset_ledger.csv').open(encoding='utf-8-sig', newline='') as stream:
        entries = {}
        for row in csv.DictReader(stream):
            key = row['source_uri']
            if key in entries:
                raise ValueError('Duplicate ledger path ' + key)
            entries[key] = row['sha256']
    expected = {key for key, mode in dependencies(root).items() if mode == 'NonUFS'}
    directory = staged/'Data'
    if directory.is_symlink() or not directory.is_dir():
        raise ValueError('Missing or redirected Data directory')
    actual = set()
    for item in directory.rglob('*'):
        if item.is_symlink():
            raise ValueError('Redirected payload ' + str(item))
        if item.is_file():
            actual.add(item.relative_to(staged).as_posix())
    if actual != expected:
        raise ValueError('Missing NonUFS: %s. Unexpected loose data: %s' %
                         (sorted(expected-actual), sorted(actual-expected)))
    for key in sorted(expected):
        digest = sha256((root/key).read_bytes()).hexdigest()
        if entries.get(key) != digest or sha256((staged/key).read_bytes()).hexdigest() != digest:
            raise ValueError('Source, ledger or staged payload differs: ' + key)
    return len(expected)


if __name__ == '__main__':
    import argparse
    cli = argparse.ArgumentParser(description='Check loose runtime payload against the source and ledger')
    cli.add_argument('staged', type=Path, help='Staged OpenTrainSimulator directory containing Data')
    args = cli.parse_args()
    print('Verified NonUFS files:', check_loose(Path(__file__).resolve().parents[2], args.staged.resolve()))
