"""Readable local evidence, with triptychs and ordered side strips per roster entry."""

from pathlib import Path
from functools import lru_cache
from html import escape
from PIL import Image, ImageDraw
import json, sys

root = Path(sys.argv[1])
out = root / "formations"
out.mkdir(exist_ok=True)
views = root / "views"


def filename(key):
    return key if key.startswith("Od3000_") else key + "_L0"


@lru_cache(512)
def side(key):
    with Image.open(views / (filename(key) + ".png")) as pic:
        return pic.crop((0, 274, 1344, 506))


def strip(key, cars):
    # Side-by-side role audit, not physical coupler or track spacing.
    width = 310
    img = Image.new("RGB", (width * len(cars), 420), "#142638")
    pen = ImageDraw.Draw(img)
    for j, caption in enumerate(["ORIGINAL", "PASS 1", "PASS 2"]):
        pen.text(
            (6, j * 140 + 3),
            key + "    /    " + caption + "    /    BODY MODULES",
            fill="white",
        )
        for i, car in enumerate(cars):
            part = side(car).crop((j * 448 + 10, 43, j * 448 + 438, 189))
            img.paste(
                part.resize((width, 102), Image.Resampling.LANCZOS),
                (i * width, j * 140 + 19),
            )
            pen.text(
                (i * width + 6, j * 140 + 123), str(i + 1) + "   " + car, fill="#cde2ec"
            )
    img.save(out / (key + ".png"))


html = [
    """<!doctype html><meta charset=utf-8><title>RC3 車両比較</title><style>
body{background:#122231;color:#e4edf4;font:16px sans-serif;margin:3%}a{color:#8ee5d7}details{padding:10px;border-bottom:1px solid #405261}img{max-width:100%}summary{cursor:pointer}input{font:inherit;padding:8px}</style>
<h1>RC3 車両比較</h1><p>編成図は車体単位の並び順。連結向き、縮尺、扉、別体の塗装や表示は未合成。画像は原形・陰影1・陰影2の順。各リンクから部品別の比較を開けます。</p>
<input placeholder="形式・キーを検索" oninput="document.querySelectorAll('details').forEach(d=>d.hidden=!d.textContent.toLowerCase().includes(this.value.toLowerCase()))">"""
]
roster = json.loads((root / "roster.json").read_text())
for key, record in roster.items():
    cars = record["bodies"]
    strip(key, cars)
    parts = list(dict.fromkeys(cars))
    if record["overlay"]:
        parts.append(record["overlay"])
    desk = cars[0].rsplit("_", 1)[0] + "_Desk"
    if (views / (filename(desk) + ".png")).exists():
        parts.append(desk)
    html.append(
        f'<details><summary>{escape(record["name"])}　{len(cars)}両　{key}</summary><p>'
    )
    for p in parts:
        html.append(f'<a href="views/{filename(p)}.png">{p}</a>　')
    html.append(
        f'</p><a href="formations/{key}.png"><img loading="lazy" src="formations/{key}.png"></a></details>'
    )
html.append("<h2>全モジュール</h2>")
for f in sorted(views.glob("*.png")):
    html.append(f'<a href="views/{f.name}">{f.stem}</a>　')
(root / "gallery.html").write_text("\n".join(html), encoding="utf8")
