"""Summarize a real presentation trace. Actor tick CSVs are deliberately incompatible."""
import argparse
import csv
import json
import math
from bisect import bisect_left, bisect_right
from pathlib import Path

STATIONS = {'kurihama':0, 'taura':7000, 'zushi':12000,
            'yokohama':25500, 'tokyo':38500, 'chiba':60000}


def metrics(ns):
    if not ns:
        raise ValueError('empty interval set')
    ranked = sorted(ns)
    count = len(ranked)
    slow = math.ceil(count / 100)
    return {
        'intervals': count, 'avg_fps': count * 1e9 / sum(ns),
        'low_1pct_fps': slow * 1e9 / sum(ranked[-slow:]),
        'p95_ms': ranked[math.ceil(.95 * count)-1] / 1e6,
        'p99_ms': ranked[math.ceil(.99 * count)-1] / 1e6,
        'max_ms': ranked[-1] / 1e6, 'over_100ms': sum(n > 100000000 for n in ns)
    }


def summarize(records):
    times, positions = [], []
    last_frame = None
    for row in records:
        frame, stamp, pos = int(row['present_id']), int(row['present_ns']), float(row['path_m'])
        if not math.isfinite(pos) or pos < 0 or stamp < 0:
            raise ValueError('invalid position or presentation time')
        if last_frame is not None and (frame != last_frame+1 or stamp <= times[-1] or pos < positions[-1]):
            raise ValueError('gap or non-monotonic trace')
        last_frame = frame
        times.append(stamp)
        positions.append(pos)
    if len(times) < 2 or positions[0] != 0 or abs(positions[-1]-60000)>2:
        raise ValueError('trace must cover the Kurihama to Chiba run')
    intervals = [b-a for a,b in zip(times, times[1:])]
    # Both endpoints count, so the interval crossing a boundary is never discarded.
    def window(axis, center, radius):
        first = max(0, bisect_left(axis, center-radius)-1)
        after = min(len(intervals), bisect_right(axis, center+radius))
        return metrics(intervals[first:after])
    stations = {name:window(positions, pos, 500) for name,pos in STATIONS.items()}
    boundaries = {}
    for meter in range(500, 60001, 500):
        i = bisect_left(positions, meter)
        if i == len(times):
            # The physics stop tolerance can leave Chiba just before the final marker.
            boundaries[str(meter)] = None
            continue
        boundaries[str(meter)] = window(times, times[i], 2_000_000_000)
    return {'overall':metrics(intervals), 'stations':stations, 'boundaries':boundaries}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace', type=Path)
    opts = parser.parse_args()
    with opts.trace.open(encoding='utf-8-sig',newline='') as stream:
        rows = csv.DictReader(stream)
        if not {'present_id','present_ns','path_m'}.issubset(rows.fieldnames or []):
            parser.error('expected present_id,present_ns,path_m from real presentation timestamps')
        print(json.dumps(summarize(rows),indent=2))
