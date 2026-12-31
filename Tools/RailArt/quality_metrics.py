"""Independently validate caches and compare pixels. Never infer visual approval."""

from pathlib import Path
import numpy as np
from PIL import Image
import json, sys

base = Path(sys.argv[1])
results = {}
for path in sorted((base / "bake").glob("*.npz")):
    name = path.stem
    with np.load(path) as d:
        p, n, ao, final, uv, glass, f = [
            d[k] for k in ("p", "n", "ao", "final", "uv", "glass", "f")
        ]
        assert all(np.isfinite(x).all() for x in [p, n, ao, final, uv, f])
        assert len(p) == len(glass) * 3 and len(p) > 0
        assert np.array_equal(ao[:, 3], final[:, 3])
        mask = glass.repeat(3)
        assert np.array_equal(ao[mask], final[mask])
        assert (final <= ao + 1e-6).all()
        assert (base / "bake" / (name + ".blend")).stat().st_size > 0
        panel = np.asarray(Image.open(base / "views" / (name + ".png")))
        rows = panel.reshape(-1, 253, 1344, 3)[:, 21:]
        a, b, c = np.split(rows, 3, axis=2)
        diff = lambda l, r: int(np.count_nonzero(np.any(l != r, axis=3)))
        results[name] = dict(
            triangles=len(p) // 3,
            bounds_mm=np.rint(np.ptp(p, axis=0) * 1000).astype(int).tolist(),
            uv=bool(np.ptp(uv, axis=0).min() > 0),
            normal_errors=int((np.abs(np.linalg.norm(n, axis=1) - 1) > 0.01).sum()),
            changed_corners=int((ao != final).any(1).sum()),
            pixels=[diff(a, b), diff(b, c), diff(a, c)],
            views=len(rows),
        )
(base / "metrics.json").write_text(json.dumps(results, indent=1))
