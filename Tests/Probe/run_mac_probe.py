#!/usr/bin/env python3
"""Safe bounded N01 minimal GPU render probe runner for macOS (TEST_PLAN.md).
- Enforces 640x360, windowed, 15fps cap, Metal RHI, 60s hard wall-clock watchdog.
- Monitors memory_pressure and terminates only the probe process on timeout/pressure.
- Never retries automatically.
"""
import argparse
import os
import signal
import subprocess
import sys
import time
from pathlib import Path


def check_memory_pressure_ok() -> tuple[bool, str]:
    try:
        out = subprocess.check_output(["memory_pressure"], text=True, timeout=3)
        for line in out.splitlines():
            if "System-wide memory free percentage" in line:
                pct_str = line.split(":")[-1].strip().rstrip("%")
                pct = int(pct_str)
                if pct < 10:
                    return False, f"low memory free percentage: {pct}%"
                return True, f"free={pct}%"
        return True, "ok"
    except Exception as exc:
        return True, f"check_err={exc}"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--ue-root", default="/Users/Shared/Epic Games/UE_5.7")
    parser.add_argument("--project", required=True)
    parser.add_argument("--binary", default="", help="Optional path to cooked standalone Mac executable")
    parser.add_argument("--out-dir", required=True)
    parser.add_argument("--timeout", type=int, default=60)
    parser.add_argument("--frames", type=int, default=310)
    parser.add_argument("--toolchain", default="com.apple.dt.toolchain.Metal.32023.883")
    args = parser.parse_args()

    out_dir = Path(args.out_dir).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)
    log_path = out_dir / "probe.log"

    if args.binary:
        target_bin = Path(args.binary).resolve()
        if not target_bin.exists():
            print(f"ERROR: Cooked binary not found at {target_bin}", file=sys.stderr)
            return 2
        cmd = [
            str(target_bin),
            "/Engine/Maps/Entry",
            "-metal",
            "-windowed",
            "-ResX=640",
            "-ResY=360",
            "-NoSound",
            "-NoSplash",
            "-MaxFPS=15",
            f"-OTProbeFrames={args.frames}",
            f"-OTProbeOut={out_dir}",
            f"-ABSLog={log_path}",
            "-ExecCmds=t.MaxFPS 15",
        ]
    else:
        editor_bin = Path(args.ue_root) / "Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
        if not editor_bin.exists():
            print(f"ERROR: UnrealEditor binary not found at {editor_bin}", file=sys.stderr)
            return 2
        cmd = [
            str(editor_bin),
            str(Path(args.project).resolve()),
            "/Engine/Maps/Entry",
            "-game",
            "-metal",
            "-windowed",
            "-ResX=640",
            "-ResY=360",
            "-NoSound",
            "-NoSplash",
            "-MaxFPS=15",
            f"-OTProbeFrames={args.frames}",
            f"-OTProbeOut={out_dir}",
            f"-ABSLog={log_path}",
            "-ExecCmds=t.MaxFPS 15",
        ]

    env = os.environ.copy()
    env["DEVELOPER_DIR"] = "/Applications/Xcode.app/Contents/Developer"
    env["TOOLCHAINS"] = args.toolchain

    ok_mem, mem_info = check_memory_pressure_ok()
    print(f"[runner] start={time.strftime('%Y-%m-%d %H:%M:%S %Z')} mem={mem_info}")
    if not ok_mem:
        print(f"[runner] ABORT before launch: {mem_info}", file=sys.stderr)
        return 3

    t0 = time.monotonic()
    console_log_path = out_dir / "console.log"
    console_file = open(console_log_path, "w", encoding="utf-8")
    proc = subprocess.Popen(cmd, env=env, stdout=console_file, stderr=subprocess.STDOUT)
    stop_reason = None

    try:
        while True:
            ret = proc.poll()
            elapsed = time.monotonic() - t0
            if ret is not None:
                print(f"[runner] exited code={ret} elapsed={elapsed:.2f}s")
                break
            if elapsed > args.timeout:
                stop_reason = f"timeout>{args.timeout}s"
                break
            ok_mem, mem_info = check_memory_pressure_ok()
            if not ok_mem:
                stop_reason = f"memory_pressure:{mem_info}"
                break
            time.sleep(1.0)
    finally:
        if proc.poll() is None:
            print(f"[runner] STOPPING probe process: {stop_reason}", file=sys.stderr)
            proc.send_signal(signal.SIGTERM)
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()
                try:
                    proc.wait(timeout=10)
                except subprocess.TimeoutExpired:
                    print("[runner] WARN: process still exiting in kernel after SIGKILL", file=sys.stderr)
        console_file.close()

    if stop_reason:
        print(f"[runner] FAILED stop_reason={stop_reason}", file=sys.stderr)
        return 4

    summary = out_dir / "summary.txt"
    shot1 = out_dir / "shot1_frame30.png"
    shot2 = out_dir / "shot2_frame240.png"
    print(f"[runner] artifacts: summary={summary.exists()} shot1={shot1.exists()} shot2={shot2.exists()}")
    if summary.exists():
        print(summary.read_text(encoding="utf-8").strip())
    return 0 if (summary.exists() and shot1.exists() and shot2.exists()) else 5


if __name__ == "__main__":
    sys.exit(main())
