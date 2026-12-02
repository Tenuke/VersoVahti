// Host-side regression checks for the small C++ subset used by these functions.
// This is not an ESP32 simulator or a substitute for the Arduino compile/device tests.
// Run: node tests/refactor-regression.cjs [path-to-pre-refactor-source]
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const source = fs.readFileSync(path.join(__dirname, '..', 'irrigation.ino'), 'utf8');
const baseline = process.argv[2] ? fs.readFileSync(process.argv[2], 'utf8') : null;
let checks = 0;

function withoutComments(text) {
  return text.replace(/\/\*[\s\S]*?\*\/|\/\/[^\r\n]*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'/g,
    token => token.startsWith('//') || token.startsWith('/*') ? '' : token);
}

function body(text, name) {
  const clean = withoutComments(text);
  const definition = new RegExp('\\b(?:void|bool|int|String|esp_err_t)\\s+' + name + '\\s*\\(').exec(clean);
  assert.ok(definition, 'Missing function: ' + name);
  const start = definition.index;
  const open = clean.indexOf('{', start);
  const tokens = /"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[{}]/g;
  tokens.lastIndex = open;
  let depth = 0;
  for (let token; (token = tokens.exec(clean));) {
    if (token[0] === '{') depth++;
    if (token[0] === '}' && --depth === 0) return clean.slice(open + 1, token.index);
  }
  throw Error('Unclosed function: ' + name);
}

// Translate only types/casts and Arduino String character operations used here.
// Arithmetic values in these tests fit the ESP32's signed 32-bit input range.
function translate(code) {
  return code
    .replace('CheckedConfigReader reader;', 'let reader = Object.assign({failed: () => false}, prefs);')
    .replace(/sizeof\((?:int32_t|uint32_t)\)/g, '4')
    .replace(/nvs_handle_t handle;/g, 'let handle;')
    .replace(/esp_err_t error =/g, 'let error =')
    .replace(/&handle/g, 'handle')
    .replace(/int middle = count \/ 2;/g, 'let middle = Math.trunc(count / 2);')
    .replace(/\bint (\w+)\[MAX_SENSORS\];/g, 'let $1 = Array(MAX_SENSORS);')
    .replace(/\(unsigned long\)/g, '')
    .replace(/\(uint32_t\)/g, '')
    .replace(/\bconst (?:unsigned long|long|int|bool)\b/g, 'const')
    .replace(/\b(?:unsigned long|long|int|bool|char|String|uint32_t|size_t)\s+(\w+)\s*(?=[=;])/g, 'let $1')
    .replace(/\bkey\[(\d+)\]/g, 'key.charCodeAt($1)')
    .replace(/'0'/g, '48')
    .replace(/\.length\(\)/g, '.length')
    .replace(/\.c_str\(\)/g, '')
    .replace(/\buint32_t\(([^()]*)\)/g, '($1 >>> 0)')
    .replace(/\bnullptr\b/g, 'null')
    .replace(/\b(\d+)(?:UL|L)\b/g, '$1');
}

function compile(code, parameters) {
  // with keeps globals in an isolated test environment rather than the Node process.
  return new Function('env', ...parameters, 'const zoneChanges=env.zoneChanges || {extendSharedCooldown(){}}; let deferredLegacyMoistureMode=-1; const historyZonePumpTransition = env.historyZonePumpTransition || (() => {}); const zoneSettingsReady = env.zoneSettingsReady || false; const webZoneRuntime = env.webZoneRuntime || (() => {}); const zonePumpRemaining = env.zonePumpRemaining || (() => 0); const zoneModeSelected = env.zoneModeSelected || (() => false); const zoneSharedHoldGate = env.zoneSharedHoldGate || (() => false); const resetZoneCommandState = env.resetZoneCommandState || (() => {}); with (env) { ' + translate(code) + ' }');
}

function environment(overrides = {}) {
  const env = {
    waterThreshold: 35, targetMoisture: 55, checkInterval: 30000,
    maxPumpTime: 80000, cooldownTime: 600000, moistureMode: 0,
    sensorWarningsEnabled: false, sensorWarningTolerance: 10,
    alarmOutputEnabled: false, alarmRepeatSeconds: 30, alarmAcknowledged: 0, alarmTestRunning: false,
    tankEnabled: false, tankStopAuto: false, tankAlarm: false,
    alarmQuietEnabled: false, alarmQuietStart: 1320, alarmQuietEnd: 420,
    DEFAULT_QUIET_START: 1320, DEFAULT_QUIET_END: 420,
    // Existing commissioned setup used by behavior tests, not startup defaults.
    sensorEnabled: [true, true, true, true, false, false, false, false],
    pumpEnabled: [true, true, true, true], pumpRunning: [false, false, false, false],
    sensorWarningActive: Array(8).fill(false), sensorWarningCounter: Array(8).fill(0),
    sensorCalibration: Array.from({ length: 8 }, () => ({ dry: 24000, wet: 12000 })),
    sensorCalibrated: Array(8).fill(false), dryReadingCounter: 2,
    hasAutomaticMoisture: true, lastAutomaticCheckFailed: false, state: 'IDLE', events: [], lines: [], saves: 0,
    zoneModeSelected: () => false, configLoadFailed: false, configSaveFailed: false, resetZoneConfiguration: () => true,
    sensorReadings: Array.from({ length: 8 }, () => ({ raw: 0, percent: 0,
      hasReading: false, hasAttempt: false, lastAttemptValid: false,
      lastAttemptTime: 0, lastSuccessTime: 0 })),
    sensorRefreshPending: false, sensorRefreshInProgress: false,
    wifiClearPending: false, networkConnectRequested: false,
    networkDisconnectRequested: false, networkApReconfigureRequested: false,
    ESP_OK: 0, ESP_ERR_NVS_NOT_FOUND: 1, NVS_READONLY: 0,
    NUM_PUMPS: 4, MAX_SENSORS: 8, SEC: 1000,
    historyFormat: false, historyClear: false, historyAutoStarted: 0, MIN_CHECK_SECONDS: 900, sensorSerialReportPending: false, hasSensorCycle: false, hasScheduledMeasurement: true,
    sensorPowerReady: () => true, lastMoistureSampleTime: 0, SENSOR_MEASUREMENT_INTERVAL_MS: 1000, SENSOR_REFRESH_INTERVAL_MS: 10000,
    MAX_INTERVAL_SECONDS: 86400, MAX_PUMP_SECONDS: 3600,
    MOISTURE_AVERAGE: 0, MOISTURE_TRIMMED_AVERAGE: 1, MOISTURE_MEDIAN: 2,
    MAX_CALIBRATION_RAW: 32767, MIN_CALIBRATION_SPAN: 100,
    DEFAULT_DRY_VALUE: 24000, DEFAULT_WET_VALUE: 12000,
    WATERING: 'WATERING', MANUAL: 'MANUAL', IDLE: 'IDLE', COOLDOWN: 'COOLDOWN',
    ...structuredClone(overrides),
  };
  let line = '';
  env.Serial = {
    print(value) { line += String(value); },
    println(value = '') { env.lines.push(line + String(value)); line = ''; },
  };
  env.countEnabledSensors = () => env.sensorEnabled.filter(Boolean).length;
  env.historyCommand = () => false;
  env.cancelWebConfirmation = () => {};
  env.updateAlarms = () => {};
  env.tankBlocksAutomatic = () => false;
  env.enforceTankLevel = () => {};
  env.invalidateWebPumpTickets = () => {};
  env.anyPumpEnabled = () => env.pumpEnabled.some(Boolean);
  env.anyPumpRunning = () => env.pumpRunning.some(Boolean);
  env.recordIrrigationStop = () => {};
  env.controlAllPumps = running => compile(body(source, 'controlAllPumps'), ['running'])(env, running);
  env.controlPump = (id, running) => compile(body(source, 'controlPump'), ['id', 'running'])(env, id, running);
  env.reportPumpCommand = error => { if (error) env.Serial.println(error); };
  env.resetSensorWarning = id => { env.sensorWarningActive[id] = false; env.sensorWarningCounter[id] = 0; };
  env.resetSensorWarnings = () => env.sensorEnabled.forEach((_, id) => env.resetSensorWarning(id));
  env.stopWatering = () => { env.events.push('stopWatering'); env.pumpRunning.fill(false); env.state = 'COOLDOWN'; };
  env.stopManualPump = id => {
    env.events.push('stopPump:' + id);
    env.pumpRunning[id] = false;
    if (!env.pumpRunning.some(Boolean)) {
      if (env.state === 'WATERING') env.stopWatering();
      else if (env.state === 'MANUAL') env.state = 'IDLE';
    }
  };
  env.saveConfig = () => { env.saves++; env.Serial.println('CONFIG SAVED'); return true; };
  // Network storage has its own regression checks below; isolate irrigation tests.
  env.defaultNetworkSettings = () => ({});
  env.storeNetworkSettings = () => true;
  for (const match of source.matchAll(/const (?:int|bool|unsigned long) (DEFAULT_\w+|SEC) = ([^;]+);/g)) {
    env[match[1]] = compile('return ' + match[2] + ';', [])(env);
  }
  env.labs = Math.abs;
  env.strcmp = (a, b) => a === b ? 0 : 1;
  env.millis = () => 100;
  env.invalidateSensorReading = id => compile(body(source, 'invalidateSensorReading'), ['id'])(env, id);
  env.nvs_open = () => env.ESP_OK;
  env.nvs_close = () => {};
  env.esp_err_to_name = error => 'NVS_ERROR_' + error;
  const valid = compile(body(source, 'isValidCalibration'), ['dry', 'wet']);
  env.isValidCalibration = (dry, wet) => valid(env, dry, wet);
  return env;
}

