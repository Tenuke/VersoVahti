const fs = require('node:fs');
const assert = require('node:assert/strict');
const {body, compile} = require('./refactor-regression.cjs');
const source = fs.readFileSync('irrigation.ino','utf8');
const env = {LOW:0,HIGH:1,SENSOR_POWER_CONTROL_PIN:6,sensorPowerOn:false,sensorPowerStarted:0,sensorPowerLastUse:0,
 SENSOR_POWER_SETTLE_MS:1000,SENSOR_POWER_HOLD_MS:15000,SENSOR_MEASUREMENT_INTERVAL_MS:1000,
 state:'IDLE',CHECK:'CHECK',WATERING:'WATERING',MANUAL:'MANUAL',IDLE:'IDLE',COOLDOWN:'COOLDOWN',
 zoneModeSelected:()=>false, now:0,events:[],countEnabledSensors:()=>1};
env.millis=()=>env.now; env.digitalWrite=(pin,value)=>env.events.push([pin,value]);
for(const name of ['setSensorPower','sensorPowerReady','updateSensorPower']) {
 const fn=compile(body(source,name).replace(/millis\(\) - (\w+)/g,'((millis() - $1) >>> 0)'),name==='setSensorPower'?['on']:[]);
 env[name]=(...args)=>fn(env,...args);
}
assert.equal(env.sensorPowerReady(),false); assert.deepEqual(env.events,[[6,0]]);
env.now=999; assert.equal(env.sensorPowerReady(),false);
env.now=1000; assert.equal(env.sensorPowerReady(),true);
for(const state of ['CHECK','WATERING','MANUAL']) {env.state=state; env.now+=20000;env.updateSensorPower();assert.equal(env.sensorPowerOn,true);}
env.state='IDLE'; env.now+=14999; env.updateSensorPower(); assert.equal(env.sensorPowerOn,true);
env.now++;env.updateSensorPower();assert.equal(env.sensorPowerOn,false);assert.deepEqual(env.events,[[6,0],[6,1]]);
// Real state machine: initial check, warmup, three dry confirmations in one session.
Object.assign(env,{configLoadFailed:false,hasScheduledMeasurement:false,lastCheckTime:0,checkInterval:10800000,
 dryReadingCounter:0,dryReadingsRequired:3,waterThreshold:35,targetMoisture:55,lastMoistureSampleTime:0,
 checkPumpTime:()=>{},enforceTankLevel:()=>{},tankBlocksAutomatic:()=>false,
 Serial:{print:()=>{},println:()=>{}},reads:0,
 readGlobalMoisture:()=>{env.reads++;return 20;},startWatering:()=>{env.state='WATERING';},hasAutomaticMoisture:false});
const update=compile(body(source,'updateSystem'),['now']);
update(env,env.now);assert.equal(env.state,'CHECK');
update(env,env.now);assert.equal(env.reads,0);
env.now+=1000;update(env,env.now);assert.equal(env.dryReadingCounter,1);
env.now+=999;update(env,env.now);assert.equal(env.reads,1);
env.now++;update(env,env.now);assert.equal(env.dryReadingCounter,2);
env.now+=1000;update(env,env.now);assert.equal(env.state,'WATERING');assert.equal(env.reads,3);
update(env,env.now);assert.equal(env.reads,3);
env.now+=1000;update(env,env.now);assert.equal(env.reads,4);
assert.equal(env.events.filter(e=>e[1]===0).length,2);
// Long idle interval is respected after a completed cycle.
env.state='IDLE';env.now=env.lastCheckTime+10800000-1;update(env,env.now);assert.equal(env.state,'IDLE');
env.now++;update(env,env.now);assert.equal(env.state,'CHECK');
console.log('PASS: sensor relay warmup, hold, burst, watering and idle scheduling.');

// Wet and failed confirmations abort the burst without starting a pump.
for(const reading of [50,-1]) {
 env.state='CHECK';env.dryReadingCounter=1;env.now+=2000;
 env.readGlobalMoisture=()=>reading;
 update(env,env.now);assert.equal(env.state,'IDLE');assert.equal(env.dryReadingCounter,0);
}
// Unsigned elapsed time also releases power over millis rollover.
env.sensorPowerOn=true;env.state='IDLE';env.sensorPowerLastUse=0xfffffff0;env.now=15000;
env.updateSensorPower();assert.equal(env.sensorPowerOn,false);
console.log('PASS: wet/error abort and relay timer rollover.');
