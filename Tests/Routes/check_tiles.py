"""Verify physical tile identity, branch reuse and continuity in the shipped trial graph."""
from pathlib import Path
import json
from math import ceil

data = Path(__file__).resolve().parents[2] / 'Data'
network = json.loads((data/'Routes/yokosuka_sobu_network.json').read_text(encoding='utf-8'))
sample = json.loads((data/'Slice/kurihama_zushi_slice.json').read_text(encoding='utf-8'))
tiles = {t['id']:t for t in network['tiles']}
edges = {e['id']:e for e in network['edges']}
common = {(e['from'],e['to'],e['lengthM']):e['tileIds'] for e in sample['edges']}
assets = {t['id']:t['assetId'] for t in sample['tiles']}
used = set()
for edge in edges.values():
    end = edge['lengthM']
    shared = common.get((edge['from'],edge['to'],end))
    if len(edge['tileIds']) != ceil(end / 500):
        raise SystemExit('Incorrect tile count for ' + edge['id'])
    for i, tid in enumerate(edge['tileIds']):
        tile = tiles[tid]
        if tid in used or tile['startM'] != i*500 or tile['endM'] != min(end,(i+1)*500):
            raise SystemExit('Duplicate or discontinuous tile: '+tid)
        if shared and tile.get('assetId') != assets[shared[i]]:
            raise SystemExit('Lost shared asset reference: '+tid)
        used.add(tid)
if len(used)!=len(network['tiles']) or used!=set(tiles):
    raise SystemExit('Unused or duplicate tiles')
routed = {edge for path in network['paths'] for edge in path['edgeIds']}
if routed!=set(edges):
    raise SystemExit('Missing or unreferenced edge')
print(len(used),'unique tiles;',len(edges),'edges;',len(network['paths']),'paths;',
      sum('assetId' in t for t in tiles.values()),'logical asset references')
