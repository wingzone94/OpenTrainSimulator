from pathlib import Path
import os
import json
import tempfile
import unittest
from check_rc5 import verify_import, verify_batch_files

class ImportLog(unittest.TestCase):
    def test_batch(self):
        with tempfile.TemporaryDirectory() as folder:
            here=Path(folder)
            (here/'exit.json').write_text(json.dumps({'code':0}))
            (here/'command.json').write_text(json.dumps(['-run=OTGenerateAssets','-OTArt']))
            full='OTArt built A min=X=0 max=X=100 lods=3 glass=1\nOTArt imported 1 meshes'
            for invalid in [full.replace('lods=3','lods=1'),full.replace('built A','built B'),
                            full.splitlines()[0],full+'\n'+full,full+'\nOTArt imported 2 meshes']:
                (here/'editor.log').write_text(invalid)
                with self.assertRaises(ValueError):
                    verify_import(here,{'A'})
            (here/'editor.log').write_text(full)
            verify_import(here,{'A'})
            (here/'exit.json').write_text(json.dumps({'code':0,'stop':'guard interrupted'}))
            with self.assertRaises(ValueError):
                verify_import(here,{'A'})
            (here/'exit.json').write_text(json.dumps({'code':1}))
            with self.assertRaises(ValueError):
                verify_import(here,{'A'})

    def test_files_must_match_same_worktree_and_import_window(self):
        with tempfile.TemporaryDirectory() as folder:
            root=Path(folder)
            mesh=root/'Content/OT/Fleet/SM_OT_A.uasset'
            mesh.parent.mkdir(parents=True)
            mesh.touch()
            os.utime(mesh,(200,200))
            (root/'Art/Export').mkdir(parents=True)
            for lod in range(3):
                fbx=root/f'Art/Export/A_L{lod}.fbx'
                fbx.touch()
                os.utime(fbx,(50,50))
            (root/'exit.json').write_text(json.dumps(dict(time=300)))
            command=root/'command.json'
            command.write_text(json.dumps([str(root/'OpenTrainSimulator.uproject')]))
            os.utime(command,(100,100))
            verify_batch_files(root,{'A'},root)
            for timestamp in (99,301):
                os.utime(mesh,(timestamp,timestamp))
                with self.assertRaises(ValueError):
                    verify_batch_files(root,{'A'},root)
            os.utime(mesh,(200,200))
            os.utime(fbx,(101,101))
            with self.assertRaises(ValueError):
                verify_batch_files(root,{'A'},root)
            with self.assertRaisesRegex(ValueError,'Different project'):
                verify_batch_files(root,{'A'},root/'other')
