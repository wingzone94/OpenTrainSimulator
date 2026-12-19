"""Single-thread CPU preview using the same mac_guard as the build."""
import argparse
import os
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "Tests/Probe"))
from mac_guard import guarded


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--target", choices=("113", "E217", "E235"), required=True)
    p.add_argument("--role", choices=("Front", "Green4", "Green5", "Coach"), default="Front")
    p.add_argument("--shot", choices=("left","right","rim","sign","blind","angle", "front", "side", "cab", "rear", "reference"), nargs="+", required=True)
    p.add_argument("--out", type=Path, required=True)
    p.add_argument("--width", type=int, default=1280, choices=range(640, 1921, 160))
    p.add_argument("--samples", type=int, choices=range(1, 17), default=4)
    p.add_argument("--blender", default="/Applications/Blender.app/Contents/MacOS/Blender")
    a = p.parse_args()
    if a.role != "Front" and set(a.shot) & {"cab", "rear", "reference", "sign", "blind"}:
        p.error("cab and rear require Front")
    if len(set(a.shot)) != len(a.shot):
        p.error("duplicate shot")
    dest = a.out.resolve()
    dest.mkdir(exist_ok=True, parents=True)
    images = [dest / f"{a.target}_{a.role}_{shot}.png" for shot in a.shot]
    for path in images:
        if path.exists():
            p.error(f"choose a new shot or output folder to preserve {path}")
    monitor = Path(tempfile.mkdtemp(prefix="OT-studio-"))
    print("Monitor", monitor, flush=True)
    env = dict(os.environ, OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1",
               VECLIB_MAXIMUM_THREADS="1", OIDN_NUM_THREADS="1", PYTHONDONTWRITEBYTECODE="1")
    cmd = [a.blender, "-b", "-t", "1", "--factory-startup", "--python-exit-code", "1",
           "--python", str(Path(__file__).resolve().with_name("studio.py")), "--",
           a.target, a.role, str(dest), str(a.width), str(a.samples), *a.shot]
    rc = guarded(cmd, env, monitor, 40 + 185 * len(a.shot))
    print((monitor / "console.log").read_text(errors="replace")[-1350:])
    if not rc:
        for path in images:
            with path.open("rb") as fh:
                assert fh.read(8) == b"\x89PNG\r\n\x1a\n", str(path)
            print(path)
    return rc


if __name__ == "__main__":
    sys.exit(main())
