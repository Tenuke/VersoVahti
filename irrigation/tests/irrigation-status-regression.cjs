// Production diagnostic and control bodies with a virtual clock/JSON adapter.
// Does not emulate ESP32 timing, hardware or FreeRTOS.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { body, compile, pumpApiEnvironment } = require('./refactor-regression.cjs');
const source = fs.readFileSync(path.join(__dirname, '..', 'irrigation.ino'), 'utf8');
const api = fs.readFileSync(path.join(__dirname, '..', 'web_api.h'), 'utf8');
const status = compile(body(api, 'webIrrigationStatus')
  .replace(/const char\* reason/g, 'let reason')
  .replace(/cJSON\* (\w+)/g, 'let $1')
  .replace(/now - (\w+)/g, '((now - $1) >>> 0)'), ['result']);
function environment(seed = {}) {
  const env = pumpApiEnvironment({ state: 'IDLE', lastCheckTime: 100,
    cooldownStartTime: 0, lastAutomaticCheckFailed: false,
    lastIrrigationStopReason: null, lastIrrigationStopMs: 0, ...seed });
  let now = 200;
  env.clock = value => { now = value; };
  env.millis = () => now >>> 0;
  env.esp_timer_get_time = () => now * 1000;
  env.cJSON_AddObjectToObject = (object, key) => object[key] = {};
  env.cJSON_AddStringToObject = env.cJSON_AddNumberToObject = (object, key, value) => object[key] = value;
  env.cJSON_AddNullToObject = (object, key) => object[key] = null;
  env.sharedCooldownRemaining = now => { const elapsed=(now-env.cooldownStartTime)>>>0; return elapsed<env.cooldownTime ? env.cooldownTime-elapsed:0; };
  env.dryReadingsRequired = 3;
  env.IDLE = 'IDLE'; env.CHECK = 'CHECK';
  env.lastMoistureSampleTime = 0;
  env.startWatering = () => { env.pumpRunning = [...env.pumpEnabled]; env.state = 'WATERING'; };
  for (const [name, parameters] of [['recordIrrigationStop', ['reason']], ['stopWatering', []],
    ['stopManualWatering', []], ['stopManualPump', ['id']], ['checkPumpTime', []], ['updateSystem', ['now']]]) {
    const fn = compile(body(source, name), parameters);
    env[name] = (...args) => fn(env, ...args);
  }
  return env;
}
let checks = 0;
function snapshot(env) { const result = {}; status(env, result); return result.irrigation; }
for (const [seed, reason] of [
  [{ configLoadFailed: true }, 'config_error'],
  [{ state: 'WATERING' }, 'automatic_watering'], [{ state: 'MANUAL' }, 'manual_watering'],
  [{ sensorEnabled: Array(8).fill(false) }, 'no_sensors'],
  [{ pumpEnabled: Array(4).fill(false) }, 'no_pumps'],
  [{ state: 'COOLDOWN' }, 'cooldown'], [{ historyClear: true }, 'history_maintenance'],
  [{ historyFormat: true }, 'history_maintenance'], [{ state: 'CHECK', dryReadingCounter: 0 }, 'checking'],
  [{ state: 'CHECK', dryReadingCounter: 2 }, 'confirming_dry'],
  [{ hasScheduledMeasurement: false }, 'check_due'],
  [{ lastAutomaticCheckFailed: true }, 'waiting_after_sensor_error'], [{}, 'waiting_check']
]) {
  const env = environment(seed), before = [env.state, [...env.pumpRunning], env.pumpStartTime];
  assert.equal(snapshot(env).reason, reason);
  assert.deepEqual([env.state, env.pumpRunning, env.pumpStartTime], before, 'Snapshot must not control pumps');
  checks++;
}
{
  const env = environment({ state: 'CHECK' }); env.sensorPowerReady = () => false;
  assert.equal(snapshot(env).reason, 'sensor_settling'); checks++;
}
{
  const env = environment({ checkInterval: 1000, lastCheckTime: 0xfffffff0 }); env.clock(0x100000010);
  assert.equal(snapshot(env).wait_remaining_ms, 968);
  env.clock(0x100000010 + 968); assert.equal(snapshot(env).reason, 'check_due'); checks++;
  env.state = 'COOLDOWN'; env.cooldownStartTime = 0xfffffff0; env.cooldownTime = 1000;
  assert.equal(snapshot(env).wait_remaining_ms, 0); checks++;
}
for (const state of ['WATERING', 'MANUAL']) {
  const env = environment({ state, pumpRunning: [true, false, false, false], pumpStartTime: 0, maxPumpTime: 200 });
  env.checkPumpTime(); assert.equal(snapshot(env).last_stop.reason, 'max_time');
  const stoppedAt = env.lastIrrigationStopMs;
  env.clock(300); env.controlAllPumps(false);
  assert.equal(env.lastIrrigationStopMs, stoppedAt, 'Repeated stop must preserve original event'); checks++;
}
{
  const env = environment({ state: 'MANUAL', pumpRunning: [true, true, false, false] });
  assert.equal(snapshot(env).last_stop, null);
  env.stopManualPump(0); assert.equal(snapshot(env).last_stop, null, 'Partial stop does not end the session');
  env.stopManualPump(1); assert.equal(snapshot(env).last_stop.reason, 'command');
  env.clock(0x200000000 + 200); assert.equal(snapshot(env).last_stop.age_ms, 0x200000000); checks++;
}
{
  const env = environment({ state: 'MANUAL', pumpRunning: [true, false, false, false] });
  const apply = compile(body(source, 'applySetting'), ['key', 'value']);
  assert.equal(apply(env, 'pump0', 0), '');
  assert.equal(snapshot(env).last_stop.reason, 'pump_disabled'); checks++;
}
for (const [moisture, expected] of [[60, 'target_reached'], [-1, 'sensor_error']]) {
  const env = environment({ state: 'WATERING', pumpRunning: [true, false, false, false] });
  env.clock(2000); env.readGlobalMoisture = () => moisture; env.updateSystem(2000);
  assert.equal(snapshot(env).last_stop.reason, expected); assert.equal(env.pumpRunning.some(Boolean), false); checks++;
}
{
  const env = environment({ state: 'CHECK', dryReadingCounter: 0 }); env.readGlobalMoisture = () => -1;
  env.updateSystem(200); assert.equal(snapshot(env).reason, 'waiting_after_sensor_error');
  env.clock(400); env.state = 'CHECK'; env.readGlobalMoisture = () => 60; env.updateSystem(400);
  assert.equal(snapshot(env).reason, 'waiting_check'); checks++;
}
{
  const env = environment({ state: 'WATERING', pumpRunning: [true, false, false, false], configLoadFailed: true });
  env.updateSystem(200); assert.equal(snapshot(env).last_stop.reason, 'config_error'); checks++;
}
{
  const env = environment({ state: 'WATERING', pumpRunning: [true, false, false, false], sensorEnabled: Array(8).fill(false) });
  env.updateSystem(200); assert.equal(snapshot(env).last_stop.reason, 'no_sensors'); checks++;
}
for (const deadlineDuringRead of [false, true]) {
  const env = environment({ state: 'WATERING', pumpRunning: [true, false, false, false], pumpStartTime: 0, maxPumpTime: 1000 });
  env.readSmoothedAnalog = () => {
    if (deadlineDuringRead) { env.clock(1000); env.checkPumpTime(); }
    return false;
  };
  const read = compile(body(source, 'readSensorMoisture'), ['sensorId', 'raw', 'percent']);
  assert.equal(read(env, 0, {}, {}), false);
  const reason = deadlineDuringRead ? 'max_time' : 'sensor_error';
  assert.equal(snapshot(env).last_stop.reason, reason, 'ADC failure must preserve an earlier deadline stop');
  env.controlPump(0, true);
  assert.equal(snapshot(env).reason, 'manual_watering');
  assert.equal(snapshot(env).last_stop.reason, reason, 'New session preserves previous stop'); checks++;
}
{
  const env = environment(); env.cJSON_AddObjectToObject = () => null;
  assert.doesNotThrow(() => status(env, {})); checks++;
}
console.log(`PASS: ${checks} irrigation status checks.`);
