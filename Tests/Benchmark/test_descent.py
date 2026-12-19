"""Guard against substituting engine throughput for Metal presentation."""
import unittest
from descent import presented

def frames(delta=16_000_000):
    return [dict(present_id=i,present_ns=1+i*delta,path_m=m,gt_ms=3,rt_ms=4,gpu_ms=9,hw_ts=1)
            for i,m in enumerate((18640,18720,18800,18900,19000,19120,19190))]

def report(**changes):
    base=dict(presented_frames=7,present_hw_timestamps=7,present_cb_timestamps=0,
              present_dropped=0,unpresented_drawables=0)
    return {**base,**changes}

class DescentTest(unittest.TestCase):
    def test_only_slope_qualifies(self):
        data=presented(report(),frames(),True)
        self.assertTrue(data['verified_60'])
        self.assertEqual(data['stats']['all_presentations']['intervals'],4)
        self.assertEqual(data['stats']['crossings'][0]['m'],19000)
    def test_slow_slope(self):
        out=presented(report(),frames(36_000_000),True)
        self.assertFalse(out['verified_60'])
        self.assertEqual(out['stats']['all_presentations']['p95_ms'],36)
    def test_no_timestamps(self):
        out=presented(report(presented_frames=0,present_hw_timestamps=0,unpresented_drawables=200),[],True)
        self.assertIsNone(out['stats'])
        self.assertFalse(out['verified_60'])
    def test_missing_or_mixed(self):
        for field in ['present_dropped','unpresented_drawables','present_cb_timestamps','present_hw_timestamps']:
            self.assertIsNone(presented(report(**{field:1}),frames(),True)['stats'])
        rows=frames()
        rows[3]['hw_ts']=0
        self.assertIsNone(presented(report(),rows,True)['stats'])
    def test_interrupted_or_gap(self):
        self.assertIsNone(presented(report(),frames(),False)['stats'])
        rows=frames()
        rows[-1]['present_id']+=1
        self.assertIsNone(presented(report(),rows,True)['stats'])
        with self.assertRaises(ValueError):presented(report(),rows[:-2],True)
