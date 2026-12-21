"""Check the two independent export paths against the same longitudinal sections.

These numbers are tolerances between game assets, not surveyed dimensions.
Run with python3 Tests/Routes/check_east_sections.py. Requires Node.
"""
import json
from pathlib import Path
import subprocess
import sys
from types import SimpleNamespace
import unittest

ART = Path(__file__).resolve().parents[2] / "Tools" / "RailArt"
sys.path.insert(0, str(ART))
import east_sections as east
from kanagawa_faces import Cab
from saikyo import wind


def passing(code, lod=0):
    return Cab(SimpleNamespace(code=code, lod=lod)).p


def local(heights):
    # Read the same ordered sources that generate locomotive/coach meshes.
    program = r"""
const fs = require("node:fs");
const sources = JSON.parse(fs.readFileSync("order.json", "utf8"))
  .map(n=>fs.readFileSync(n+".js", "utf8")).join("\n");
const {faceMap,localShapes}=new Function(sources+"\nreturn {faceMap,localShapes};")();
const zz=JSON.parse(fs.readFileSync(0,"utf8"));
const result={};
for(const name of ["Y205","N233","Y233"]){
  const face=faceMap(localShapes[name]);
  result[name]=zz.map(z=>face(0,z)[0]);
}
process.stdout.write(JSON.stringify(result));
"""
    return json.loads(subprocess.check_output(
        ["node", "-e", program], cwd=ART / "PhotoFleet",
        input=json.dumps(heights), text=True))


class Profiles(unittest.TestCase):
    def test_shared_centreline(self):
        heights = sorted(set([.99 + 2.62 * i / 400 for i in range(401)]
                             + [v for s in east.sections.values() for v in s[::2]]))
        poses = local(heights)
        for name, fn, offset in (("Y205", passing("205Y"), east.y205_delta),
                                 ("N233", wind, 0.),
                                 ("Y233", passing("E2336000"), 0.)):
            with self.subTest(name=name):
                values = poses[name]
                self.assertEqual(len(values), len(heights))
                for z, x in zip(heights, values):
                    self.assertAlmostEqual(x + offset, fn(0., z)[0], places=9, msg=f"height={z}")
        print(f"3 pairs x {len(heights)} centreline levels")

    def test_face_rake(self):
        for code, low, high in (("205Y", .004, .012), ("2090K", .008, .017),
                                ("209500K", .018, .034), ("E2336000", .115, .137),
                                ("E2337000", .115, .137)):
            for lod in range(3):
                fn = wind if code == "E2337000" else passing(code, lod)
                for y in (-.82, 0., .82):
                    with self.subTest(code=code, lod=lod, y=y):
                        delta = fn(y, 2.15)[0] - fn(y, 3.15)[0]
                        self.assertTrue(low < delta < high, delta)
                        self.assertAlmostEqual(fn(y, 3.15)[0], fn(-y, 3.15)[0])
                        self.assertAlmostEqual(fn(y, 2.15, .01)[0] - fn(y, 2.15)[0], .01)
            print(code, round(1000 * (fn(0., 2.15)[0] - fn(0., 3.15)[0]), 1), "mm")

    def test_no_interpolation_overshoot(self):
        for points in east.sections.values():
            fn = east.section(points)
            self.assertEqual(fn(-1.), points[1])
            self.assertEqual(fn(4.), points[-1])
            for i in range(0, len(points) - 2, 2):
                a, x, b, y = points[i:i+4]
                self.assertEqual(fn(a), x)
                for j in range(1, 32):
                    self.assertTrue(min(x, y) <= fn(a + (b-a)*j/32) <= max(x, y))
        for invalid in ([1., 2.], [1., 2., 3.], [2., 3., 2., 4.]):
            with self.assertRaises(ValueError):
                east.section(invalid)


if __name__ == "__main__":
    unittest.main()
