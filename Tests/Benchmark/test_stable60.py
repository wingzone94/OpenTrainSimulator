from stable60 import assess, run
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest


class StableTest(unittest.TestCase):
    def setUp(self):
        self.settings=dict(event='presentationSettings',ceiling=0,vsync=0,scale=100)
        self.rep=dict(test_mode='bench12',events=[self.settings,
            dict(event='assetCheck',meshesMissing=0,wavesMissing=0),
            dict(event='renderFrames',rows=101,written=True,omitted=0,scale=100),
            dict(event='stop',nodeId='zushi')],present_source='MTLDrawable.presentedTime',
            present_hw_timestamps=101,presented_frames=101,drawable_width=1280,drawable_height=720,
            present_dropped=0,present_cb_timestamps=0,unpresented_drawables=0,
            build_config='Shipping',rhi='Metal',final_phase=2)
        self.trace=[dict(hw_ts='1',present_ns=1+i*16000000,present_id=i+1,path_m=i*120,
                         gt_ms=2,rt_ms=4,gpu_ms=12) for i in range(101)]
        self.frames=[dict(elapsed_s=i*.016,last_swap_ms=0,frame_ms=16,gt_ms=2,rt_ms=4,
                          gpu_ms=12,physical_mib=310,draw_calls=103,triangles=324111) for i in range(101)]
        self.health=[dict(pressure=1,cpu_speed_limit=100,thermal=0,memory_free_pct=40)]

    def result(self,photo=False):
        return assess(self.rep,self.trace,self.frames,self.health,photo)[0]

    def test_tail(self):
        self.assertEqual(self.result()['status'],'PASS')
        self.trace[-1]['present_ns']+=18000000
        r=self.result()
        self.assertEqual(r['status'],'FAIL')
        self.assertTrue(r['budget']['average'])
        self.assertFalse(r['budget']['low'])
        self.assertEqual(r['all_presentations']['over_33_3ms'],1)

    def test_coverage(self):
        self.assertEqual(self.result(True)['status'],'DIAGNOSTIC')
        self.rep['unpresented_drawables']=1
        self.assertEqual(self.result()['status'],'DIAGNOSTIC')
        self.trace[5]['hw_ts']='0'
        self.assertEqual(self.result()['status'],'NOT TESTED')
        self.trace=[]
        self.assertEqual(self.result()['status'],'NOT TESTED')

    def test_separate_settings(self):
        for key,value in [('ceiling',60),('vsync',1),('scale',75)]:
            previous=self.settings[key]
            self.settings[key]=value
            self.assertEqual(self.result()['status'],'DIAGNOSTIC')
            self.settings[key]=previous
        self.rep['test_mode']='benchshort'
        self.assertEqual(self.result()['status'],'DIAGNOSTIC')

    def test_guard(self):
        self.health[0]['cpu_speed_limit']=90
        self.assertEqual(self.result()['status'],'DIAGNOSTIC')

    def test_early_guard_stop_without_trace(self):
        with TemporaryDirectory() as tmp:
            folder=Path(tmp)
            (folder/'exit.json').write_text('{"code":0,"stop":"CPU speed limit"}')
            with self.assertRaisesRegex(ValueError,'guard stopped the run'):
                run(folder)
            self.assertFalse((folder/'budget.json').exists())
