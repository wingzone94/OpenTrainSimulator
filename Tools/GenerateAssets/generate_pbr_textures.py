#!/usr/bin/env python3
"""Generate 100% original procedural PBR textures (BaseColor, Normal, ORM) for OpenTrain Simulator.

Pure Python standard library (deterministic). Zero external assets, zero logos, zero third-party data.
Outputs RGB PNG files into Intermediate/GeneratedTextures/ for import into UE 4.27.2 Content/OT/Textures/.
- *_BC.png  : sRGB Base Color
- *_N.png   : Linear Tangent-Space Normal Map (OpenGL/UE DirectX-Y compatible)
- *_ORM.png : Linear packed mask (R=Ambient Occlusion, G=Roughness, B=Metallic)
"""
import math
from pathlib import Path
import struct
import zlib

ROOT = Path(__file__).resolve().parents[2]
OUT_DIR = ROOT / 'Intermediate' / 'GeneratedTextures'


def write_png(path: Path, w: int, h: int, rgb: bytearray):
    def chunk(tag: bytes, data: bytes) -> bytes:
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)

    raw = bytearray()
    stride = w * 3
    for y in range(h):
        raw.append(0)  # Filter type 0 (None)
        raw.extend(rgb[y * stride:(y + 1) * stride])
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)
    png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr) + chunk(b'IDAT', zlib.compress(bytes(raw), 6)) + chunk(b'IEND', b'')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def clamp8(v: float) -> int:
    if v <= 0.0:
        return 0
    if v >= 255.0:
        return 255
    return int(v + 0.5)


def hash2(x: int, y: int, seed: int) -> float:
    n = (x * 374761393 + y * 668265263 + seed * 1442695041) & 0xffffffff
    n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff
    n = n ^ (n >> 16)
    return (n & 0xffffff) / 16777215.0


def tile_value_noise(u: float, v: float, period: int, seed: int) -> float:
    x = u * period
    y = v * period
    x0 = int(math.floor(x)) % period
    y0 = int(math.floor(y)) % period
    x1 = (x0 + 1) % period
    y1 = (y0 + 1) % period
    fx = x - math.floor(x)
    fy = y - math.floor(y)
    sx = fx * fx * (3.0 - 2.0 * fx)
    sy = fy * fy * (3.0 - 2.0 * fy)
    n00 = hash2(x0, y0, seed)
    n10 = hash2(x1, y0, seed)
    n01 = hash2(x0, y1, seed)
    n11 = hash2(x1, y1, seed)
    a = n00 + (n10 - n00) * sx
    b = n01 + (n11 - n01) * sx
    return a + (b - a) * sy


def fbm_tile(u: float, v: float, base_period: int, octaves: int, seed: int) -> float:
    val = 0.0
    amp = 0.5
    norm = 0.0
    p = base_period
    for o in range(octaves):
        val += amp * tile_value_noise(u, v, p, seed + o * 31)
        norm += amp
        amp *= 0.5
        p *= 2
    return val / norm


def height_to_normal(hmap, w: int, h: int, strength: float) -> bytearray:
    out = bytearray(w * h * 3)
    for y in range(h):
        ym = (y - 1) % h
        yp = (y + 1) % h
        row = y * w
        row_m = ym * w
        row_p = yp * w
        for x in range(w):
            xm = (x - 1) % w
            xp = (x + 1) % w
            dx = (hmap[row + xp] - hmap[row + xm]) * strength
            dy = (hmap[row_p + x] - hmap[row_m + x]) * strength
            nx = -dx
            ny = dy  # UE4 green-down convention
            nz = 1.0
            inv = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
            i = (row + x) * 3
            out[i] = clamp8((nx * inv * 0.5 + 0.5) * 255.0)
            out[i + 1] = clamp8((ny * inv * 0.5 + 0.5) * 255.0)
            out[i + 2] = clamp8((nz * inv * 0.5 + 0.5) * 255.0)
    return out


def save_pbr(name: str, w: int, h: int, bc: bytearray, hmap, orm: bytearray, normal_strength: float):
    nrm = height_to_normal(hmap, w, h, normal_strength)
    write_png(OUT_DIR / f'T_OT_{name}_BC.png', w, h, bc)
    write_png(OUT_DIR / f'T_OT_{name}_N.png', w, h, nrm)
    write_png(OUT_DIR / f'T_OT_{name}_ORM.png', w, h, orm)
    print(f'Generated T_OT_{name} ({w}x{h})')


