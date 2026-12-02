// Real cJSON and production C++ functions; fake storage, no hardware access.
const fs=require('fs'), path=require('path'), {spawnSync}=require('child_process');
const root=path.resolve(__dirname,'..');
const cjson=process.env.CJSON_DIR || path.join(require('../tools/project-paths.cjs').toolsRoot, 'cjson-1.7.19');
const dir=require('../tools/project-paths.cjs').buildPath('.build-native');fs.mkdirSync(dir,{recursive:true});
const exe=path.join(dir,process.platform==='win32'?'zone-json.exe':'zone-json');
const compiler=process.env.ZIG || process.env.CXX || 'c++';
const args=[...(process.env.ZIG?['c++','-nostdlib++']:[]),'-I', require('../tools/project-paths.cjs').buildPath('.build-native'), '-std=c++17','-Wall','-Wextra','-Werror','-I',cjson,
  '-x','c',path.join(cjson,'cJSON.c'),'-x','c++',path.join(__dirname,'native/zone-json.cpp'),'-o',exe];
// cJSON is C99. Compile it separately so C++ flags never affect its C build.
const cObject=path.join(dir,'zone-test-cjson.o');
const cc=process.env.ZIG || process.env.CC || 'cc';
const cArgs=[...(process.env.ZIG?['cc']:[]),'-std=c99','-I',cjson,'-c',path.join(cjson,'cJSON.c'),'-o',cObject];
const cppArgs=args.slice(0,args.indexOf('-x')).concat(cObject,path.join(__dirname,'native/zone-json.cpp'),'-o',exe);
for(const [command,parameters] of [[cc,cArgs],[compiler,cppArgs],[exe,[]]]) {
  const result=spawnSync(command,parameters,{cwd:root,stdio:'inherit'});
  if(result.error)throw result.error;
  if(result.status!==0)process.exit(result.status||1);
}
