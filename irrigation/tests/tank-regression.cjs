const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { body, compile, pumpApiEnvironment } = require('./refactor-regression.cjs');
const read = name => fs.readFileSync(path.join(__dirname, '..', name), 'utf8');
const ino = read('irrigation.ino');
const update = compile(body(read('tank_monitor.h'), 'update')
  .replace(/uint32_t\(now - since\)/, '((now - since) >>> 0)')
  .replace(/(300000|30000)U/g, '$1'), ['enabled', 'low', 'now']);
const tank = { tracking: false, lastLow: false, since: 0, level: 0, TANK_CHECKING: 0, TANK_ENOUGH: 1, TANK_LOW: 2 };
for (const [enabled, low, now, level] of [
  [false, true, 0, 0], [true, true, 10, 0], [true, true, 300009, 0],
  [true, false, 300010, 0], [true, false, 330010, 1],
  [true, true, 400000, 1], [true, true, 700000, 2],
  [true, false, 710000, 2], [true, true, 735000, 2],
  [true, false, 740000, 2], [true, false, 770000, 1],
  [false, true, 780000, 0], [true, true, 0xfffffff0, 0],
  [true, true, (0xfffffff0 + 300000) >>> 0, 2]
]) {
  update(tank, enabled, low, now);
  assert.equal(tank.level, level);
}
const blocks = compile(body(ino, 'tankBlocksAutomatic'), []);
const enforce = compile(body(ino, 'enforceTankLevel'), []);
for (const [state, enabled, stop, level, expected] of [
  ['WATERING', true, true, 2, 'COOLDOWN'],
  ['MANUAL', true, true, 2, 'MANUAL'],
  ['CHECK', true, true, 2, 'IDLE'],
  ['WATERING', true, false, 2, 'WATERING'],
  ['WATERING', false, true, 2, 'WATERING'],
  ['WATERING', true, true, 1, 'WATERING']
]) {
  const env = pumpApiEnvironment({ state, tankEnabled: enabled, tankStopAuto: stop,
    tankMonitor: { level }, TANK_LOW: 2, CHECK: 'CHECK', pumpRunning: [true, false, false, false] });
  env.tankBlocksAutomatic = () => blocks(env);
  let reason;
  env.recordIrrigationStop = value => { reason = value; };
  enforce(env);
  assert.equal(env.state, expected);
  if (expected === 'COOLDOWN') {
    assert.equal(env.anyPumpRunning(), false);
    assert.equal(reason, 'tank_low');
  }
}
console.log('PASS: tank timing, restart of confirmation, clock wrap and automatic-only interruption.');
