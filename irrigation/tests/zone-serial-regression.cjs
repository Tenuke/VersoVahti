// Arduino String substitute, production command handler/runtime, fake hardware/NVS.
const path=require('path'),{spawnSync}=require('child_process');
const root=path.resolve(__dirname,'..');
function run(cmd,args){const r=spawnSync(cmd,args,{cwd:root,stdio:'inherit'});if(r.error)throw r.error;if(r.status!==0)process.exit(r.status||1);}
run(process.execPath,['tests/zone-control-integration-regression.cjs']);
const exe=path.join(require('../tools/project-paths.cjs').buildPath('.build-native'),process.platform==='win32'?'zone-serial.exe':'zone-serial');
run(process.env.ZIG || process.env.CXX || 'c++',[...(process.env.ZIG?['c++','-nostdlib++']:[]),'-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17','-Wall','-Wextra','-Werror',path.join(__dirname,'native/zone-serial.cpp'),'-o',exe]);run(exe,[]);
