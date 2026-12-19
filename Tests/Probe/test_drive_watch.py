"""Run a tiny substitute child. No UE or GPU calls."""
from drive_watch import watch
from pathlib import Path
from tempfile import TemporaryDirectory
import json,sys,unittest

class TestStop(unittest.TestCase):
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
    def test_stuck(self):
        self.exercise('mark.write_text(json.dumps(dict(frame=2,thermal=1)));time.sleep(3)',83)
    def test_thermal(self):
        self.exercise('mark.write_text(json.dumps(dict(frame=7,thermal=2)));time.sleep(2)',83)
    def test_nonzero(self):
        self.exercise('raise SystemExit(3)',3)
    def test_reset(self):
        reports=iter((set(),{'gpuRestart'},{'gpuRestart'}))
        self.exercise('mark.write_text(json.dumps(dict(frame=5,thermal=1,finishing=1)));time.sleep(2)',83,lambda:next(reports))

if __name__=='__main__':unittest.main()
