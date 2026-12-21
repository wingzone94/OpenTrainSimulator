"""Small binary fixtures for resuming Blender FBX 7.4 exports."""
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/'Tools/RailArt'))
from relative_media import portable_mesh


def string(value):
    return b'S'+struct.pack('<I', len(value))+value


def document(path, declared=None):
    head=b'Kaydara FBX Binary  \0\x1a\0'+struct.pack('<I', 7400)
    props=(string(b'Original|ApplicationNativeFile')+string(b'KString')
           +string(b'')+string(b'')+string(path))
    if declared is not None:
        props=props[:-len(path)-4]+struct.pack('<I', declared)+path
    body=head+struct.pack('<IIIB', len(head)+14+len(props), 5, len(props), 1)+b'P'+props
    # Leave a second property with the same string to check field isolation.
    other=string(b'Working label')+string(path)
    body+=struct.pack('<IIIB',len(body)+14+len(other),2,len(other),1)+b'P'+other
    body+=bytes(13)+bytes(20)
    return body+bytes(16-len(body)%16)+head[23:]+bytes(136)


class PortableExport(unittest.TestCase):
    def test_source_only(self):
        path=b'/example/intermediate/limited.blend'
        original=document(path)
        portable=portable_mesh(original,{})
        self.assertEqual(portable.count(path),1)
        self.assertIn(string(b'Working label')+string(path),portable)
        self.assertEqual(portable_mesh(portable,{}),portable)
        self.assertLess(len(portable),len(original))

    def test_fresh_scene(self):
        fbx=document(b'')
        self.assertEqual(portable_mesh(fbx,{}),fbx)

    def test_invalid_source_length(self):
        with self.assertRaises(ValueError):
            portable_mesh(document(b'cab.blend',declared=1),{})


if __name__=='__main__':
    unittest.main()
