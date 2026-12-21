"""Run a tiny substitute child. No UE or GPU calls."""
from drive_watch import watch, prelaunch_stub
from run_drive_mac import headless_flags, verified_headless_result
from pathlib import Path
from tempfile import TemporaryDirectory
import json,sys,unittest

class TestStop(unittest.TestCase):
    def test_only_prelaunch_stub(self):
        executable='/Example/OT Beta 3.app/Contents/MacOS/OpenTrainSimulator-Mac-Shipping'
        self.assertTrue(prelaunch_stub(' 16 '+executable))
        for line in ('','16','16 /usr/bin/nice','bad '+executable,'16384 '+executable,'0 '+executable):
            self.assertFalse(prelaunch_stub(line))
    def exercise(self,code,rc,reset_reader=lambda:set()):
        with TemporaryDirectory() as name:
            root=Path(name)
            child='import pathlib,time,json;mark=pathlib.Path('+repr(str(root/'drive_frame.json'))+');'+code
            result=watch(root,[sys.executable,'-c',child],stall=.44,reset_reader=reset_reader)
            self.assertEqual(result,rc)
            self.assertEqual((root/'drive_stop.json').is_file(),rc!=0)
            if rc==83:self.assertIsNotNone(json.loads((root/'drive_stop.json').read_text())['last_observed'])
    def test_success(self):
        self.exercise('mark.write_text(json.dumps(dict(frame=5,thermal=1,finishing=1)));time.sleep(.7)',0)
    def test_finish_without_another_render(self):
        # FinishTestAndExit writes the shutdown bit on the last rendered tick.
        self.exercise('mark.write_text(json.dumps(dict(frame=8,thermal=1,finishing=0)));'
                      'time.sleep(.25);mark.write_text(json.dumps(dict(frame=8,thermal=1,finishing=1)));'
                      'time.sleep(.65)',0)
    def test_same_tick_updates_are_not_frames(self):
        self.exercise('mark.write_text(json.dumps(dict(frame=8,thermal=1,finishing=0)));'
                      'time.sleep(.26);mark.write_text(json.dumps(dict(frame=8,thermal=1,finishing=0,tick=99)));'
                      'time.sleep(.36)',83)
    def test_same_tick_shutdown_still_times_out(self):
        with TemporaryDirectory() as name:
            folder=Path(name)
            child=('import pathlib,time,json;mark=pathlib.Path('+repr(str(folder/'drive_frame.json'))+');'
                   'mark.write_text(json.dumps(dict(frame=8,thermal=1,finishing=0)));time.sleep(.25);'
                   'mark.write_text(json.dumps(dict(frame=8,thermal=1,finishing=1)));time.sleep(3)')
            result=watch(folder,[sys.executable,'-c',child],stall=.44,reset_reader=set,exit_timeout=.6)
            self.assertEqual(result,83)
            reason=json.loads((folder/'drive_stop.json').read_text())['stop']
            self.assertIn('Shutdown did not finish',reason)
    def test_stuck(self):
        self.exercise('mark.write_text(json.dumps(dict(frame=2,thermal=1)));time.sleep(3)',83)
    def test_thermal(self):
        self.exercise('mark.write_text(json.dumps(dict(frame=7,thermal=2)));time.sleep(2)',83)
    def test_nonzero(self):
        self.exercise('raise SystemExit(3)',3)
    def test_interactive_liveness(self):
        with TemporaryDirectory() as name:
            p=Path(name)
            marker=p/'drive_frame.json'
            child=('import pathlib,time,json;mark=pathlib.Path('+repr(str(marker))+');'
                   'mark.write_text(json.dumps(dict(frame=3,watch=1,thermal=0,finishing=0)));time.sleep(.3);'
                   'mark.write_text(json.dumps(dict(frame=4,watch=1,thermal=0,finishing=1)));time.sleep(.25)')
            self.assertEqual(watch(p,[sys.executable,'-c',child,'-OTGuardPlay'],reset_reader=set),0)
            rows=[json.loads(row) for row in (p/'play_frames.jsonl').read_text().splitlines()]
            self.assertEqual([row['frame'] for row in rows],[3,4])
            self.assertTrue(json.loads((p/'last_frame.json').read_text())['finishing'])
    def test_reset(self):
        reports=iter((set(),{'gpuRestart'},{'gpuRestart'}))
        self.exercise('mark.write_text(json.dumps(dict(frame=5,thermal=1,finishing=1)));time.sleep(2)',83,lambda:next(reports))

