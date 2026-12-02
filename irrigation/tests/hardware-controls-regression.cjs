// Tests the firmware wrappers with a mocked Bounce object, not a reimplementation
// of Bounce2 or an electrical bounce simulator. Device testing is still required.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { body, compile } = require('./refactor-regression.cjs');
const source = fs.readFileSync(path.join(__dirname, '..', 'irrigation.ino'), 'utf8');
const setup = compile(body(source, 'setupHardwareControls'), []);
const update = compile(body(source, 'updateHardwareControls'), []);
const updateApLed = compile(body(source, 'updateAccessPointStatusLed'), []);
let cases = 0;
function environment(initialLevel) {
  const env = { AP_SWITCH_PIN: 4, AP_STATUS_LED_PIN: 14, AP_SWITCH_DEBOUNCE_MS: 50, ALARM_OUTPUT_PIN: 5,
    ALARM_MUTE_SWITCH_PIN: 7, ALARM_MUTE_DEBOUNCE_MS: 50, TANK_FLOAT_PIN: 15, alarmMutedBySwitch: false, muteLevel: 1,
    ALARM_OFF_LEVEL: 1, HIGH: 1, LOW: 0, INPUT_PULLUP: 'pullup', OUTPUT_OPEN_DRAIN: 0x13, PULLUP: 0x04,
    accessPointSwitchOn: false, events: [], level: initialLevel, messages: [] };
  env.digitalWrite = (pin, level) => env.events.push(['write', pin, level]);
  env.millis = () => 100;
  env.updateAlarmOutput = now => env.events.push(['alarm', now]);
  env.alarmMuteDebouncer = { updates: 0, attach: (pin, mode) => env.events.push(['mute-attach', pin, mode]),
    interval: ms => env.events.push(['mute-interval', ms]), read: () => env.muteLevel,
    update() { this.updates++; } };
  env.pinMode = (pin, mode) => env.events.push(['mode', pin, mode]);
  env.setAccessPointSwitch = on => { env.accessPointSwitchOn = on; env.events.push(['ap', on]); };
  env.Serial = { println: message => env.messages.push(message) };
  env.apSwitchDebouncer = { updates: 0, attach: (pin, mode) => env.events.push(['attach', pin, mode]),
    interval: ms => env.events.push(['interval', ms]), read: () => env.level,
    update() { this.updates++; } };
  return env;
}
for (const initialLevel of [0, 1]) {
  const env = environment(initialLevel); setup(env);
  assert.equal(env.accessPointSwitchOn, initialLevel === 0); cases++;
  assert.deepEqual(env.events.slice(0, 5), [['mode', 15, 'pullup'], ['write', 5, 1], ['mode', 5, 0x17], ['attach', 4, 'pullup'], ['interval', 50]]); cases++;
  const count = env.events.length;
  update(env); update(env); assert.equal(env.events.length, count); assert.equal(env.messages.length, 0); assert.equal(env.apSwitchDebouncer.updates, 2); cases++;
  env.level = initialLevel === 0 ? 1 : 0; update(env);
  assert.equal(env.accessPointSwitchOn, env.level === 0); assert.equal(env.messages.length, 1); cases++;
  update(env); assert.equal(env.messages.length, 1); cases++;
  env.level = initialLevel; update(env);
  assert.equal(env.accessPointSwitchOn, initialLevel === 0); assert.equal(env.messages.length, 2); cases++;
  assert.equal(env.events.some(event => event[1] === 6), false); cases++;
}
for (const initialLevel of [0, 1]) {
  const env = environment(1); env.muteLevel = initialLevel; setup(env);
  assert.equal(env.alarmMutedBySwitch, initialLevel === 0); cases++;
  update(env); assert.equal(env.messages.length, 0); cases++;
  env.muteLevel = initialLevel === 0 ? 1 : 0; update(env);
  assert.equal(env.alarmMutedBySwitch, env.muteLevel === 0);
  assert.deepEqual(env.events.at(-1), ['alarm', 100]); assert.equal(env.messages.length, 1); cases++;
  update(env); assert.equal(env.messages.length, 1); assert.equal(env.alarmMuteDebouncer.updates, 3); cases++;
}
const loop = body(source, 'loop').split('checkPumpTime();').at(-1);
for (const running of [false, true]) {
  const env = environment(1); env.accessPointRunning = running;
  updateApLed(env);
  assert.deepEqual(env.events, [['write', 14, running ? 0 : 1]]); cases++;
}
assert.ok(loop.indexOf('updateAccessPointStatusLed()') > loop.indexOf('updateNetwork(')); cases++;
assert.equal((loop.match(/updateHardwareControls\(\)/g) || []).length, 1);
assert.ok(loop.indexOf('updateHardwareControls()') < loop.indexOf('updateNetwork(')); cases++;
const boot = body(source, 'setup');
assert.equal((boot.match(/setupHardwareControls\(\)/g) || []).length, 1);
assert.ok(boot.indexOf('setupHardwareControls()') < boot.indexOf('loadNetworkSettings()')); cases++;
const pinValues = ['AP_SWITCH_PIN', 'AP_STATUS_LED_PIN', 'ALARM_OUTPUT_PIN', 'ALARM_MUTE_SWITCH_PIN', 'SENSOR_POWER_CONTROL_PIN', 'I2C_SDA_PIN', 'I2C_SCL_PIN', 'TANK_FLOAT_PIN']
  .map(name => Number(source.match(new RegExp(`const int ${name} = (\\d+);`))[1]));
assert.equal(new Set([...pinValues, 10, 11, 12, 13]).size, 12); cases++;
console.log(`PASS: ${cases} hardware control integration checks (mocked Bounce2).`);
