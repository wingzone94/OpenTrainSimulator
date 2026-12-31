"""Assemble study sheets from aligned car projections. Runtime attachments excluded."""

import sys, json
from pathlib import Path
from functools import lru_cache
from PIL import Image, ImageDraw
import numpy as np
import quality_compare as qc

root = Path(sys.argv[1])
out = root / "formations"
out.mkdir(exist_ok=True)
log = json.load(open("docs/VEHICLE_MODEL_PROGRESS.json"))["vehicles"]


@lru_cache(16)
def stripe(name):
    data = np.load(root.parent / "bake" / (name + "_L0.npz"))
    tex = np.array(Image.open("Art/Textures/Regional_BC.png").convert("RGB"))
    x, y = (data["uv"] * np.array(tex.shape[1::-1])).astype(int).T
    rgb = tex[(-1 - y) % len(tex), x % tex.shape[1]].astype("f")
    return np.column_stack(
        (data["p"], data["n"], rgb * np.sqrt(data["ao"][:, :3]))
    ).astype("f")


@lru_cache(512)
def render(name, band, stage):
    a = np.fromfile(root / stage / (name + ".bin"), dtype="f").reshape(-1, 9)
    if band:
        a = np.vstack([a, stripe(band)])
    front = a[:, 0].max()
    length = front - a[:, 0].min()
    origin = [float(front - length / 2), 0, 2.05]
    side = Image.fromarray(qc.snapshot(a, [0, -1, 0], origin, length + 0.18)).crop(
        (0, 63, 520, 218)
    )
    approach = Image.fromarray(
        qc.snapshot(a, [1, -0.21, 0.04], [front - 1.0, 0, 2], 10)
    )
    return side, approach


for key in sys.argv[3:]:
    row = log[key]
    cars = row["bodies"]
    w = max(1040, 326 * len(cars))
    image = Image.new("RGB", (w, 570), "#152738")
    pen = ImageDraw.Draw(image)
    for i, stage in enumerate(["base", "final"]):
        y = i * 141
        pen.text((8, y + 4), f"{key}   /   Round {i+2}   /   body order", fill="white")
        for j, car in enumerate(cars):
            side, approach = render(car, row["overlay"], stage)
            x = (w - 326 * len(cars)) // 2 + 326 * j
            image.paste(side.resize((326, 97), Image.Resampling.LANCZOS), (x, y + 22))
            pen.text((x + 6, y + 121), f"{j+1}   {car}", fill="#bbe8ff")
            if j == 0:
                image.paste(approach, ((w - 1040) // 2 + 520 * i, 290))
    image.save(out / (key + ".jpg"), quality=92, subsampling=0)
