"""Synthetic BMP and present trace checks only. Does not certify a Metal run."""
import struct
import unittest
from verify_smoke import rgb_signature, iris_plus, parse_presents


def bitmap(width=640, height=360):
    header = bytearray(54)
    header[:2] = b'BM'
    struct.pack_into('<I', header, 10, 54)
    struct.pack_into('<iiHHI', header, 18, width, height, 1, 24, 0)
    return header + bytearray(b'\0\0\xff\0\xff\0\xff\0\0' * (640 * 360 // 3))


class BitmapTest(unittest.TestCase):
    def test_adapter(self):
        self.assertTrue(iris_plus('Intel(R) Iris(TM) Plus Graphics'))
        self.assertTrue(iris_plus('Intel Iris Plus Graphics'))
        self.assertFalse(iris_plus('Software renderer'))
        self.assertFalse(iris_plus('Intel Iris Xe'))

    def test_good(self):
        rgb, colors = rgb_signature(bitmap())
        self.assertEqual(colors, [76800] * 3)
        self.assertEqual(rgb[:3], b'\xff\0\0')

    def test_negative(self):
        with self.assertRaises(ValueError):
            rgb_signature(bitmap()[:-1])
        with self.assertRaises(ValueError):
            rgb_signature(bitmap(width=320))
        with self.assertRaises(ValueError):
            rgb_signature(bitmap()[:54] + bytearray(640 * 360 * 3))

    def test_presents_good(self):
        rows = [
            {'present_id': str(i), 'present_ns': str(1_000_000_000 + i * 66_666_667),
             'drawable_id': str(10 + i), 'hw_ts': '1'}
            for i in range(1, 301)
        ]
        m = parse_presents(rows, 300)
        self.assertEqual(m['presented_frames'], 300)
        self.assertEqual(m['hw_timestamps'], 300)
        self.assertAlmostEqual(m['present_avg_fps'], 15.0, places=2)
        self.assertAlmostEqual(m['present_p95_ms'], 66.667, places=2)

    def test_presents_negative(self):
        rows = [
            {'present_id': '1', 'present_ns': '1000', 'drawable_id': '1', 'hw_ts': '1'},
            {'present_id': '2', 'present_ns': '1000', 'drawable_id': '2', 'hw_ts': '1'},
        ]
        with self.assertRaises(ValueError):
            parse_presents(rows, 2)
        rows2 = [
            {'present_id': '1', 'present_ns': '1000', 'drawable_id': '5', 'hw_ts': '1'},
            {'present_id': '2', 'present_ns': '2000', 'drawable_id': '5', 'hw_ts': '1'},
        ]
        with self.assertRaises(ValueError):
            parse_presents(rows2, 2)
        with self.assertRaises(ValueError):
            parse_presents(rows[:1], 2)


if __name__ == '__main__':
    unittest.main()
