// Native execution; set ZIG or CXX as with native-storage-regression.cjs.
const fs = require('node:fs');
const path = require('node:path');
const {spawnSync} = require('node:child_process');
const root = path.resolve(__dirname, '..');
const dir = require('../tools/project-paths.cjs').buildPath('.build-native');
fs.mkdirSync(dir, {recursive: true});
const executable = path.join(dir, process.platform === 'win32' ? 'zone-controller.exe' : 'zone-controller');
const args = [...(process.env.ZIG ? ['c++', '-nostdlib++'] : []), '-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
  '-I', path.join(__dirname, 'native/zone_nvs'), path.join(__dirname, 'native/zone-controller.cpp'), '-o', executable];
for (const [command, parameters] of [[process.env.ZIG || process.env.CXX || 'c++', args], [executable, []]]) {
  const result = spawnSync(command, parameters, {cwd: root, stdio: 'inherit'});
  if (result.error) throw result.error;
  if (result.status !== 0) process.exit(result.status || 1);
}
