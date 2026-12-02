const fs=require('node:fs'),assert=require('node:assert/strict');const {body,compile}=require('./refactor-regression.cjs');
const source=fs.readFileSync('history_runtime.h','utf8');
const retained=compile(body(source,'historyRetained').replace(/\(uint64_t\)/g,'').replace(/uint64_t /g,'let ').replace(/std::max/g,'Math.max').replace('HistorySettings settings;','let settings;').replace('settings=historySettings;','settings=structuredClone(historySettings);').replace(/&historyMux/g,'historyMux'),['r']);
const e={historySettings:{rawDays:7,summaryDays:365,eventDays:7,pumpDays:365,errorDays:2},historyBoot:2,historyMux:0,portENTER_CRITICAL:()=>{},portEXIT_CRITICAL:()=>{},historyUtc:()=>2000000000,historyNow:()=>100000};
for(const [type,days]of [[1,7],[2,7],[3,7],[4,365],[8,365],[9,365],[5,365],[6,2],[12,7],[13,7],[14,365],[15,365]]){assert.equal(retained(e,{type,utc:2000000000-days*86400+1}),true);assert.equal(retained(e,{type,utc:2000000000-days*86400}),false);}
assert.equal(retained(e,{type:1,utc:0,boot:1,uptime:0}),true);
const env={historySettings:{hours:12,rawDays:7,summaryDays:365,eventDays:7,pumpDays:365,errorDays:7},historyCapacity:16384,historyMux:0,portENTER_CRITICAL:()=>{},portEXIT_CRITICAL:()=>{},storage:{begin:()=>true,putUInt:()=>4,end:()=>{}}};
let c=body(source,'historySet').replace('HistorySettings candidate=historySettings;','let candidate=structuredClone(historySettings);').replace('Preferences p;','let p=storage;').replace(/\(uint64_t\)/g,'').replace(/uint64_t /g,'let ').replace(/std::max/g,'Math.max').replace('HistorySettings settings;','let settings;').replace('settings=historySettings;','settings=structuredClone(historySettings);').replace(/&historyMux/g,'historyMux').replace(/&historyMux/g,'historyMux');const settings=compile(c,['key','value']);
for(const h of [6,8,12,24,48,96,168])assert.equal(settings(env,'hours',h),'');
for(const h of [0,5,7,13,169])assert.ok(settings(env,'hours',h));
env.historyCapacity=2048;assert.ok(settings(env,'hours',168));assert.equal(settings(env,'hours',12),'');
for(const k of ['raw','summary','events','pumps','errors']){assert.equal(settings(env,k,30),'');assert.ok(settings(env,k,0));}
env.storage.putUInt=()=>0;assert.ok(settings(env,'raw',1));assert.equal(env.historySettings.rawDays,30);
// Exercise the actual save branch; unavailable storage must not report success.
const commandBody=body(source,'historyCommand');
const saveCommand=compile(commandBody.slice(0,commandBody.indexOf('if(!c.startsWith'))+'return false;',['c']);
for(const [mounted,worker] of [[false,null],[true,null],[false,1],[true,1]]){
 const messages=[];const state={historyMounted:mounted,historyTaskHandle:worker,historyForce:false,Serial:{println:text=>messages.push(text)}};
 assert.equal(saveCommand(state,'history save'),true);
 assert.equal(state.historyForce,Boolean(mounted&&worker));
 assert.match(messages[0],mounted&&worker?/queued/:/unavailable/);
}
console.log('PASS: actual history retention, all seven flush intervals, RAM rejection, failed settings persistence and save availability.');
