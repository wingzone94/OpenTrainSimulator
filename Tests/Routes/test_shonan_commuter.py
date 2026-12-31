"""Static checks for the four Shonan-Shinjuku passenger routes. No UE build required."""
from pathlib import Path
import re
import unittest

DRIVE = Path(__file__).resolve().parents[2] / 'Source/OTGame/Private/Drive'


def source(name):
    text = (DRIVE / name).read_text(encoding='utf-8')
    return re.sub(r'//[^\n]*|/\*.*?\*/', '', text, flags=re.S)


def array(text, name):
    body = re.search(r'\b' + name + r'\s*\[\]\s*=\s*\{(.*?)\};', text, re.S).group(1)
    return re.sub(r'#include\s+"([^"]+)"', lambda m: source(m[1]), body)


COMMON = '大宮 浦和 赤羽 池袋 新宿 渋谷 恵比寿 大崎 西大井 武蔵小杉 新川崎 横浜 保土ケ谷 東戸塚 戸塚 大船'.split()
WEST = ('高崎 倉賀野 新町 神保原 本庄 岡部 深谷 籠原 熊谷 行田 吹上 北鴻巣 鴻巣 北本 桶川 北上尾 上尾 宮原'.split()
        + COMMON + '藤沢 辻堂 茅ケ崎 平塚 大磯 二宮 国府津 鴨宮 小田原'.split())
EAST = ('宇都宮 雀宮 石橋 自治医大 小金井 小山 間々田 野木 古河 栗橋 東鷲宮 久喜 新白岡 白岡 蓮田 東大宮 土呂'.split()
        + COMMON + '北鎌倉 鎌倉 逗子'.split())
PASS = set('行田 吹上 北鴻巣 北上尾 宮原 恵比寿 西大井 新川崎 保土ケ谷 東戸塚 辻堂 大磯 二宮 鴨宮'.split())
ROUTES = {
    'sa': ('ShonanTakasakiOdawara', WEST, 189800, 'special'),
    'sb': ('ShonanOdawaraTakasaki', WEST[::-1], 189800, 'special'),
    'sc': ('ShonanUtsunomiyaZushi', EAST, 168600, 'local'),
    'se': ('ShonanZushiUtsunomiya', EAST[::-1], 168600, 'local'),
}
LINES = source('BranchLines.h')
SERVICES = source('BranchServices.h')
BOARD = source('DepartureBoard.h')
STOPS = source('ShonanStops.inl')


def stops(key):
    body = array(STOPS, ROUTES[key][0] + 'Stops')
    return [(sid, name, int(m), int(arr), int(dep)) for sid, name, m, arr, dep in
            re.findall(r'\{\s*"(ssl_\w+)",\s*"([^"]+)",\s*(\d+),\s*(-?\d+),\s*(-?\d+)\s*\}', body)]


class ShonanCommuter(unittest.TestCase):
    def test_registered_corridors(self):
        self.assertIn('#include "ShonanStops.inl"', LINES)
        registry = re.sub(r'\s+', '', array(LINES, 'Corridors'))
        pairs = re.findall(r'\{Route::(\w+),"([^"]+)"', registry)
        for key, (route, _, _, _) in ROUTES.items():
            with self.subTest(key=key):
                self.assertEqual([r for r, k in pairs if k == key], [route])
                self.assertEqual([k for r, k in pairs if r == route], [key])
                self.assertIn(f'{{Route::{route},"{key}","湘南新宿ライン","jr_east",'
                              f'{route}Stops,int(std::size({route}Stops)),'
                              f'{route}Limits,int(std::size({route}Limits))}}', registry)
        for pair in [('AsamaUp', 'sd'), ('ShonanShinjuku', 'ln'), ('ShonanShinjukuUp', 'lu')]:
            self.assertIn(pair, pairs)

    def test_services_and_classes(self):
        workings = re.sub(r'\s+', '', array(SERVICES, 'Workings'))
        predicate = re.search(r'bool shonanTrial\([^)]*\)\s*\{([^}]+)', SERVICES)[1]
        self.assertCountEqual(re.findall(r'"([^"]+)"', predicate),
                              [f'svc_b3_{k}_{v[3]}' for k, v in ROUTES.items()])
        for key, (route, names, _, kind) in ROUTES.items():
            with self.subTest(key=key):
                sid = f'svc_b3_{key}_{kind}'
                pattern = ',"ssl_special"' if kind == 'special' else ''
                self.assertEqual(workings.count(f'"{sid}"'), 1)
                self.assertEqual(workings.count(f'{{Route::{route},'), 1)
                self.assertRegex(workings, rf'\{{Route::{route},stock\(data::TrainSeries::SeriesE'
                                 rf'(231_1000|233_3000)_Ten\),"{names[-1]}",\d+,"{sid}"{pattern}\}}')
        self.assertIn('if(shonanTrialRoute(w.route))returnstd::string_view(w.pattern)=="ssl_special"?"特別快速":"普通"',
                      re.sub(r'\s+', '', SERVICES))
        self.assertIn('"svc_b3_ln_shonan_e257","shonan"', workings)
        self.assertIn('"svc_b3_lu_shonan_e257","shonan"', workings)
        board = re.sub(r'\s+', '', BOARD)
        self.assertIn('if(expansion::shonanTrial(run->id))returnShonanCommuter', board)
        self.assertRegex(board, r'caseR::ShonanShinjuku:caseR::ShonanShinjukuUp:[^;]*returnShonanLiner')

    def test_calls_and_times(self):
        for key, (route, names, length, kind) in ROUTES.items():
            with self.subTest(key=key):
                rows = stops(key)
                self.assertEqual([r[1] for r in rows], names)
                self.assertEqual(len(set(r[0] for r in rows)), len(names))
                self.assertEqual(rows[0][2:], (0, 0, 0))
                self.assertEqual(rows[-1][2], length)
                self.assertEqual(rows[-1][3], rows[-1][4])
                prev_m = prev_dep = -1
                for _, name, m, arr, dep in rows:
                    self.assertGreater(m, prev_m, name)
                    prev_m = m
                    if kind == 'special' and name in PASS:
                        self.assertEqual((arr, dep), (-1, -1), name)
                    else:
                        self.assertGreater(arr, prev_dep, name)
                        self.assertGreaterEqual(dep, arr, name)
                        if 0 < m < length:
                            self.assertGreater(dep, arr, name)
                        prev_dep = dep
                limits = array(STOPS, route + 'Limits')
                bands = [(int(m), int(v)) for m, v in re.findall(r'\{\s*(\d+),\s*(\d+)\s*\}', limits)]
                self.assertEqual(bands[0][0], 0)
                self.assertLess(bands[-1][0], length)
                self.assertTrue(all(0 < v <= 120 for m, v in bands))
                self.assertTrue(all(a[0] < b[0] for a, b in zip(bands, bands[1:])))

    def test_shared_alignment(self):
        def southbound(key):
            length = ROUTES[key][2]
            if key in ('sb', 'se'):
                return [(i, n, length - m) for i, n, m, _, _ in reversed(stops(key))]
            return [row[:3] for row in stops(key)]

        self.assertEqual(southbound('sa'), southbound('sb'))
        self.assertEqual(southbound('sc'), southbound('se'))
        common = []
        for key, start in [('sa', 74700), ('sc', 82500)]:
            section = [(i, n, m - start) for i, n, m in southbound(key) if n in COMMON]
            self.assertEqual([r[1] for r in section], COMMON)
            self.assertEqual((section[0][2], section[-1][2]), (0, 77700))
            common.append(section)
        self.assertEqual(*common)


if __name__ == '__main__':
    unittest.main()
