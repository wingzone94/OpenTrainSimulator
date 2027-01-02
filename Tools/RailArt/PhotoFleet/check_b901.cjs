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
// The E231-0 and the 209-500 share the front measured in e209.js.
assert.equal(localShapes.S231.front, 'e209');
assert.equal(localShapes.S2319.guard.bar, .565);
assert.deepEqual(localShapes.S2319.doors, localShapes.S231.doors);
for (const id of ['S231', 'S2319', 'S2095', 'K2095', 'J231']) {
  const stock = localShapes[id];
  const mesh = buildMesh('RSO_B3' + id + '_End', 0);
  const strip = mesh.faces.filter(f => f[4] === 'front-livery');
  const has = c => strip.some(f => (typeof c === 'string' ? paintB3(c) : c).every((v, i) => Math.abs(f[1][6+i]-v) < 1e-5));
  if (stock.faceBelt) for (const [,, c] of stock.faceBelt) assert(has(c), id);
  else assert(has(stock.canary === true ? 'f6cf1f' : stock.canary), id);
  assert(!has('ee7f2a') && !has('1f9a5c'), id);
  console.log('PASS', id, strip.length);
}
