"""Generate UE-independent dimension table for the same FBX revision as stock.json."""
from pathlib import Path
import json
base=Path(__file__).resolve().parent
stock=json.loads((base/'stock.json').read_text())
def number(n):
    return str(float(n))+'f'
def emit():
    yield '// Generated from Tools/RailArt/stock.json by emit_stock.py. Metres.'
    yield 'inline constexpr CarGeometry kGeometry[3][4] = {'
    for series in ('113','E217','E235'):
        d=stock[series]
        yield '    { // '+series
        for role in ('cabDoors','ordinaryDoors','green4','green5'):
            car=d[role] if role.startswith('green') else d
            doors=car['doors'] if 'doors' in car else car[role]
            vals=[number(car['pitch']),number(car['width']/2),number(car['leaf']),number(car['bogies']),str(len(doors))]
            yield '        {'+', '.join(vals)+', {'+', '.join(map(number,doors))+'}},'
        yield '    },'
    yield '};'
if __name__=='__main__':
    (base.parents[1]/'Source/OTGame/Private/Drive/StockData.inl').write_text('\n'.join(emit())+'\n')