def gen_ballast(w=512, h=512):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    # Worley-like crushed stone cells on a tileable grid
    grid = 24
    pts = [(hash2(gx, gy, 101) + gx, hash2(gx, gy, 202) + gy, hash2(gx, gy, 303))
           for gy in range(grid) for gx in range(grid)]
    for y in range(h):
        v = y / h
        gy_c = int(v * grid)
        for x in range(w):
            u = x / w
            gx_c = int(u * grid)
            d1 = 99.0
            d2 = 99.0
            tone = 0.5
            for oy in (-1, 0, 1):
                for ox in (-1, 0, 1):
                    gx = (gx_c + ox) % grid
                    gy = (gy_c + oy) % grid
                    px, py, pt = pts[gy * grid + gx]
                    dx = (u * grid) - (gx_c + ox + (px - gx))
                    dy = (v * grid) - (gy_c + oy + (py - gy))
                    d = math.sqrt(dx * dx + dy * dy)
                    if d < d1:
                        d2 = d1
                        d1 = d
                        tone = pt
                    elif d < d2:
                        d2 = d
            edge = min(1.0, (d2 - d1) * 2.8)
            grain = fbm_tile(u, v, 16, 3, 17)
            height = edge * 0.72 + grain * 0.28
            hmap[y * w + x] = height
            base = 92.0 + tone * 58.0 + (grain - 0.5) * 28.0
            shade = 0.55 + 0.45 * edge
            r = base * shade * (1.03 if tone > 0.6 else 0.98)
            g = base * shade * 0.98
            b = base * shade * (0.94 if tone > 0.6 else 0.98)
            i = (y * w + x) * 3
            bc[i] = clamp8(r)
            bc[i + 1] = clamp8(g)
            bc[i + 2] = clamp8(b)
            orm[i] = clamp8((0.45 + 0.55 * edge) * 255.0)       # AO
            orm[i + 1] = clamp8((0.86 + 0.10 * (1 - edge)) * 255.0)  # Roughness
            orm[i + 2] = 0                                      # Metallic
    save_pbr('Ballast', w, h, bc, hmap, orm, 4.5)


def gen_steel_rail(w=256, h=256):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        for x in range(w):
            u = x / w
            # Longitudinal brushed polish on top band, weathered oxide on web edges
            streak = tile_value_noise(u, v * 0.15, 32, 41)
            fine = tile_value_noise(u, v, 64, 43)
            # Top running surface around u in [0.28, 0.72]
            top_mask = max(0.0, min(1.0, 1.0 - abs(u - 0.5) * 3.8))
            hmap[y * w + x] = 0.5 + (streak - 0.5) * 0.15 + (fine - 0.5) * 0.08
            r = 122.0 * (1.0 - top_mask) + (188.0 + streak * 25.0) * top_mask
            g = 96.0 * (1.0 - top_mask) + (192.0 + streak * 25.0) * top_mask
            b = 82.0 * (1.0 - top_mask) + (198.0 + streak * 25.0) * top_mask
            i = (y * w + x) * 3
            bc[i], bc[i + 1], bc[i + 2] = clamp8(r), clamp8(g), clamp8(b)
            orm[i] = clamp8((0.82 + 0.18 * top_mask) * 255.0)
            orm[i + 1] = clamp8((0.72 * (1.0 - top_mask) + 0.24 * top_mask) * 255.0)
            orm[i + 2] = clamp8((0.45 * (1.0 - top_mask) + 0.94 * top_mask) * 255.0)
    save_pbr('SteelRail', w, h, bc, hmap, orm, 1.8)


def gen_wood_sleeper(w=256, h=256):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        for x in range(w):
            u = x / w
            grain = fbm_tile(u * 0.25, v * 2.0, 8, 4, 55)
            crack = 1.0 if abs(((v * 11.0 + grain * 0.7) % 1.0) - 0.5) < 0.03 else 0.0
            hval = grain * 0.85 - crack * 0.45
            hmap[y * w + x] = hval
            base = 64.0 + grain * 42.0 - crack * 26.0
            i = (y * w + x) * 3
            bc[i] = clamp8(base * 1.12)
            bc[i + 1] = clamp8(base * 0.88)
            bc[i + 2] = clamp8(base * 0.68)
            orm[i] = clamp8((0.92 - crack * 0.42) * 255.0)
            orm[i + 1] = clamp8((0.82 + 0.12 * (1.0 - grain)) * 255.0)
            orm[i + 2] = 0
    save_pbr('WoodSleeper', w, h, bc, hmap, orm, 3.2)