function snapshot(env) {
  return JSON.parse(JSON.stringify(env));
}

const setting = compile(body(source, 'applySetting'), ['key', 'value']);
function newSetting(env, key, value) {
  const error = setting(env, key, value);
  if (error) env.Serial.println(error);
  else env.saveConfig();
}

for (const [key, value, accepted, resets] of [
  ['th', 34, true, true], ['th', 35, true, false], ['th', 55, false, false],
  ['target', 35, false, false], ['target', 56, true, false],
  ['mode', 1, true, true], ['mode', 0, true, false],
  ['mode', 2, true, true], ['mode', 3, false, false],
  ['sensor0', 0, true, true], ['sensor4', 0, true, false],
  ['sensor4', 1, true, true], ['sensor8', 1, false, false],
  ['check', 900, true, false], ['check', 0, false, false],
  ['maxpump', 3601, false, false], ['warntol', 100, true, false],
  ['sensorwarn', 1, true, false], ['pump0', 0, true, false],
]) {
  const env = environment();
  newSetting(env, key, value);
  assert.equal(env.saves, accepted ? 1 : 0);
  assert.equal(env.dryReadingCounter, resets ? 0 : 2);
  checks++;
}

// Exercise the actual calculation bodies, preserving C++ integer division.
const average = compile(body(source, 'calculateAverage'), ['values', 'count']);
const trimmed = compile(body(source, 'calculateTrimmedAverage'), ['values', 'count']);
const median = compile(body(source, 'calculateMedian'), ['values', 'count']);
const globalCalculation = compile(body(source, 'calculateGlobalMoisture'), ['values', 'count']);
const calculationEnv = environment({ moistureMode: 2 });
calculationEnv.calculateAverage = (v, n) => Math.trunc(average(calculationEnv, v, n));
calculationEnv.calculateTrimmedAverage = (v, n) => Math.trunc(trimmed(calculationEnv, v, n));
calculationEnv.calculateMedian = (v, n) => Math.trunc(median(calculationEnv, v, n));
for (const values of [[42], [10, 91], [100, 0, 40], [60, 20, 60, 60],
  [0, 100, 0, 100, 0], [90, 10, 80, 20, 70, 30],
  [100, 90, 80, 70, 60, 50, 40], [100, 0, 80, 20, 60, 40, 50, 51]]) {
  const original = [...values];
  const sorted = [...values].sort((a, b) => a - b);
  const middle = Math.floor(values.length / 2);
  const expected = values.length % 2 ? sorted[middle]
    : Math.trunc((sorted[middle - 1] + sorted[middle]) / 2);
  assert.equal(globalCalculation(calculationEnv, values, values.length), expected);
  assert.deepEqual(values, original);
  checks++;
}
assert.equal(globalCalculation(calculationEnv, [], 0), 0);
checks++;
const oneSensor = environment({ sensorEnabled: [true, false, false, false, false, false, false, false] });
assert.equal(setting(oneSensor, 'mode', 2), '');
assert.equal(oneSensor.moistureMode, 2);
assert.equal(oneSensor.dryReadingCounter, 0);
oneSensor.dryReadingCounter = 2;
assert.equal(setting(oneSensor, 'mode', 2), '');
assert.equal(oneSensor.dryReadingCounter, 2);
checks++;

// Dormant Shared aggregation must not force three sensors in PerZone.
{
  const env=environment({moistureMode:1,sensorEnabled:[true,true,true,false,false,false,false,false]});
  env.zoneModeSelected=()=>true;assert.equal(setting(env,'sensor2',0),'');assert.equal(env.sensorEnabled[2],false);checks++;
}
{
  const env=environment();const calls=[];env.zoneChanges={extendSharedCooldown:(...args)=>calls.push(args)};
  assert.equal(setting(env,'cooldown',1000),'');assert.deepEqual(calls,[[600000,1000000,env.millis()]]);
  env.zoneModeSelected=()=>true;assert.equal(setting(env,'cooldown',1200),'');assert.equal(calls.length,1);checks++;
}
const loadConfig = compile(body(source, 'loadConfig'), []);
const persist = compile(body(source, 'saveConfig'), []);
const writeCheck = compile(body(source, 'checkConfigWrite'), ['success', 'key']);
const saveFailure = compile(body(source, 'reportConfigSaveFailure'), []);
function storageEnvironment({ open = true, nvsError = 0, failKey = null, remove = false, locked = false } = {}) {
  const env = environment({ configLoadFailed: locked });
  env.nvs_open = () => nvsError;
  env.pumpsOff = () => { env.events.push('pumpsOff'); env.pumpRunning.fill(false); };
  env.checkConfigWrite = (success, key) => writeCheck(env, success, key);
  env.reportConfigSaveFailure = () => saveFailure(env);
  const get = (key, fallback) => fallback;
  const put = (key, size) => { env.events.push('write:' + key); return key === failKey ? 0 : size; };
  env.prefs = { begin: () => open, end() { env.events.push('end'); },
    getInt: get, getULong: get, getBool: get, getUInt: get,
    isKey: key => remove && key.startsWith('ac'),
    putInt: key => put(key, 4), putULong: key => put(key, 4),
    putBool: key => put(key, 1), putUInt: key => put(key, 4),
    remove: key => put(key, 1) === 1 };
  env.saveConfig = () => persist(env);
  return env;
}

