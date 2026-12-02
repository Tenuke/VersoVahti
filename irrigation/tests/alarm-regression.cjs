// Execute the firmware alarm functions, not a separate implementation.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { body, compile } = require('./refactor-regression.cjs');
const source = fs.readFileSync(path.join(__dirname, '..', 'alarm_runtime.h'), 'utf8');
const ino = fs.readFileSync(path.join(__dirname, '..', 'irrigation.ino'), 'utf8');
function env() {
  const e = { alarmActive: 0, alarmAcknowledged: 0, alarmOutputOn: false, alarmWasEnabled: false,
    alarmPulseSent: false, alarmTestRunning: false, alarmPulseStarted: 0, alarmTestStarted: 0,
    alarmOutputEnabled: false, alarmMutedBySwitch: false, alarmWasMutedBySwitch: false,
    alarmRepeatSeconds: 30, ALARM_PULSE_MS: 100, ALARM_TEST_MS: 1000,
    ALARM_OUTPUT_PIN: 5, HIGH: 1, LOW: 0, MAX_SENSORS: 8, configLoadFailed: false, configSaveFailed: false,
    networkSettingsReady: true, networkSaveFailed: false, sensorWarningsEnabled: false,
    tankEnabled: false, tankAlarm: false, tankMonitor: { level: 2 }, TANK_LOW: 2,
    alarmQuietEnabled: false, alarmQuietStart: 1320, alarmQuietEnd: 420,
    alarmQuietMuted: () => false, alarmLocalMinute: () => 0, time: () => 1800000000,
    sensorWarningActive: Array(8).fill(false), sensorEnabled: Array(8).fill(false),
    sensorReadings: Array.from({ length: 8 }, () => ({ hasAttempt: false, lastAttemptValid: false })),
    now: 0, writes: [], lines: [], state: 'MANUAL', dryReadingCounter: 2, pumpRunning: [true, false, false, false] };
  e.Serial = { print: () => {}, println: value => e.lines.push(value) };
  e.digitalWrite = (pin, level) => e.writes.push([pin, level]);
  e.millis = () => e.now;
  e.alarmCode = bit => String(bit);
  for (const name of ['updateAlarmConditions', 'collectAlarmConditions', 'updateAlarmOutput', 'updateAlarms', 'acknowledgeAlarms', 'testAlarmOutput']) {
    const params = name === 'updateAlarmConditions' ? ['current'] : name === 'updateAlarmOutput' ? ['now'] : [];
    const fn = compile(body(source, name).replace(/now - (alarm\w+)/g, '((now - $1) >>> 0)'), params);
    e[name] = (...args) => fn(e, ...args);
  }
  return e;
}
let cases = 0;
function check(fn) { fn(); cases++; }
const e = env();
check(() => {
  const q = env();
  q.alarmOutputEnabled = true;
  q.configSaveFailed = true;
  q.alarmQuietMuted = () => true;
  q.updateAlarms();
  assert.ok(q.alarmActive);
  assert.equal(q.alarmOutputOn, false);
  assert.equal(q.testAlarmOutput(), false);
  q.alarmQuietMuted = () => false;
  q.updateAlarms();
  assert.equal(q.alarmOutputOn, true);
  q.alarmQuietMuted = () => true;
  q.updateAlarms();
  assert.equal(q.alarmOutputOn, false);
  q.acknowledgeAlarms();
  q.alarmQuietMuted = () => false;
  q.updateAlarms();
  assert.equal(q.alarmOutputOn, false);
});
check(() => {
  const t = env(); t.tankEnabled = true; t.alarmOutputEnabled = true;
  t.updateAlarms(); assert.equal(t.alarmOutputOn, false);
  t.tankAlarm = true; t.updateAlarms(); assert.equal(t.alarmActive, 1 << 20); assert.equal(t.alarmOutputOn, true);
  t.acknowledgeAlarms(); assert.equal(t.alarmOutputOn, false);
  t.tankMonitor.level = 1; t.updateAlarms(); assert.equal(t.alarmActive, 0);
});
check(() => { e.updateAlarms(); assert.equal(e.alarmActive, 0); assert.equal(e.writes.length, 0); });
check(() => { e.sensorEnabled[0] = true; e.updateAlarms(); assert.equal(e.alarmActive, 0); });
check(() => { e.sensorReadings[0].hasAttempt = true; e.updateAlarms(); assert.equal(e.alarmActive, 1); assert.equal(e.alarmOutputOn, false); });
check(() => { e.alarmOutputEnabled = true; e.updateAlarms(); assert.equal(e.alarmOutputOn, true); assert.deepEqual(e.writes.at(-1), [5, 0]); });
check(() => { e.now = 99; e.updateAlarms(); assert.equal(e.alarmOutputOn, true); e.now = 100; e.updateAlarms(); assert.equal(e.alarmOutputOn, false); });
check(() => { e.now = 29999; e.updateAlarms(); assert.equal(e.alarmOutputOn, false); e.now = 30000; e.updateAlarms(); assert.equal(e.alarmOutputOn, true); });
check(() => { e.acknowledgeAlarms(); assert.equal(e.alarmOutputOn, false); assert.equal(e.alarmActive, 1); assert.equal(e.alarmAcknowledged, 1); });
check(() => { e.now += 30000; e.updateAlarms(); assert.equal(e.alarmOutputOn, false); });
check(() => { e.configSaveFailed = true; e.updateAlarms(); assert.equal(e.alarmOutputOn, true); assert.equal(e.alarmAcknowledged, 1); });
check(() => { e.acknowledgeAlarms(); e.configSaveFailed = false; e.updateAlarms(); assert.equal(e.alarmAcknowledged, 1); e.configSaveFailed = true; e.updateAlarms(); assert.equal(e.alarmOutputOn, true); });
check(() => { e.acknowledgeAlarms(); e.sensorReadings[0].lastAttemptValid = true; e.updateAlarms(); assert.equal(e.alarmActive & 1, 0); assert.equal(e.alarmAcknowledged & 1, 0); e.sensorReadings[0].lastAttemptValid = false; e.updateAlarms(); assert.equal(e.alarmOutputOn, true); });
check(() => { e.sensorEnabled[0] = false; e.updateAlarms(); assert.equal(e.alarmActive & 1, 0); });
check(() => { e.sensorEnabled[1] = true; e.sensorWarningActive[1] = true; e.updateAlarms(); assert.equal(e.alarmActive & 512, 0); e.sensorWarningsEnabled = true; e.updateAlarms(); assert.equal(e.alarmActive & 512, 512); });
check(() => { e.configLoadFailed = true; e.networkSettingsReady = false; e.networkSaveFailed = true; e.updateAlarms(); assert.equal(e.alarmActive & 0xf0000, 0xf0000); });
check(() => { e.alarmOutputEnabled = false; e.updateAlarms(); assert.equal(e.alarmOutputOn, false); assert.ok(e.alarmActive); assert.equal(e.testAlarmOutput(), false); });
check(() => { e.alarmOutputEnabled = true; e.acknowledgeAlarms(); assert.equal(e.testAlarmOutput(), true); assert.equal(e.alarmOutputOn, true); const start = e.alarmTestStarted; e.now += 500; e.testAlarmOutput(); assert.equal(e.alarmTestStarted, start); e.now += 500; e.updateAlarms(); assert.equal(e.alarmOutputOn, false); });
check(() => { e.testAlarmOutput(); e.acknowledgeAlarms(); assert.equal(e.alarmTestRunning, false); assert.equal(e.alarmOutputOn, false); });
check(() => { e.testAlarmOutput(); e.alarmOutputEnabled = false; e.updateAlarms(); assert.equal(e.alarmTestRunning, false); assert.equal(e.alarmOutputOn, false); });
check(() => { assert.deepEqual(e.pumpRunning, [true, false, false, false]); assert.equal(e.state, 'MANUAL'); assert.equal(e.dryReadingCounter, 2); });
check(() => { const w = env(); w.alarmOutputEnabled = true; w.alarmActive = 1; w.now = 0xfffffff0; w.updateAlarmOutput(w.now); w.now = 0x54; w.updateAlarmOutput(w.now); assert.equal(w.alarmOutputOn, false); w.now = (0xfffffff0 + 30000) >>> 0; w.updateAlarmOutput(w.now); assert.equal(w.alarmOutputOn, true); });
check(() => { const s = compile(body(ino, 'applySetting'), ['key', 'value']); assert.equal(s(e, 'alarm', 2), 'Error: alarm must be 0-1'); assert.equal(s(e, 'alarmrepeat', 0), 'Error: alarmrepeat must be 1-3600 seconds'); assert.equal(s(e, 'alarmrepeat', 3601), 'Error: alarmrepeat must be 1-3600 seconds'); assert.equal(s(e, 'alarmrepeat', 1), ''); assert.equal(e.alarmRepeatSeconds, 1); assert.equal(e.dryReadingCounter, 2); });
check(() => { for (const key of ['alarm', 'arep']) assert.ok(body(ino, 'saveConfig').includes(`"${key}"`)); assert.ok(body(ino, 'loadConfig').includes('DEFAULT_ALARM_REPEAT_SECONDS')); assert.ok(body(ino, 'factoryReset').includes('alarmAcknowledged = 0')); });
check(() => {
  const m = env(); m.alarmOutputEnabled = true; m.alarmMutedBySwitch = true;
  m.configSaveFailed = true; m.updateAlarms();
  assert.equal(m.alarmOutputOn, false); assert.ok(m.alarmActive); assert.equal(m.alarmAcknowledged, 0);
  assert.equal(m.testAlarmOutput(), false);
  m.configLoadFailed = true; m.now += 50000; m.updateAlarms();
  assert.equal(m.alarmOutputOn, false); assert.equal(m.alarmActive, (1 << 16) | (1 << 17));
  m.alarmMutedBySwitch = false; m.updateAlarms(); assert.equal(m.alarmOutputOn, true);
  m.alarmMutedBySwitch = true; m.updateAlarms(); assert.equal(m.alarmOutputOn, false);
  m.acknowledgeAlarms(); const acknowledged = m.alarmAcknowledged;
  m.alarmMutedBySwitch = false; m.updateAlarms();
  assert.equal(m.alarmOutputOn, false); assert.equal(m.alarmAcknowledged, acknowledged);
  m.networkSaveFailed = true; m.updateAlarms(); assert.equal(m.alarmOutputOn, true);
  assert.equal(m.alarmOutputEnabled, true); assert.equal(m.dryReadingCounter, 2);
});
check(() => {
  const m = env(); m.alarmOutputEnabled = true; m.testAlarmOutput();
  assert.equal(m.alarmTestRunning, true);
  m.alarmMutedBySwitch = true; m.updateAlarms();
  assert.equal(m.alarmOutputOn, false); assert.equal(m.alarmTestRunning, false);
  m.alarmMutedBySwitch = false; m.updateAlarms(); assert.equal(m.alarmOutputOn, false);
});
// Serialize a large real config/state response using the actual firmware bodies.
// JSON allocation is mocked, but the field set and fixed response budget are real.
check(() => {
  const api = fs.readFileSync(path.join(__dirname, '..', 'web_api.h'), 'utf8');
  const a = env();
  Object.assign(a, { NUM_PUMPS: 4, SEC: 1000, alarmActive: 0x1fffff, alarmAcknowledged: 0,
    restoreFailed: false, tankStopAuto: false, TANK_ENOUGH: 1,
    DEFAULT_NETWORK_PASSWORD: 'test-default', strcmp: (left, right) => left === right ? 0 : 1,
    webIrrigationStatus: () => {},
    waterThreshold: 99, targetMoisture: 100, checkInterval: 86400000, maxPumpTime: 3600000,
    cooldownTime: 86400000, moistureMode: 1, sensorWarningTolerance: 100,
    hasAutomaticMoisture: false, state: 'IDLE', WATERING: 'WATERING', MANUAL: 'MANUAL',
    now: 0xffffffff, pumpStartTime: 0, stationConnected: false, accessPointRunning: false,
    accessPointConflict: false, manualAccessPoint: false, accessPointSwitchOn: false,
    webSecurity: { home: '255.255.255.255', ap: '255.255.255.255' }, sensorRefreshPending: false,
    sensorCalibration: Array.from({ length: 8 }, () => ({ dry: 32767, wet: 32667 })),
    sensorCalibrated: Array(8).fill(false), pumpEnabled: Array(4).fill(false), pumpRunning: Array(4).fill(false),
    networkSettings: { ssid: '"'.repeat(32), draftSsid: '\\'.repeat(32), apSsid: '"'.repeat(32),
      apIp: '255.255.255.255', apMask: '255.255.255.255', authUser: '\\'.repeat(32),
      fallbackSeconds: 86400, closeSeconds: 86400, manualSeconds: 86400, retrySeconds: 86400 },
    stateName: () => 'IDLE', moistureModeName: () => 'Trimmed average', cachedGlobalMoisture: () => -1,
    updateAlarms: () => {}, alarmCode: bit => bit < 8 ? 'sensor_read_failed' : bit < 16 ? 'sensor_out_of_range' : 'network_save_failed',
    cJSON_CreateObject: () => ({}), cJSON_AddItemToArray: (a, item) => a.push(item),
    cJSON_AddNumberToObject: (o, k, v) => o[k] = v,
    cJSON_AddBoolToObject: (o, k, v) => o[k] = !!v,
    cJSON_AddStringToObject: (o, k, v) => o[k] = v,
    cJSON_AddNullToObject: (o, k) => o[k] = null,
    cJSON_AddArrayToObject: (o, k) => o[k] = [], cJSON_AddObjectToObject: (o, k) => o[k] = {} });
  a.sensorEnabled.fill(true);
  a.sensorReadings.forEach(s => Object.assign(s, { hasAttempt: true, hasReading: true, raw: 32767, percent: 100, lastSuccessTime: 0, lastAttemptTime: 0 }));
  a.roomHasReading = true; a.roomLastAttemptValid = true; a.roomTemperature = 22.4; a.roomHumidity = 46.5; a.roomSuccessTime = 0; a.roomReadingValid = () => false;
  for (const name of ['webRoomData', 'webSensorData', 'webState', 'webConfig', 'webIrrigationSettings']) {
    const fn = compile(body(api, name).replace(/cJSON\* (\w+)/g, 'let $1'), ['result']);
    a[name] = result => { fn(a, result); return true; };
  }
  const result = { ok: true, boot_id: 'f'.repeat(32) }; a.webConfig(result);
  const bytes = Buffer.byteLength(JSON.stringify(result)) + 1;
  assert.equal(result.alarms.length, 21);
  assert.ok(bytes <= 6144, `Config JSON ${bytes} exceeds 6144-byte buffer`);
  console.log(`Large config response: ${bytes}/6144 bytes.`);
});
console.log(`PASS: ${cases} alarm runtime regression cases.`);
