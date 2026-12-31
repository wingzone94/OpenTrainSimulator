"""Index the paired studies and annotate the fleet register without approving assets.
Run from repo root: python3 Tools/RailArt/quality_round3.py /path/to/round3
Input: unpacked comparisons, urls.json and search.json. Does not download images.
"""

from collections import Counter
from html import escape
from pathlib import Path
import json
import re
import sys


def read(path):
    return json.loads(path.read_text(encoding="utf-8"))


def publish(root):
    progress = Path("docs/VEHICLE_MODEL_PROGRESS.json")
    log = read(progress)
    urls = read(root / "urls.json")
    queries = read(root / "search.json")
    folder = root / "comparison"
    metrics = {p.stem: read(p) for p in sorted(folder.glob("*.json"))}
    output = [
        """<!doctype html><html lang="ja"><meta charset="utf-8">
    <title>RC3　車両比較 03</title>
    <style>body{font:16px/1.7 system-ui;background:#112438;color:#f1f6ff;margin:3%}
    a{color:#9ee1ff}td,th{border-bottom:1px solid #567;padding:.65em;text-align:left}
    thead{position:sticky;top:0;background:#163850}small{color:#b6c5de}</style>
    <h1>RC3　第3回　車両比較</h1>
    <p>左が第2回、右が第3回。編成側面のみ上が第2回。先頭側の接近図は静止画。
    断面・仮色・別体部品の省略あり。写真リンクは外部の同系列を含み、番台・更新時期は要照合。合格判定前。</p>
    <p><a href="RC3-Tozai-bridges.jpg">東西線の橋梁</a> ／ <a href="RC3-Tozai-track.jpg">10駅の配線断面</a></p>
    <table><thead><tr><th>運用枠</th><th>車体・運転台</th><th>実車候補</th><th>次の確認</th></tr></thead><tbody>"""
    ]
    used = set()
    for key, row in log["vehicles"].items():
        lead = re.sub("^RSO_B3|_End$", "", row["bodies"][0])
        lead = {"HF_Band": "HF521", "IR521_Band": "IR521"}.get(row["overlay"], lead)
        unknown = key.startswith("yard-Ebina")
        photo = None if unknown else urls["Y115" if key == "meet-115" else lead]
        caveat = (
            "形式未同定"
            if unknown
            else (
                "現状は113系の代用。115系の特定が必要"
                if key == "meet-115"
                else "同系列等の参考候補。番台・編成・時期の一致は保留"
            )
        )
        parts = list(dict.fromkeys(row["bodies"]))
        if lead in ("R521_T", "IR521", "HF521"):
            parts.append("Cab521")
        for path in row["renders"]:
            if path.startswith("views/"):
                name = Path(path).stem.removesuffix("_L0")
                if "Desk" in name or name == "Cab521":
                    parts.append(name)
        parts = list(dict.fromkeys(parts))
        used.update(parts)
        paths = [f"formations/{key}.jpg"] + [f"comparison/{n}.jpg" for n in parts]
        for path in paths:
            if not (root / path).is_file():
                raise FileNotFoundError(path)
        stats = {n: metrics[n]["triangles"] for n in parts}
        diff = {n: sum(metrics[n]["pixels"].values()) for n in parts}
        if not all(diff.values()):
            raise ValueError(key)
        if "round3" not in row:
            row["iterations"] += 1
            row["changes"].append(
                "第3回の台車・車輪周辺を比較。車体別の変更範囲は品質報告と各比較図参照"
            )
            row["deductions"].append(caveat)

            row[
                "validation"
            ] += "。第3回は個別に固定視点の画素差を検出。実車の全方向・走行時の照合は未完"
        row["renders"] = [p for p in row["renders"] if not p.startswith("round3/")] + [
            "round3/" + p for p in paths
        ]
        row["round3"] = {
            "base": "6ba0a3d",
            "query": queries.get(row["name"], {}).get("query"),
            "photo_candidate": photo,
            "scope": caveat,
            "triangles_L0_before_after": stats,
            "changed_pixels_across_views": diff,
            "score_delta": 0,
            "runtime_verified": False,
        }
        links = " ・ ".join(
            f'<a href="{p}">{escape(n)}</a>' for p, n in zip(paths[1:], parts)
        )
        ref = f'<a href="{escape(photo)}">写真候補</a>' if photo else caveat
        output.append(
            f'<tr><td><a href="{paths[0]}">{escape(row["name"])}</a><br><small>{key}</small></td><td>{links}</td><td>{ref}</td><td>{escape(row["focus"])}</td></tr>'
        )
    rest = sorted(set(metrics) - used)
    output.append(
        "</tbody></table><p>補助部品　"
        + " ・ ".join(f'<a href="comparison/{n}.jpg">{n}</a>' for n in rest)
        + "</p></html>"
    )
    (root / "index.html").write_text("\n".join(output), encoding="utf-8")
    print(len(used), rest, Counter(len(m["pixels"]) for m in metrics.values()))
    progress.write_text(
        json.dumps(log, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    publish(Path(sys.argv[1]))
