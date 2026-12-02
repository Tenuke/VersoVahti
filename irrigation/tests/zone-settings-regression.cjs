// Executes the real header's function bodies with the same narrow C++ -> JS
// technique as refactor-regression. Not native C++ execution or a device test.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const source = fs.readFileSync(path.join(__dirname, '..', 'zone_settings.h'), 'utf8');
const IrrigationMode = {Shared: 0, PerZone: 1};
const ZoneMoistureMode = {Average: 0, Driest: 1, Wettest: 2, WeightedAverage: 3};
const ZoneSensorFailure = {Block: 0, UseHealthySensor: 1};
const blank = () => ({mode: 0, zones: Array.from({length: 4}, () => ({name: Array(33).fill('\0'), sensorIds: [0, 0]}))});
function compile(name, params) {
  const start = source.indexOf('{', source.indexOf('inline bool ' + name + '('));
  let end = start + 1, depth = 1;
  for (; depth; ++end) { if (source[end] === '{') ++depth; if (source[end] === '}') --depth; }
  const body = source.slice(start + 1, end - 1)
    .replace(/\bZoneSettings candidate = \{\};/, 'let candidate = blank();')
    .replace(/const char\* names\[\] = \{([^}]+)\};/, 'const names = [$1];')
    .replace(/(?:const )?ZoneConfig& (\w+) =/g, 'const $1 =')
    .replace(/\b(?:int|bool) (\w+) =/g, 'let $1 =')
    .replace(/(IrrigationMode|ZoneMoistureMode|ZoneSensorFailure)::/g, '$1.')
    .replace(/settings = candidate;/, 'Object.assign(settings, candidate);');
  return new Function(...params, 'IrrigationMode', 'ZoneMoistureMode', 'ZoneSensorFailure', 'blank', 'validZoneConfig', 'validZoneSettings', body);
}
const local = compile('validZoneConfig', ['zone']);
const all = compile('validZoneSettings', ['settings']);
const init = compile('initializeZoneSettings', ['settings', 'activeCount', 'threshold', 'target', 'cooldownSeconds']);
const dependencies = () => [IrrigationMode, ZoneMoistureMode, ZoneSensorFailure, blank, validLocal, validAll];
const validLocal = zone => local(zone, ...dependencies());
const validAll = settings => all(settings, ...dependencies());
const initialize = (settings, count = 4, threshold = 35, target = 55, cooldown = 600) =>
  init(settings, count, threshold, target, cooldown, ...dependencies());
let checks = 0;
function check(value, message) { assert.ok(value, message); ++checks; }
function defaults(count = 4) { const settings = blank(); check(initialize(settings, count), 'initialize'); return settings; }
function rejects(mutate) { const s = defaults(); mutate(s); check(!validAll(s), 'reject invalid settings'); }
for (let count = 1; count <= 4; ++count) {
  const s = defaults(count);
  check(s.mode === IrrigationMode.Shared, 'keep shared mode');
  s.mode = IrrigationMode.PerZone;
  check(validAll(s), '1..4 active zones');
  for (let i = 0; i < 4; ++i) {
    const z = s.zones[i];
    check(z.name.slice(0, 10).join('') === `Laatikko ${i + 1}`, 'default name');
    check(z.pumpId === i && z.sensorIds[0] === i * 2 && z.sensorIds[1] === i * 2 + 1, 'default assignment');
    check(z.enabled === (i < count), 'active zone count');
    check(z.threshold === 35 && z.target === 55 && z.cooldownSeconds === 600, 'copy current settings');
    check(z.firstWeightPercent === 50 && z.sensorFailure === ZoneSensorFailure.Block, 'safe initial policy');
  }
}
for (const mode of Object.values(ZoneMoistureMode)) {
  for (const failure of Object.values(ZoneSensorFailure)) {
    const s = defaults(); const z = s.zones[0];
    z.moistureMode = mode; z.sensorFailure = failure; z.sensorCount = 1; z.sensorIds[1] = -1;
    check(validAll(s), 'one sensor, each calculation/failure mode');
  }
}
for (const weight of [0, 50, 100]) { const s = defaults(); s.zones[0].firstWeightPercent = weight; check(validAll(s), 'weight boundary'); }
for (const cooldown of [1, 86400]) { const s = defaults(); s.zones[0].cooldownSeconds = cooldown; check(validAll(s), 'cooldown boundary'); }
for (const [field, values] of Object.entries({pumpId: [-1, 4], sensorCount: [0, 3], firstWeightPercent: [-1, 101], threshold: [-1, 55, 101], target: [-1, 35, 101], cooldownSeconds: [0, 86401], moistureMode: [-1, 4], sensorFailure: [-1, 2]}))
  for (const value of values) rejects(s => { s.zones[0][field] = value; });
rejects(s => { s.mode = 2; });
rejects(s => { s.zones[0].name.fill('x'); });
rejects(s => { s.zones[0].name.fill('\0'); });
rejects(s => { s.zones[0].sensorIds[0] = -1; });
rejects(s => { s.zones[0].sensorIds[1] = 8; });
rejects(s => { s.zones[0].sensorIds[1] = 0; });
rejects(s => { s.zones[0].sensorCount = 1; });
rejects(s => { s.zones[1].pumpId = 0; });
for (const a of [0, 1]) for (const b of [0, 1]) rejects(s => { s.zones[1].sensorIds[b] = s.zones[0].sensorIds[a]; });
const inactive = defaults(1); inactive.zones[1].pumpId = 0; inactive.zones[1].sensorIds = [0, 1];
check(validAll(inactive), 'inactive draft does not reserve devices');
inactive.zones[1].enabled = true; check(!validAll(inactive), 'reactivation validates conflicts');
const none = defaults(); none.zones.forEach(z => { z.enabled = false; });
check(validAll(none), 'shared mode permits no active zones'); none.mode = IrrigationMode.PerZone;
check(!validAll(none), 'zone mode requires an active zone');
const custom = defaults(); [custom.zones[0].pumpId, custom.zones[3].pumpId] = [3, 0];
[custom.zones[0].sensorIds, custom.zones[3].sensorIds] = [[6, 7], [0, 1]];
check(validAll(custom), 'custom assignments');
const snapshot = structuredClone(custom); validAll(custom);
assert.deepEqual(custom, snapshot); ++checks;
for (const args of [[0, 35, 55, 600], [5, 35, 55, 600], [4, 60, 50, 600], [4, 35, 55, 0]]) {
  check(!initialize(custom, ...args), 'invalid initialization'); assert.deepEqual(custom, snapshot); ++checks;
}
const copied = blank(); check(initialize(copied, 2, 20, 80, 1234), 'custom source values');
check(copied.zones.every(z => z.threshold === 20 && z.target === 80 && z.cooldownSeconds === 1234), 'no hardcoded defaults');
console.log(`PASS zone settings: ${checks} host checks (translated C++, not native/device tests)`);