def gen_stainless(w=512, h=512):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        seam_y = 1.0 if (y % 128 < 2) else 0.0
        for x in range(w):
            u = x / w
            seam_x = 1.0 if (x % 256 < 2) else 0.0
            seam = max(seam_x, seam_y)
            brush = fbm_tile(u * 0.15, v * 4.0, 16, 3, 71)
            wear = fbm_tile(u, v, 4, 3, 73)
            hmap[y * w + x] = 0.6 + (brush - 0.5) * 0.14 - seam * 0.35
            val = 192.0 + (brush - 0.5) * 22.0 + (wear - 0.5) * 14.0 - seam * 45.0
            i = (y * w + x) * 3
            bc[i] = clamp8(val * 0.98)
            bc[i + 1] = clamp8(val * 1.00)
            bc[i + 2] = clamp8(val * 1.03)
            orm[i] = clamp8((0.96 - seam * 0.45) * 255.0)
            orm[i + 1] = clamp8((0.28 + wear * 0.14 + seam * 0.25) * 255.0)
            orm[i + 2] = clamp8((0.86 - seam * 0.30) * 255.0)
    save_pbr('StainlessBody', w, h, bc, hmap, orm, 2.2)


def gen_painted_body(w=512, h=512):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        seam_y = 1.0 if (y % 170 < 2) else 0.0
        for x in range(w):
            u = x / w
            seam_x = 1.0 if (x % 256 < 2) else 0.0
            seam = max(seam_x, seam_y)
            micro = fbm_tile(u, v, 12, 3, 83)
            weather = fbm_tile(u, v, 4, 2, 89)
            hmap[y * w + x] = 0.55 + (micro - 0.5) * 0.08 - seam * 0.30
            # Neutral light gray-white so Tint controls 113 cream / navy / blue accurately
            val = 232.0 + (micro - 0.5) * 12.0 - weather * 14.0 - seam * 42.0
            i = (y * w + x) * 3
            bc[i], bc[i + 1], bc[i + 2] = clamp8(val), clamp8(val), clamp8(val)
            orm[i] = clamp8((0.96 - seam * 0.40) * 255.0)
            orm[i + 1] = clamp8((0.36 + weather * 0.16 + seam * 0.25) * 255.0)
            orm[i + 2] = clamp8(0.08 * 255.0)
    save_pbr('PaintedBody', w, h, bc, hmap, orm, 1.8)


def gen_concrete(w=512, h=512):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        joint_y = 1.0 if (y % 128 < 2) else 0.0
        for x in range(w):
            u = x / w
            joint_x = 1.0 if (x % 128 < 2) else 0.0
            joint = max(joint_x, joint_y)
            n = fbm_tile(u, v, 8, 4, 97)
            stain = fbm_tile(u, v, 3, 2, 103)
            hmap[y * w + x] = n * 0.75 - joint * 0.35
            val = 158.0 + (n - 0.5) * 34.0 - stain * 22.0 - joint * 36.0
            i = (y * w + x) * 3
            bc[i] = clamp8(val * 1.01)
            bc[i + 1] = clamp8(val * 1.00)
            bc[i + 2] = clamp8(val * 0.96)
            orm[i] = clamp8((0.92 - joint * 0.45) * 255.0)
            orm[i + 1] = clamp8((0.78 + 0.14 * (1.0 - n)) * 255.0)
            orm[i + 2] = 0
    save_pbr('Concrete', w, h, bc, hmap, orm, 2.8)


def gen_tactile_yellow(w=256, h=256):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    dots = 8
    for y in range(h):
        v = y / h
        dy = ((v * dots) % 1.0) - 0.5
        for x in range(w):
            u = x / w
            dx = ((u * dots) % 1.0) - 0.5
            r_dist = math.sqrt(dx * dx + dy * dy)
            bump = max(0.0, 1.0 - (r_dist / 0.28) ** 2) if r_dist < 0.28 else 0.0
            grain = tile_value_noise(u, v, 32, 111)
            hmap[y * w + x] = bump * 0.85 + grain * 0.12
            shade = 0.86 + 0.14 * bump - (1.0 - grain) * 0.06
            i = (y * w + x) * 3
            bc[i] = clamp8(242.0 * shade)
            bc[i + 1] = clamp8(194.0 * shade)
            bc[i + 2] = clamp8(38.0 * shade)
            orm[i] = clamp8((0.78 + 0.22 * bump) * 255.0)
            orm[i + 1] = clamp8((0.68 - 0.12 * bump) * 255.0)
            orm[i + 2] = 0
    save_pbr('TactileYellow', w, h, bc, hmap, orm, 4.0)


