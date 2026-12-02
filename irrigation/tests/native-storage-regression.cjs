// Native compilation of the same header implementations used by firmware.
// Set ZIG to a portable zig executable, or CXX to a C++17 compiler executable.
const fs = require('node:fs');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const root = path.resolve(__dirname, '..');
const directory = require('../tools/project-paths.cjs').buildPath('.build-native');
fs.mkdirSync(directory, { recursive: true });
const executable = path.join(directory, process.platform === 'win32' ? 'storage.exe' : 'storage');
const compiler = process.env.ZIG || process.env.CXX || 'c++';
const args = [...(process.env.ZIG ? ['c++'] : []), '-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
  '-I', path.join(__dirname, 'native'), path.join(__dirname, 'native', 'storage.cpp'), '-o', executable];
for (const [command, parameters] of [[compiler, args], [executable, []]]) {
  const result = spawnSync(command, parameters, { cwd: root, stdio: 'inherit' });
  if (result.error) throw new Error(`Native test requires a C++17 compiler (CXX or ZIG): ${result.error.message}`);
  if (result.status !== 0) process.exit(result.status || 1);
}
