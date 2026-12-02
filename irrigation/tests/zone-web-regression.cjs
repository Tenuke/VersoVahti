// Real JSON, production endpoint bodies, controller, and runtime; fake ADC/GPIO/NVS.
const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process');
const root=path.resolve(__dirname,'..'),dir=require('../tools/project-paths.cjs').buildPath('.build-native');
function run(cmd,args){const r=spawnSync(cmd,args,{cwd:root,stdio:'inherit'});if(r.error)throw r.error;if(r.status!==0)process.exit(r.status||1);}
run(process.execPath,['tests/zone-control-integration-regression.cjs']);
function extract(file,name){const s=fs.readFileSync(path.join(root,file),'utf8'),start=s.search(new RegExp('(?:bool|void|const char\\*) '+name+'\\('));if(start<0)throw Error(name);const tokens=/\/\/[^\n]*|\/\*[^]*?\*\/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|[{}]/g;tokens.lastIndex=s.indexOf('{',start);let depth=0;for(let m;(m=tokens.exec(s));){if(m[0]==='{')++depth;else if(m[0]==='}' && --depth===0)return s.slice(start,tokens.lastIndex);}throw Error(name);}
fs.writeFileSync(path.join(dir,'zone-web-functions.h'),['webError','webInteger','webText','cancelWebConfirmation'].map(n=>extract('web_api.h',n)).concat(['webTicketFresh','webTokenMatches'].map(n=>extract('web_security.h',n))).join('\n'));
const cjson=process.env.CJSON_DIR || path.join(require('../tools/project-paths.cjs').toolsRoot, 'cjson-1.7.19'),obj=path.join(dir,'zone-test-cjson.o');
run(process.env.ZIG || process.env.CC || 'cc',[...(process.env.ZIG?['cc']:[]),'-std=c99','-I',cjson,'-c',path.join(cjson,'cJSON.c'),'-o',obj]);
const exe=path.join(dir,process.platform==='win32'?'zone-web.exe':'zone-web');
run(process.env.ZIG || process.env.CXX || 'c++',[...(process.env.ZIG?['c++','-nostdlib++']:[]),'-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17','-Wall','-Wextra','-Werror','-I',cjson,obj,path.join(__dirname,'native/zone-web.cpp'),'-o',exe]);run(exe,[]);
