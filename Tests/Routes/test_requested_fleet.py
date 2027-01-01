"""Check the RC5 fleet report in an isolated directory using its committed route inventory."""
import csv
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
REPORTS = Path('Reports/RegionalExpansion')
GENERATOR = ROOT / 'Tools/Routes/Regional/report.py'


def rows(name):
    with (ROOT / REPORTS / name).open(encoding='utf8', newline='') as f:
        return list(csv.reader(f))


class RequestedFleet(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / REPORTS).mkdir(parents=True)
        (self.root / 'docs').mkdir()
        shutil.copyfile(ROOT / 'docs/VEHICLE_MODEL_PROGRESS.json',
                        self.root / 'docs/VEHICLE_MODEL_PROGRESS.json')
        self.trips = [row[:11] for row in rows('ROUTE_COVERAGE.csv')[1:]]
        self.legs = rows('REGIONAL_LEGS.csv')
        self.tsv('east.tsv', rows('TOZAI_EAST.csv')[1:])
        self.tsv('old.tsv', [row for row in self.trips if int(row[0]) < 323])

    def tsv(self, name, data):
        with (self.root / name).open('w', encoding='utf8', newline='') as f:
            csv.writer(f, delimiter='\t').writerows(data)

    def report(self):
        self.tsv('new.tsv', self.trips)
        with (self.root / REPORTS / 'REGIONAL_LEGS.csv').open('w', encoding='utf8', newline='') as f:
            csv.writer(f).writerows(self.legs)
        subprocess.run([sys.executable, '-B', str(GENERATOR), '.'], cwd=self.root,
                       check=True, stdout=subprocess.PIPE)
        with (self.root / REPORTS / 'REQUESTED_FLEET.csv').open(encoding='utf8', newline='') as f:
            items = list(csv.reader(f))[1:]
        self.assertEqual(len({(r[0], r[1]) for r in items}), len(items))
        return {(r[0], r[1]):r[2:] for r in items}

    def test_only_real_through_paths_count(self):
        fleet = self.report()
        forms, status, verdict = fleet['京葉線', 'E231-0']
        self.assertEqual(forms, 'f_e231_musashino')
        self.assertIn('409・410', status)
        self.assertIn('一部区間のみ走行', status)
        self.assertIn('専用割当は未対応', status)
        self.assertEqual(verdict, '未認定')
        self.assertEqual(fleet['武蔵野線', 'E231-0'][0], forms)
        self.assertEqual(fleet['京葉線', '205'][0], 'f_205_keiyo')
        self.assertEqual(fleet['武蔵野線', 'E233-5000'][0], '')
        # The same menu labels, services and rolling stock with no Keiyo
        # legs must not count. This also rejects the Nishi-Funabashi locals.
        for leg in self.legs[1:]:
            if leg[0] in ('z8','z9') and leg[5] in ('ke','kw','ks'):
                leg[5] = 'mu'
        self.assertEqual(self.report()['京葉線', 'E231-0'][0], '')

    def test_dedicated_assignment_takes_precedence(self):
        for trip in self.trips:
            if trip[2] == 'svc_b3_z4_0':
                trip[6] = 'f_e231_0'
        forms, status, verdict = self.report()['京葉線', 'E231-0']
        self.assertEqual(forms, 'f_e231_0')
        self.assertNotIn('直通', status)
        self.assertEqual(verdict, '未認定')


if __name__ == '__main__':
    unittest.main()
