"""Attach observed geometry differences to the existing roster and build an offline index."""

from pathlib import Path
import json, sys
from html import escape

root = Path(sys.argv[1])
path = Path("docs/VEHICLE_MODEL_PROGRESS.json")
log = json.loads(path.read_text())
records = {
    p.stem: json.loads(p.read_text())
    for p in sorted((root / "comparison").glob("*.json"))
}
index = [
    "<!doctype html><meta charset=utf-8><title>RC3 車両比較</title><style>body{max-width:1000px;margin:auto;background:#102333;color:white;font:16px/1.8 sans-serif}a{color:#80dedb}section{border-bottom:1px solid #526878;padding:12px}</style><h1>RC3　車体の比較</h1><p>左から旧版、機器修正、今回の候補。中央が空欄の画像は旧版と候補のみ。数値は近景の三角形数。ブラウザー内検索で形式を選択。</p>"
]


def link(name):
    assert (root / "comparison" / (name + ".png")).is_file()
    a, _, b = records[name]["triangles"]
    return f'<a href="comparison/{name}.png">{name}</a> ({a} → {b})'


for key, v in log["vehicles"].items():
    names = list(dict.fromkeys(v["bodies"]))
    index.append(
        "<section>"
        + escape(v["name"] + "　" + v["variant"])
        + "<br>"
        + "　".join(map(link, names))
        + "</section>"
    )
    if "round2" in v:
        continue
    assert not v["approved"]
    parts = sorted({p for n in names for p in records[n]["parts"]})
    assert all(records[n]["triangles"][0] != records[n]["triangles"][2] for n in names)
    v["round2"] = {
        "base": "ab4efae",
        "triangles_L0_before_after": {n: records[n]["triangles"][::2] for n in names},
        "changed_triangle_groups": parts,
    }
    v["renders"].extend("comparison/" + n + ".png" for n in names)
    v["iterations"] += 1 + int(
        any(
            records[n]["triangles"][0]
            != records[n]["triangles"][1]
            != records[n]["triangles"][2]
            for n in names
        )
    )
    v["changes"].append("近景形状の試作。三角形数が変化した部位は round2 に記載")
    v[
        "validation"
    ] += "。第2回は車体形状と固定視点の差分を検出。写真照合の範囲は別表。UE実機未検証"
    v["status"] = "IMPROVING"
    v["next"] += "。実車の該当番台・更新時期と照合後、UEでLOD遷移を確認"
index.append("<h2>全モジュール・運転台</h2>" + "<br>".join(map(link, records)))
(root / "index.html").write_text("\n".join(index))
path.write_text(json.dumps(log, ensure_ascii=False, indent=2) + "\n")
