"""Synthetic trace checks and the real menu inventory. No GPU acceptance."""
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path
import plistlib
import tempfile
import unittest
from rc5_windows import plan, validate
from rc5_identity import identify, PAK

class WindowTest(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.run=Path(tmp.name)
        contents=self.run/'Fixture.app/Contents'
        (contents/'MacOS').mkdir(parents=True)
        binary=contents/'MacOS/OpenTrainSimulator-Mac-Shipping'
        binary.write_bytes(b'fixture')
        self.pak=contents/PAK
        self.pak.parent.mkdir(parents=True)
        self.pak.write_bytes(b'asset')
        self.info=contents/'Info.plist'
        self.meta=dict(OTReleaseTag='v0.9.0-rc.5',CFBundleVersion='0.9.9',CFBundleExecutable=binary.name)
        self.args=[str(binary),'-OTDriveTest=extension','-nosound','-OTRoute=126',
                   '-OTVideoFrom=108900','-OTLastM=108920','-OTVideoTicks=15','-OTTime=1','-OTWeather=0']
        self.events=[dict(tick=30+i*15,m=108900+i*5) for i in range(4)]
        self.end=dict(slot=126,id=plan()[126][0],valid=1)
        self.report=dict(final_service=self.end['id'],final_path_m=108920,test_mode='extension',rhi='Metal',build_config='Shipping')

    def read(self):
        self.info.write_bytes(plistlib.dumps(self.meta))
        (self.run/'rc5-build.json').write_text(json.dumps(identify(self.info.parent)))
        (self.run/'command.json').write_text(json.dumps(self.args))
        return validate(self.run,self.report,self.events,self.end)

    def test_build_changes(self):
        record=self.read()
        self.assertEqual(record['pak_sha256'],hashlib.sha256(b'asset').hexdigest())
        self.pak.write_bytes(b'other')
        with self.assertRaisesRegex(ValueError,'build changed'):
            validate(self.run,self.report,self.events,self.end)
        self.assertNotEqual(self.read()['build_sha256'],record['build_sha256'])
        (self.run/'rc5-build.json').unlink()
        with self.assertRaisesRegex(ValueError,'prelaunch'):
            validate(self.run,self.report,self.events,self.end)

    def test_service_bounds(self):
        roster=plan()
        self.assertEqual(set(roster),set(range(421)))
        self.assertEqual({s for s,r in roster.items() if r[-2]>0},{126,127,128,206,207,208})
        self.assertEqual(self.read()['review'],'未確認')
        self.args[4]='-OTVideoFrom=0'
        with self.assertRaises(ValueError):
            self.read()

    def test_wrong_service(self):
        self.end['id']='another train'
        with self.assertRaises(ValueError):
            self.read()

    def test_truncated(self):
        self.args[5]='-OTLastM=109000'
        with self.assertRaises(ValueError):
            self.read()

    def test_old_app(self):
        self.meta['OTReleaseTag']='v0.9.0-rc.4'
        with self.assertRaises(ValueError):
            self.read()

    def test_mismatched_sampling(self):
        self.args[6]='-OTVideoTicks=30'
        with self.assertRaises(ValueError):
            self.read()

    @unittest.skipUnless(shutil.which('ffmpeg') and shutil.which('ffprobe'),'ffmpeg and ffprobe')
    def test_three_view_encode(self):
        self.read()
        for view,color in enumerate(('green','red','blue')):
            subprocess.run(['ffmpeg','-v','error','-f','lavfi','-i',f'color=c={color}:s=16x16',
                            '-frames:v','4','-threads','1','-start_number','0',str(self.run/f'Ride_{view}_%06d.png')],check=True)
        events=[dict(r,event='ride_frame',frame=i) for i,r in enumerate(self.events)]
        events.append(dict(self.end,event='extension'))
        (self.run/'extension_report.json').write_text(json.dumps(dict(self.report,events=events)))
        (self.run/'exit.json').write_text(json.dumps(dict(code=0)))
        movie=self.run/'fixture.mp4'
        call=[sys.executable,str(Path(__file__).with_name('window_video.py')),str(self.run),str(movie),'--rc5']
        subprocess.run(call,check=True,capture_output=True)
        meta=json.loads(movie.with_suffix('.json').read_text())
        self.assertEqual(meta['frames'],4)
        self.assertEqual(meta['video_sha256'],hashlib.sha256(movie.read_bytes()).hexdigest())
        raw=subprocess.check_output(['ffmpeg','-v','error','-threads','1','-i',str(movie),
                                    '-frames:v','1','-f','rawvideo','-pix_fmt','rgb24','-'])
        self.assertEqual(len(raw),48*16*3)
        for index in range(3):
            offset=(48*8+16*index+8)*3
            rgb=raw[offset:offset+3]
            self.assertEqual(rgb.index(max(rgb)),index)
        (self.run/'Ride_2_000002.png').unlink()
        call[-2]=str(self.run/'missing.mp4')
        failed=subprocess.run(call,capture_output=True)
        self.assertNotEqual(failed.returncode,0)
        self.assertIn(b'incomplete frame set',failed.stderr)
        self.assertFalse((self.run/'missing.mp4').exists())
