#!/usr/bin/env python3
"""Turns voices.txt into MotorVoices.inl.

voices.txt holds the tones read off spectrograms of public videos, one block
per type: "@name lowest highest" in km/h, then one line per tone:
kind v0 hz0 dB0 dBmid v1 hz1 dB1. Kind r is tied to the rotor and is heard
while coasting too. Speeds rest on an assumed gear ratio. No audio is kept.
"""
import math, pathlib, sys
here = pathlib.Path(__file__).parent
direct = {"R113", "R115", "R189", "R205", "R211"}
voices = []
for row in (here / "voices.txt").read_text().splitlines():
    f = row.split()
    if not f or f[0] == "#": continue
    if f[0].startswith("@"):
        voices.append((f[0][1:], float(f[1]), float(f[2]), []))
    else:
        voices[-1][3].append((f[0], *map(float, f[1:])))
points, lines, rows, low, high = [], [], [], [], []
for name, lo, hi, tones in voices:
    first, made = len(lines), []
    for kind, v0, h0, d0, dm, v1, h1, d1 in tones:
        if min(h0, h1) < 55 or v1 - v0 < .5: continue
        # Camera hiss and fans do not follow a direct-current motor.
        if name in direct and abs(h1 / h0 / (v1 / v0) - 1) > .14: continue
        # Old motors: hum near 80 Hz hides the rest in a microphone, less so by ear.
        lv = [10 ** (max(-46., d) * (.55 if name in direct else .8) / 20) for d in (d0, dm, d1)]
        # Gear teeth pass at 8.4 to 10.6 Hz per km/h on these wheels. They
        # and the rotor are heard while coasting too.
        a, b = h0 / v0, h1 / v1
        if name not in direct and 8.2 < min(a, b) and max(a, b) < 11 and abs(a - b) < .7 and v1 - v0 > 8: kind = "r"
        if name in direct and v0 <= 35:
            v = 6.; h0, v0 = h0 * v / v0, v
            if h0 < 24: h0, v0 = h0 * 24 / h0, v0 * 24 / h0
        made.append((kind, [(v0, h0, lv[0]), ((v0 + v1) / 2, (h0 + h1) / 2, lv[1]), (v1, h1, lv[2])]))
    # The gear keeps singing at speeds where noise hid it. Carry its top line
    # to the ends of the measured range at the pitch the teeth give.
    gear = [p for k, p in made if k == "r" and 8.2 < p[2][1] / p[2][0] < 11]
    if gear and name not in direct:
        g, b = max(gear, key=lambda p: p[2][0]), min(gear, key=lambda p: p[0][0])
        x, z = g[2], b[0]
        row = sorted(gear, key=lambda p: p[0][0])
        for p, q in zip(row, row[1:]):
            if q[0][0] > p[2][0] + 1: p[2] = (q[0][0], p[2][1] * q[0][0] / p[2][0], p[2][2])
        if x[0] < hi - 1: g[2] = (hi, x[1] * hi / x[0], x[2])
        if z[0] > lo + 1: b[0] = (lo, z[1] * lo / z[0], z[2] * .7)
    # The loudest speed of every type comes out equally loud.
    def power(v):
        s = 0
        for _, p in made:
            if p[0][0] <= v <= p[2][0]:
                a, b = (p[0], p[1]) if v < p[1][0] else (p[1], p[2])
                s += (a[2] + (b[2] - a[2]) * (v - a[0]) / (b[0] - a[0])) ** 2
        return s
    loud = math.sqrt(max(power(lo + (hi - lo) * i / 200) for i in range(201)) * .6)
    for kind, p in made:
        lines.append((len(points), len(p), kind == "r")); points += p
    rows.append((name, first, len(made), name in direct, .24 / loud)); low.append(lo); high.append(hi)
f = lambda x, n: f"{x:.{n}f}f"
out = ["// Written by Tools/MotorSound/make_voices.py. Do not edit.", "inline constexpr TonePoint tonePoints[]={"]
out += ["    {%s,%s,%s}," % (f(a, 1), f(b, 1), f(c, 4)) for a, b, c in points] + ["};", "inline constexpr ToneLine toneLines[]={"]
out += ["    {%d,%d,%s}," % (a, b, str(c).lower()) for a, b, c in lines] + ["};", "inline constexpr MotorVoice motorVoices[]={"]
out += ['    {"%s",%d,%d,%s,%s},' % (n, a, b, str(d).lower(), f(g, 4)) for n, a, b, d, g in rows] + ["};"]
out += ["inline constexpr float %s[]={%s};" % (n, ",".join(f(x, 1) for x in v)) for n, v in (("lowest", low), ("highest", high))]
(here.parents[1] / "Source/OTGame/Private/Drive/MotorVoices.inl").write_text("\n".join(out) + "\n")
print(len(rows), "voices", len(lines), "lines", max(r[2] for r in rows), "at most")
