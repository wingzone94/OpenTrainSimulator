"""Design fixture check only. Run with Python 3 from any directory."""
from copy import deepcopy
import json
from math import isclose, isfinite
from pathlib import Path


def require(value, code):
    if not value:
        raise ValueError(code)


def check(f):
    require(f["schemaVersion"] == "1.0" and f["fixtureOnly"], "version")
    names = {n["id"]: n["name"] for n in f["nodes"]}
    require(len(names) == len(f["nodes"]), "duplicate")
    edges = {e["id"]: e for e in f["edges"]}
    require(len(edges) == len(f["edges"]), "duplicate")
    route, distances = ["kurihama"], [0]
    for key in f["path"]["edgeIds"]:
        require(key in edges, "missing")
        e = edges[key]
        require(e["from"] == route[-1] and e["to"] in names, "gap")
        require(isfinite(e["lengthM"]) and e["lengthM"] > 0, "length")
        route.append(e["to"])
        distances.append(distances[-1] + e["lengthM"])
    require([names[k] for k in route] == "久里浜 衣笠 横須賀 田浦 東逗子 逗子".split(), "route")
    s = f["service"]
    require(s["pathId"] == f["path"]["id"] and s["formationId"] == f["formation"]["id"], "id")
    calls = s["calls"]
    require([c["vertex"] for c in calls] == list(range(6)), "stops")
    last = 0
    for c in calls:
        require(c["nodeId"] == route[c["vertex"]], "station")
        require(last <= c["arrS"] <= c["depS"], "clock")
        last = c["depS"]
    cut, join = s["events"]
    require(cut["kind"] == "AutoCut" and calls[cut["callIndex"]]["nodeId"] == "taura", "cut")
    require(join["kind"] == "RhythmJoin" and calls[join["callIndex"]]["nodeId"] == "zushi", "join")
    units = {u["id"]: u for u in f["units"]}
    main = units[f["formation"]["units"][0]["unitId"]]
    p = join["payload"]
    addon = units[p["unitId"]]
    require((main["role"], addon["role"]) == ("main", "addon"), "role")
    sizes = [len(u["carIds"]) for u in (main, addon)]
    require(sizes == [11, 4] and sum(sizes) == 15, "size")
    pair = {main["series"], addon["series"]}
    require(len(pair) == 1 or (pair == {"113", "e217"} and f["fictionalMix"]), "mix")
    results = [abs(t - p["targetTick"]) <= p["halfWindowTicks"] for t in (113,114,120,126,127)]
    require(results == [False, True, True, True, False], "window")
    require(len(f["hudCases"]) == 5, "samples")
    for h in f["hudCases"]:
        x, i = h["pathM"], h["callIndex"]
        end = i == len(calls) - 1
        next_name = None if end else names[calls[i+1]["nodeId"]]
        leg = 1 if end else (x - distances[i]) / (distances[i+1] - distances[i])
        preview = any("noticeM" in b and b["noticeM"] <= x < b["startM"] for b in s["speedBands"])
        require(h["next"] == next_name and h["preview"] == preview, "display")
        require(isclose(h["legRatio"], leg, abs_tol=1e-8), "segment")
        require(isclose(h["routeRatio"], x/distances[-1], abs_tol=1e-8), "total")


data = json.loads(Path(__file__).with_name("slice.json").read_text(encoding="utf-8"))
check(data)
print("PASS fixture: 6 stations, 5 edges, 12000 fictional metres, 11+4 cars, 5 timing and 5 HUD samples")
changes = [
    ("version", ("schemaVersion",), "2.0"),
    ("duplicate", ("nodes", 1, "id"), "taura"),
    ("missing", ("path", "edgeIds", 0), "absent"),
    ("gap", ("edges", 1, "from"), "taura"),
    ("length", ("edges", 0, "lengthM"), 0),
    ("length", ("edges", 0, "lengthM"), -1),
    ("clock", ("service", "calls", 2, "arrS"), 1),
    ("station", ("service", "calls", 1, "nodeId"), "zushi"),
    ("cut", ("service", "events", 0, "callIndex"), 2),
    ("size", ("units", 1, "carIds"), []),
    ("mix", ("fictionalMix",), False),
    ("mix", ("units", 1, "series"), "e235_1000"),
    ("display", ("hudCases", 4, "next"), "逗子"),
    ("display", ("hudCases", 3, "preview"), True),
    ("segment", ("hudCases", 1, "legRatio"), 1),
    ("total", ("hudCases", 4, "routeRatio"), 0),
]
for code, path, replacement in changes:
    f = deepcopy(data)
    item = f
    for key in path[:-1]:
        item = item[key]
    item[path[-1]] = replacement
    try:
        check(f)
    except ValueError as exc:
        require(str(exc) == code, "unexpected error " + str(exc))
    else:
        raise RuntimeError("missed " + code)
print("PASS rejected", len(changes), "invalid fixture variants with expected diagnostics")
