"""Draft FBX via the existing exporter. No UE imports or shared manifest edits."""

import sys, subprocess, json, tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import bpy, mesh, regional

args = sys.argv[sys.argv.index("--") + 1 :]
out = Path(args[0]).resolve()
out.mkdir(parents=True, exist_ok=True)
assert out != mesh.OUT.resolve()
regional.OUT = out
src = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(dir=out) as temp:
    root = Path(temp)
    names = [s for s in args[1:] if not (out / (s + ".json")).exists()]
    if not names:
        print("Already exported")
    subprocess.run(
        [
            "node",
            str(src / "quality_stream.cjs"),
            str(src / "PhotoFleet"),
            temp,
            "--fbx",
            *names,
        ],
        check=True,
    )
    palette = json.loads((root / "palette.json").read_text())
    for name in names:
        mesh.setup()
        for node in bpy.data.materials["Body"].node_tree.nodes:
            if node.type == "TEX_IMAGE":
                t = (
                    out.parent
                    / "Textures"
                    / Path(node.image.filepath).name.replace("Fleet_", "Regional_")
                )
                node.image = bpy.data.images.load(str(t), check_existing=True)
                if not t.stem.endswith("_BC"):
                    node.image.colorspace_settings.name = "Non-Color"
        collection = bpy.context.scene.collection
        records = []
        for lod in range(3):
            label = f"{name}_L{lod}"
            raw = root / (label + ".f32")
            rec = {"count": raw.stat().st_size // 132}
            regional.build(root, label, lod, list(palette), collection, rec)
            records.append(rec)
        (out / (name + ".json")).write_text(json.dumps(records))
