// Shared locations for generated files and locally installed dependencies.
const fs = require('node:fs');
const path = require('node:path');
const os = require('node:os');
const config = require('./project-paths.json');
const toolsRoot = path.resolve(process.env.VERSOVAHTI_TOOLS_ROOT ||
  (process.platform === 'win32' ? config.toolsRoot : path.join(os.homedir(), '.local/share/versovahti/tools')));
const buildRoot = path.resolve(process.env.VERSOVAHTI_BUILD_ROOT ||
  (process.platform === 'win32' ? config.buildRoot : path.join(os.tmpdir(), 'versovahti/irrigation')));
function buildPath(...parts) {
  const directory = path.join(buildRoot, ...parts);
  fs.mkdirSync(directory, { recursive: true });
  return directory;
}
const zig = path.join(toolsRoot, 'zig-x86_64-windows-0.15.2', 'zig.exe');
if (process.platform === 'win32' && !process.env.ZIG && !process.env.CXX && fs.existsSync(zig)) {
  process.env.ZIG = zig;
}
module.exports = { toolsRoot, buildRoot, buildPath };
