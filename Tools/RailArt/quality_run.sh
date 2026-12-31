#!/usr/bin/env bash
# Run at repository root. Use an empty directory outside the worktree.
set -euo pipefail
root=$(realpath -m "${1:?output path}")
mkdir -p "$root"/{bake,views,snapshot}
export OPENBLAS_NUM_THREADS=1
src=Tools/RailArt
g++ -std=c++17 -O3 -shared -fPIC "$src/audit_raster.cpp" -o "$root/draw.so"
g++ -std=c++17 -ISource/OTCore/Public -ISource/OTGame/Private/Drive "$src/quality_consists.cpp" -o "$root/consists"
"$root/consists" > "$root/cars.tsv"
python3 "$src/quality_roster.py" "$root/cars.tsv" "$root/roster.json"
# Pin the audited file list. New models must enter the next inventory separately.
python3 - <<'PY' > "$root/files"
import json
from pathlib import Path
for model in json.loads(Path('docs/VEHICLE_MODEL_PROGRESS.json').read_text())['modules']:
    if not model.startswith('Od3000_'):
        path=Path('Art/Export')/(model+'.fbx')
        if not path.is_file():raise SystemExit('Missing '+str(path))
        print(path)
PY
xargs -P 2 -n 14 blender -b -t 1 --python-exit-code 1 -P "$src/quality_bake.py" -- "$root/bake" < "$root/files"
blender -b -t 1 --python-exit-code 1 -P "$src/quality_od.py" -- "$root/bake"
find "$root/bake" -name '*.npz' -print0 | xargs -0 -P 2 -n 12 python3 "$src/quality_views.py" "$root/draw.so" "$root/views"
python3 "$src/quality_metrics.py" "$root"
python3 "$src/quality_gallery.py" "$root"
python3 "$src/quality_checkpoint.py" "$root" "$root/snapshot"
