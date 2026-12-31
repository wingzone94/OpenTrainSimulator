"""Run in a fresh background Blender process. Save outside Data/Od3000."""
import bpy
import json
from pathlib import Path
import sys

dest = Path(sys.argv[sys.argv.index('--')+1]).resolve()
dest.mkdir(parents=True, exist_ok=False)
source = Path(__file__).resolve().parent
if not bpy.app.background or bpy.data.filepath:
    raise RuntimeError("Use a new, background --factory-startup session")
bpy.ops.wm.read_factory_settings(use_empty=True)
for step in range(1, 9):
    script, = source.glob(f'{step:02d}_*.py')
    if step == 8:
        bpy.ops.wm.save_as_mainfile(filepath=str(dest/'3268.blend'), compress=True)
    scope = {'__file__':str(script), '__name__':'__main__'}
    exec(compile(script.read_text(), str(script), 'exec'), scope)
(dest/'palette.json').write_text(json.dumps(scope['palette'], ensure_ascii=False))
if not (dest/'whole.obj').stat().st_size:
    raise RuntimeError("No OBJ data")
