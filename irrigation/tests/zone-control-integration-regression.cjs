// Compiles actual firmware function bodies against deterministic fake GPIO/ADC.
const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process');
const root=path.resolve(__dirname,'..'),dir=require('../tools/project-paths.cjs').buildPath('.build-native');fs.mkdirSync(dir,{recursive:true});
const source=fs.readFileSync(path.join(root,'irrigation.ino'),'utf8');
function extract(name,sourceText=source){
 const source=sourceText; const re=new RegExp('\\b(?:void|bool|int) '+name+'\\(');const start=source.search(re);if(start<0)throw Error(name);
 const brace=source.indexOf('{',start),tokens=/\/\/[^\n]*|\/\*[^]*?\*\/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[{}]/g;
 tokens.lastIndex=brace;let depth=0;for(let m;(m=tokens.exec(source));){if(m[0]==='{')++depth;else if(m[0]==='}' && --depth===0)return source.slice(start,tokens.lastIndex);}throw Error(name);
}
const names=['setPumpOutput','anyPumpRunning','anyPumpEnabled','countEnabledSensors','pumpsOn','pumpsOff','setSensorPower','sensorPowerReady','updateSensorPower','readSensorSample','readSmoothedAnalog','readSensorMoisture','startWatering','stopWatering','enforceTankLevel','startManualWatering','stopManualWatering','startManualPump','stopManualPump','checkPumpTime','updateSystem'];
const functions=names.map(name=>extract(name));
functions.push(extract('persistRestoredZones',fs.readFileSync(path.join(root,'zone_runtime.h'),'utf8')));
functions.push(extract('loadZoneConfiguration',fs.readFileSync(path.join(root,'zone_runtime.h'),'utf8')));
functions.push(extract('collectAlarmConditions',fs.readFileSync(path.join(root,'alarm_runtime.h'),'utf8')));
fs.writeFileSync(path.join(dir,'zone-control-functions.h'),functions.join('\n'));
fs.writeFileSync(path.join(dir,'zone-control-prototypes.h'),functions.map(t=>t.slice(0,t.indexOf('{'))+';').join('\n'));
fs.writeFileSync(path.join(dir,'zone-control-types.h'),source.match(/enum State \{[^]*?};/)[0]+'\n'+source.match(/struct SensorReadingCache \{[^]*?};/)[0]);
const executable=path.join(dir,process.platform==='win32'?'zone-control-integration.exe':'zone-control-integration');
const args=[...(process.env.ZIG?['c++','-nostdlib++']:[]),'-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17','-Wall','-Wextra','-Werror',path.join(__dirname,'native/zone-control-integration.cpp'),'-o',executable];
for(const [cmd,params] of [[process.env.ZIG || process.env.CXX || 'c++',args],[executable,[]]]) {
 const r=spawnSync(cmd,params,{cwd:root,stdio:'inherit'});if(r.error)throw r.error;if(r.status!==0)process.exit(r.status||1);
}
