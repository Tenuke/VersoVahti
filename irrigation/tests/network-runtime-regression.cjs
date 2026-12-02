// Executes the timing/control bodies with simulated Wi-Fi calls, not a radio emulator.
// Run: node tests/network-runtime-regression.cjs
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const { body, compile } = require('./refactor-regression.cjs');
const source = fs.readFileSync(path.join(__dirname, '..', 'network_runtime.h'), 'utf8');
let checks = 0;
function functionBody(name) {
  return body(source, name)
    .replace(/networkSettings.ssid\[0\] != '\\0'/g, 'networkSettings.ssid.length > 0')
    .replace(/now - (\w+)/g, '((now - $1) >>> 0)');
}
const required = compile(functionBody('accessPointRequired'), ['now', 'connected', 'hasCredentials']);
const update = compile(functionBody('updateNetwork'), ['now']);
const startStation = compile(functionBody('startNetworkStation'), ['now']);
function environment(ssid = 'home') {
  const env = {
    networkSettings: { ssid, password: 'secret-password', apIp: '192.168.42.1', apMask: '255.255.255.0',
      fallbackSeconds: 60, closeSeconds: 60, manualSeconds: 3600, retrySeconds: 30 },
    networkSettingsReady: true, networkRuntimeStarted: false,
    networkConnectRequested: false, networkDisconnectRequested: false,
    networkApReconfigureRequested: false, stationStartPending: false,
    stationConnected: false, accessPointRunning: false, manualAccessPoint: false,
    accessPointSwitchOn: false, accessPointAttempted: false, accessPointConflict: false,
    stationLostTime: 0, stationConnectedTime: 0, stationAttemptTime: 0,
    accessPointAttemptTime: 0, manualAccessPointTime: 0,
    WL_CONNECTED: 3, INADDR_NONE: 0, connected: false, link: false, ip: [192, 168, 1, 7],
    overlap: false, calls: [], lines: [],
    invalidateWebPumpTickets: () => {},
  };
  let line = '';
  env.Serial = { print(v) { line += String(v); }, println(v = '') { env.lines.push(line + v); line = ''; } };
  env.WiFi = {
    STA: { connected: () => env.link },
    status: () => env.connected ? 3 : 6,
    localIP: () => env.ip,
    persistent: value => env.calls.push(['persistent', value]),
    enableSTA: value => { env.calls.push(['STA', value]); return true; },
    setAutoReconnect: value => env.calls.push(['auto', value]),
    disconnect: (...args) => { env.calls.push(['disconnect', ...args]); env.connected = false; return true; },
    config: (...args) => { env.calls.push(['DHCP', ...args]); return true; },
    begin: () => { assert.equal(env.link, false); env.calls.push(['begin']); },
  };
  env.startNetworkStation = now => startStation(env, now);
  env.startNetworkAccessPoint = now => {
    env.calls.push(['AP start']); env.accessPointRunning = true;
    env.accessPointAttempted = true; env.accessPointAttemptTime = now;
  };
  env.stopNetworkAccessPoint = () => { env.calls.push(['AP stop']); env.accessPointRunning = false; };
  env.networkApAddressAllowed = () => !env.overlap;
  env.accessPointRequired = (now, connected, configured) => required(env, now, connected, configured);
  return env;
}
{
  const env = environment(''); update(env, 100);
  assert.equal(env.accessPointRunning, true);
  assert.ok(!env.calls.some(c => c[0] === 'begin'));
  checks++;
}
{
  const env = environment(); update(env, 0); update(env, 59999);
  assert.equal(env.accessPointRunning, false);
  update(env, 60000);
  assert.equal(env.accessPointRunning, true);
  assert.equal(env.calls.filter(c => c[0] === 'begin').length, 2);
  assert.equal(env.stationLostTime, 0); // retries never postpone fallback
  env.connected = true; env.link = true;
  update(env, 61000); update(env, 120999);
  assert.equal(env.accessPointRunning, true);
  update(env, 121000); assert.equal(env.accessPointRunning, false);
  env.connected = false; env.link = false;
  update(env, 130000); update(env, 189999);
  assert.equal(env.accessPointRunning, false);
  update(env, 190000); assert.equal(env.accessPointRunning, true);
  checks++;
}
{
  const env = environment(); env.networkRuntimeStarted = true;
  env.manualAccessPoint = true; env.manualAccessPointTime = 100;
  env.connected = true; env.link = true;
  update(env, 100); update(env, 3600099); assert.equal(env.accessPointRunning, true);
  update(env, 3600100); assert.equal(env.accessPointRunning, false);
  env.manualAccessPoint = true; env.manualAccessPointTime = 3600100;
  env.accessPointSwitchOn = true;
  update(env, 7200100); assert.equal(env.accessPointRunning, true);
  assert.equal(env.manualAccessPoint, false);
  env.accessPointSwitchOn = false;
  update(env, 7200101); assert.equal(env.accessPointRunning, false);
  checks++;
}
{
  const env = environment(''); env.manualAccessPoint = true;
  update(env, 0); env.manualAccessPoint = false; update(env, 1);
  assert.equal(env.accessPointRunning, true); // ap off cannot suppress recovery
  checks++;
}
{
  const env = environment(); update(env, 0); update(env, 60000);
  env.connected = true; env.link = true; update(env, 61000);
  env.connected = false; env.link = false; update(env, 62000);
  assert.equal(env.accessPointRunning, true); // lost connection cancels closure, never closes AP
  env.connected = true; env.link = true; update(env, 63000);
  update(env, 122999); assert.equal(env.accessPointRunning, true);
  update(env, 123000); assert.equal(env.accessPointRunning, false);
  checks++;
}
{
  const env = environment(); update(env, 0);
  env.connected = true; env.link = true; update(env, 1);
  env.networkConnectRequested = true;
  update(env, 2);
  assert.equal(env.stationStartPending, true);
  assert.equal(env.calls.filter(c => c[0] === 'begin').length, 1);
  env.link = false;
  update(env, 3);
  assert.equal(env.stationStartPending, false);
  assert.equal(env.calls.filter(c => c[0] === 'begin').length, 2);
  assert.ok(env.calls.filter(c => c[0] === 'disconnect').every(c => c[3] === 0));
  checks++;
}
{
  const env = environment(); update(env, 0);
  env.networkSettings.ssid = ''; env.networkDisconnectRequested = true;
  update(env, 1);
  assert.equal(env.accessPointRunning, true);
  assert.equal(env.stationConnected, false);
  checks++;
}
{
  const env = environment(); env.networkSettingsReady = false;
  update(env, 0); assert.deepEqual(env.calls, []);
  checks++;
}
{
  const env = environment(); update(env, 0);
  env.connected = true; env.link = true; env.overlap = true;
  env.manualAccessPoint = true;
  update(env, 1); assert.equal(env.accessPointRunning, false);
  assert.ok(env.lines.some(line => line.includes('overlap')));
  env.overlap = false; update(env, 2); assert.equal(env.accessPointRunning, true);
  env.networkApReconfigureRequested = true;
  update(env, 3);
  assert.deepEqual(env.calls.slice(-2), [['AP stop'], ['AP start']]);
  checks++;
}
{
  const env = environment(); env.stationLostTime = 0xfffffff0;
  assert.equal(required(env, 0x0000ea4f, false, true), false); // elapsed 59999
  assert.equal(required(env, 0x0000ea50, false, true), true); // elapsed 60000
  checks++;
}
assert.ok(!/while\s*\(|\bdelay\s*\(/.test(source));
// Execute the lease arithmetic with unsigned 32-bit bitwise results.
const lease = compile(body(source, 'accessPointLeaseRange')
  .replace(/\(a & m\)/g, '((a & m) >>> 0)')
  .replace(/\(a \| ~m\)/g, '((a | ~m) >>> 0)')
  .replace(/\bstart\b/g, 'range.start').replace(/\bend\b/g, 'range.end'), ['a', 'm', 'range']);
for (let prefix = 8; prefix <= 30; prefix++) {
  const mask = (0xffffffff << (32 - prefix)) >>> 0;
  const base = (0xc0a82a00 & mask) >>> 0;
  const broadcast = (base | ~mask) >>> 0;
  for (const address of [base + 1, broadcast - 1, Math.floor((base + broadcast) / 2)]) {
    const range = {};
    assert.equal(lease({}, address, mask, range), true);
    assert.ok(range.start > base && range.end < broadcast);
    assert.ok(address < range.start || address > range.end);
    assert.ok(range.end >= range.start && range.end - range.start <= 1);
    checks++;
  }
}
console.log('PASS: ' + checks + ' Wi-Fi runtime regression cases.');
