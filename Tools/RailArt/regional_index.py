"""Keep partial RailArt exports local to their own fleet keys."""
from pathlib import Path
import json
import os


def merge_partial(previous, batch):
    if previous['palette'] != batch['palette']:
        raise ValueError('A new palette requires a full export')
    updated = dict(previous)
    updated['meshes'] = {**previous['meshes'], **batch['meshes']}
    stock = previous['stock'].copy()
    for key, spec in batch['stock'].items():
        prefixes = ('Meet'+key+'_', 'RSO_'+key+'_', 'RSO_B3'+key+'_')
        if any(mesh.startswith(prefixes) for mesh in batch['meshes']):
            stock[key] = spec
    updated['stock'] = stock
    return updated


def write_index(archive, data):
    temp = Path(str(archive)+'.'+str(os.getpid())+'.tmp')
    try:
        temp.write_text(json.dumps(data, indent=2, ensure_ascii=False)+'\n', encoding='utf8')
        os.replace(temp, archive)
    finally:
        temp.unlink(missing_ok=True)
