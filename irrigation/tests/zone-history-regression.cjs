const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process');
const root=path.resolve(__dirname,'..'),dir=require('../tools/project-paths.cjs').buildPath('.build-native');
function run(cmd,args){const r=spawnSync(cmd,args,{cwd:root,stdio:'inherit'});if(r.error)throw r.error;if(r.status!==0)process.exit(r.status||1);}
run(process.execPath,['tests/zone-control-integration-regression.cjs']);
fs.writeFileSync(path.join(dir,'zone-history-record.h'),fs.readFileSync(path.join(root,'history_runtime.h'),'utf8').match(/struct HistoryRecord \{[^]*?};/)[0]);
const exe=path.join(dir,process.platform==='win32'?'zone-history.exe':'zone-history');
run(process.env.ZIG || process.env.CXX || 'c++',[...(process.env.ZIG?['c++','-nostdlib++']:[]),'-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17','-Wall','-Wextra','-Werror',path.join(__dirname,'native/zone-history.cpp'),'-o',exe]);run(exe,[]);
