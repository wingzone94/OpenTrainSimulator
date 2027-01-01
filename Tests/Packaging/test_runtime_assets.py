"""Exercise the actual UBT data declarations plus missing or unsupported ones."""
import sys
import tempfile
from pathlib import Path
import unittest
PROJECT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(PROJECT))
from Tools.RailArt.runtime_assets import RULES,dependencies,runtime_record

class Manifest(unittest.TestCase):
    def setUp(self):
        here=tempfile.TemporaryDirectory()
        self.addCleanup(here.cleanup)
        self.root=Path(here.name)
        self.cs=self.root/RULES
        self.cs.parent.mkdir(parents=True)
        self.file=self.root/'Data/a.otm'
        self.file.parent.mkdir()
        self.file.write_bytes(b'x')
        self.line='RuntimeDependencies.Add("$(ProjectDir)/Data/a.otm", StagedFileType.NonUFS);'

    def test_real_files(self):
        found=dependencies(PROJECT)
        self.assertEqual(len(found),89)
        self.assertEqual(list(found.values()).count('NonUFS'),77)
        ids=set()
        for key in found:
            record=runtime_record(key)
            self.assertEqual(record['status'],'pending')
            ids.add(record['asset_id'])
        self.assertEqual(len(ids),89)

    def test_broken_dependency(self):
        self.cs.write_text(self.line)
        self.assertEqual(dependencies(self.root),{'Data/a.otm':'NonUFS'})
        self.file.write_bytes(b'')
        with self.assertRaises(ValueError):
            dependencies(self.root)
        self.file.unlink()
        with self.assertRaises(ValueError):
            dependencies(self.root)

    def test_duplicates_and_unknown_forms(self):
        for other in (self.line,'RuntimeDependencies.Add(computed);',
                      self.line.replace('a.otm','Coastal/*.otm'),
                      self.line.replace('a.otm','../Data/a.otm')):
            with self.subTest(other=other):
                self.cs.write_text(self.line+'\n'+other)
                with self.assertRaises(ValueError):
                    dependencies(self.root)
