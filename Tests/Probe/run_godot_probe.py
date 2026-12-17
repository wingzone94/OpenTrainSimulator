#!/usr/bin/env python3
"""Safe bounded G0 minimal 3D GPU probe runner for Godot 4 on macOS."""
import argparse
import os
import signal
import subprocess
import sys
import time
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--godot", default=os.path.expanduser("~/Applications/Godot.app/Contents/MacOS/Godot"))
    parser.add_argument("--project-dir", required=True)
    parser.add_argument("--out-dir", required=True)
    parser.add_argument("--timeout", type=int, default=60)
    parser.add_argument("--frames", type=int, default=310)
    parser.add_argument("--res", default="640x360")
    parser.add_argument("--driver", default="metal")
    args = parser.parse_args()

    out_dir = Path(args.out_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    console_log = out_dir / "console.log"

    cmd = [
        args.godot,
        "--path", str(Path(args.project_dir).resolve()),
        "--rendering-driver", args.driver,
        "--resolution", args.res,
        "--windowed",
        "--audio-driver", "Dummy",
        "--",
        f"--out={out_dir}",
        f"--frames={args.frames}",
    ]

    t0 = time.monotonic()
    print(f"[godot-runner] start={time.strftime('%Y-%m-%d %H:%M:%S %Z')} driver={args.driver} res={args.res}")
    with open(console_log, "w", encoding="utf-8") as cf:
        proc = subprocess.Popen(cmd, stdout=cf, stderr=subprocess.STDOUT)
        stop_reason = None
        try:
            while True:
                ret = proc.poll()
                elapsed = time.monotonic() - t0
                if ret is not None:
                    print(f"[godot-runner] exited code={ret} elapsed={elapsed:.2f}s")
                    break
                if elapsed > args.timeout:
                    stop_reason = f"timeout>{args.timeout}s"
                    break
                time.sleep(0.5)
        finally:
            if proc.poll() is None:
                print(f"[godot-runner] STOPPING: {stop_reason}", file=sys.stderr)
                proc.send_signal(signal.SIGTERM)
                try:
                    proc.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    proc.kill()
                    proc.wait(timeout=5)

    if stop_reason:
        print(f"[godot-runner] FAILED stop_reason={stop_reason}", file=sys.stderr)
        return 4

    summary = out_dir / "summary.txt"
    shot1 = out_dir / "shot1_frame30.png"
    shot2 = out_dir / "shot2_frame240.png"
    print(f"[godot-runner] artifacts: summary={summary.exists()} shot1={shot1.exists()} shot2={shot2.exists()}")
    if summary.exists():
        print(summary.read_text(encoding="utf-8").strip())
    return 0 if (summary.exists() and shot1.exists() and shot2.exists()) else 5


if __name__ == "__main__":
    sys.exit(main())
