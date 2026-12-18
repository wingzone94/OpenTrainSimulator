import unittest
from summarize import metrics, summarize


def samples():
    stamp = 0
    for i in range(601):
        yield dict(present_id=i, present_ns=stamp, path_m=100*i)
        stamp += 125000000 if i==69 else 20000000


class BenchmarkTest(unittest.TestCase):
    def test_slowest_one_percent(self):
        result = metrics([20000000]*198+[80000000,120000000])
        self.assertEqual(result['low_1pct_fps'],10)
        self.assertEqual(result['p95_ms'],20)
        self.assertEqual(result['p99_ms'],20)
        self.assertEqual(result['over_100ms'],1)
        self.assertAlmostEqual(result['avg_fps'],200/4.16)

    def test_all_stations_and_switches(self):
        report = summarize(samples())
        self.assertEqual(len(report['stations']),6)
        self.assertEqual(len(report['boundaries']),120)
        self.assertEqual(report['stations']['taura']['max_ms'],125)
        self.assertEqual(report['boundaries']['7000']['max_ms'],125)
        self.assertEqual(report['stations']['tokyo']['max_ms'],20)
        self.assertEqual(report['overall']['intervals'],600)

    def test_gap_and_nonfinite(self):
        for key,value in [('present_id',999),('path_m',float('nan')),('present_ns',0)]:
            rows = list(samples())
            rows[100][key] = value
            with self.assertRaises(ValueError):
                summarize(rows)

    def test_partial_trace(self):
        with self.assertRaises(ValueError):
            summarize(list(samples())[:-2])


if __name__ == '__main__':
    unittest.main()
