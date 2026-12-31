"""Create a new snapshot, keeping previous assessments separate."""

import json, sys, subprocess
from pathlib import Path

base = Path(sys.argv[1])
out = Path(sys.argv[2])
out.mkdir(exist_ok=True, parents=True)
roster = json.loads((base / "roster.json").read_text())
metrics = json.loads((base / "metrics.json").read_text())
tracked = set(
    subprocess.check_output(["git", "ls-files", "Art/Export"], text=True).splitlines()
)


def asset(s):
    return s if s.startswith("Od3000_") else s + "_L0"


def dump(name, data):
    (out / name).write_text(
        json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf8"
    )


def score(parts):
    return dict(
        A=0,
        B=0,
        C=0,
        D=0,
        E=int(all(metrics[p]["uv"] for p in parts)),
        F=int(
            all(
                all("Art/Export/" + p[:-1] + str(i) + ".fbx" in tracked for i in (1, 2))
                for p in parts
            )
        ),
        G=int(all(metrics[p]["normal_errors"] == 0 for p in parts)),
    )


spec = json.loads(Path("docs/Revision2/vehicle_spec.json").read_text())
rows = []
for key, r in roster.items():
    bodies = r["bodies"]
    parts = list(dict.fromkeys(map(asset, bodies)))
    if r["overlay"]:
        parts.append(asset(r["overlay"]))
    desk = asset(bodies[0].rsplit("_", 1)[0] + "_Desk")
    if desk in metrics:
        parts.append(desk)
    assert all((base / "views" / (p + ".png")).is_file() for p in parts)
    assert (base / "formations" / (key + ".png")).is_file()
    points = score(parts)
    total = sum(points.values())
    targets = [r["focus"] or r["name"] + "の前面・側窓・灯具を同時期の写真で照合"]
    manual = None
    if bodies[0] == "Od3000_End":
        r["sources"] = [
            "https://2nd-train.net/formations/data/id/5387/",
            "Tools/Odakyu3000/README.md",
        ]
        targets = ["3468開口部の推定半径を図面と3268側写真で検証。各車の機器を確認"]
        manual = "pilot/compare.png"
    if bodies[0] == "RSO_B3W285_End":
        r["sources"].append(
            "https://www.jr-odekake.net/railroad/train/sunriseseto_izumo/img/mv.jpg"
        )
        targets = ["前面赤帯の欠け、灯具奥行き、ソロ・個室・ノビノビ座席の号車別再現"]
        manual = "jr/W285_compare.png"
    if key == "so-meet-T3000R":
        r["sources"].append("https://travel.watch.impress.co.jp/docs/news/2050996.html")
        targets = ["3812から仮適用した灯具を3112正面と照合。拡散面の角と反射を再調整"]
        manual = "tokyu/3112_comparison.png"
    if bodies[0] == "RSO_B3S2319_End":
        r["sources"].append("https://2nd-train.net/formations/data/id/3676/")
        targets = ["B901スカート、前照灯の寸法、前面帯、6扉車の台帳と実装を照合"]
        manual = "b901/compare.png"
    refkey = key.split("-")[1] if key.startswith(("meet-", "yokosuka-")) else None
    if refkey in spec:
        d = spec[refkey]
        if d.get("ref"):
            r["sources"].append(d["ref"])
        r["dimension_review"] = dict(
            reference_head_mm=d.get("head"),
            reference_width_mm=d.get("width"),
            mesh_envelope_mm=metrics[parts[0]]["bounds_mm"],
            note=d.get("note"),
        )
    if key == "meet-115":
        targets.append("現行のY113代用を115系専用車体と比較")
    if key == "meet-E231900":
        targets.append("S2319の千葉表示・試作車差と5両目の6扉を確認")
    if key == "branch-PKQ" or key == "meet-Keikyu1000":
        targets.append("18 mピッチと20 m設定を組立状態で照合")
    if key.startswith("yard-"):
        targets = ["架空の留置車。実車一致の採点対象外、車体接続と留置位置を確認"]
    if not r["sources"]:
        r["sources"] = [
            "docs/VEHICLE_JR_AUDIT.md",
            "docs/VEHICLE_PRIVATE_AUDIT.md",
            "Tools/RailArt/PhotoFleet/references.md",
        ]
    r["variant"] = (r["variant"] + " " + str(len(bodies)) + "両 " + key).strip()
    r.update(
        initial=total,
        latest=total,
        best=total,
        breakdown=points,
        iterations=2,
        changes=["試作のみ。頂点陰影45 mm、14 mm。原本保持"]
        + (["対向表示をS2319に変更"] if key == "meet-E231900" else []),
        deductions=targets + ["共通未検証項目 A–G は評価基準参照"],
        renders=["formations/" + key + ".png"] + ["views/" + p + ".png" for p in parts],
        detail_study=manual,
        validation=(
            "部分目視・実車写真あり"
            if manual
            else "数値検査のみ。個別の実車目視照合は未検証"
        ),
        status="IMPROVING" if manual else "AUDITING",
        next=targets[0],
        approved=False,
    )
    if manual:
        detail = {
            "pilot/compare.png": "3468のスカート開口下隅に曲面を追加",
            "b901/compare.png": "B901の帯重複を解消、スカートと前照灯を調整",
            "jr/W285_compare.png": "285系灯具に反射面、縁、下部暗色部を試作",
            "tokyu/3112_comparison.png": "3112更新車の灯具に横長の発光部と外側レンズを試作",
        }
        r["changes"].append(detail[manual])
        r["detail_iterations"] = {
            "pilot/compare.png": 1,
            "b901/compare.png": 4,
            "jr/W285_compare.png": 2,
            "tokyu/3112_comparison.png": 2,
        }[manual]
        if not (base / manual).exists():
            r.update(validation="前回の写真比較を再検証すること", status="AUDITING")
    rows.append(
        f"|{key}|{r['name']}|{len(bodies)}|{' / '.join(map(str,points.values()))}|{total} → {total} / {total}|{targets[0]}|"
    )
dump(
    "VEHICLE_MODEL_PROGRESS.json",
    dict(
        base="6ddc98fbf0469705dd56e0dabe7b67a6b05a8318",
        status="IMPROVING",
        score_type="確認済み下限 / 100。A–G内訳は初回・最新・最高で共通。未検証は加点なし",
        vehicles=roster,
        modules=metrics,
    ),
)
(out / "VEHICLE_MODEL_ROWS.md").write_text("\n".join(rows) + "\n", encoding="utf8")