class HeadlessTest(unittest.TestCase):
    def test_no_drawable(self):
        flags=headless_flags('soundmix',['-OTRoute=52','-OTVoice=0'])
        self.assertIn('-nullrhi',flags)
        self.assertNotIn('-metal',flags)
        self.assertIn('-DeterministicAudio',flags)
        self.assertNotIn('-NoSound',flags)
        self.assertIn('-NoSound',headless_flags('weathermenu',[]))
        for extra in [['-metal'],['-OTVoice=0','-OTVoice=1'],['-OTRoute=1 -metal'],
                      ['-NoSound'],['-OTDriveOut=/'],['-UserDir=other']]:
            with self.assertRaises(ValueError):headless_flags('soundmix',extra)
        with self.assertRaises(ValueError):headless_flags('weathermenu',['-OTRoute=0'])
        self.assertIn('-DeterministicAudio',headless_flags('soundmix',['-OTListenGroup=4','-OTVoice=3']))
        self.assertIn('-DeterministicAudio',headless_flags('soundmix',['-OTLinkPair=10','-OTVoice=3']))
        for extra in (['-OTLinkPair=11'],['-OTListenGroup=5'],['-OTListenGroup=-1'],['-OTListenGroup=1','-OTListenGroup=2'],
                      ['-OTListenGroup=0','-OTLinkPair=0']):
            with self.assertRaises(ValueError):headless_flags('soundmix',extra)

    def test_report_does_not_prove_clean_shutdown(self):
        result={'checked':1,'sessions':1,'pass':1,'render':0,'nullrhi':1,'selections':[{'started':1}]}
        for code,expected in [('pass',0),('raise SystemExit(4)',4),('time.sleep(4)',83)]:
            with TemporaryDirectory() as name:
                p=Path(name)
                report=p/'weathermenu_report.json'
                child='import pathlib,time;pathlib.Path('+repr(str(report))+').write_text('+repr(json.dumps(result))+');'+code
                rc=watch(p,[sys.executable,'-c',child,'-OTDriveTest=weathermenu','-nullrhi'],
                         reset_reader=set,exit_timeout=.35)
                self.assertEqual(rc,expected)
                self.assertFalse((p/'drive_frame.json').exists())
                self.assertEqual((p/'drive_stop.json').exists(),expected!=0)
                if expected==83:self.assertIn('Shutdown',json.loads((p/'drive_stop.json').read_text())['stop'])
                self.assertFalse(verified_headless_result(p,'weathermenu'))
                (p/'headless_release.json').write_text('{"nullrhi":1,"released":12,"remaining":0}')
                self.assertTrue(verified_headless_result(p,'weathermenu'))
                report.write_text('{"pass":1}')
                self.assertFalse(verified_headless_result(p,'weathermenu'))

    def test_audio_proof_requires_complete_output(self):
        with TemporaryDirectory() as name:
            p=Path(name)
            report=p/'soundmix_report.json'
            trace={'event':'soundmix','samples':12,'nullrhi':1,'valid':1,'render':0}
            row=dict(test_mode='soundmix',presented_frames=0,events=[trace])
            report.write_text(json.dumps(row))
            (p/'headless_release.json').write_text('{"nullrhi":1,"released":12,"remaining":0}')
            (p/'master.f32').write_bytes(b'a'*47)
            self.assertFalse(verified_headless_result(p,'soundmix'))
            (p/'master.f32').write_bytes(b'a'*48)
            self.assertTrue(verified_headless_result(p,'soundmix'))
            for count,left in ((0,0),(True,0),(11,1)):
                (p/'headless_release.json').write_text(json.dumps(dict(nullrhi=1,released=count,remaining=left)))
                self.assertFalse(verified_headless_result(p,'soundmix'))
            (p/'headless_release.json').write_text('{"nullrhi":1,"released":12,"remaining":0}')
            trace['render']=1
            report.write_text(json.dumps(row))
            self.assertFalse(verified_headless_result(p,'soundmix'))
            report.write_text('{')
            self.assertFalse(verified_headless_result(p,'soundmix'))

if __name__=='__main__':unittest.main()
