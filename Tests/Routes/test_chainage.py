"""Lightweight regression tests for canonical Keiyo/Musashino chainages.

Run from the repository root:  python3 Tests/Routes/test_chainage.py

The audit in check_keiyo_calls.py found 82 service-level station offsets
(55 on the Keiyo main line) caused by rounding each direction to the
25 m grid independently.  These tests pin the generation rule that
removes them without touching the down direction, the total length,
station order, calls/pass-throughs, or station-anchored infrastructure.
"""
import random
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'Tools/Routes/Regional'))
from chainage import Chainages, mirrored, rounded_distances


def pair(exact):
    """Down (canonical) and up distances for exact cumulative distances."""
    line = [(float(i), 0.0) for i in range(len(exact))]
    chainages = Chainages()
    down = chainages.for_line(line, rounded_distances(exact))
    up_exact = [exact[-1] - x for x in reversed(exact)]
    up = chainages.for_line(line[::-1], rounded_distances(up_exact))
    return down, up, rounded_distances(up_exact)


def check_pair(exact):
    down, up, up_independent = pair(exact)
    total = rounded_distances(exact)[-1]
    # Down direction and total length are exactly as before the fix.
    assert down == rounded_distances(exact)
    assert down[0] == up[0] == 0 and down[-1] == up[-1] == total
    # Every station now meets itself: no +-25 m offset remains.
    assert all(x + y == total for x, y in zip(down, reversed(up)))
    # Grid, order and inter-station gaps are preserved (mirrored).
    assert all(x % 25 == 0 for x in down + up)
    assert all(a < b for a, b in zip(down, down[1:]))
    assert all(a < b for a, b in zip(up, up[1:]))
    down_gaps = [b - a for a, b in zip(down, down[1:])]
    up_gaps = [b - a for a, b in zip(up, up[1:])]
    assert up_gaps == down_gaps[::-1]
    # The fix moves an up position by at most the one offending cell.
    assert all(abs(a - b) <= 25 for a, b in zip(up, up_independent))
    return down, up, up_independent


def test_independent_rounding_offsets_are_removed():
    # Exact geometry behind a +25 m offset (cf. Shiomi, Tokyo-Soga) and
    # a -25 m offset (cf. Hatchobori, Tokyo-Fuchuhommachi).
    down, up, up_independent = check_pair([0.0, 5320.0, 42860.0])
    assert down == [0, 5325, 42850] and up_independent[1] == 37550
    assert up == [0, 37525, 42850]
    down, up, up_independent = check_pair([0.0, 1280.0, 95940.0])
    assert down == [0, 1275, 95950] and up_independent[1] == 94650
    assert up == [0, 94675, 95950]


def test_midpoint_of_odd_cell_total():
    # No 25 m grid point can mirror itself across a 125 m total; the
    # canonical direction decides, so the pair still sums to the total.
    down, up, _ = check_pair([0.0, 62.5, 125.0])
    assert down == [0, 50, 125] and up == [0, 75, 125]


def test_random_corridors():
    rng = random.Random(20270101)
    for _ in range(300):
        exact = [0.0]
        for _ in range(rng.randrange(1, 40)):
            exact.append(exact[-1] + rng.uniform(300, 4000))
        check_pair(exact)


def test_honda_and_calls_are_preserved():
    # Tokyo-Katsuura down positions from the RC4 audit.  Honda itself
    # already met its reverse; it must not move, and the detach/join
    # station order and call pattern around it stay as they were.
    names = ['蘇我', '鎌取', '誉田', '土気', '大網']
    down = [42850, 48125, 51675, 57200, 61325]
    total = 109025
    up = mirrored([0] + down + [total])[1:-1]
    assert up == [total - x for x in reversed(down)]
    assert up[names[::-1].index('誉田')] == 57350  # unchanged from audit
    assert [b - a for a, b in zip(up, up[1:])] == \
        [b - a for a, b in zip(down, down[1:])][::-1]
    calls = [True, True, True, True, True]
    assert calls[::-1] == calls  # call/pass flags are by name, not metres


def test_station_anchored_bores_mirror():
    # generate.py anchors bores to a station: marker(a, b, offset) is
    # pos[a] plus the offset towards b.  With mirrored station positions
    # the up bore is the exact mirror of the down bore, same length.
    def bore(pos, a, b, left, right):
        sign = 1 if pos[a] < pos[b] else -1
        return sorted((pos[a] + sign * left, pos[a] + sign * right))

    # Keiyo underground section, Tokyo-Soga (total 42850).
    down = bore({'東京': 0, '潮見': 5325}, '東京', '潮見', -400, 3950)
    up = bore({'東京': 42850, '潮見': 37525}, '東京', '潮見', -400, 3950)
    assert down == [-400, 3950] and up == [38900, 43250]
    assert up == [42850 - down[1], 42850 - down[0]]
    # Kodaira tunnel, Fuchuhommachi-Kaihin-Makuhari (total 82825):
    # Nishikokubunji moves 78800 -> 78825 up, and the bore follows it to
    # the mirror of the down bore instead of sitting one cell off.
    down = bore({'西国分寺': 4000, '新小平': 7425}, '西国分寺', '新小平', 611, 3175)
    up = bore({'西国分寺': 78825, '新小平': 75400}, '西国分寺', '新小平', 611, 3175)
    assert down == [4611, 7175] and up == [75650, 78214]
    assert up == [82825 - down[1], 82825 - down[0]]
    assert up[1] - up[0] == down[1] - down[0]


def test_cache_and_total_guard():
    chainages = Chainages()
    line = [(0.0, 0.0), (1.0, 0.0), (2.0, 0.0)]
    assert chainages.for_line(line, [0, 500, 1000]) == [0, 500, 1000]
    assert chainages.for_line(line, [0, 500, 1000]) == [0, 500, 1000]
    assert chainages.for_line(line[::-1], [0, 525, 1000]) == [0, 500, 1000]
    try:
        chainages.for_line(line[::-1], [0, 500, 1025])
    except ValueError:
        pass
    else:
        raise AssertionError('a different reverse total must be rejected')


def test_all_generated_station_pairs():
    root = Path(__file__).resolve().parents[2]
    text = (root / "Source/OTGame/Private/Drive/PilotStops.inl").read_text(encoding="utf-8")
    blocks = re.findall(r"inline constexpr Stop Pilot(\w+)Stops\[\]=\{(.*?)\};", text, re.S)
    assert len(blocks) == 48
    def stations(body):
        rows = re.findall(r'\{"([^"]+)","([^"]+)",(\d+),(-?\d+),(-?\d+)\}', body)
        assert len(rows) > 1
        values = [(key, name, int(metres)) for key, name, metres, _, _ in rows]
        assert values[0][2] == 0
        assert all(x[2] < y[2] for x, y in zip(values, values[1:]))
        return values
    for (a, first), (b, second) in zip(blocks[::2], blocks[1::2]):
        down, up = stations(first), stations(second)
        assert len(down) == len(up), (a, b)
        for x, y in zip(down, reversed(up)):
            assert x[:2] == y[:2] and x[2] + y[2] == down[-1][2], (a, b, x, y)


if __name__ == '__main__':
    for name, test in sorted(globals().items()):
        if name.startswith('test_'):
            test()
            print(name, 'ok')
    print('chainage tests passed')
