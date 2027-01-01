"""Evidence from an incomplete, stale or superseded import cannot certify the 285."""
import contextlib
import io
import json
import os
from pathlib import Path
import tempfile
import unittest

from check_sunrise_import import inspect


class SunriseImport(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.names = ['RSO_B3W285_' + str(i) for i in range(10)]
        (self.root / 'Art/Export').mkdir(parents=True)
        (self.root / 'Content/OT/Fleet').mkdir(parents=True)
        levels = [{'exported': 30}, {'exported': 20}, {'exported': 10}]
        index = {'meshes': {name: levels for name in self.names}}
        (self.root / 'Art/Regional.json').write_text(json.dumps(index))
        for name in self.names:
            for lod in range(3):
                source = self.root / f'Art/Export/{name}_L{lod}.fbx'
                source.write_text(name)
                os.utime(source, (5, 5))

    def batch(self, start, names):
        directory = self.root / str(start)
        directory.mkdir()
        command = directory / 'command.json'
        command.write_text(json.dumps([str(self.root / 'OpenTrainSimulator.uproject'),
                                       '-run=OTGenerateAssets', '-OTArt']))
        os.utime(command, (start, start))
        (directory / 'exit.json').write_text(json.dumps({'time': start + 5, 'code': 0}))
        log = []
        for name in names:
            for i, count in enumerate((30, 20, 10)):
                log.extend([f'OTArt FBX {name} L{i} faces={count}',
                            f'OTBasis SM_OT_{name} L{i} pass=0 vertices=50 bad=1',
                            f'OTBasis SM_OT_{name} L{i} pass=1 vertices=51 bad=0'])
            log.append(f'OTArt built {name} min=0 max=1 lods=3 glass=1')
            package = self.root / f'Content/OT/Fleet/SM_OT_{name}.uasset'
            package.write_bytes(name.encode() * 120)
            os.utime(package, (start + 2, start + 2))
        log.append(f'OTArt imported {len(names)} meshes')
        (directory / 'editor.log').write_text('\n'.join(log))
        return directory

    def read(self, *batches):
        with contextlib.redirect_stdout(io.StringIO()):
            return inspect(batches, self.root)

    def test_replacement_needs_a_complete_baseline(self):
        first = self.batch(10, self.names)
        self.assertEqual(len(self.read(first)), 30)
        second = self.batch(20, self.names[:3])
        for batches in [(first,), (second,), (second, first), (first, second, second)]:
            with self.assertRaises(ValueError):
                self.read(*batches)
        self.assertEqual(sum(r[2] == 2 for r in self.read(first, second)), 9)

    def test_protected_stop_invalidates_replacement(self):
        first = self.batch(10, self.names)
        second = self.batch(20, self.names[:3])
        (second / 'exit.json').write_text(json.dumps({'code': 0, 'time': 25, 'stop': 'CPU limit'}))
        with self.assertRaisesRegex(ValueError, 'failed or stopped'):
            self.read(first, second)

    def test_bad_basis_and_triangle_loss_fail(self):
        first = self.batch(10, self.names)
        path = first / 'editor.log'
        original = path.read_text()
        for old, new in [('bad=0', 'bad=1'), ('faces=30', 'faces=28'), ('pass=1', 'pass=2')]:
            path.write_text(original.replace(old, new, 1))
            with self.assertRaises(ValueError):
                self.read(first)
