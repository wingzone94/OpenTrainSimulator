"""Longitudinal centreline section for near and passing stock.

The paired heights and ordinates are shared with the browser/FBX source.
Positions are in metres. The 205's passing underframe has its own origin.
"""
from bisect import bisect_right
import json
from pathlib import Path

path = Path(__file__).with_name("PhotoFleet") / "eastSections.js"
sections = json.loads(path.read_text(encoding="utf8").split("const eastSections=", 1)[1].split(";", 1)[0])


def section(knots):
    """Monotone cubic Hermite interpolation as in PhotoFleet/nose.js."""
    z, x = knots[::2], knots[1::2]
    if len(x) != len(z) or len(z) < 2 or any(b <= a for a, b in zip(z, z[1:])):
        raise ValueError("Invalid ordinate table")
    slopes = [(b - a) / (v - u) for a, b, u, v in zip(x, x[1:], z, z[1:])]
    tangents = [slopes[0]]
    for a, b in zip(slopes, slopes[1:]):
        tangents.append(2 * a * b / (a + b) if a * b > 0 else 0.)
    tangents.append(slopes[-1])

    def position(level):
        if level <= z[0]:
            return x[0]
        if level >= z[-1]:
            return x[-1]
        i = bisect_right(z, level) - 1
        h = z[i+1] - z[i]
        t = (level - z[i]) / h
        mid = x[i] + (x[i+1] - x[i]) * (t*t*(3 - 2*t))
        return mid + h*t*(1 - t)*((1 - t)*tangents[i] - t*tangents[i+1])

    return position


e233 = section(sections["E233"])
y205 = section(sections["Y205"])
y205_delta = 9.717 - y205(2.27)

# The earlier 209 boundary is narrower and meets the roof sooner.
# These are visual estimates based on the supplied Keihin-Tohoku photos.
k209 = section([.98, 9.704, 1.12, 9.757, 1.5, 9.771, 1.74, 9.772,
                2.11, 9.766, 2.79, 9.758, 3.2, 9.754, 3.43, 9.748,
                3.525, 9.726, 3.582, 9.669, 3.622, 9.557])
k500 = section([.98, 9.718, 1.13, 9.752, 1.38, 9.779, 1.814, 9.785,
                2.09, 9.777, 2.631, 9.766, 3.227, 9.751, 3.401, 9.739,
                3.489, 9.718, 3.566, 9.676, 3.615, 9.561, 3.645, 9.51])
