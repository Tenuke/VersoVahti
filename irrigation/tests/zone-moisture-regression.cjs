// Host arithmetic checks of the actual C++ function body, following the existing
// refactor regression approach. This is not native C++ execution or an ESP32 test.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const source = fs.readFileSync(path.join(__dirname, '..', 'zone_moisture.h'), 'utf8');
const Mode = { Average: 0, Driest: 1, Wettest: 2, WeightedAverage: 3 };
const match = /inline int calculateZoneMoisture\([^]*?\)\s*\{([^]*)\}\s*$/.exec(source);
assert.ok(match, 'Production calculation must be present');
const body = match[1].replace(/ZoneMoistureMode::/g, 'Mode.')
  .replace(/\bnullptr\b/g, 'null').replace(/\bint\s+(\w+)/g, 'let $1');
const compiled = new Function('values', 'count', 'mode', 'firstWeightPercent', 'Mode', body);
// All products/sums are <=10000 and exact in JS. The only division is returned;
// truncating the result reproduces C++ positive integer division.
const calculate = (values, count, mode, weight = 50) =>
  Math.trunc(compiled(values, count, mode, weight, Mode));
let checks = 0;
function equal(actual, expected) { assert.equal(actual, expected); ++checks; }

for (const mode of Object.values(Mode)) {
  for (let value = 0; value <= 100; ++value)
    equal(calculate([value], 1, mode), value);
  for (const count of [-1, 0, 3, 100]) equal(calculate([30, 60], count, mode), -1);
  equal(calculate(null, 1, mode), -1);
  for (const invalid of [-1, 101, -32768, 32767]) {
    equal(calculate([invalid], 1, mode), -1);
    equal(calculate([30, invalid], 2, mode), -1);
    equal(calculate([invalid, 60], 2, mode), -1);
  }
}
for (const mode of [-1, 4, 255]) equal(calculate([30, 60], 2, mode), -1);
for (const weight of [-1, 101, -32768, 32767]) {
  equal(calculate([30, 60], 2, Mode.WeightedAverage, weight), -1);
  equal(calculate([30], 1, Mode.WeightedAverage, weight), -1);
}
// Zero weight is an intentional endpoint, not permission to ignore a bad sensor.
equal(calculate([-1, 60], 2, Mode.WeightedAverage, 0), -1);
equal(calculate([30, -1], 2, Mode.WeightedAverage, 100), -1);
equal(calculate([30, 60], 2, Mode.WeightedAverage, 70), 39);
equal(calculate([30, 60], 2, Mode.Average), 45);
equal(calculate([30, 60], 2, Mode.Driest), 30);
equal(calculate([30, 60], 2, Mode.Wettest), 60);
equal(calculate([0, 1], 2, Mode.Average), 0);

for (let a = 0; a <= 100; ++a) {
  for (let b = 0; b <= 100; ++b) {
    const values = Object.freeze([a, b]);
    const low = Math.min(a, b), high = Math.max(a, b);
    equal(calculate(values, 2, Mode.Average), Math.floor((a + b) / 2));
    equal(calculate(values, 2, Mode.Driest), low);
    equal(calculate(values, 2, Mode.Wettest), high);
    equal(calculate(values, 2, Mode.WeightedAverage, 50), calculate(values, 2, Mode.Average));
    equal(calculate(values, 2, Mode.WeightedAverage, 0), b);
    equal(calculate(values, 2, Mode.WeightedAverage, 100), a);
    let previous = calculate(values, 2, Mode.WeightedAverage, 0);
    for (let weight = 0; weight <= 100; ++weight) {
      const result = calculate(values, 2, Mode.WeightedAverage, weight);
      assert.ok(result >= low && result <= high, 'Weighted result stays within readings'); ++checks;
      equal(result, calculate([b, a], 2, Mode.WeightedAverage, 100 - weight));
      assert.ok(a >= b ? result >= previous : result <= previous, 'Weight moves toward first sensor'); ++checks;
      previous = result;
    }
    equal(values[0], a); equal(values[1], b);
  }
}
console.log(`PASS zone moisture: ${checks} arithmetic checks (translated production C++, not native/device tests)`);