// The checked reader's latched error must block both modes after partial loading.
{
  const env=storageEnvironment();env.prefs.failed=()=>true;
  env.prefs.getBool=(key,fallback)=>key==='p0'||key==='s0'?true:fallback;
  env.pumpRunning.fill(true);loadConfig(env);
  assert.equal(env.configLoadFailed,true);assert.ok(env.pumpRunning.every(x=>!x));
  assert.notEqual(env.controlAllPumps(true),'');assert.notEqual(env.controlPump(0,true),'');
  env.stopManualWatering=()=>env.pumpRunning.fill(false);
  assert.equal(env.controlAllPumps(false),'');assert.equal(env.controlPump(0,false),'');checks++;
}

// Startup distinguishes an absent namespace from a real NVS/Preferences error.
{
  const env = storageEnvironment({ nvsError: 1 });
  // Execute the actual array initializers as a fresh program would.
  for (const name of ['pumpEnabled', 'sensorEnabled']) {
    const initializer = withoutComments(source).match(new RegExp(`bool ${name}\\[[^\\]]+\\] = \\{([\\s\\S]*?)\\};`));
    assert.ok(initializer, name);
    env[name] = compile('return [' + initializer[1] + '];', [])(env);
    assert.ok(env[name].every(enabled => enabled === false));
  }
  env.prefs.begin = () => { throw Error('Missing namespace must not open Preferences'); };
  loadConfig(env);
  assert.equal(env.configLoadFailed, false);
  assert.ok(env.lines.some(line => line.includes('startup defaults')));
  assert.ok(env.pumpEnabled.every(enabled => !enabled));
  assert.ok(env.sensorEnabled.every(enabled => !enabled));
  checks++;
}
// Missing per-device keys use OFF, while explicitly stored flags survive.
for (const stored of [{}, { p0: true, p1: false, s0: true, s7: true }]) {
  const env = storageEnvironment();
  env.prefs.getBool = (key, fallback) => Object.hasOwn(stored, key) ? stored[key] : fallback;
  loadConfig(env);
  assert.deepEqual(env.pumpEnabled, Array.from({ length: 4 }, (_, i) => stored['p' + i] ?? false));
  assert.deepEqual(env.sensorEnabled, Array.from({ length: 8 }, (_, i) => stored['s' + i] ?? false));
  assert.equal(env.configLoadFailed, false);
  if (!Object.keys(stored).length) {
    env.CHECK = 'CHECK'; env.state = 'CHECK'; env.checkPumpTime = () => {};
    env.readGlobalMoisture = () => { throw Error('No enabled sensors must not start ADC reads'); };
    compile(body(source, 'updateSystem'), ['now'])(env, 100);
    assert.equal(env.state, 'IDLE');
    assert.ok(env.pumpRunning.every(running => !running));
    assert.notEqual(env.controlPump(0, true), '');
    assert.equal(setting(env, 'sensor0', 1), '');
    assert.equal(setting(env, 'pump0', 1), '');
    assert.equal(env.sensorEnabled[0], true);
    assert.equal(env.pumpEnabled[0], true);
    assert.ok(env.pumpRunning.every(running => !running));
  }
  checks++;
}
for (const options of [{ nvsError: 9 }, { open: false }]) {
  const env = storageEnvironment(options);
  env.pumpEnabled[0] = false;
  env.pumpRunning.fill(true);
  loadConfig(env);
  assert.equal(env.configLoadFailed, true);
  assert.ok(env.pumpRunning.every(value => !value));
  assert.equal(env.pumpEnabled[0], false);
  assert.equal(env.state, 'IDLE');
  for (const [name, parameters, args] of [['startWatering', [], []],
    ['startManualWatering', [], []], ['startManualPump', ['id'], [0]],
    ['updateSystem', ['now'], [0]]]) {
    env.anyPumpRunning = () => env.pumpRunning.some(Boolean);
    compile(body(source, name), parameters)(env, ...args);
    assert.ok(env.pumpRunning.every(value => !value));
    assert.equal(env.state, 'IDLE');
  }
  checks++;
}
for (const options of [{ open: false }, { failKey: 'tg' }, { failKey: 'p1' },
  { failKey: 's2' }, { failKey: 'ac0' }, { failKey: 'ac0', remove: true }, {}]) {
  const env = storageEnvironment(options);
  if (!options.remove) env.sensorCalibrated[0] = true;
  env.targetMoisture = 61;
  env.state = 'MANUAL';
  env.pumpRunning[1] = true;
  const failed = options.open === false || !!options.failKey;
  assert.equal(Boolean(persist(env)), !failed);
  assert.equal(env.configSaveFailed, failed);
  assert.equal(env.targetMoisture, 61);
  assert.equal(env.state, 'MANUAL');
  assert.equal(env.pumpRunning[1], true);
  if (options.failKey) {
    assert.ok(env.lines.some(line => line.includes(options.failKey)));
    assert.ok(env.events.includes('write:s7')); // later writes still attempted
  }
  if (failed) assert.ok(env.lines.some(line => line.includes('current RAM settings')));
  env.prefs.begin = () => true;
  env.prefs.putInt = env.prefs.putULong = env.prefs.putUInt = () => 4;
  env.prefs.putBool = () => 1;
  env.prefs.remove = () => true;
  assert.equal(Boolean(persist(env)), true);
  assert.equal(env.configSaveFailed, false);
  checks++;
}
{
  const env = storageEnvironment({ locked: true });
  assert.equal(Boolean(persist(env)), true);
  assert.equal(env.configLoadFailed, true); // saving alone never unlocks watering
  loadConfig(env);
  assert.equal(env.configLoadFailed, false);
  checks++;
}
for (const open of [true, false]) {
  const env = storageEnvironment({ open, locked: true });
  compile(body(source, 'factoryReset'), [])(env);
  assert.equal(env.configLoadFailed, false); // explicit acceptance of defaults
  assert.equal(env.configSaveFailed, !open);
  assert.equal(env.targetMoisture, env.DEFAULT_TARGET_MOISTURE);
  assert.ok(env.pumpEnabled.every(enabled => !enabled));
  assert.ok(env.sensorEnabled.every(enabled => !enabled));
  checks++;
}

