"""Synthetic BMP checks only. Does not certify a Metal run."""
import struct
import unittest
from verify_smoke import rgb_signature, iris_plus


def bitmap(width=640, height=360):
    header=bytearray(54)
    header[:2]=b'BM'
    struct.pack_into('<I',header,10,54)
    struct.pack_into('<iiHHI',header,18,width,height,1,24,0)
    return header+bytearray(b'\0\0\xff\0\xff\0\xff\0\0'*(640*360//3))


class BitmapTest(unittest.TestCase):
    def test_adapter(self):
        self.assertTrue(iris_plus('Intel(R) Iris(TM) Plus Graphics'))
        self.assertTrue(iris_plus('Intel Iris Plus Graphics'))
        self.assertFalse(iris_plus('Software renderer'))
        self.assertFalse(iris_plus('Intel Iris Xe'))

    def test_good(self):
        rgb,colors=rgb_signature(bitmap())
        self.assertEqual(colors,[76800]*3)
        self.assertEqual(rgb[:3],b'\xff\0\0')

    def test_negative(self):
        with self.assertRaises(ValueError):
            rgb_signature(bitmap()[:-1])
        with self.assertRaises(ValueError):
            rgb_signature(bitmap(width=320))
        with self.assertRaises(ValueError):
            rgb_signature(bitmap()[:54]+bytearray(640*360*3))


if __name__=='__main__':
    unittest.main()
