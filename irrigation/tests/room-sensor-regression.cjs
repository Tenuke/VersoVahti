const assert=require('node:assert/strict'), fs=require('node:fs');
const {body}=require('./refactor-regression.cjs');
const source=fs.readFileSync('room_sensor.h','utf8');
function fn(name,args=[]) {
 let code=body(source,name).replace(/uint8_t bytes\[6\];/g,'let bytes=Array(6);').replace(/\(uint8_t\)/g,'').replace(/\b(?:unsigned long|uint8_t|float|int|bool)\s+/g,'let ').replace(/(\d+\.\d+)f/g,'$1').replace(/now - (\w+)/g,'((now - $1) >>> 0)');
 return new Function('e',...args,'with(e){'+code+'}');
}
const crc=fn('roomCrcValid',['first','second','expected']);
assert.equal(crc({},0xbe,0xef,0x92),true);assert.equal(crc({},0xbe,0xef,0x93),false);
function checksum(a,b){for(let c=0;c<256;c++)if(crc({},a,b,c))return c;}
const frame=[0x66,0x66,checksum(0x66,0x66),0x80,0,checksum(0x80,0)];
const e={i2cReady:true,now:0,ROOM_SENSOR_ADDRESS:0x44,ROOM_INTERVAL_MS:30000,ROOM_STALE_MS:90000,roomHasReading:false,roomLastAttemptValid:false,roomPending:false,roomAttempted:false,roomAttemptTime:0,roomSuccessTime:0,roomTemperature:0,roomHumidity:0,commands:0,ack:0,size:6,index:0,frame};
e.millis=()=>e.now;e.constrain=(v,l,h)=>Math.max(l,Math.min(h,v));e.roomCrcValid=(...a)=>crc(e,...a);
e.Wire={beginTransmission:a=>assert.equal(a,0x44),write:c=>{assert.equal(c,0xfd);e.commands++;},endTransmission:()=>e.ack,requestFrom:()=>{e.index=0;return e.size;},read:()=>e.frame[e.index++]};
const update=fn('updateRoomSensor');const valid=fn('roomReadingValid',['now']);
update(e);assert.equal(e.roomPending,true);e.now=9;update(e);assert.equal(e.roomHasReading,false);
e.now=10;update(e);assert.equal(e.roomHasReading,true);assert.ok(Math.abs(e.roomTemperature-25)<.01);assert.ok(Math.abs(e.roomHumidity-56.501)<.01);assert.equal(valid(e,10),true);
e.now=29999;update(e);assert.equal(e.commands,1);
e.now=30000;update(e);e.now+=10;e.frame=[...frame];e.frame[5]^=1;update(e);assert.equal(e.roomLastAttemptValid,false);assert.equal(e.roomHasReading,true);assert.equal(e.roomSuccessTime,10);
e.now=60000;e.ack=2;update(e);assert.equal(e.roomPending,false);
e.now=90000;e.ack=0;e.frame=frame;update(e);e.now+=10;update(e);assert.equal(valid(e,e.now),true);assert.equal(valid({...e,now:e.now+90000},e.now+90000),false);
e.now=120000;update(e);e.now+=1001;update(e);assert.equal(e.roomLastAttemptValid,false);
e.roomAttemptTime=0xfffffff0;e.now=29984;e.roomPending=false;update(e);assert.equal(e.roomPending,true);
console.log('PASS: SHT41 CRC, conversion, async wait, polling, NACK/CRC failure, reconnect, stale and rollover.');

// Short frames preserve the last good values and mark the latest attempt invalid.
e.now=160000;e.roomPending=false;e.roomAttemptTime=120000;e.size=5;
update(e);e.now+=10;update(e);assert.equal(e.roomLastAttemptValid,false);assert.equal(e.roomHasReading,true);
// A failed shared-bus initialization must not initiate any SHT41 traffic.
const commands=e.commands;e.i2cReady=false;e.now+=30000;update(e);assert.equal(e.commands,commands);
console.log('PASS: short-frame and unavailable-bus handling.');