// Zone-default persistence failure must survive the legacy factory path.
{
  const env = storageEnvironment({ locked: true });
  env.resetZoneConfiguration = () => { env.configLoadFailed = true; return false; };
  assert.equal(Boolean(compile(body(source, 'factoryReset'), [])(env)), false);
  assert.equal(env.configLoadFailed, true);
  assert.ok(env.pumpEnabled.every(enabled => !enabled));
  checks++;
}
for (const mode of [0, 1, 2, 3]) {
  const env = environment();
  const get = (key, fallback) => key === 'mode' ? mode : fallback;
  env.prefs = { begin: () => true, end() {}, getInt: get, getULong: get,
    getBool: get, getUInt: get, isKey: () => false };
  loadConfig(env);
  assert.equal(env.moistureMode, mode === 2 ? 2 : 0); // No sensors: trimmed falls back to average.
  checks++;
}

if (baseline) {
  const oldBody = body(baseline, 'handleSetCommand');
  const legacy = compile(oldBody.slice(oldBody.indexOf('bool changed')), ['key', 'value']);
  const keys = ['th', 'target', 'check', 'maxpump', 'cooldown', 'mode', 'sensorwarn', 'warntol',
    'pump0', 'pump3', 'pump4', 'pump00', 'sensor0', 'sensor3', 'sensor4', 'sensor7', 'sensor8', 'sensor00', 'unknown'];
  const values = [-2147483648, -1, 0, 1, 2, 34, 35, 54, 55, 56, 80, 81, 99, 100, 101, 3600, 3601, 86400, 86401, 2147483647];
  const seeds = [{}, { state: 'WATERING', pumpRunning: [true, true, true, true] },
    { state: 'MANUAL', pumpRunning: [true, false, false, false] },
    { sensorEnabled: [true, false, false, false, false, false, false, false] },
    { moistureMode: 1, sensorEnabled: [true, true, true, false, false, false, false, false] },
    { moistureMode: 1, sensorWarningActive: Array(8).fill(true), sensorWarningCounter: Array(8).fill(2) }];
  for (const seed of seeds) for (const key of keys) for (const value of values) {
    const before = environment(seed), after = environment(seed);
    legacy(before, key, value);
    newSetting(after, key, value);
    assert.deepEqual(snapshot(after), snapshot(before), key + '=' + value + ' ' + JSON.stringify(seed));
    checks++;
  }

  // Factory defaults and startup loading must produce the same state and logs.
  const newFactory = compile(body(source, 'factoryReset'), []);
  const oldFactory = compile(body(baseline, 'factoryReset'), []);
  for (const state of ['IDLE', 'COOLDOWN', 'WATERING', 'MANUAL']) {
    const seed = { state, waterThreshold: 20, targetMoisture: 80, moistureMode: 1,
      sensorWarningsEnabled: true, sensorWarningTolerance: 99,
      sensorCalibrated: Array(8).fill(true), sensorEnabled: Array(8).fill(true) };
    const before = environment(seed), after = environment(seed);
    oldFactory(before); newFactory(after);
    assert.deepEqual(snapshot(after), snapshot(before));
    checks++;
  }
  const newLoad = compile(body(source, 'loadConfig'), []);
  const oldLoad = compile(body(baseline, 'loadConfig'), []);
  const storedCases = [{}, { th: -1, tg: 101, chk: 0, maxp: 0, cool: 0, mode: 7, wtol: 101 },
    { th: 70, tg: 60 }, { th: 35, tg: 35 }, { th: 0, tg: 1 }, { th: 99, tg: 100 },
    { th: 100, tg: 100 }, { chk: 86400001, maxp: 3600001, cool: 86400001 },
    { mode: 1, s0: true, s1: false, s2: false, s3: false },
    { s0: false, s1: false, s2: false, s3: false },
    { swarn: true, wtol: 100, ac0: 24000 * 65536 + 12000, ac1: 0 },
    { ac7: 1000 * 65536 + 3000, s7: true, p0: false }];
  for (const stored of storedCases) {
    const before = environment(), after = environment();
    for (const env of [before, after]) {
      const get = (key, fallback) => Object.hasOwn(stored, key) ? stored[key] : fallback;
      env.prefs = { begin: () => true, end() {}, getInt: get, getULong: get,
        getBool: get, getUInt: get, isKey: key => Object.hasOwn(stored, key) };
    }
    oldLoad(before); newLoad(after);
    assert.deepEqual(snapshot(after), snapshot(before), JSON.stringify(stored));
    checks++;
  }
}

// Check calibration without a Serial command or storage dependency.
const calibration = compile(body(source, 'applySensorCalibration'), ['sensorId', 'dry', 'wet']);
for (const [id, dry, wet, state, accepted] of [
  [0, 24000, 12000, 'IDLE', true], [7, 1000, 3000, 'IDLE', true],
  [0, 1000, 1100, 'IDLE', true], [0, 1000, 1099, 'IDLE', false],
  [-1, 24000, 12000, 'IDLE', false], [8, 24000, 12000, 'IDLE', false],
  [0, 32768, 12000, 'IDLE', false], [0, -1, 12000, 'IDLE', false],
  [0, 24000, 12000, 'WATERING', false], [0, 24000, 12000, 'MANUAL', false],
]) {
  const env = environment({ state });
  const previous = snapshot(env);
  const error = calibration(env, id, dry, wet);
  assert.equal(error === '', accepted);
  if (accepted) {
    assert.deepEqual(env.sensorCalibration[id], { dry, wet });
    assert.equal(env.sensorCalibrated[id], true);
    assert.equal(env.dryReadingCounter, 0);
    assert.equal(env.hasAutomaticMoisture, false);
    assert.equal(env.saves, 0);
  } else assert.deepEqual(snapshot(env), previous);
  if (baseline) {
    const oldBody = body(baseline, 'handleCalibrationCommand');
    const domain = oldBody.slice(oldBody.indexOf('if (!isValidCalibration'));
    const legacy = compile('const values = [sensorId, dry, wet];' +
      'if (sensorId < 0 || sensorId >= MAX_SENSORS) {' +
      'Serial.println("Error: expected cal <id> <DRY> <WET>, id must be 0-7"); return; }' + domain,
      ['sensorId', 'dry', 'wet']);
    const before = environment({ state });
    legacy(before, id, dry, wet);
    if (error) env.Serial.println(error);
    else { env.Serial.print('[CALIBRATION] Updated sensor '); env.Serial.println(id); env.saveConfig(); }
    assert.deepEqual(snapshot(env), snapshot(before));
  }
  checks++;
}