def gen_building_facade(w=512, h=512):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    cols, rows = 8, 8
    for y in range(h):
        v = y / h
        ry = int(v * rows)
        fy = (v * rows) % 1.0
        for x in range(w):
            u = x / w
            rx = int(u * cols)
            fx = (u * cols) % 1.0
            in_win = (0.14 < fx < 0.86) and (0.20 < fy < 0.80)
            if in_win:
                # Subtle interior curtain/room variation + reflective dark glass
                room = hash2(rx, ry, 131)
                grad = 0.72 + 0.28 * (1.0 - fy)
                r = (36.0 + room * 34.0) * grad
                g = (48.0 + room * 38.0) * grad
                b = (64.0 + room * 42.0) * grad
                hmap[y * w + x] = 0.20
                ao, rough, metal = 0.72, 0.14, 0.15
            else:
                n = fbm_tile(u, v, 16, 3, 137)
                wall = 172.0 + (n - 0.5) * 26.0
                r, g, b = wall * 1.01, wall * 0.99, wall * 0.96
                hmap[y * w + x] = 0.78 + (n - 0.5) * 0.08
                ao, rough, metal = 0.96, 0.84, 0.0
            i = (y * w + x) * 3
            bc[i], bc[i + 1], bc[i + 2] = clamp8(r), clamp8(g), clamp8(b)
            orm[i], orm[i + 1], orm[i + 2] = clamp8(ao * 255), clamp8(rough * 255), clamp8(metal * 255)
    save_pbr('BuildingFacade', w, h, bc, hmap, orm, 3.5)


def gen_tunnel_lining(w=256, h=256):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        seam = 1.0 if (y % 64 < 2) else 0.0
        for x in range(w):
            u = x / w
            n = fbm_tile(u, v, 8, 4, 151)
            streak = fbm_tile(u * 2.0, v * 0.25, 8, 3, 157)
            hmap[y * w + x] = n * 0.8 - seam * 0.4
            val = 56.0 + n * 30.0 - streak * 16.0 - seam * 20.0
            i = (y * w + x) * 3
            bc[i], bc[i + 1], bc[i + 2] = clamp8(val), clamp8(val * 0.99), clamp8(val * 0.97)
            orm[i] = clamp8((0.80 - seam * 0.35) * 255.0)
            orm[i + 1] = clamp8((0.88 - streak * 0.16) * 255.0)
            orm[i + 2] = 0
    save_pbr('TunnelLining', w, h, bc, hmap, orm, 3.0)


def gen_roof_corrugated(w=256, h=256):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        for x in range(w):
            u = x / w
            rib = 0.5 + 0.5 * math.sin(u * 2.0 * math.pi * 24.0)
            n = fbm_tile(u, v, 8, 3, 163)
            hmap[y * w + x] = rib * 0.72 + n * 0.20
            val = 126.0 + rib * 28.0 + (n - 0.5) * 18.0
            i = (y * w + x) * 3
            bc[i], bc[i + 1], bc[i + 2] = clamp8(val * 0.97), clamp8(val), clamp8(val * 1.04)
            orm[i] = clamp8((0.72 + 0.28 * rib) * 255.0)
            orm[i + 1] = clamp8((0.52 + 0.18 * (1.0 - rib)) * 255.0)
            orm[i + 2] = clamp8(0.62 * 255.0)
    save_pbr('RoofCorrugated', w, h, bc, hmap, orm, 3.2)


def gen_terrain_grass(w=512, h=512):
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.0] * (w * h)
    for y in range(h):
        v = y / h
        for x in range(w):
            u = x / w
            macro = fbm_tile(u, v, 6, 4, 173)
            fine = fbm_tile(u, v, 24, 3, 179)
            hmap[y * w + x] = macro * 0.65 + fine * 0.35
            r = 62.0 + macro * 38.0 + (fine - 0.5) * 18.0
            g = 94.0 + macro * 42.0 + (fine - 0.5) * 22.0
            b = 54.0 + macro * 24.0 + (fine - 0.5) * 12.0
            i = (y * w + x) * 3
            bc[i], bc[i + 1], bc[i + 2] = clamp8(r), clamp8(g), clamp8(b)
            orm[i] = clamp8((0.68 + 0.32 * macro) * 255.0)
            orm[i + 1] = clamp8((0.88 + 0.08 * (1.0 - fine)) * 255.0)
            orm[i + 2] = 0
    save_pbr('TerrainGrass', w, h, bc, hmap, orm, 2.5)


