"""Generate the playable revision. Keep the previous bundle byte-identical for replay."""
import argparse
from copy import deepcopy
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2] / 'Data/Routes'
# All times are simulation offsets, not operating data. The abbreviated distance
# axis stays compatible with the prototype scenery, speed bands and camera marks.
# Kurihama to Tokyo in order, (arrival, departure) in seconds after Kurihama.
TIMES = [
    (0, 0), (270, 300), (565, 600), (750, 780), (990, 1020),
    (1215, 1515), (1785, 1815), (1995, 2025), (2340, 2400),
    (2640, 2670), (2850, 2880), (3120, 3150), (3300, 3360),
    (3810, 3840), (4020, 4050), (4290, 4320), (4530, 4590),
    (4860, 4890), (5040, 5160)
]
SPLITS = {
    'e_07': [(1710, 'kita_kamakura', '北鎌倉')],
    'e_08': [(1570, 'totsuka', '戸塚'), (3010, 'higashi_totsuka', '東戸塚'),
             (4620, 'hodogaya', '保土ケ谷')],
    'e_09': [(3750, 'shin_kawasaki', '新川崎'), (4960, 'musashi_kosugi', '武蔵小杉'),
             (6550, 'nishi_oi', '西大井')],
    'e_10': [(3140, 'shimbashi', '新橋')]
}


def divide(data):
    original = {t['id']: t for t in data['tiles']}
    expansion, edges, tiles = {}, [], []
    for e in data['edges']:
        eid = e['id']
        if eid not in SPLITS:
            tiles.extend(original[k] for k in e['tileIds'])
            edges.append(e)
            expansion[eid] = [eid]
            continue
        expansion[eid] = []
        left, station = 0, e['from']
        for i, (right, dest, name) in enumerate(SPLITS[eid] + [(e['lengthM'], e['to'], '')]):
            if name:
                data['nodes'].append(dict(id=dest, name=name, kind='station'))
            part = eid + chr(ord('a') + i)
            expansion[eid].append(part)
            ids = []
            # Intersect existing half-open ranges. Never stretch an asset or move
            # a tunnel portal to a local 500 m grid at a newly inserted station.
            for key in e['tileIds']:
                tile = original[key]
                a, b = max(left, tile['startM']), min(right, tile['endM'])
                if b > a:
                    ids.append(f'tile_{part}_{len(ids):03d}')
                    tiles.append(dict(tile, id=ids[-1], startM=a-left, endM=b-left))
            edges.append(dict(e, id=part, geometryId='g'+part[1:], tileIds=ids,
                              **{'from': station, 'to': dest, 'lengthM': right-left}))
            left, station = right, dest
    data.update(edges=edges, tiles=tiles)
    for path in data['paths']:
        path['edgeIds'] = [k for e in path['edgeIds'] for k in expansion[e]]
    return {e['id']: e for e in edges}


def make():
    data = json.loads((ROOT/'yokosuka_sobu_network.json').read_text(encoding='utf8'))
    edges = divide(data)
    common = data['paths'][0]['edgeIds'][:len(TIMES)-1]
    assert all(p['edgeIds'][:len(common)] == common for p in data['paths'])
    nodes = ['kurihama'] + [edges[key]['to'] for key in common]
    assert nodes[8] == 'ofuna' and nodes[-1] == 'tokyo'
    local = [dict(vertex=i, nodeId=n, arrS=a, depS=d)
             for i, (n, (a, d)) in enumerate(zip(nodes, TIMES))]
    cut = deepcopy(data['services'][0]['events'][0])
    assert cut['kind'] == 'AutoCut'
    cut['callIndex'] = nodes.index('taura')
    for i, service in enumerate(data['services']):
        old = service['calls']
        delta = TIMES[-1][1] - next(c['depS'] for c in old if c['nodeId'] == 'tokyo')
        calls = deepcopy(local) + [dict(c, vertex=c['vertex']+8,
                                      arrS=c['arrS']+delta, depS=c['depS']+delta)
                                  for c in old if c['vertex'] > 10]
        order = [c['nodeId'] for c in calls]
        for ev in service['events']:
            ev['callIndex'] = order.index(old[ev['callIndex']]['nodeId'])
        if not any(e['kind'] == 'AutoCut' for e in service['events']):
            service['events'].insert(0, dict(cut, id=f'taura_cut_local_{i}'))
        service.update(id=service['id']+'_local', calls=calls)
    data['paths'].append(dict(id='p_ofuna', edgeIds=common[:8]))
    stops = local[:9]
    stops[-1]['depS'] = stops[-1]['arrS']
    data['services'].append(dict(
        id='svc_ofuna_e235', pathId='p_ofuna', formationId='f_e235_11', seed=108,
        era='fictional_mixed_era', serviceClass='local_yokosuka',
        calls=stops, events=[dict(cut, id='taura_cut_ofuna')],
        speedBands=[dict(startM=0, endM=12000, limitMps=25.0),
                    dict(startM=12000, endM=19500, limitMps=27.78, noticeM=11500)]))
    return data


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    options = parser.parse_args()
    out = ROOT/'yokosuka_local.json'
    bundle = make()
    raw = (json.dumps(bundle, ensure_ascii=False, indent=2)+'\n').encode('utf8')
    if options.check:
        if raw != out.read_bytes():
            raise SystemExit('regenerate '+out.name)
    else:
        out.write_bytes(raw)
    print(' '.join(f'{k}={len(bundle[k])}' for k in ('nodes','edges','tiles','paths','services')))
