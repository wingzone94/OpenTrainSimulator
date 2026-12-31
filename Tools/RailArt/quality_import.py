"""Convert non-PhotoFleet study meshes for two-state CPU comparisons."""

import sys, json
from pathlib import Path
from PIL import Image
import numpy as np

root = Path(sys.argv[1])
tex = np.asarray(Image.open("Art/Textures/Fleet_BC.png").convert("RGB"))
for new in sorted((root / "bakenew").glob("*.npz")):
    name = new.stem.removesuffix("_L0")
    old = root.parent / "bake" / new.name
    if "--new-only" in sys.argv:
        stages = [("final", new)]
    elif not old.exists():
        continue
    else:
        stages = [("base", old), ("final", new)]
    for stage, path in stages:
        with np.load(path) as d:
            if "rgb" in d:
                rgb = d["rgb"]
            else:
                x, y = (d["uv"] * np.array(tex.shape[1::-1])).astype(int).T
                rgb = tex[(-1 - y) % len(tex), x % tex.shape[1]].astype("f")
                rgb[d["glass"].repeat(3)] = [64, 97, 113]
            mesh = np.column_stack(
                (d["p"], d["n"], rgb * np.sqrt(d["ao"][:, :3]))
            ).astype("f")
            assert np.isfinite(mesh).all()
            dest = root / stage / (name + ".bin")
            mesh.tofile(dest)
            Path(str(dest) + ".json").write_text(json.dumps({"body": len(mesh) // 3}))
    print(name)
