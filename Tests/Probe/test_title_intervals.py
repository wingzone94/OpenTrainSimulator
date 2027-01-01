"""Synthetic traces only. No hardware or game acceptance is inferred."""
import csv
import json
import tempfile
import unittest
from pathlib import Path

from title_intervals import analyze


class TitleTrace(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.run_dir = Path(temp.name)
        (self.run_dir / 'Performance').mkdir()
        self.write('exit.json', {'code': 0})
        self.write('command.json', ['test.app', '-OTDriveTest=startup', '-OTTitleSeconds=1'])
        self.window = dict(event='window', observations=30, inactive=0, hidden=0, changed=0)
        self.info = dict(test_mode='startup', present_source='synthetic', presented_frames=26,
                         present_hw_timestamps=26, present_cb_timestamps=0, present_dropped=0,
                         unpresented_drawables=0, drawable_width=1280, drawable_height=720,
                         events=[self.window])
        self.write('startup_report.json', self.info)
        self.ticks()
        self.stamps()

    def write(self, file, data):
        (self.run_dir / file).write_text(json.dumps(data), encoding='utf-8')

    def ticks(self, screen='title'):
        (self.run_dir / 'Performance/GameThread.csv').write_text(
            'screen,n,seconds\n' + screen + ',30,1.0\n', encoding='utf-8')

    def stamps(self, short=False, callback=False, repeat=False):
        t = 1_000_000_000
        with (self.run_dir / 'presents.csv').open('w', newline='', encoding='utf-8') as f:
            w = csv.writer(f)
            w.writerow(['present_ns', 'hw_ts'])
            w.writerow([t, 1])
            for i, ms in enumerate([35]*23 + [75, 120]):
                t += 0 if repeat and i == 1 else ms * (500_000 if short else 1_000_000)
                w.writerow([t, int(not callback or i != 3)])

    def test_statistics_come_from_hardware_intervals(self):
        result = analyze(self.run_dir)
        self.assertEqual(result['ticks'], 30)
        self.assertEqual(result['intervals'], 25)
        self.assertEqual(result['mean_fps'], 25)
        self.assertEqual(result['median_ms'], 35)
        self.assertEqual(result['p95_ms'], 75)
        self.assertEqual(result['max_ms'], 120)
        self.assertEqual((result['over50'], result['over100']), (2, 1))

    def test_window(self):
        for flag in ['inactive', 'hidden', 'changed']:
            with self.subTest(flag=flag):
                self.window[flag] = 1
                self.write('startup_report.json', self.info)
                with self.assertRaises(ValueError):
                    analyze(self.run_dir)
                self.window[flag] = 0

    def test_bad_presentation(self):
        for flag in ['short', 'callback', 'repeat']:
            with self.subTest(flag=flag):
                self.stamps(**{flag: True})
                with self.assertRaises(ValueError):
                    analyze(self.run_dir)

    def test_wrong_screen(self):
        self.ticks('transition')
        with self.assertRaises(ValueError):
            analyze(self.run_dir)

    def test_cancelled(self):
        self.write('drive_stop.json', {'stop': 'synthetic'})
        with self.assertRaises(ValueError):
            analyze(self.run_dir)

    def test_failed_exit(self):
        self.write('exit.json', {'code': 1})
        with self.assertRaises(ValueError):
            analyze(self.run_dir)

    def test_report_disagreement(self):
        for field in ['present_dropped', 'present_cb_timestamps', 'present_hw_timestamps', 'presented_frames']:
            with self.subTest(field=field):
                self.write('startup_report.json', {**self.info, field: 1})
                with self.assertRaises(ValueError):
                    analyze(self.run_dir)


if __name__ == '__main__':
    unittest.main()
