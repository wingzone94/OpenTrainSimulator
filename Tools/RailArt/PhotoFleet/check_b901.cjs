// Run with node. Use the same assembly order as export.cjs.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const src = require('./order.json').map(
  file => fs.readFileSync(path.join(__dirname, file + '.js'), 'utf8')
).join('\n');
const {localShapes, buildMesh, paintB3} = new Function(
  src + '\nreturn {localShapes, buildMesh, paintB3};'
)();
assert.equal(localShapes.S231.guard.bar, .373);
assert.equal(localShapes.S2319.guard.bar, .565);
assert.deepEqual(localShapes.S2319.doors, localShapes.S231.doors);
for (const id of ['S231', 'S2319', 'S2095', 'K2095', 'J231']) {
  const stock = localShapes[id];
  const mesh = buildMesh('RSO_B3' + id + '_End', 0);
  const strip = mesh.faces.filter(f => f[4] === 'front-livery');
  const has = hex => strip.some(f => paintB3(hex).every((c, i) => Math.abs(f[1][6+i]-c) < 1e-5));
  assert(has(stock.canary === true ? 'f6cf1f' : stock.canary), id);
  if (stock.lime) assert(has(stock.lime));
  assert(!has('ee7f2a') && !has('1f9a5c'), id);
  console.log('PASS', id, strip.length);
}
