"""Regenerating the recording sheet cannot drop voices or change the live timetable."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

root=Path(__file__).resolve().parents[2]

class RecordingSheet(unittest.TestCase):
    def test_script_and_audio_keys(self):
        script=root/'docs/Announcements/script.csv'
        with script.open(encoding='utf-8-sig') as file:
            rows=list(csv.DictReader(file))
        keys={row['ファイル'] for row in rows}
        self.assertEqual(len(keys),len(rows))
        sounds={file.stem[5:] for file in (root/'Content/OT/Audio').glob('S_OT_Say*.uasset')}
        self.assertEqual(keys,sounds)
        for side in ('F','M'):
            for name in ('Change_cy_meijijingumae','End_cc_otsuki','Hail_mm','Train_JobanOdawara',
                         'Train_JobanTama','Train_Otsuki','Train_TokyoRapid'):
                self.assertIn('Say'+side+'_'+name,keys)

    def test_rebuild(self):
        with tempfile.TemporaryDirectory() as tmp:
            output=Path(tmp)/'script.csv'
            # Redirect both generated paths. The C++ index must not be requested.
            script="""import sys
from pathlib import Path
sys.path.insert(0,'Tools/Routes')
import voice_script
voice_script.out=Path(sys.argv[1])
original=Path.write_text
def protect(p,*a,**kw):
    if p.name=='AnnouncementScript.inl':raise RuntimeError('unexpected C++ write')
    return original(p,*a,**kw)
Path.write_text=protect
voice_script.compile_(script_only=True)
"""
            subprocess.run([sys.executable,'-c',script,str(output)],cwd=root,check=True)
            self.assertEqual(output.read_bytes(),(root/'docs/Announcements/script.csv').read_bytes())
