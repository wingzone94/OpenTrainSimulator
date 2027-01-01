"""Extend the compiled RC4 roster with non-branch renderers. Run from repo root."""

from pathlib import Path
import re, sys, json

drive = Path("Source/OTGame/Private/Drive")
refs = {}
for line in Path("docs/Beta5Fleet.md").read_text().splitlines():
    if line.startswith("| ") and "`" in line:
        _, name, key, unit, links, detail, *_ = line.split("|")
        refs[key.strip(" `")] = (
            name.strip(),
            unit.strip(),
            re.findall(r"\]\(([^)]+)\)", links),
            detail.strip(),
        )


refs["KE5"]=("E233系5000番台", "ケヨ501参考 10両",
             ["https://tochiyo-shiryo.hatenablog.com/entry/TcE233-5001",
              "https://www.itreni.net/jnrkeishikipage/ec/ece233/jrece233_5000.html"],
             "3・5・9号車の集電装置位置、予備パンタは固定5号車、分割5・9号車。行先窓と帯色、屋根の向きは要実機確認")


def roster(tsv):
    records = {}

    def add(key, code, bodies, label=None, overlay=None):
        assert key not in records
        info = refs.get(code, (code, "", [], ""))
        records[key] = dict(
            name=label or info[0],
            variant=info[1],
            sources=info[2],
            focus=info[3],
            bodies=bodies,
            overlay=overlay,
        )

    for line in tsv.read_text().splitlines():
        key, title, *bodies = line.split("\t")
        code = key.split("-", 1)[1]
        if key.startswith(("drive-", "branch-")):
            code = bodies[0].split("_")[-2].removeprefix("B3")
        if code in ("F210", "F510", "H200", "F64"):
            title = {"F210": "EF210", "F510": "EF510", "H200": "EH200", "F64": "EF64"}[
                code
            ] + ("＋コキ106" if key.endswith("Koki") else "＋タキ1000")
        add(
            key,
            code,
            bodies,
            refs[code][0] if title == code and code in refs else title,
        )
    for code in ("113", "E217", "E235"):
        prefix = "RSO_B3Y" + code.lstrip("E") + "_"
        # stock::equipment uses main then addon, head first.
        gear = json.loads(
            "["
            + next(
                row
                for row in (drive / "CollectorTable.inl").read_text().splitlines()
                if row.strip().startswith("{" + json.dumps(code) + ",")
            )
            .split(",{")[1]
            .split("}")[0]
            + "]"
        )
        for count in (11, 15):
            cars = []
            for i in range(count):
                if i in (6, 7):
                    cars.append("R" + code + "_Green" + str(11 - i))
                else:
                    role = (
                        "End"
                        if not i
                        else (
                            "Rear"
                            if i == count - 1
                            else (
                                "Idle" if i in (10, 11) else "Pan" if gear[i] else "Mid"
                            )
                        )
                    )
                    cars.append(prefix + role)
            add(f"yokosuka-{code}-{count}", code, cars)

    def series(prefix, n, pan, ends=("End", "Rear")):
        return [
            prefix
            + "_"
            + (
                ends[0]
                if i == 0
                else ends[1] if i == n - 1 else "Pan" if i + 1 in pan else "Mid"
            )
            for i in range(n)
        ]

    for code, n in re.findall(
        r'\{"(\w+)","[^"]+",(\d+)\}',
        (drive / "SotetsuMeets.h").read_text().split("Roster[]={")[1].split("};")[0],
    ):
        add("so-meet-" + code, code, series("Meet" + code, int(n), [2, 6]))
    for code in (
        "T3020",
        "T50504000",
        "T3000",
        "T3000R",
        "T5080",
        "S12000",
        "S20000",
        "E2337000",
    ):
        n = 8 if code.startswith("T") and code != "T50504000" else 10
        pan = (
            [2, 5, 7]
            if n == 8
            else (
                [2, 5, 9]
                if code.startswith("T")
                else [2, 5, 8] if code == "S20000" else [3, 7, 9]
            )
        )
        add(
            "through-" + code,
            code,
            series("RSO_" + code if code != "E2337000" else "RSO_B3S233", n, pan),
        )
    for code in ("OdaJoban", "OdaOdakyu", "OdaChiyoda"):
        add("ebina-" + code, code, series("RSO_" + code, 10, [2, 6, 9]))
    for code, n in [("EbinaBlue", 10), ("EbinaRed", 7)]:
        add("yard-" + code, code, series("RSO_" + code, n, [], ("Cab", "Cab")))
    for code in ("HF01", "JR521", "IR521"):
        for n in (2, 4):
            add(
                f"hapi-{code}-{n}",
                code,
                ["R521_T", "R521_M"] * (n // 2),
                overlay=("HF" if code == "HF01" else code) + "_Band",
            )
    for code, n in [("J681", 6), ("J683", 6), ("J683", 9)]:
        add(f"hapi-{code}-{n}", code, series("RSO_" + code, n, [2, 5, 8]))
    add("usui-EF63", "EF63", ["RSO_B3F63_End", "RSO_B3F63_Rear"], "EF63 重連補機")
    join = records["drive-e257_2500"]["bodies"] + records["drive-e257_2000"]["bodies"]
    join[4:6] = ["RSO_B3E257U_Idle", "RSO_B3E257T_Idle"]
    add("shonan-14", "E257", join, "E257系2500＋2000番台 湘南")
    return records


if __name__ == "__main__":
    records = roster(Path(sys.argv[1]))
    Path(sys.argv[2]).write_text(json.dumps(records, ensure_ascii=False, indent=2))
    print(len(records))
