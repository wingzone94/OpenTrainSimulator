"""Inspect geometry streams before and after, fixed cameras and shared lighting."""

import ctypes, sys, json
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

root = Path(sys.argv[1])
draw = ctypes.CDLL(sys.argv[2]).draw
draw.restype = None
W, H = 520, 280


def snapshot(data, direction, center, width):
    eye = np.array(direction, dtype="f")
    eye /= np.linalg.norm(eye)
    right = np.cross([0, 0, 1] if abs(eye[2]) < 0.999 else [0, 1, 0], eye)
    right /= np.linalg.norm(right)
    basis = np.array([right, np.cross(right, eye), eye], dtype="f")
    tri = np.empty((len(data), 6), "f")
    tri[:, :3] = (data[:, :3] - np.asarray(center, "f")) @ basis.T
    tri[:, :2] *= W / width
    tri[:, :2] += [W / 2, H / 2]
    light = np.array([0.53, -0.52, 0.67], "f")
    spec = light + eye
    spec /= np.linalg.norm(spec)
    tri[:, 3:] = (
        data[:, 6:] * (0.62 + 0.41 * np.maximum(0, data[:, 3:6] @ light))[:, None]
        + (37 * np.clip(data[:, 3:6] @ spec, 0, 1) ** 24)[:, None]
    )
    frame = np.full((H, W, 3), [200, 210, 220], np.uint8)
    draw(
        W,
        H,
        len(data) // 3,
        ctypes.c_void_p(tri.ctypes.data),
        ctypes.c_void_p(frame.ctypes.data),
    )
    return frame


def compare(name):
    out = root / "comparison"
    paths = [root / s / (name + ".bin") for s in ("base", "first", "final")]
    if not paths[1].exists():
        paths[1] = paths[0]
    meshes = [np.fromfile(p, dtype="f").reshape(-1, 9) for p in paths]
    count = [len(a) // 3 for a in meshes]
    lo, hi = [f(meshes[0][:, :3], axis=0) for f in (np.min, np.max)]
    center = (lo + hi) / 2
    if "Desk" in name or name == "Cab521":
        views = [
            ("Console", [-1, 0, 0.46], center, 3.55),
            ("Controls", [-1, 0.14, 0.42], [-1, 0.74, 2.09], 1.64),
        ]
    else:
        views = [
            ("Body", [0.52, -1, 0.2], center, (hi[0] - lo[0]) + 1.8),
            ("Running gear", [0.18, -1, 0.03], [hi[0] - 3.4, -1, 0.57], 3.22),
            ("Cases", [0.22, -1, -0.24], [1.2, -1, 0.6], 2.87),
        ]
        if name.endswith(("_End", "_Front", "_Cab", "_M", "_T", "_Rear")):
            views.append(("End", [1, 0, 0.04], [hi[0], 0, 1.93], 8.6))
    if name.startswith("OppN700") and not name.endswith("Coach"):
        views.append(("Lamps", [1, 0, 0.15], [12.7, 0, 1.77], 3.6))
    sheet = Image.new("RGB", (W * 3, len(views) * (H + 28)), "#152738")
    pen = ImageDraw.Draw(sheet)
    changes = []
    for j, (label, eye, target, span) in enumerate(views):
        frames = [snapshot(a, eye, target, span) for a in meshes]
        changes.append(
            [
                int(np.any(frames[i] != frames[k], axis=2).sum())
                for i, k in ((0, 1), (1, 2), (0, 2))
            ]
        )
        for i, frame in enumerate(frames):
            if i == 1 and paths[0] == paths[1]:
                pen.text(
                    (W + 30, j * (H + 28) + 130), "Two snapshots only", fill="white"
                )
                continue
            y = j * (H + 28)
            pen.text(
                (i * W + 6, y + 7),
                f'{name}   |   {label}   |   {("Original","Pass 1","Pass 2")[i]}   |   {count[i]} tris',
                fill="white",
            )
            sheet.paste(Image.fromarray(frame), (W * i, y + 28))
    sheet.save(out / (name + ".png"), compress_level=2)
    parts = [json.loads(Path(str(p) + ".json").read_text()) for p in paths]
    changed = [
        k for k in set(parts[0]) | set(parts[-1]) if parts[0].get(k) != parts[-1].get(k)
    ]
    (out / (name + ".json")).write_text(
        json.dumps(dict(triangles=count, pixels=changes, parts=sorted(changed)))
    )


if __name__ == "__main__":
    for name in sys.argv[3:]:
        compare(name)
