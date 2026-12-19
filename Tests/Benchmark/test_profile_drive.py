import unittest
from profile_drive import digest, numbers, render_summary

def row(seq,stamp,path,hw=1):
    return dict(present_id=seq,present_ns=stamp,path_m=path,gt_ms=2,rt_ms=4,gpu_ms=9,hw_ts=hw)

class ProfileTest(unittest.TestCase):
    def test_mixed_callbacks_and_one_boundary(self):
        m=digest([row(1,10,100),row(2,10000010,499.5,0),row(3,41000010,500),row(4,53000010,520)])
        self.assertEqual(m['hardware_samples'],3)
        self.assertEqual(m['all_presentations']['intervals'],3)
        self.assertEqual(len(m['crossings']),1)
        self.assertEqual(m['crossings'][0]['ms'],31)
        self.assertEqual(m['crossings'][0]['within_15m']['max_ms'],31)
    def test_render_submission_and_nearby_cost(self):
        a=dict(elapsed_s=0.,path_m=500.,cell=1,frame_ms=26,last_swap_ms=.45,
               gt_ms=5,rt_ms=4,gpu_ms=16,physical_mib=250,draw_calls=150,triangles=330000)
        b=dict(a,elapsed_s=.061,frame_ms=61,last_swap_ms=0)
        sample=render_summary([a,b])
        self.assertEqual(sample['submissions'],[dict(cell=1,path_m=500.,submit_ms=.45,nearby_max_ms=61)])
        self.assertEqual(sample['stats']['draw_calls']['n'],2)
        for records in [[],[a,a],[a,dict(b,last_swap_ms=-1)]]:
            with self.assertRaises(ValueError):render_summary(records)
    def test_bad_telemetry(self):
        base=row(1,15,10)
        for b in [row(2,11,15),row(2,21,9),row(1,25,15),row(2,20,float('nan'))]:
            with self.assertRaises(ValueError):digest([base,b])
    def test_unavailable_counter(self):
        self.assertIsNone(numbers([None,float('nan')]))
        self.assertEqual(numbers([4,None,8])['mean'],6)
    def test_missing_id_is_not_interpolated(self):
        m=digest([row(1,20,400),row(3,54000020,402)])
        self.assertEqual(m['gap_count'],1)
        self.assertEqual(m['all_presentations']['max_ms'],54)

if __name__=='__main__':unittest.main()
