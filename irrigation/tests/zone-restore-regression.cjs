// Real cJSON and production C++ functions; fake storage, no hardware access.
const fs=require('fs'), path=require('path'), {spawnSync}=require('child_process');
const root=path.resolve(__dirname,'..');
const cjson=process.env.CJSON_DIR || path.join(require('../tools/project-paths.cjs').toolsRoot, 'cjson-1.7.19');
const dir=require('../tools/project-paths.cjs').buildPath('.build-native');fs.mkdirSync(dir,{recursive:true});


function functionSource(file,name){
  const text=fs.readFileSync(path.join(root,file),'utf8');
  const start=text.search(new RegExp('(?:bool|const char\\*) '+name+'\\('));
  if(start<0)throw Error(name);
  const tokens=/\/\/[^\n]*|\/\*[^]*?\*\/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[{}]/g;
  tokens.lastIndex=text.indexOf('{',start);
  let depth=0;
  for(let token;(token=tokens.exec(text));){if(token[0]==='{')++depth;else if(token[0]==='}' && --depth===0)return text.slice(start,tokens.lastIndex);}
  throw Error('Unclosed '+name);
}
const network=fs.readFileSync('network_settings.h','utf8');
const fixture=network.slice(network.indexOf('struct NetworkSettings'),network.indexOf('NetworkSettings networkSettings ='));
const history=fs.readFileSync('history_runtime.h','utf8').match(/struct HistorySettings[^]*?};/)[0];
const functions=['webInteger','webText','webUniqueKeys','webIrrigationSettings'].map(n=>functionSource('web_api.h',n));
functions.push(functionSource('history_web.h','webHistorySettings'));
fs.writeFileSync(path.join(dir,'zone-restore-replay.h'),functionSource('config_restore.h','replayConfigRestore'));
fs.writeFileSync(path.join(dir,'zone-restore-body.h'),functionSource('web_api.h','webRestoreBody'));
fs.writeFileSync(path.join(dir,'zone-restore-fixture.h'),fixture+'\n'+history+'\n');
fs.writeFileSync(path.join(dir,'zone-restore-functions.h'),functions.join('\n'));
const exe=path.join(dir,process.platform==='win32'?'zone-restore.exe':'zone-restore');
const compiler=process.env.ZIG || process.env.CXX || 'c++';
const args=[...(process.env.ZIG?['c++','-nostdlib++']:[]),'-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17','-Wall','-Wextra','-Werror','-I',cjson,
  '-x','c',path.join(cjson,'cJSON.c'),'-x','c++',path.join(__dirname,'native/zone-restore.cpp'),'-o',exe];
// cJSON is C99. Compile it separately so C++ flags never affect its C build.
const cObject=path.join(dir,'zone-test-cjson.o');
const cc=process.env.ZIG || process.env.CC || 'cc';
const cArgs=[...(process.env.ZIG?['cc']:[]),'-std=c99','-I',cjson,'-c',path.join(cjson,'cJSON.c'),'-o',cObject];
const cppArgs=args.slice(0,args.indexOf('-x')).concat(cObject,path.join(__dirname,'native/zone-restore.cpp'),'-o',exe);
for(const [command,parameters] of [[cc,cArgs],[compiler,cppArgs],[exe,[]]]) {
  const result=spawnSync(command,parameters,{cwd:root,stdio:'inherit'});
  if(result.error)throw result.error;
  if(result.status!==0)process.exit(result.status||1);
}