function smoothed(text, legacy) {
  const code = body(text, 'readSmoothedAnalog')
    .replace(/int sample;/, 'let sample = { value: 0 };')
    .replace(/sum \+= sample;/, 'sum += sample.value;')
    .replace(/raw = sum \/ samples;/, 'raw.value = Math.trunc(sum / samples);');
  return compile(code, legacy ? ['sensorId', 'raw'] : ['sensorId', 'raw', 'betweenSamples']);
}
const smooth = smoothed(source, false);
const convert = compile(body(source, 'rawToPercent'), ['raw', 'sensorId']);
const integrate = compile(body(source, 'readSensorMoisture')
  .replace(/percent = rawToPercent\(raw,/, 'percent.value = rawToPercent(raw.value,')
  .replace(/\.raw = raw;/, '.raw = raw.value;')
  .replace(/\.percent = percent;/, '.percent = percent.value;'), ['sensorId', 'raw', 'percent']);
const oldSmooth = baseline ? smoothed(baseline, true) : null;

function measurementEnvironment(state, failAt, stopAt) {
  const env = environment({ state, pumpRunning: [true, true, true, true] });
  let sample = 0, ticks = 0;
  env.checkPumpTime = () => {
    env.events.push('tick');
    if (++ticks === stopAt) {
      if (env.state === 'WATERING') env.stopWatering();
      else if (env.state === 'MANUAL') { env.pumpRunning.fill(false); env.state = 'IDLE'; }
    }
  };
  env.readSensorSample = (id, raw) => {
    env.events.push('sample:' + sample);
    if (sample++ === failAt) return false;
    raw.value = [24000, 18000, 12000, 18000, 18000][sample - 1];
    return true;
  };
  env.delay = ms => env.events.push('delay:' + ms);
  env.updateSensorWarning = (id, raw) => env.events.push('warning:' + id + ':' + raw);
  env.map = (raw, dry, wet, low, high) => low + Math.trunc((raw - dry) * (high - low) / (wet - dry));
  env.constrain = (value, low, high) => Math.max(low, Math.min(high, value));
  env.rawToPercent = (raw, id) => convert(env, raw, id);
  env.readSmoothedAnalog = (id, raw, tick) => smooth(env, id, raw, tick);
  return env;
}

// With no callback, the filter must not change watering/confirmation state.
{
  const env = measurementEnvironment('WATERING', -1, -1);
  const raw = { value: -999 };
  assert.equal(smooth(env, 0, raw, null), true);
  assert.equal(raw.value, 18000);
  assert.equal(env.state, 'WATERING');
  assert.equal(env.dryReadingCounter, 2);
  assert.equal(env.hasAutomaticMoisture, true);
  assert.ok(!env.events.some(event => event === 'tick' || event.startsWith('warning:')));
  checks++;
}

for (const state of ['IDLE', 'WATERING', 'MANUAL']) for (const failAt of [-1, 0, 1, 2, 3, 4]) for (const stopAt of [-1, 1, 4, 10]) {
  const env = measurementEnvironment(state, failAt, stopAt);
  const raw = { value: -999 }, percent = { value: -999 };
  const ok = integrate(env, 0, raw, percent);
  assert.equal(ok, failAt === -1);
  if (ok) { assert.equal(raw.value, 18000); assert.equal(percent.value, 50); }
  else { assert.equal(env.dryReadingCounter, 0); assert.equal(env.hasAutomaticMoisture, false); }
  if (oldSmooth) {
    const previous = measurementEnvironment(state, failAt, stopAt);
    const oldRaw = { value: -999 }, oldPercent = { value: -999 };
    const oldOk = oldSmooth(previous, 0, oldRaw);
    if (oldOk) oldPercent.value = previous.rawToPercent(oldRaw.value, 0);
    assert.equal(ok, oldOk);
    assert.deepEqual(raw, oldRaw);
    assert.deepEqual(percent, oldPercent);
    assert.deepEqual(snapshot(env), snapshot(previous));
  }
  checks++;
}

if (baseline) {
  const notes = text => text.slice(0, text.indexOf('*/') + 2);
  assert.equal(notes(source), notes(baseline));
  checks++;
  const canonical = code => code.replace(/"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\s+/g,
    token => /^\s+$/.test(token) ? '' : token);
  for (const name of ['setupAdc', 'readSensorSample', 'isValidCalibration', 'updateSensorWarning',
    'countEnabledSensors', 'calculateAverage', 'calculateTrimmedAverage', 'calculateGlobalMoisture',
    'setPumpOutput', 'anyPumpRunning', 'anyPumpEnabled', 'pumpsOn', 'pumpsOff',
    'startWatering', 'stopWatering', 'startManualWatering', 'stopManualWatering',
    'startManualPump', 'stopManualPump', 'checkPumpTime', 'updateSystem',
    'handleSerial', 'parseManualPumpId', 'parseCommand', 'printStatus', 'printConfig',
    'saveConfig', 'setup', 'loop']) {
    assert.equal(canonical(body(source, name)), canonical(body(baseline, name)), name);
    checks++;
  }
  const before = environment(), after = environment();
  compile(body(baseline, 'printHelp'), [])(before);
  compile(body(source, 'printHelp'), [])(after);
  assert.deepEqual(after.lines, before.lines);
  checks++;
}
// Model Serial.read() as one raw byte at a time, including UTF-8 input.
const serialLimit = Number(/const size_t MAX_COMMAND_LENGTH = (\d+);/.exec(source)[1]);
assert.equal(serialLimit, 128);
const serialHandler = compile(body(source, 'handleSerial'), []);
function serialEnvironment() {
  const env = environment({ cmd: '', discardLine: false, MAX_COMMAND_LENGTH: serialLimit });
  env.commands = [];
  env.parseCommand = command => env.commands.push(command);
  env.feed = input => {
    const bytes = Buffer.from(input, 'utf8');
    let offset = 0;
    env.Serial.available = () => offset < bytes.length;
    env.Serial.read = () => String.fromCharCode(bytes[offset++]);
    while (offset < bytes.length) serialHandler(env);
  };
  return env;
}
for (const length of [80, 81, 127, 128, 129]) {
  const env = serialEnvironment();
  env.feed('x'.repeat(length) + '\r\nstatus\n');
  assert.deepEqual(env.commands, length <= serialLimit ? ['x'.repeat(length), 'status'] : ['status']);
  assert.equal(env.lines.filter(line => line.includes('command too long')).length, length > serialLimit ? 1 : 0);
  assert.equal(env.cmd, '');
  assert.equal(env.discardLine, false);
  checks++;
}
{
  const env = serialEnvironment();
  const command = 'wifi set password ' + 'p'.repeat(63);
  env.feed(command.slice(0, 40));
  assert.deepEqual(env.commands, []);
  env.feed(command.slice(40) + '\n');
  assert.deepEqual(env.commands, [command]);
  checks++;
}
{
  const env = serialEnvironment();
  env.feed('\u00e4'.repeat(64) + '\n'); // 128 bytes accepted
  env.feed('\u00e4'.repeat(65) + '\nstatus\n'); // 130 bytes rejected
  assert.equal(Buffer.from(env.commands[0], 'latin1').toString('utf8'), '\u00e4'.repeat(64));
  assert.equal(env.commands[1], 'status');
  assert.equal(env.commands.length, 2);
  checks++;
}
{
  const env = serialEnvironment();
  env.feed('x'.repeat(129));
  assert.equal(env.discardLine, true);
  env.feed('on\nstatus\n');
  assert.deepEqual(env.commands, ['status']);
  assert.equal(env.lines.length, 1);
  checks++;
}
// An endless byte stream must return after its budget; queued commands remain ordered.
{
 const env=serialEnvironment();let consumed=0;
 env.Serial.available=()=>true;env.Serial.read=()=>{consumed++;return 'x';};
 serialHandler(env);assert.equal(consumed,64);assert.equal(env.cmd.length,64);checks++;
 const e=serialEnvironment();const input='status\noff\n';let offset=0;
 e.Serial.available=()=>offset<input.length;e.Serial.read=()=>input[offset++];
 serialHandler(e);assert.deepEqual(e.commands,['status']);
 serialHandler(e);assert.deepEqual(e.commands,['status','off']);checks++;
}
// Deadline handling must stop before any potentially blocking status output.
for(const state of ['WATERING','MANUAL']) {
 const events=[];const env={state,WATERING:'WATERING',MANUAL:'MANUAL',pumpStartTime:0,maxPumpTime:80,millis:()=>80,
 stopWatering:()=>events.push('stop'),stopManualWatering:()=>events.push('stop'),recordIrrigationStop:()=>{},Serial:{println:()=>events.push('log')}};
 compile(body(source,'checkPumpTime'),[])(env);assert.deepEqual(events,['stop','log']);checks++;
}
// Preserve the output-reference contract and count UTF-8 bytes as Arduino does.
const textParser = compile(body(source, 'parseTextCommandValue')
  .replace(/value = line.substring/, 'value.value = line.substring'),
  ['line', 'prefix', 'minBytes', 'maxBytes', 'value']);
for (const [suffix, min, max, accepted] of [
  ['abc def', 1, 63, true], [' leading', 1, 63, true],
  ['trailing ', 1, 63, true], ['  both  ', 1, 63, true],
  [' ', 1, 63, true], ['', 0, 63, true], ['', 1, 63, false],
  ['x'.repeat(63), 1, 63, true], ['x'.repeat(64), 1, 63, false],
  ['\u00e4'.repeat(31), 1, 63, true], ['\u00e4'.repeat(32), 1, 63, false],
  ['abc\n', 1, 63, false], ['abc\r', 1, 63, false], ['abc\0', 1, 63, false],
]) {
  const prefix = 'wifi set password ';
  const line = Buffer.from(prefix + suffix, 'utf8').toString('latin1');
  const output = { value: 'unchanged' };
  const error = textParser({ MAX_COMMAND_LENGTH: serialLimit }, line, prefix, min, max, output);
  assert.equal(error === '', accepted);
  assert.equal(output.value, accepted ? Buffer.from(suffix, 'utf8').toString('latin1') : 'unchanged');
  checks++;
}
for (const [line, prefix, min, max] of [
  ['wifi set ssid test', 'wifi set password ', 0, 63],
  ['wifi set password abc', '', 0, 63],
  ['wifi set password abc', 'wifi set password', 0, 63],
  ['wifi set password abc', 'wifi set password ', 64, 63],
  ['wifi set password ' + 'x'.repeat(111), 'wifi set password ', 0, 200],
]) {
  const output = { value: 'unchanged' };
  assert.notEqual(textParser({ MAX_COMMAND_LENGTH: serialLimit }, line, prefix, min, max, output), '');
  assert.equal(output.value, 'unchanged');
  checks++;
}
// Existing commands still normalize surrounding whitespace in their own copy.
const legacyCommand = compile(body(source, 'parseCommand').replace(/c.trim\(\);/, 'c = c.trim();'), ['rawCommand']);
for (const [line, expected] of [['  status  ', 'status'], ['\tconfig\t', 'config'], [' help ', 'help']]) {
  const env = environment({ factoryResetPending: false });
  env.printStatus = () => env.events.push('status');
  env.printConfig = () => env.events.push('config');
  env.printHelp = () => env.events.push('help');
  legacyCommand(env, line);
  assert.deepEqual(env.events, [expected]);
  checks++;
}
// Zone commands must retain their own pending confirmation until the handler.
for (const line of ['zones', 'zone confirm 7', 'zone off 0', 'zone set 0 name Tomaatti']) {
  const env = environment({ factoryResetPending: true, wifiClearPending: true });
  let cancellations = 0;
  env.cancelWebConfirmation = () => cancellations++;
  env.handleZoneSerial = command => env.events.push(command);
  legacyCommand(env, '  ' + line + '  ');
  assert.deepEqual(env.events, [line]);
  assert.equal(cancellations, 0);
  assert.equal(env.factoryResetPending, false);
  assert.equal(env.wifiClearPending, false);
  checks++;
}
const requestRefresh = compile(body(source, 'requestSensorRefresh'), []);
const processRefresh = compile(body(source, 'processSensorRefresh')
  .replace(/int raw;/g, 'let raw = { value: 0 };')
  .replace(/int percent;/g, 'let percent = { value: 0 };'), []);
const cachedGlobal = compile(body(source, 'cachedGlobalMoisture'), []);
const autoReading = compile(body(source, 'readGlobalMoisture')
  .replace(/int raw;/g, 'let raw = { value: 0 };')
  .replace(/int percent;/g, 'let percent = { value: 0 };')
  .replace(/values\[count\] = percent;/g, 'values[count] = percent.value;'), []);
function cacheEnvironment() {
  const env = environment();
  env.updateSensorWarning = () => {};
  env.checkPumpTime = () => {};
  env.rawToPercent = raw => raw === 0 ? 0 : 50;
  env.failSensor = -1;
  env.readSmoothedAnalog = (id, raw, tick) => {
    env.events.push('read:' + id);
    tick();
    raw.value = id === 0 ? 0 : 18000;
    return id !== env.failSensor;
  };
  env.readSensorMoisture = (id, raw, percent) => integrate(env, id, raw, percent);
  env.calculateGlobalMoisture = (values, count) => count
    ? Math.trunc(values.reduce((sum, value) => sum + value, 0) / count) : 0;
  return env;
}
{
  const env = cacheEnvironment();
  assert.equal(cachedGlobal(env), -1); // no measurement is not a dry 0 %
  requestRefresh(env); requestRefresh(env); requestRefresh(env);
  processRefresh(env);
  assert.deepEqual(env.events, ['read:0', 'read:1', 'read:2', 'read:3']);
  assert.equal(env.dryReadingCounter, 2);
  assert.equal(env.lastCheckTime, undefined); // no automatic timer touched
  assert.equal(env.sensorReadings[0].percent, 0); // genuine dry reading
  assert.equal(env.sensorReadings[0].hasReading, true);
  assert.equal(env.sensorReadings[0].lastSuccessTime, 100);
  assert.equal(cachedGlobal(env), 37);
  const reads = env.events.length;
  for (let i = 0; i < 10; i++) cachedGlobal(env);
  processRefresh(env); // no pending request
  assert.equal(env.events.length, reads);
  env.sensorRefreshInProgress = true;
  requestRefresh(env); processRefresh(env);
  assert.equal(env.sensorRefreshPending, false);
  assert.equal(env.events.length, reads);
  env.sensorRefreshInProgress = false;
  env.failSensor = 1;
  env.millis = () => 10200;
  env.state = 'WATERING';
  requestRefresh(env); processRefresh(env);
  assert.equal(env.state, 'COOLDOWN');
  assert.equal(env.dryReadingCounter, 0);
  assert.equal(env.sensorReadings[1].hasReading, true);
  assert.equal(env.sensorReadings[1].percent, 50);
  assert.equal(env.sensorReadings[1].lastAttemptValid, false);
  assert.equal(env.sensorReadings[1].lastAttemptTime, 10200);
  assert.equal(env.sensorReadings[1].lastSuccessTime, 100);
  assert.equal(env.sensorReadings[3].lastSuccessTime, 10200); // diagnostics continues
  assert.equal(cachedGlobal(env), -1);
  env.cachedGlobalMoisture = () => cachedGlobal(env);
  env.moistureModeName = () => 'Average';
  const readsBeforeDisplay = env.events.length;
  const counterBeforeDisplay = env.dryReadingCounter;
  compile(body(source, 'printCachedSensors'), [])(env);
  assert.ok(env.lines.some(line => line.includes('STALE last good raw=18000')));
  assert.ok(env.lines.some(line => line.includes('age=10100 ms')));
  assert.equal(env.events.length, readsBeforeDisplay);
  assert.equal(env.dryReadingCounter, counterBeforeDisplay);
  env.invalidateSensorReading(1);
  assert.equal(env.sensorReadings[1].hasReading, false);
  assert.equal(env.sensorReadings[1].hasAttempt, false);
  checks++;
}
{
  const env = cacheEnvironment();
  requestRefresh(env);
  assert.equal(autoReading(env), 37);
  assert.equal(env.sensorRefreshPending, false);
  processRefresh(env);
  assert.equal(env.events.length, 4); // automatic cycle satisfies pending refresh
  assert.equal(env.dryReadingCounter, 2);
  assert.equal(env.sensorReadings[4].hasAttempt, false); // disabled sensor not read
  assert.equal(setting(env, 'sensor1', 0), '');
  assert.equal(env.sensorReadings[1].hasReading, false);
  assert.equal(setting(env, 'sensor1', 1), '');
  assert.equal(cachedGlobal(env), -1);
  const calibration = compile(body(source, 'applySensorCalibration'), ['sensorId', 'dry', 'wet']);
  assert.equal(calibration(env, 0, 24000, 12000), '');
  assert.equal(env.sensorReadings[0].hasReading, false);
  checks++;
}
// Translate the new record/storage bodies with a simulated NVS blob.
// This checks transactions and failures, not ESP32 flash durability or radio behavior.
const networkSource = fs.readFileSync(path.join(__dirname, '..', 'network_settings.h'), 'utf8');
function networkFunction(name, parameters) {
  let code = body(networkSource, name)
    .replace(/NetworkSettings candidate = networkSettings;/g, 'let candidate = structuredClone(networkSettings);')
    .replace(/NetworkSettings candidate = \{\};/g, 'let candidate = {};')
    .replace(/Preferences storage;/g, 'let storage = makeStorage();')
    .replace(/nvs_handle_t handle;/g, 'let handle = {};')
    .replace(/esp_err_t error/g, 'let error')
    .replace(/sizeof\(candidate\)/g, '1')
    .replace(/offsetof\(NetworkSettings, retrySeconds\)/g, '2')
    .replace(/sizeof\(candidate\.\w+\)/g, '64')
    .replace(/&candidate/g, 'candidate').replace(/&handle/g, 'handle')
    .replace(/networkSettings = candidate;/g, 'networkSettings = structuredClone(candidate);')
    .replace(/strcpy\(candidate\.(\w+), candidate\.(\w+)\);/g, 'candidate.$1 = candidate.$2;')
    .replace(/memset\(candidate\.(\w+), 0, 64\);/g, 'candidate.$1 = "";')
    .replace(/candidate\.ssid\[0\]/g, 'candidate.ssid.length')
    .replace(/\bsize_t\b/g, 'int')
    .replace(/\(uint8_t\)value\[i\]/g, 'value.charCodeAt(i)');
  return compile(code, parameters);
}
const networkText = networkFunction('validNetworkText', ['value', 'minimum', 'maximum']);
const networkPassword = networkFunction('validWifiPassword', ['value', 'allowOpen']);
const networkStore = networkFunction('storeNetworkSettings', ['candidate']);
const networkLoad = networkFunction('loadNetworkSettings', []);
const networkClear = networkFunction('clearNetworkCredentials', []);
const networkActivate = networkFunction('activateNetworkCredentials', []);
function networkEnvironment() {
  const env = environment();
  env.networkSettingsReady = true;
  env.networkSettings = { version: 2, ssid: 'old', password: 'old-password',
    draftSsid: '', draftPassword: '', draftSsidSet: 0, draftPasswordSet: 0,
    apSsid: 'Versovahti', apPassword: 'kastelu2', authUser: 'kastelu', authPassword: 'kastelu2' };
  env.savedBlob = structuredClone(env.networkSettings);
  env.storeOpen = true; env.storeWrite = true; env.blobSize = 1;
  env.validNetworkSettings = candidate => candidate.version === 2;
  env.makeStorage = () => ({ begin: () => env.storeOpen, end() {},
    putBytes(key, value) {
      if (!env.storeWrite) return 0;
      env.savedBlob = structuredClone(value); return 1;
    },
    getBytesLength: () => env.blobSize,
    getBytes(key, target) { Object.assign(target, structuredClone(env.savedBlob)); return env.blobSize; } });
  env.storeNetworkSettings = value => networkStore(env, value);
  return env;
}
for (const [value, allowed] of [['', true], ['1234567', false], ['12345678', true],
  ['p'.repeat(63), true], ['p'.repeat(64), false], ['abcdefgh\n', false], ['abcd\0efgh', false]]) {
  const env = networkEnvironment();
  env.validNetworkText = (v, min, max) => networkText(env, v, min, max);
  assert.equal(networkPassword(env, value, true), allowed);
  if (!value) assert.equal(networkPassword(env, value, false), false);
  checks++;
}
for (const failure of ['open', 'write', 'none']) {
  const env = networkEnvironment();
  env.networkSettings.draftSsid = 'new network'; env.networkSettings.draftSsidSet = 1;
  // A partial draft must never borrow the old password.
  assert.equal(networkActivate(env), false);
  assert.equal(env.networkSettings.ssid, 'old');
  env.networkSettings.draftPassword = ' new password '; env.networkSettings.draftPasswordSet = 1;
  env.storeOpen = failure !== 'open'; env.storeWrite = failure !== 'write';
  const before = structuredClone(env.networkSettings);
  assert.equal(networkActivate(env), failure === 'none');
  if (failure === 'none') {
    assert.equal(env.networkSettings.ssid, 'new network');
    assert.equal(env.networkSettings.password, ' new password ');
    assert.equal(env.savedBlob.password, ' new password ');
    assert.equal(env.networkSettings.draftSsidSet, 0);
    env.networkSettings = {};
    networkLoad(env);
    assert.equal(env.networkSettings.password, ' new password ');
  } else assert.deepEqual(env.networkSettings, before);
  assert.ok(env.lines.every(line => !line.includes('new password')));
  checks++;
}
{
  const env = networkEnvironment();
  env.networkSettings.draftSsid = 'unfinished'; env.networkSettings.draftSsidSet = 1;
  networkStore(env, env.networkSettings);
  env.networkSettings = {};
  networkLoad(env);
  assert.equal(env.networkSettings.ssid, 'old'); // restart ignores unfinished draft
  assert.equal(env.networkSettings.draftSsid, 'unfinished');
  assert.equal(networkClear(env), true);
  assert.equal(env.networkSettings.ssid, '');
  assert.equal(env.networkSettings.password, '');
  assert.equal(env.networkSettings.draftSsidSet, 0);
  assert.equal(env.networkSettings.apPassword, 'kastelu2');
  assert.equal(env.networkSettings.authPassword, 'kastelu2');
  checks++;
}
for (const corrupt of ['size', 'version', 'open']) {
  const env = networkEnvironment();
  if (corrupt === 'size') env.blobSize = 2;
  if (corrupt === 'version') env.savedBlob.version = 99;
  if (corrupt === 'open') env.storeOpen = false;
  networkLoad(env);
  assert.equal(env.networkSettingsReady, false);
  assert.equal(networkActivate(env), false);
  checks++;
}
{
  const env = networkEnvironment();
  env.blobSize = 2; env.savedBlob.version = 1;
  networkLoad(env);
  assert.equal(env.networkSettingsReady, true);
  assert.equal(env.networkSettings.version, 2);
  assert.equal(env.networkSettings.retrySeconds, 30);
  assert.equal(env.networkSettings.password, 'old-password');
  assert.equal(env.savedBlob.version, 1); // migration never writes during startup
  checks++;
}
// Confirmation routing exercises the actual Serial parser.
for (const commands of [['factory', 'wifi clear', 'confirm'], ['wifi clear', 'factory', 'confirm'],
  ['wifi clear', 'off', 'confirm'], ['wifi clear', 'status', 'confirm'], ['confirm']]) {
  const env = environment({ factoryResetPending: false });
  env.factoryReset = () => env.events.push('factory');
  env.clearNetworkCredentials = () => env.events.push('clear');
  env.printStatus = () => env.events.push('status');
  env.stopManualWatering = () => env.events.push('off');
  for (const command of commands) legacyCommand(env, command);
  const expected = commands[0] === 'factory' ? ['clear']
    : commands[1] === 'factory' ? ['factory'] : commands[1] === 'off' ? ['off'] : [];
  assert.deepEqual(env.events, expected);
  checks++;
}
// History commands obey the same cancellation rule as other Serial commands.
for (const pending of ['factory', 'wifi clear']) {
  const env = environment({ factoryResetPending: false });
  env.factoryReset = () => env.events.push('factory');
  env.clearNetworkCredentials = () => env.events.push('clear');
  env.historyCommand = command => {
    if (!command.startsWith('history ')) return false;
    env.events.push(command); return true;
  };
  legacyCommand(env, pending);
  legacyCommand(env, 'history save');
  legacyCommand(env, 'confirm');
  assert.deepEqual(env.events, []);
  assert.equal(env.factoryResetPending, false);
  assert.equal(env.wifiClearPending, false);
  legacyCommand(env, 'history save');
  assert.deepEqual(env.events, ['history save']);
  checks++;
}
// Pump API tests execute the actual manual control functions (no timer reset mocks).
function pumpApiEnvironment(seed = {}) {
  const env = environment({ pumpStartTime: 12, lastCheckTime: 7, ...seed });
  env.millis = () => 100;
  env.anyPumpRunning = () => env.pumpRunning.some(Boolean);
  env.setPumpOutput = (id, running) => {
    assert.ok(id >= 0 && id < 4, 'No invalid index may reach output');
    env.pumpRunning[id] = running;
  };
  env.pumpsOn = () => env.pumpRunning = [...env.pumpEnabled];
  env.pumpsOff = () => env.pumpRunning.fill(false);
  for (const name of ['startManualWatering', 'stopManualWatering', 'startManualPump', 'stopManualPump']) {
    const fn = compile(body(source, name), ['id']);
    env[name] = id => fn(env, id);
  }
  return env;
}
for (const id of [-2147483648, -1, 4, 2147483647]) {
  for (const running of [false, true]) {
    const env = pumpApiEnvironment({ state: 'MANUAL', pumpRunning: [true, false, false, false] });
    const before = snapshot(env);
    assert.ok(env.controlPump(id, running));
    assert.deepEqual(snapshot(env), before);
    checks++;
  }
}
for (const state of ['IDLE', 'CHECK', 'COOLDOWN', 'WATERING', 'MANUAL']) {
  const seed = { state, pumpRunning: state === 'WATERING' || state === 'MANUAL'
    ? [true, true, true, true] : [false, false, false, false] };
  const env = pumpApiEnvironment(seed);
  assert.equal(env.controlPump(1, true), '');
  assert.equal(env.state, 'MANUAL');
  assert.equal(env.pumpStartTime, ['WATERING', 'MANUAL'].includes(state) ? 12 : 100);
  if (state === 'WATERING') assert.deepEqual(env.pumpRunning, [false, true, false, false]);
  const started = env.pumpStartTime;
  env.millis = () => 10200;
  assert.equal(env.controlPump(2, true), '');
  assert.equal(env.controlAllPumps(true), '');
  assert.equal(env.pumpStartTime, started);
  assert.equal(env.dryReadingCounter, 0);
  assert.equal(env.lastCheckTime, 7);
  assert.equal(env.controlAllPumps(false), '');
  assert.equal(env.state, 'IDLE');
  assert.ok(env.pumpRunning.every(value => !value));
  checks++;
}
for (const locked of [false, true]) {
  const env = pumpApiEnvironment({ configLoadFailed: locked, pumpEnabled: [false, false, false, false] });
  const before = snapshot(env);
  assert.ok(env.controlAllPumps(true));
  assert.ok(env.controlPump(0, true));
  assert.deepEqual(snapshot(env), before);
  env.state = 'MANUAL'; env.pumpRunning[0] = true;
  assert.equal(env.controlPump(0, false), '');
  assert.equal(env.state, 'IDLE');
  assert.equal(env.controlAllPumps(false), '');
  checks++;
}
{
  const env = pumpApiEnvironment({ state: 'WATERING', pumpRunning: [true, true, false, false] });
  assert.equal(env.controlPump(0, false), '');
  assert.equal(env.state, 'WATERING');
  assert.equal(env.controlPump(1, false), '');
  assert.equal(env.state, 'COOLDOWN');
  checks++;
}
// Relay policy migrates obsolete rapid checks without touching commissioned flags.
for (const [stored, expected] of [[30000,10800000],[899000,10800000],[900000,900000],[21600000,21600000]]) {
  const env = storageEnvironment();
  env.prefs.getULong = (key, fallback) => key === 'chk' ? stored : fallback;
  loadConfig(env);
  assert.equal(env.checkInterval, expected);
  checks++;
}
console.log('PASS: ' + checks + ' host regression cases' + (baseline ? ' including pre-refactor comparisons.' : '.'));
module.exports = { body, compile, pumpApiEnvironment };
