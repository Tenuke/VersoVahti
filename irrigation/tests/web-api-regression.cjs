// Executes selected firmware security/dispatch bodies using mocked JSON and HTTP.
// Not a socket/FreeRTOS emulator; concurrency and radio require device tests.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { body, compile } = require('./refactor-regression.cjs');
const security = fs.readFileSync(path.join(__dirname, '..', 'web_security.h'), 'utf8');
const api = fs.readFileSync(path.join(__dirname, '..', 'web_api.h'), 'utf8');
const restore = fs.readFileSync(path.join(__dirname, '..', 'config_restore.h'), 'utf8');
let checks = 0;
function translated(name, parameters, source = security) {
  return compile(body(source, name)
    .replace(/now - (\w+)/g, '((now - $1) >>> 0)')
    .replace(/normalized.remove\(normalized.length\(\) - 3\);/g, 'normalized = normalized.slice(0, -3);')
    .replace(/\bsize_t\b/g, 'int')
    .replace(/unsigned char difference/g, 'int difference')
    .replace(/\(unsigned char\)expected\[i\]/g, 'expected.charCodeAt(i)')
    .replace(/\(unsigned char\)supplied\[i\]/g, 'supplied.charCodeAt(i)')
    .replace(/char c = body\[i\];/g, 'let c = body[i];'), parameters);
}
const hostAllowed = translated('webHostAllowed', ['host', 'home', 'ap']);
const originAllowed = translated('webOriginAllowed', ['origin', 'host']);
const fresh = translated('webTicketFresh', ['now', 'issued']);
const jobFresh = translated('webJobFresh', ['now', 'received']);
const tokenMatch = translated('webTokenMatches', ['expected', 'supplied']);
const flat = translated('webFlatBody', ['body']);
const base = { WEB_TICKET_MS: 5000, WEB_JOB_MS: 2000, strlen: value => value.length };
for (const [host, allowed] of [['192.168.1.7', true], ['192.168.1.7:80', true],
  ['192.168.42.1', true], ['evil.example', false], ['192.168.1.7.evil', false],
  ['', false], ['192.168.1.7:8080', false]]) {
  assert.equal(Boolean(hostAllowed(base, host, '192.168.1.7', '192.168.42.1')), allowed);
  checks++;
}
for (const origin of ['http://192.168.1.7', 'http://192.168.1.7:80']) {
  assert.equal(originAllowed(base, origin, '192.168.1.7:80'), true); checks++;
}
for (const origin of ['', 'null', 'https://192.168.1.7', 'http://evil', 'http://192.168.1.7.evil',
  'http://192.168.1.7:8080']) {
  assert.equal(originAllowed(base, origin, '192.168.1.7'), false); checks++;
}
for (const [now, issued, expected] of [[4999, 0, true], [5000, 0, false], [5001, 0, false],
  [0x1000, 0xfffffff0, true], [0x2000, 0xfffffff0, false]]) {
  assert.equal(fresh(base, now, issued), expected); checks++;
}
assert.equal(jobFresh(base, 1999, 0), true); assert.equal(jobFresh(base, 2000, 0), false); checks++;
for (const supplied of ['a'.repeat(32), 'a'.repeat(31), 'a'.repeat(33), 'b' + 'a'.repeat(31),
  'a'.repeat(31) + 'b']) {
  assert.equal(tokenMatch(base, 'a'.repeat(32), supplied), supplied === 'a'.repeat(32)); checks++;
}
for (const [value, accepted] of [['{}', true], [' {"key":"password","value":" { [ ] } "} ', true],
  ['{"x":"escaped\\\"quote"}', true], ['{"x":{"y":1}}', false], ['[1]', false],
  ['{"x":[]}', false], ['{}{}', false], ['{"x":"unterminated}', false]]) {
  assert.equal(flat(base, value), accepted); checks++;
}
assert.equal(flat(base, JSON.stringify({ value: 'literal\\u0000' })), true);
assert.equal(flat(base, JSON.stringify({ value: 'real\0null' })), false); checks++;
const basicAuth = compile(body(api, 'webBasicAuth')
  .replace(/unsigned char decoded\[100\];/g, 'let decoded = Array(100).fill(0);')
  .replace(/size_t length = 0;/g, 'let decodedSize = { value: 0 };')
  .replace(/&length/g, 'decodedSize').replace(/if \(length !=/g, 'if (decodedSize.value !=')
  .replace(/\(const unsigned char\*\)/g, '')
  .replace(/\bsize_t\b/g, 'int').replace(/unsigned char difference/g, 'int difference')
  .replace(/\^ ':'/g, '^ 58')
  .replace(/security.user\[i\]/g, 'security.user.charCodeAt(i)')
  .replace(/security.password\[i\]/g, 'security.password.charCodeAt(i)')
  .replace(/sizeof\(decoded\)/g, '100'), ['authorization', 'security']);
const authEnv = { strlen: text => text.length, memset: array => array.fill(0),
  mbedtls_base64_decode(decoded, size, length, encoded) {
    if (!/^[A-Za-z0-9+/]*={0,2}$/.test(encoded) || encoded.length % 4) return 1;
    const bytes = Buffer.from(encoded, 'base64');
    if (bytes.length > size) return 1;
    length.value = bytes.length;
    bytes.forEach((v, i) => decoded[i] = v); return 0;
  } };
for (const [credentials, accepted] of [['kastelu:kastelu2', true], ['kastelu:wrong', false],
  ['other:kastelu2', false], ['kastelu2:kastelu2', false], ['kastelu:kastelu2x', false],
  ['kastelu:kastelu', false], ['kastelu:kastelu2\0', false]]) {
  assert.equal(basicAuth(authEnv, 'Basic ' + Buffer.from(credentials).toString('base64'),
    { user: 'kastelu', password: 'kastelu2' }), accepted); checks++;
}
assert.equal(basicAuth(authEnv, 'Basic !!!', { user: 'kastelu', password: 'kastelu2' }), false); checks++;
// Exercise the actual HTTP entry guard. Error cases return before touching the job.
const httpEntry = compile(body(api, 'handleWebRequest')
  .replace(/WebSecuritySnapshot security;/g, 'let security;')
  .replace(/char smallBody\[WEB_BODY_SIZE \+ 1\];/g, 'let smallBody = [];')
  .replace(/std::unique_ptr<char\[\]> restoreBody\(.*\);/g, 'let restoreBody = null;')
  .replace(/char\* body = /g, 'let body = ')
  .replace(/const char\* status/g, 'let status').replace(/esp_err_t sent/g, 'let sent')
  .replace(/\bsize_t\b/g, 'int').replace(/req->/g, 'req.')
  .replace(/&webMux/g, 'webMux').replace(/sizeof\(webJob.path\)/g, '48'), ['req']);
const correctHeaders = { Host: '192.168.1.7', Authorization: 'Basic ' + Buffer.from('kastelu:kastelu2').toString('base64'),
  Origin: 'http://192.168.1.7', 'X-CSRF-Token': 'a'.repeat(32), 'Content-Type': 'application/json' };
for (const [overrides, method, contentLen, expected, uri] of [
  [{ Host: 'evil.example' }, 0, 0, 'invalid_host'],
  [{ Authorization: '' }, 0, 0, 'authentication_required'],
  [{ Authorization: 'Basic ' + Buffer.from('kastelu:wrong').toString('base64') }, 1, 2, 'authentication_required'],
  [{ Origin: 'http://evil.example' }, 1, 2, 'csrf_or_origin_rejected'],
  [{ Origin: '' }, 1, 2, 'csrf_or_origin_rejected'],
  [{ 'X-CSRF-Token': 'b'.repeat(32) }, 1, 2, 'csrf_or_origin_rejected'],
  [{ 'X-CSRF-Token': '' }, 1, 2, 'csrf_or_origin_rejected'],
  [{ 'Content-Type': 'application/x-www-form-urlencoded' }, 1, 2, 'invalid_body_or_content_type'],
  [{}, 1, 769, 'invalid_body_or_content_type'], [{}, 0, 2, 'invalid_body_or_content_type'],
  [{}, 1, 12289, 'invalid_body_or_content_type', '/api/config/restore'],
  [{ 'X-CSRF-Token': '' }, 1, 2000, 'csrf_or_origin_rejected', '/api/config/restore'],
  [{}, 1, 4097, 'invalid_body_or_content_type', '/api/zones/prepare'],
  [{ Authorization: '' }, 1, 2000, 'authentication_required', '/api/zones/prepare'],
  [{ Host: 'evil.example' }, 1, 2, 'invalid_host', '/api/zones/commit'],
  [{ Origin: '' }, 1, 2, 'csrf_or_origin_rejected', '/api/zones/ticket'],
  [{ 'X-CSRF-Token': '' }, 1, 2, 'csrf_or_origin_rejected', '/api/zones/manual'],
  [{}, 2, 0, 'method_not_allowed'],
]) {
  const headers = { ...correctHeaders, ...overrides };
  const env = { HTTP_GET: 0, HTTP_POST: 1, WEB_BODY_SIZE: 768, WEB_RESTORE_SIZE: 12288,
    WEB_RESTORE_PATH: '/api/config/restore', strcmp: (a, b) => a === b ? 0 : 1, webMux: {}, webJob: { state: 'IDLE' },
    webSecurity: { ready: true, revision: 1, user: 'kastelu', password: 'kastelu2',
      csrf: 'a'.repeat(32), home: '192.168.1.7', ap: '192.168.42.1' },
    portENTER_CRITICAL() {}, portEXIT_CRITICAL() {}, strlen: text => text.length,
    strchr: (text, needle) => text.includes(needle), webHeader: (req, name) => headers[name] || '',
    httpd_resp_set_hdr() {}, webHttpError: (req, status, error) => ({ status, error }) };
  env.webHostAllowed = (host, home, ap) => hostAllowed(base, host, home, ap);
  env.webOriginAllowed = (origin, host) => originAllowed(base, origin, host);
  env.webTokenMatches = (expected, supplied) => tokenMatch(base, expected, supplied);
  env.webBasicAuth = (authorization, credentials) => basicAuth(authEnv, authorization, credentials);
  const result = httpEntry(env, { method, content_len: contentLen, uri: uri || '/api/pumps/stop' });
  assert.equal(result.error, expected);
  assert.equal(env.webJob.state, 'IDLE'); checks++;
}
// Integer boundary/type checks execute the actual cJSON adapter.
const integer = compile(body(api, 'webInteger')
  .replace(/cJSON\* item/g, 'let item')
  .replace(/item->valuedouble/g, 'item.value')
  .replace(/value = \(long\)item.value;/g, 'value.value = item.value;'), ['input', 'key', 'minimum', 'maximum', 'value']);
const jsonEnv = { cJSON_GetObjectItemCaseSensitive: (object, key) => object[key],
  cJSON_IsNumber: item => typeof item?.value === 'number', isfinite: Number.isFinite, floor: Math.floor };
for (const value of [0, 3, -1, 4, 1.5, '0', true, Infinity, NaN]) {
  const out = {};
  assert.equal(integer(jsonEnv, { id: { value } }, 'id', 0, 3, out), Number.isInteger(value) && value >= 0 && value <= 3);
  checks++;
}
function ticketFunction(name) {
  return compile(body(api, name)
    .replace(/const char\* (\w+)/g, 'let $1')
    .replace(/long id;/g, 'let id = { value: 0 };')
    .replace(/\.id = id;/g, '.id = id.value;'), ['input', 'result']);
}
const issue = ticketFunction('webIssuePumpTicket'), use = ticketFunction('webUsePumpTicket');
function ticketEnvironment() {
  const env = { ...base, WEB_TICKET_COUNT: 8, NUM_PUMPS: 4, now: 100,
    webTickets: Array.from({ length: 8 }, () => ({ token: '', issued: 0, used: false })),
    sequence: 0, operations: [], errors: [] };
  env.millis = () => env.now;
  env.webText = (input, key) => typeof input[key] === 'string' ? input[key] : null;
  env.cJSON_GetArraySize = input => Object.keys(input).length;
  env.webInteger = (input, key, min, max, out) => {
    if (!Number.isInteger(input[key]) || input[key] < min || input[key] > max) return false;
    out.value = input[key]; return true;
  };
  env.strcmp = (a, b) => a === b ? 0 : 1;
  env.webTicketFresh = (now, issued) => fresh(env, now, issued);
  env.webTokenMatches = (a, b) => tokenMatch(env, a, b);
  // C++ writes into char* token; replace that assignment at the call site below.
  env.nextToken = () => (++env.sequence).toString(16).padStart(32, '0');
  env.cJSON_AddStringToObject = env.cJSON_AddNumberToObject = (result, key, value) => result[key] = value;
  env.webError = (result, status, code) => { result.status = status; result.error = code; env.errors.push(code); };
  env.controlAllPumps = running => { env.operations.push([-1, running]); return ''; };
  env.controlPump = (id, running) => { env.operations.push([id, running]); return ''; };
  return env;
}
const issuer = compile(body(api, 'webIssuePumpTicket')
  .replace(/const char\* action/g, 'let action')
  .replace(/long id;/g, 'let id = { value: 0 };')
  .replace(/\.id = id;/g, '.id = id.value;')
  .replace(/webRandomToken\(webTickets\[i\].token\);/g, 'webTickets[i].token = nextToken();'), ['input', 'result']);
{
  const env = ticketEnvironment(), result = {};
  issuer(env, { id: 2, action: 'on' }, result);
  use(env, { ticket: result.ticket }, {});
  use(env, { ticket: result.ticket }, {});
  assert.deepEqual(env.operations, [[2, true]]);
  assert.equal(env.errors.at(-1), 'expired_or_used_ticket');
  checks++;
}
{
  const env = ticketEnvironment(), result = {};
  issuer(env, { id: -1, action: 'off' }, result);
  env.now += 5000;
  use(env, { ticket: result.ticket }, {});
  assert.deepEqual(env.operations, []);
  checks++;
}
{
  const env = ticketEnvironment();
  for (let i = 0; i < 8; i++) issuer(env, { id: 0, action: 'on' }, {});
  const ninth = {}; issuer(env, { id: 0, action: 'on' }, ninth);
  assert.equal(ninth.status, 429);
  env.now += 5000; issuer(env, { id: 1, action: 'off' }, {});
  assert.equal(env.webTickets[0].id, 1);
  checks++;
}
for (const input of [{ id: 4, action: 'on' }, { id: -2, action: 'on' },
  { id: '0', action: 'on' }, { id: 0, action: 'toggle' }, { id: 0.5, action: 'on' },
  { id: 0, action: 'on', extra: true }]) {
  const env = ticketEnvironment(), result = {};
  issuer(env, input, result); assert.equal(result.status, 400);
  assert.ok(env.webTickets.every(t => t.token === '')); checks++;
}
{
  const env = ticketEnvironment();
  use(env, { ticket: 'f'.repeat(32) }, {}); // old boot / unknown command
  assert.deepEqual(env.operations, []); checks++;
}
// Execute POST dispatch and its confirmation branch, not a separate model.
const dispatcherBody = body(api, 'executeWebJob');
const postStart = dispatcherBody.indexOf('if (path == WEB_BACKUP_PATH)');
const dispatch = compile('let path = webJob.path; ' + dispatcherBody.slice(postStart)
  .replace(/const char\* (\w+)/g, 'let $1')
  .replace(/cJSON\* on/g, 'let on')
  .replace(/ConfigRestore settings\{\};/g, 'let settings = { history: { hours: 12 } };')
  .replace(/\(uint64_t\)/g, '')
  .replace(/long id, dry, wet;/g, 'let id, dry, wet;')
  .replace(/NetworkSettings candidate = networkSettings;/g, 'let candidate = structuredClone(networkSettings);')
  .replace(/strcpy\(webConfirmationAction, action\);/g, 'webConfirmationAction = action;')
  .replace(/webRandomToken\(webConfirmation\);/g, 'webConfirmation = nextToken();'), ['input', 'result']);
function confirmationEnvironment() {
  const env = ticketEnvironment();
  Object.assign(env, { state: 'IDLE', WATERING: 'WATERING', MANUAL: 'MANUAL',
    WEB_BACKUP_PATH: '/api/config/backup', WEB_RESTORE_PATH: '/api/config/restore',
    webZonePost: () => false, configLoadFailed: false, restoreFailed: false, restorePending: false,
    alarmMutedBySwitch: false,
    factoryResetPending: false, wifiClearPending: false, webConfirmation: '', webConfirmationAction: '',
    webJob: { path: '/api/confirmation' } });
  env.cancelWebConfirmation = () => { env.webConfirmation = env.webConfirmationAction = ''; };
  env.factoryReset = () => { env.operations.push('factory'); return true; };
  env.clearNetworkCredentials = () => { env.operations.push('clear'); return true; };
  env.invalidateWebPumpTickets = () => env.webTickets.forEach(t => t.token = '');
  return env;
}
const queueRestore = compile(body(restore, 'queueConfigRestore').replace(/\(uint64_t\)/g, ''), ['settings', 'body', 'result']);
for (const scenario of ['valid', 'invalid', 'running', 'capacity', 'write_failed']) {
  const env = confirmationEnvironment(), result = {};
  env.webJob.path = env.WEB_RESTORE_PATH;
  env.historyCapacity = scenario === 'capacity' ? 100 : 5000;
  env.readConfigRestore = () => scenario !== 'invalid';
  env.anyPumpRunning = () => scenario === 'running';
  let writes = 0;
  env.stageConfigRestore = () => { writes++; return scenario !== 'write_failed'; };
  env.queueConfigRestore = (...args) => queueRestore(env, ...args);
  dispatch(env, {}, result);
  assert.equal(env.restorePending, scenario === 'valid');
  assert.equal(writes, ['valid', 'write_failed'].includes(scenario) ? 1 : 0);
  assert.equal(result.error, { invalid: 'invalid_backup', running: 'stop_watering_before_restore',
    capacity: 'restore_history_capacity', write_failed: 'restore_stage_failed' }[scenario]);
  checks++;
}
const replayRestore = compile(body(restore, 'replayConfigRestore')
  .replace(/const char\* format/g, 'const format')
  .replace(/nvs_handle_t journal;/, 'let journal = {};')
  .replace(/esp_err_t error/g, 'let error')
  .replace(/size_t size = 0;/, 'let size = { value: 0 };')
  .replace(/&journal|&size/g, match => match.slice(1))
  .replace(/sizeof\(webJob.body\)/g, '12289')
  .replace(/!size\b|size >|\bsize - 1/g, match => match.replace('size', 'size.value'))
  .replace(/ConfigRestore settings\{\};/, 'let settings = candidate;')
  .replace(/cJSON\* input/g, 'let input'), []);
for (const failure of ['none', 'checkpoint', 'missing_namespace', 'missing_record', 'invalid', 'config', 'history', 'network', 'zones', 'erase']) {
  const calls = [];
  const saved = '{}\0';
  const env = {
    ESP_OK: 0, ESP_ERR_NVS_NOT_FOUND: 1, NVS_READONLY: 'read', NVS_READWRITE: 'write',
    CHECKPOINT_FORMAT: 'versovahti-checkpoint',
    webText: () => failure === 'checkpoint' ? 'versovahti-checkpoint' : null,
    strcmp: (a, b) => a === b ? 0 : 1,
    webJob: { body: '' }, NUM_PUMPS: 1, MAX_SENSORS: 1, SEC: 1000,
    pumpEnabled: [false], sensorEnabled: [false], sensorCalibrated: [false], sensorCalibration: [{}],
    candidate: { pumps: [true], sensors: [true], calibrated: [true], dry: [12], wet: [34] },
    nvs_open: (space, mode) => failure === 'missing_namespace' ? 1 : 0,
    nvs_close: () => {}, strlen: () => saved.length - 1, webRestoreBody: () => true,
    nvs_get_blob: (handle, key, buffer, size) => {
      if (failure === 'missing_record') return 1;
      size.value = saved.length;
      env.webJob.body = saved;
      return 0;
    },
    cJSON_ParseWithLengthOpts: () => ({}), cJSON_Delete: () => {},
    readConfigRestore: () => failure !== 'invalid',
    memset: () => { env.webJob.body = ''; },
    saveConfig: () => { calls.push('config'); return failure !== 'config'; },
    saveRestoredHistory: () => { calls.push('history'); return failure !== 'history'; },
    storeNetworkSettings: () => { calls.push('network'); return failure !== 'network'; },
    persistRestoredZones: () => { calls.push('zones'); return failure !== 'zones'; },
    nvs_erase_key: () => { calls.push('erase'); return failure === 'erase' ? 2 : 0; },
    nvs_commit: () => { calls.push('commit'); return 0; }
  };
  const success = ['none', 'checkpoint', 'missing_namespace', 'missing_record'].includes(failure);
  assert.equal(replayRestore(env), success);
  const ordered = ['config', 'history', 'network', 'zones', 'erase', 'commit'];
  const last = ordered.indexOf(failure);
  assert.deepEqual(calls, failure === 'checkpoint' ? ordered.filter(call => call !== 'network') :
    failure === 'none' ? ordered : ordered.slice(0, last + 1));
  checks++;
}
for (const scenario of ['valid', 'extra_field', 'load_failed', 'allocation_failed']) {
  const env = confirmationEnvironment(), result = {};
  env.webJob.path = env.WEB_BACKUP_PATH;
  env.factoryResetPending = true;
  env.configLoadFailed = scenario === 'load_failed';
  env.webConfigBackup = response => { response.backup = { version: 2 }; return scenario !== 'allocation_failed'; };
  env.cJSON_DeleteItemFromObjectCaseSensitive = (response, key) => delete response[key];
  dispatch(env, scenario === 'extra_field' ? { unexpected: true } : {}, result);
  assert.equal(result.backup?.version, scenario === 'valid' ? 2 : undefined);
  assert.equal(result.error, { extra_field: 'expected_empty_object', load_failed: 'backup_settings_unavailable',
    allocation_failed: 'out_of_memory' }[scenario]);
  assert.equal(env.factoryResetPending, true);
  assert.deepEqual(env.operations, []);
  checks++;
}
for (const action of ['factory', 'wifi_clear']) {
  const env = confirmationEnvironment(), result = {};
  dispatch(env, { action }, result);
  env.webJob.path = '/api/confirm';
  dispatch(env, { action: action === 'factory' ? 'wifi_clear' : 'factory', confirmation: result.confirmation }, {});
  assert.deepEqual(env.operations, []);
  dispatch(env, { action, confirmation: result.confirmation }, {});
  dispatch(env, { action, confirmation: result.confirmation }, {});
  assert.deepEqual(env.operations, [action === 'factory' ? 'factory' : 'clear']);
  checks++;
}
{
  const env = confirmationEnvironment(), first = {}, second = {};
  dispatch(env, { action: 'factory' }, first); dispatch(env, { action: 'wifi_clear' }, second);
  env.webJob.path = '/api/confirm';
  dispatch(env, { action: 'factory', confirmation: first.confirmation }, {});
  assert.deepEqual(env.operations, []);
  dispatch(env, { action: 'wifi_clear', confirmation: second.confirmation }, {});
  assert.deepEqual(env.operations, ['clear']); checks++;
}
{
  const env = confirmationEnvironment(), result = {};
  dispatch(env, { action: 'factory' }, result); env.state = 'WATERING';
  env.webJob.path = '/api/confirm';
  const rejected = {}; dispatch(env, { action: 'factory', confirmation: result.confirmation }, rejected);
  assert.equal(rejected.status, 409); assert.deepEqual(env.operations, []);
  assert.equal(env.webConfirmation, ''); checks++;
}
{
  const env = confirmationEnvironment(), result = {};
  dispatch(env, { action: 'factory' }, result);
  env.webJob.path = '/api/pumps/stop'; dispatch(env, {}, {});
  assert.equal(env.webConfirmation, ''); assert.equal(env.factoryResetPending, false);
  env.webJob.path = '/api/confirm'; dispatch(env, { action: 'factory', confirmation: result.confirmation }, {});
  assert.ok(!env.operations.includes('factory')); checks++;
}
// Read-only history POSTs preserve a pending confirmation token.
{
  const env = confirmationEnvironment(), result = {};
  dispatch(env, { action: 'factory' }, result);
  env.webJob.path = '/api/history/query';
  env.webHistoryQuery = () => {};
  dispatch(env, { after: 0 }, {});
  env.webJob.path = '/api/confirm';
  dispatch(env, { action: 'factory', confirmation: result.confirmation }, {});
  assert.deepEqual(env.operations, ['factory']); checks++;
}
// Alarm POSTs use the same guarded dispatcher and require an empty object.
for (const route of ['/api/alarm/ack', '/api/alarm/test']) {
  const env = confirmationEnvironment(); env.webJob.path = route;
  env.acknowledgeAlarms = () => env.operations.push('ack');
  env.testAlarmOutput = () => { env.operations.push('test'); return true; };
  dispatch(env, { extra: 1 }, {}); assert.deepEqual(env.operations, []); checks++;
  dispatch(env, {}, {}); assert.deepEqual(env.operations, [route.endsWith('ack') ? 'ack' : 'test']); checks++;
}
{
  const env = confirmationEnvironment(); env.webJob.path = '/api/alarm/test';
  env.testAlarmOutput = () => false;
  const result = {}; dispatch(env, {}, result); assert.equal(result.status, 409); checks++;
}
{
  const env = confirmationEnvironment(); env.webJob.path = '/api/alarm/test';
  env.alarmMutedBySwitch = true; env.testAlarmOutput = () => false;
  const result = {}; dispatch(env, {}, result);
  assert.equal(result.status, 409); assert.equal(env.errors.at(-1), 'alarm_output_muted'); checks++;
}
// Source invariants supplement simulations for async integration points.
assert.ok(api.includes('webJob.revision != webSecurity.revision'));
assert.ok(api.includes('webJob.state == WEB_DONE'));
assert.ok(!api.includes('Access-Control-Allow-Origin'));
// Exercise the one-slot lifecycle: no stale queued mutation, cancellation frees
// the slot without signalling an unrelated future request.
const processJob = compile(body(api, 'processWebJob')
  .replace(/cJSON\* (\w+)/g, 'let $1').replace(/&webMux/g, 'webMux')
  .replace(/strcpy\(webJob.response, ("(?:\\.|[^"\\])*")\);/g, 'webJob.response = $1;')
  .replace(/sizeof\(webJob.response\)/g, '12288').replace(/sizeof\(webJob.body\)/g, '12289'), []);
for (const scenario of ['valid', 'expired', 'new_revision', 'unavailable', 'cancelled', 'bad_json', 'no_job']) {
  const env = { ...base, WEB_WAITING: 'waiting', WEB_WORKING: 'working', WEB_DONE: 'done',
    WEB_CANCELLED: 'cancelled', WEB_IDLE: 'idle', webMux: {},
    WEB_BACKUP_PATH: '/api/config/backup', WEB_RESTORE_PATH: '/api/config/restore', strcmp: (a, b) => a === b ? 0 : 1,
    webJob: { state: scenario === 'no_job' ? 'idle' : 'waiting', post: true, received: 0,
      revision: 1, body: '{}', response: '' },
    webSecurity: { ready: scenario !== 'unavailable', revision: scenario === 'new_revision' ? 2 : 1, boot: 'boot' },
    operations: 0, signals: 0, now: scenario === 'expired' ? 2000 : 100 };
  env.portENTER_CRITICAL = env.portEXIT_CRITICAL = () => {};
  env.millis = () => env.now;
  env.webJobFresh = (now, received) => jobFresh(base, now, received);
  env.cJSON_CreateObject = () => ({});
  env.cJSON_ParseWithLengthOpts = () => {
    if (scenario === 'cancelled') env.webJob.state = 'cancelled';
    return scenario === 'bad_json' ? null : {};
  };
  env.webUniqueKeys = input => !!input;
  env.executeWebJob = () => env.operations++;
  env.webError = (result, status, error) => { env.webJob.status = status; result.ok = false; result.error = error; };
  env.cJSON_AddBoolToObject = env.cJSON_AddStringToObject = (result, key, value) => result[key] = value;
  env.cJSON_PrintPreallocated = result => { env.webJob.response = JSON.stringify(result); return true; };
  env.cJSON_Delete = () => {};
  env.webCompleted = {}; env.xSemaphoreGive = () => env.signals++;
  processJob(env);
  assert.equal(env.operations, scenario === 'valid' ? 1 : 0);
  assert.equal(env.webJob.state, ['no_job', 'cancelled'].includes(scenario) ? 'idle' : 'done');
  assert.equal(env.signals, ['no_job', 'cancelled'].includes(scenario) ? 0 : 1);
  checks++;
}
const firmware = fs.readFileSync(path.join(__dirname, '..', 'irrigation.ino'), 'utf8');
for (const name of ['stopWatering', 'stopManualWatering', 'stopManualPump', 'factoryReset']) {
  assert.ok(body(firmware, name).includes('invalidateWebPumpTickets()')); checks++;
}
console.log('PASS: ' + checks + ' web security/API regression cases.');
