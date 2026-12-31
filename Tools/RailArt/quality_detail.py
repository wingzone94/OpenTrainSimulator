"""Paired diagnostic renders. Use the original camera for both passes."""

from pathlib import Path
import sys, json
import numpy as np
from PIL import Image, ImageDraw
import quality_compare as qc


def compare(root, name, lead):
    dest = root / "comparison"
    data = [
        np.fromfile(root / k / (name + ".bin"), dtype="f").reshape(-1, 9)
        for k in ["base", "final"]
    ]
    lo, hi = [fn(data[0][:, :3], axis=0) for fn in (np.min, np.max)]
    c = (lo + hi) / 2
    w = float(hi[0] - lo[0]) + 1.5
    if "Desk" in name or name == "Cab521":
        views = [
            ("Desk", [-1, 0, 0.45], c, 3.6),
            ("Driver", [-1, 0.15, 0.42], [-1, 0.74, 2.09], 1.66),
        ]
    else:
        views = [
            ("Side", [0, -1, 0], c, w),
            ("Bogie", [0.14, -1, 0.03], [hi[0] - 3.4, 0, 0.59], 3.65),
            ("Floor", [0, 0, -1], c, w),
            ("Cabin section", [-1, 0, 0.23], [1, 0, 2], 5.8),
        ]
        if name in lead:
            views.extend(
                [
                    ("Front", [1, 0, 0], c, 9.3),
                    ("Back", [-1, 0, 0], c, 9.3),
                    ("Front 45", [1, -1, 0.17], c, w * 0.89),
                    ("Rear 45", [-1, -1, 0.17], c, w * 0.89),
                    ("Roof", [0, 0, 1], c, w),
                    ("Cab section", [-1, 0, 0.25], [hi[0] - 1.2, 0, 2.15], 5.55),
                    ("Approach", [1, -0.18, 0.045], [hi[0] - 1, 0, 2.15], 10),
                ]
            )
    sheet = Image.new("RGB", (2 * qc.W, len(views) * (qc.H + 26)), "#162a3d")
    pen = ImageDraw.Draw(sheet)
    diff = {}
    for j, (title, eye, origin, width) in enumerate(views):
        frames = []
        for k, d in enumerate(data):
            if title.endswith("section"):
                cut = 0 if title.startswith("Cabin") else hi[0] - 2.64
                p = d.reshape(-1, 3, 9)
                mask = (
                    (p[:, :, 0].min(1) > cut)
                    & (p[:, :, 0].max(1) < cut + 4.8)
                    & (p[:, :, 2].max(1) < 3.48)
                )
                d = p[mask].reshape(-1, 9)
            frame = qc.snapshot(d, eye, origin, width)
            y = j * (qc.H + 26)
            pen.text(
                (k * qc.W + 8, y + 6),
                f"{name}   /   {title}   /   Round {k+2}   /   {len(d)//3} tris",
                fill="white",
            )
            sheet.paste(Image.fromarray(frame), (k * qc.W, y + 26))
            frames.append(frame)
        diff[title] = int((frames[0] != frames[1]).any(2).sum())
    sheet.save(dest / (name + ".jpg"), quality=91, subsampling=0)
    (dest / (name + ".json")).write_text(
        json.dumps(dict(triangles=[len(a) // 3 for a in data], pixels=diff))
    )


if __name__ == "__main__":
    log = json.loads(Path("docs/VEHICLE_MODEL_PROGRESS.json").read_text())
    lead = {v["bodies"][0] for v in log["vehicles"].values()}
    for name in sys.argv[3:]:
        compare(Path(sys.argv[1]), name, lead)
