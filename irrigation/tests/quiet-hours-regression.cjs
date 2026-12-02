const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const { body, compile } = require('./refactor-regression.cjs');
const source = fs.readFileSync(path.join(__dirname, '..', 'alarm_quiet_hours.h'), 'utf8');
const window = compile(body(source, 'alarmQuietWindow'), ['minute', 'start', 'end']);
for (const [minute, start, end, muted] of [
  [1319, 1320, 420, false], [1320, 1320, 420, true], [0, 1320, 420, true],
  [419, 1320, 420, true], [420, 1320, 420, false], [720, 1320, 420, false],
  [479, 480, 600, false], [480, 480, 600, true], [599, 480, 600, true],
  [600, 480, 600, false], [0, 480, 480, true], [1439, 480, 480, true]
]) assert.equal(window({}, minute, start, end), muted);
const mute = compile(body(source, 'alarmQuietMuted'), []);
const env = {
  alarmQuietEnabled: true, alarmQuietStart: 1320, alarmQuietEnd: 420, time: () => 0,
  alarmQuietWindow: (...args) => window({}, ...args),
  alarmLocalMinute: () => -1
};
assert.equal(mute(env), true);
env.alarmLocalMinute = () => 720;
assert.equal(mute(env), false);
env.alarmQuietEnabled = false;
env.alarmLocalMinute = () => { throw new Error('disabled schedule consulted the clock'); };
assert.equal(mute(env), false);
console.log('PASS: quiet hours, midnight, boundary minutes, all-day mute and unknown time.');
