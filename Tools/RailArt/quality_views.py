"""CPU diagnostic contact sheets from quality_bake triangle caches."""

from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
import ctypes, sys, functools

draw = ctypes.CDLL(sys.argv[1]).draw
draw.restype = None
out = Path(sys.argv[2])
out.mkdir(parents=True, exist_ok=True)
W, H = 448, 232


@functools.lru_cache(None)
def atlas(kind):
    return np.asarray(Image.open("Art/Textures/" + kind + "_BC.png").convert("RGB"))


def load(path):
    with np.load(path) as data:
        p, n, ao, f, final, glass, uv = [
            data[k] for k in ("p", "n", "ao", "f", "final", "glass", "uv")
        ]
        if "rgb" in data:
            rgb = data["rgb"]
        else:
            tex = atlas(
                "Regional"
                if path.name.startswith(
                    ("RSO", "R521", "HF", "Meet", "IR521", "JR521", "Cab521")
                )
                else "Fleet"
            )
            x, y = (uv * np.array(tex.shape[1::-1])).astype(int).T
            rgb = tex[(-1 - y) % len(tex), x % tex.shape[1]].astype("f")
            rgb[glass.repeat(3)] = [64, 97, 113]
    light = 0.68 + 0.47 * np.maximum(0, n @ np.array([0.49, -0.55, 0.67], "f"))
    rgb *= light[:, None]
    shades = [rgb * np.sqrt(a[:, :3]) for a in (ao, ao * f[0, :, None], final)]
    return p, shades


def project(p, colors, eye, center=None, width=None):
    z = np.array(eye, "f")
    z /= np.linalg.norm(z)
    x = np.cross([0, 0, 1] if abs(z[2]) < 0.999 else [0, 1, 0], z)
    x /= np.linalg.norm(x)
    q = p @ np.array([x, np.cross(x, z), z], "f").T
    if center is None:
        lo, hi = q.min(0), q.max(0)
        q[:, :2] -= ((lo + hi) / 2)[:2]
        width = max(hi[0] - lo[0], (hi[1] - lo[1]) * W / H) * 1.06
    else:
        q[:, :2] -= [x @ center, np.cross(x, z) @ center]
    q[:, :2] *= W / width
    q[:, :2] += [W / 2, H / 2]
    assert np.isfinite(q).all()
    tri = np.empty((len(q), 6), "f")
    tri[:, :3] = q
    frames = []
    for color in colors:
        tri[:, 3:] = color
        frame = np.full((H, W, 3), [202, 211, 218], np.uint8)
        draw(
            W,
            H,
            len(q) // 3,
            ctypes.c_void_p(tri.ctypes.data),
            ctypes.c_void_p(frame.ctypes.data),
        )
        frames.append(frame)
    return np.concatenate(frames, axis=1)


def sheet(path):
    dest = out / (path.stem + ".png")
    if dest.exists():
        return
    p, c = load(path)
    nose = float(p[:, 0].max())
    rows = []

    def add(title, *args):
        rows.append((title, project(p, c, *args)))

    if "Desk" in path.name or path.name.startswith("Cab"):
        add("Controls", (-1, 0, 0.45))
        add("Console", (-1, -1, 0.6))
    else:
        add("Front", (1, 0, 0))
        add("Side", (0, -1, 0))
        add("Back of module", (-1, 0, 0))
        add("Front 45", (1, -1, 0.24))
        add("Rear 45", (-1, -1, 0.24))
        add("Roof", (0, 0, 1))
        add("Underframe", (0, 0, -1))
        add("Bogie zone", (0.12, -1, -0.08), (nose - 3.35, 0, 0.6), 4.9)
        add("Approach crop", (1, -0.18, 0.08), (nose - 1, 0, 2), 9.5)
        if nose > 6:
            for title, a, b in [
                ("Cab section", nose - 2.1, nose),
                ("Interior section", 0, 4),
            ]:
                sel = (
                    ((p[:, 0] > a) & (p[:, 0] < b + 2) & (p[:, 2] < 3.35))
                    .reshape(-1, 3)
                    .all(1)
                    .repeat(3)
                )
                if sel.any():
                    rows.append(
                        (
                            title,
                            project(
                                p[sel],
                                [v[sel] for v in c],
                                (-1, 0, 0.28),
                                [b, 0, 2],
                                4.8,
                            ),
                        )
                    )
    panel = Image.new("RGB", (3 * W, len(rows) * (H + 21)), (18, 32, 47))
    pen = ImageDraw.Draw(panel)
    for j, (title, frame) in enumerate(rows):
        y = j * (H + 21)
        for i, stage in enumerate(["Original", "45 mm", "45 + 14 mm"]):
            pen.text(
                (W * i + 5, y + 3),
                f"{path.stem}   /   {title}   /   {stage}",
                fill="white",
            )
        panel.paste(Image.fromarray(frame), (0, y + 21))
    panel.save(dest, compress_level=2)


for arg in sys.argv[3:]:
    sheet(Path(arg))
