"""Check only the 285 UE meshes, including any later replacement batches.

This cannot clear the full RC5 Cook or rights gates. Pass the initial 10-part
import first, then each successful partial re-import in order of completion.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import re

from check_rc5 import ROOT, require, verify_batch_files, verify_import


def inspect(directories, root=ROOT):
    index = json.loads((root/'Art/Regional.json').read_text())['meshes']
    names = {n for n in index if n.startswith('RSO_B3W285_')}
    require(len(names) == 10, 'Expected ten 285 parts')
    owner, logs = {}, {}
    previous = 0
    for directory in directories:
        command = directory/'command.json'
        require(command.stat().st_mtime_ns > previous, 'Out-of-order or overlapping imports')
        status = json.loads((directory/'exit.json').read_text())
        require(status.get('code') == 0 and 'stop' not in status, '285 import failed or stopped')
        previous = int(status['time'] * 1e9)
        log = (directory/'editor.log').read_text(errors='replace')
        parts = set(re.findall(r'OTArt built (\S+) min=', log))
        require(parts == names if not owner else bool(parts) and parts <= names, 'Wrong 285 import scope')
        verify_import(directory, parts)
        logs[directory] = log
        owner.update({name: directory for name in parts})
    require(set(owner) == names, 'Incomplete 285 import')
    rows = []
    for number, (directory, log) in enumerate(logs.items(), 1):
        current = {n for n in owner if owner[n] == directory}
        verify_batch_files(directory, current, root)
        for name in sorted(current):
            package = root/'Content/OT/Fleet'/('SM_OT_' + name + '.uasset')
            size = package.stat().st_size
            require(size > 1024, name + ' empty package')
            digest = hashlib.sha256(package.read_bytes()).hexdigest()
            for lod in range(3):
                label = f'{name} L{lod}'
                faces = re.findall(r'OTArt FBX ' + label + r' faces=(\d+)', log)
                source = root/'Art/Export'/f'{name}_L{lod}.fbx'
                require(faces == [str(index[name][lod]['exported'])], label + ' triangle count changed')
                passes = re.findall(r'OTBasis SM_OT_' + label + r' pass=(\d+) vertices=(\d+) bad=(\d+)', log)
                require([p[0] for p in passes] in (['0'], ['0', '1']), label + ' audit missing or duplicated')
                require(passes[-1][2] == '0' and int(passes[-1][1]) > 0, label + ' invalid tangent frame')
                rows.append([name, lod, number, faces[0], passes[-1][1], passes[0][2], passes[-1][2],
                             hashlib.sha256(source.read_bytes()).hexdigest(), size, digest])
    require(len(rows) == 30, 'Expected all 30 levels')
    return sorted(rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('imports', type=Path, nargs='+')
    parser.add_argument('--csv', type=Path, required=True)
    args = parser.parse_args()
    rows = inspect(args.imports)
    with args.csv.open('x', newline='') as output:
        writer = csv.writer(output, lineterminator='\n')
        writer.writerow('mesh lod import_batch triangles vertices bad_initial bad_final fbx_sha256 ue_bytes ue_sha256'.split())
        writer.writerows(rows)
    print('PASS 285 only: 10 UE packages, 30 levels, all triangle counts match')
