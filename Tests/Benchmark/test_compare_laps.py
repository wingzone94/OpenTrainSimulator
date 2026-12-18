import unittest
from compare_laps import compare


def run(interval,last=60000):
    for i in range(101):
        yield dict(present_id=i,present_ns=i*interval,path_m=min(600*i,last))


class LapTests(unittest.TestCase):
    def test_one_slow_lap(self):
        result=compare([run(20000000),run(33300001),run(20000000)])
        self.assertFalse(result['all_timing_ok'])
        self.assertTrue(result['laps'][1]['overall']['avg_fps']>30)
        self.assertTrue(result['boundary_coverage'])

    def test_exact_p95_missing_tail(self):
        result=compare([run(33300000),run(33300000),run(33300000,59999)])
        self.assertTrue(result['all_timing_ok'])
        self.assertFalse(result['boundary_coverage'])
        self.assertEqual(result['laps'][2]['missing_boundaries'],['60000'])

    def test_lap_count(self):
        with self.assertRaises(ValueError):
            compare([run(20000000)])


if __name__=='__main__':
    unittest.main()
