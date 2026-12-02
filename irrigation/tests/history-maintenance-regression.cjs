const fs=require('node:fs'),assert=require('node:assert/strict');
const api=fs.readFileSync('web_api.h','utf8');
let code=api.slice(api.indexOf('if(cJSON_GetArraySize(input)!=1||!webText(input,"confirm")'),api.indexOf('else if (path == "/api/pump-ticket")'));
code=code.slice(0,code.lastIndexOf('}'));
const run=new Function('e','with(e){'+code+'}');
for(const path of ['/api/history/clear','/api/history/initialize']) for(const worker of [null,1]) for(const pending of [false,true]) {
 const e={path,input:{},result:{},historyTaskHandle:worker,historyClear:pending,historyFormat:false,cJSON_GetArraySize:()=>1,webText:()=> 'YES',strcmp:(a,b)=>a===b?0:1,anyPumpRunning:()=>false,status:200,webError:(_r,status)=>e.status=status};
 run(e);assert.equal(e.status,!worker?503:pending?409:200);
 if(!worker&&!pending)assert.equal(e.historyClear||e.historyFormat,false);
 if(worker&&!pending)assert.equal(path.endsWith('clear')?e.historyClear:e.historyFormat,true);
}
const source=fs.readFileSync('history_runtime.h','utf8');
const {body}=require('./refactor-regression.cjs');
const get=new Function('e','sequence','r','with(e){'+body(source,'historyGet').replace(/&historyMux/g,'historyMux')+'}');
for(const seq of [3,4]){
 let locked=false;const e={historyRecords:[{sequence:4,magic:0x56534831}],historyCapacity:1,historyMux:0,portENTER_CRITICAL:()=>{assert.equal(locked,false);locked=true;},portEXIT_CRITICAL:()=>{assert.equal(locked,true);locked=false;}};
 Object.defineProperty(e,'historyFloor',{get:()=>{assert.equal(locked,true);return 4;}});
 assert.equal(get(e,seq,{}),seq===4);assert.equal(locked,false);
}
console.log('PASS: maintenance unavailable/busy guards and historyFloor read under lock. Mocked execution, not a FreeRTOS concurrency test.');

// Execute the production field comparison, translating only C++ syntax.
let settingsCode=source.slice(source.indexOf('int32_t currentSettings[35]'),source.indexOf('if(now-historyLastSummary'));
settingsCode=settingsCode.replace('int32_t currentSettings[35]={waterThreshold,targetMoisture,moistureMode};','let currentSettings=[waterThreshold,targetMoisture,moistureMode];').replace('for(int i=','for(let i=').replace('std::equal(currentSettings,currentSettings+35,previousSettings)','currentSettings.every((v,i)=>v===previousSettings[i])').replace('std::copy(currentSettings,currentSettings+35,previousSettings);','previousSettings=currentSettings.slice();');
const recordSettings=new Function('e','with(e){'+settingsCode+'}');
const env={waterThreshold:35,targetMoisture:55,moistureMode:0,sensorCalibration:Array.from({length:8},()=>({dry:24000,wet:12000})),sensorEnabled:Array(8).fill(true),sensorCalibrated:Array(8).fill(false),previousSettings:[],settingsRecorded:false,events:0,historySnapshot:t=>t,historyPush:t=>{assert.equal(t,7);env.events++;}};
recordSettings(env);recordSettings(env);assert.equal(env.events,1);
env.sensorCalibration[0]={dry:12000,wet:24000};recordSettings(env);assert.equal(env.events,2);
env.sensorCalibrated[0]=true;recordSettings(env);assert.equal(env.events,3);
recordSettings(env);assert.equal(env.events,3);
console.log('PASS: reversed calibration, calibrated flag and unchanged settings history.');

// Execute the worker's actual clear completion logic; file-I/O is tested natively.
let clearCode=source.slice(source.indexOf('    if(historyClear) {'),source.indexOf('    uint64_t now=historyNow();',source.indexOf('void historyWorker')));
clearCode=clearCode.replace('bool cleared=','let cleared=').replace(/&historyMux/g,'historyMux');
const completeClear=new Function('e','with(e){for(let tick=0;tick<1;tick++){'+clearCode+'}}');
for(const mounted of [false,true])for(const success of [false,true]){
 const e={historyClear:true,historyMounted:mounted,historyMaintenanceError:true,historyNext:9,historySaved:3,historyFloor:1,historyDiskSlots:1,io:{},historyMux:0,
 historyClearFiles:()=>success,portENTER_CRITICAL:()=>{},portEXIT_CRITICAL:()=>{},vTaskDelay:()=>{},pdMS_TO_TICKS:x=>x};
 completeClear(e);assert.equal(e.historyClear,false);assert.equal(e.historyMaintenanceError,!(mounted&&success));
 assert.equal(e.historyFloor,mounted&&success?9:1);assert.equal(e.historySaved,mounted&&success?8:3);
}
console.log('PASS: failed/unmounted clear preserves RAM boundary, latches error and releases maintenance lock; successful retry clears error.');
