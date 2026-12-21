"""Keep Blender FBX 7.4 media references relative to Art/Export.

Blender's STRIP option still emits the absolute output path in FileName,
Filename and Video/Properties70/Path. The game imports geometry only, but
a standalone reader should find the real sibling Textures directory.
"""
from pathlib import Path
import struct

_NODE = struct.Struct('<IIIB')
_U32 = struct.Struct('<I')


def portable_mesh(data, maps):
    """Rewrite only named media strings, ancestor offsets and footer padding."""
    if not data.startswith(b'Kaydara FBX Binary  \x00\x1a\x00') or _U32.unpack_from(data, 23)[0] != 7400:
        raise ValueError('Expected Blender binary FBX 7.4')
    result = bytearray(data[:27])
    changes = 0

    def string(value):
        return b'S' + _U32.pack(len(value)) + value

    def children(pos, end):
        nonlocal changes
        while pos < end:
            stop, count, length, n = _NODE.unpack_from(data, pos)
            if not stop:
                if data[pos:pos+13] != bytes(13):
                    raise ValueError('Malformed FBX node terminator')
                result.extend(bytes(13))
                return pos + 13
            start = pos + 13 + n
            if not start + length <= stop <= end:
                raise ValueError('Invalid FBX node boundary')
            name = data[pos+13:start]
            payload = data[start:start+length]
            if name in (b'Filename', b'FileName', b'RelativeFilename', b'P'):
                for old, new in maps.items():
                    token = string(old)
                    if payload.endswith(token) and old != new:
                        payload = payload[:-len(token)] + string(new)
                        changes += 1
                        break
            cursor = len(result)
            result.extend(_NODE.pack(0, count, len(payload), n))
            result.extend(name)
            result.extend(payload)
            if children(start+length, stop) != stop:
                raise ValueError('Invalid FBX children')
            _U32.pack_into(result, cursor, len(result))
            pos = stop
        return pos

    footer = children(27, len(data))
    if not 161 <= len(data)-footer <= 176 or data[-140:-136] != data[23:27]:
        raise ValueError('Unexpected FBX footer')
    if not changes:
        return data
    result.extend(data[footer:footer+20])
    result.extend(bytes(16-len(result) % 16))
    result.extend(data[-140:])
    return bytes(result)


def localize(path):
    path = Path(path).resolve()
    root = path.parent
    maps = {}
    for f in (root.parent/'Textures').glob('Regional_*.png'):
        name = f.name.encode()
        target = b'../Textures/' + name
        for raw in (str(root/f.name).encode(),name):
            maps[raw] = target
    original = path.read_bytes()
    clean = portable_mesh(original, maps)
    if str(root).encode() in clean:
        raise ValueError('Unrecognized absolute FBX media path: '+path.name)
    if clean != original:
        path.write_bytes(clean)
