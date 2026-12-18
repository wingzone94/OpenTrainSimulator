"""Validate the diagnostic smoke evidence. Never infer GPU presents from UE ticks."""
import csv
import json
import math
import struct
import subprocess
from pathlib import Path

VALID_PRESENT_SOURCES = {
    'MTLDrawable.presentedTime',
    'MTLDrawable.presentedTime+addPresentedHandler',
    'MTLDrawable.addPresentedHandler_CACurrentMediaTime',
}


def decode(raw):
    return raw.decode('utf-16' if raw.startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')


def rgb_signature(bmp):
    if len(bmp) < 54 or bmp[:2] != b'BM':
        raise ValueError('missing BMP header')
    offset = struct.unpack_from('<I', bmp, 10)[0]
    width, height, planes, bits, compression = struct.unpack_from('<iiHHI', bmp, 18)
    if (width, abs(height), planes) != (640, 360, 1) or bits not in (24, 32) or compression not in (0, 3):
        raise ValueError('expected 640x360 BGR/BGRA')
    step = bits // 8
    size = 640 * 360 * step
    data = bmp[offset:offset + size]
    if offset < 54 or len(data) != size:
        raise ValueError('truncated pixels')
    counts = [0, 0, 0]
    pixels = bytearray()
    for i in range(0, size, step):
        b, g, r = data[i:i + 3]
        pixels.extend((r, g, b))
        if r > max(g, b) + 18:
            counts[0] += 1
        if g > max(r, b) + 18:
            counts[1] += 1
        if b > max(r, g) + 18:
            counts[2] += 1
    if min(counts) < 100:
        raise ValueError(f'not enough red, green and blue pixels: {counts}')
    return pixels, counts


def iris_plus(name):
    canonical = name.lower().replace('(r)', '').replace('(tm)', '')
    return ' '.join(canonical.split()) in ('intel iris plus', 'intel iris plus graphics')


def parse_presents(rows, min_frames):
    times = []
    drawables = []
    hw_ts = 0
    last_id = 0
    for row in rows:
        pid = int(row['present_id'])
        ns = int(row['present_ns'])
        did = int(row['drawable_id'])
        hw = int(row.get('hw_ts', 0))
        if pid != last_id + 1 or ns <= 0:
            raise ValueError('non-consecutive present_id or invalid present_ns')
        if times and ns <= times[-1]:
            raise ValueError('non-monotonic present_ns')
        if drawables and did > 0 and drawables[-1] > 0 and did <= drawables[-1]:
            raise ValueError('non-monotonic drawable_id')
        last_id = pid
        times.append(ns)
        drawables.append(did)
        hw_ts += int(hw == 1)
    if len(times) < min_frames:
        raise ValueError(f'insufficient hardware presentations: {len(times)} < {min_frames}')
    intervals = [b - a for a, b in zip(times, times[1:])]
    ranked = sorted(intervals)
    count = len(ranked)
    slow = max(1, math.ceil(count / 100))
    return {
        'presented_frames': len(times),
        'hw_timestamps': hw_ts,
        'present_avg_fps': count * 1e9 / sum(intervals),
        'present_low_1pct_fps': slow * 1e9 / sum(ranked[-slow:]),
        'present_p95_ms': ranked[math.ceil(0.95 * count) - 1] / 1e6,
        'present_p99_ms': ranked[math.ceil(0.99 * count) - 1] / 1e6,
        'present_max_ms': ranked[-1] / 1e6,
    }


def verify(root, frames):
    info = json.loads((root / 'exit.json').read_text())
    if info.get('code') != 0 or 'stop' in info:
        raise ValueError('abnormal termination')
    samples = [json.loads(line) for line in (root / 'health.jsonl').read_text().splitlines()]
    if len(samples) < 3 or samples[0].get('pgid') != -1 or any(
            'stop' in s or s['thermal'] not in (0, 1) or s['pressure'] != 1 for s in samples):
        raise ValueError('invalid monitor status')
    if any(not 0 < b['monotonic'] - a['monotonic'] < 2.5 for a, b in zip(samples, samples[1:])):
        raise ValueError('monitor gap')
    summary = dict(line.split('=', 1) for line in decode((root / 'summary.txt').read_bytes()).splitlines() if '=' in line)
    if summary.get('rhi', '').lower() != 'metal' or not iris_plus(summary.get('gpu', '')):
        raise ValueError('expected hardware Metal / Intel Iris Plus')
    actor_ticks = int(summary.get('actor_ticks', summary['frames']))
    if actor_ticks < frames:
        raise ValueError('actor tick count below target')
    ticks = list(csv.DictReader(decode((root / 'frames.csv').read_bytes()).splitlines()))
    if len(ticks) != actor_ticks - 1 or any(int(row['frame']) != i or not math.isfinite(float(row['interval_ms']))
            or float(row['interval_ms']) <= 0 for i, row in enumerate(ticks, 1)):
        raise ValueError('invalid actor tick intervals')
    shots = []
    for name in ('shot1_frame30.png', 'shot2_frame240.png'):
        path = root / name
        if not samples[0]['time'] <= path.stat().st_mtime <= info['time']:
            raise ValueError('stale screenshot')
        target = root / (name + '.bmp')
        subprocess.run(['sips', '-s', 'format', 'bmp', str(path), '--out', str(target)], check=True, timeout=10)
        shots.append(rgb_signature(target.read_bytes()))
    diff = sum(abs(a - b) > 12 for a, b in zip(shots[0][0], shots[1][0]))
    if diff < 1000:
        raise ValueError('insufficient camera motion')

    present_source = summary.get('present_source', '')
    presents_path = root / 'presents.csv'
    present_metrics = None
    if presents_path.is_file() and present_source in VALID_PRESENT_SOURCES:
        present_rows = list(csv.DictReader(decode(presents_path.read_bytes()).splitlines()))
        present_metrics = parse_presents(present_rows, frames)

    result = dict(
        gpu=summary['gpu'],
        rhi=summary['rhi'],
        actor_ticks=actor_ticks,
        rgb_counts=[s[1] for s in shots],
        changed_channels=diff,
        monitor_samples=len(samples),
        present_source=present_source or None,
        presented_frames=present_metrics['presented_frames'] if present_metrics else None,
        present_hw_timestamps=present_metrics['hw_timestamps'] if present_metrics else None,
        present_avg_fps=round(present_metrics['present_avg_fps'], 3) if present_metrics else None,
        present_low_1pct_fps=round(present_metrics['present_low_1pct_fps'], 3) if present_metrics else None,
        present_p95_ms=round(present_metrics['present_p95_ms'], 3) if present_metrics else None,
        present_p99_ms=round(present_metrics['present_p99_ms'], 3) if present_metrics else None,
        present_max_ms=round(present_metrics['present_max_ms'], 3) if present_metrics else None,
        drawable_size=[int(summary.get('drawable_width', 0)), int(summary.get('drawable_height', 0))],
        status='合格' if present_metrics else '証拠不足',
    )
    (root / 'smoke.json').write_text(json.dumps(result, ensure_ascii=False, indent=2))
    return result