def gen_cab_panel(w=512, h=512):
    """Readable matte dark cab instrument panel with analog speedometer, pressure gauge, and ATC bezel."""
    bc = bytearray(w * h * 3)
    orm = bytearray(w * h * 3)
    hmap = [0.5] * (w * h)

    def put_px(px: int, py: int, r: int, g: int, b: int, rough=0.65, hval=0.5):
        if 0 <= px < w and 0 <= py < h:
            i = (py * w + px) * 3
            bc[i], bc[i + 1], bc[i + 2] = r, g, b
            orm[i], orm[i + 1], orm[i + 2] = 240, clamp8(rough * 255), 30
            hmap[py * w + px] = hval

    # Matte anti-glare charcoal panel base
    for y in range(h):
        for x in range(w):
            n = tile_value_noise(x / w, y / h, 48, 191)
            base = int(34 + n * 10)
            put_px(x, y, base, base + 2, base + 5, rough=0.72, hval=0.5 + (n - 0.5) * 0.04)

    def draw_dial(cx: int, cy: int, rad: int, ticks: int, accent_rgb):
        for y in range(cy - rad - 8, cy + rad + 9):
            for x in range(cx - rad - 8, cx + rad + 9):
                d = math.hypot(x - cx, y - cy)
                if rad < d <= rad + 7:
                    put_px(x, y, 78, 84, 92, rough=0.35, hval=0.82)
                elif d <= rad:
                    put_px(x, y, 232, 236, 238, rough=0.22, hval=0.45)
        # Scale ticks from 135 deg to 405 deg
        for t in range(ticks + 1):
            ang = math.radians(135.0 + 270.0 * t / ticks)
            major = (t % 2 == 0)
            r0 = rad - (20 if major else 12)
            r1 = rad - 3
            for s in range(r0, r1 + 1):
                px = int(cx + math.cos(ang) * s)
                py = int(cy + math.sin(ang) * s)
                for ox in (-1, 0, 1) if major else (0,):
                    for oy in (-1, 0, 1) if major else (0,):
                        put_px(px + ox, py + oy, 22, 26, 30, rough=0.35, hval=0.46)
        # Needle
        nang = math.radians(165.0)
        for s in range(0, rad - 16):
            px = int(cx + math.cos(nang) * s)
            py = int(cy + math.sin(nang) * s)
            for ox in (-1, 0, 1):
                for oy in (-1, 0, 1):
                    put_px(px + ox, py + oy, accent_rgb[0], accent_rgb[1], accent_rgb[2], rough=0.30, hval=0.52)

    draw_dial(150, 240, 108, 12, (218, 48, 38))   # Speedometer (0..120 km/h)
    draw_dial(365, 240, 88, 10, (32, 130, 215))   # Brake pressure gauge (BC/MR)

    # Digital ATC / status strip across top
    for y in range(44, 106):
        for x in range(44, 468):
            border = (y < 49 or y > 100 or x < 49 or x > 462)
            if border:
                put_px(x, y, 70, 78, 88, rough=0.4, hval=0.72)
            else:
                put_px(x, y, 16, 28, 38, rough=0.18, hval=0.42)
    # Illuminated green/blue indicator segments
    for idx, col in enumerate([(44, 212, 102), (48, 174, 244), (244, 186, 46)]):
        x0 = 72 + idx * 124
        for y in range(62, 88):
            for x in range(x0, x0 + 88):
                put_px(x, y, col[0], col[1], col[2], rough=0.20, hval=0.44)

    save_pbr('CabPanel', w, h, bc, hmap, orm, 2.0)


def main():
    gen_ballast()
    gen_steel_rail()
    gen_wood_sleeper()
    gen_stainless()
    gen_painted_body()
    gen_concrete()
    gen_tactile_yellow()
    gen_building_facade()
    gen_tunnel_lining()
    gen_roof_corrugated()
    gen_terrain_grass()
    gen_cab_panel()
    print('All 12 PBR material sets (36 PNG textures) generated in', OUT_DIR)


if __name__ == '__main__':
    main()
