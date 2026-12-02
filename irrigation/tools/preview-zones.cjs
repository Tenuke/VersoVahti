// Deterministic UI mock only. Production behavior is verified by native C++ tests.
const {randomBytes}=require('node:crypto');
module.exports=function({getSettings,setSettings,pumps,sensors,config,flags,clearTickets,boot}){
 let pending=null;const tickets=new Map(),runs=Array.from({length:4},()=>({started:0,stopped:0,manual:false}));
 const token=()=>randomBytes(16).toString('hex');
 function valid(c){if(!c||!['shared','per_zone'].includes(c.mode)||!Array.isArray(c.zones)||c.zones.length!==4)return false;const usedP=new Set(),usedS=new Set();
 return c.zones.every((z,i)=>{if(z.id!==i||!z.name||Buffer.byteLength(z.name)>32||!Number.isInteger(z.pump)||z.pump<0||z.pump>3||!Array.isArray(z.sensors)||z.sensors.length<1||z.sensors.length>2||new Set(z.sensors).size!==z.sensors.length||z.sensors.some(s=>!Number.isInteger(s)||s<0||s>7)||z.threshold<0||z.target>100||z.threshold>=z.target||z.cooldown_seconds<1||z.cooldown_seconds>86400)return false;
 if(z.enabled){if(usedP.has(z.pump)||z.sensors.some(s=>usedS.has(s)))return false;usedP.add(z.pump);z.sensors.forEach(s=>usedS.add(s));}return true;})&&(c.mode==='shared'||c.zones.some(z=>z.enabled));}
 function mask(c){const old=getSettings();if(old.mode!==c.mode)return 15;let bits=0;
 old.zones.forEach((z,i)=>{const n=c.zones[i],{name:a,...x}=z,{name:b,...y}=n;if((z.enabled||n.enabled)&&JSON.stringify(x)!==JSON.stringify(y))bits|=(1<<z.pump)|(1<<n.pump);});return bits&&old.mode==='shared'?15:bits;}
 const running=()=>pumps.reduce((bits,p)=>bits|(p.output_on?1<<p.id:0),0);
 function snapshot(){const c=getSettings(),active=c.mode==='per_zone';return {irrigation_mode:c.mode,zone_control_available:!flags.zoneUnavailable,zone_settings_ready:!flags.zoneLocked,legacy_manual:active&&!!flags.legacyManual,
 zone_runtime:c.zones.map((z,i)=>{const r=runs[i],pump=pumps[z.pump];if(r.started&&Date.now()-r.started>=config.maxpump_seconds*1000){pump.output_on=false;r.started=0;r.stopped=Date.now();}
 const values=z.sensors.map(id=>sensors[id]).filter(s=>s?.enabled&&s.valid).map(s=>s.moisture),fallback=values.length>0&&values.length<z.sensors.length;
 let moisture=null;if(values.length&&(values.length===z.sensors.length||z.sensor_failure===1))moisture=values.length===1?values[0]:z.calculation===1?Math.min(...values):z.calculation===2?Math.max(...values):z.calculation===3?Math.floor((values[0]*z.first_weight_percent+values[1]*(100-z.first_weight_percent))/100):Math.floor((values[0]+values[1])/2);
 const reason=!active?'shared':!z.enabled?'disabled':!pump.enabled?'pump_disabled':pump.output_on?r.manual?'manual':'watering':values.length<z.sensors.length&&z.sensor_failure===0?'sensor_error':moisture===null?'sensor_error':r.stopped?'cooldown':'idle';
 return {id:i,name:z.name,enabled:z.enabled,pump:z.pump,output_on:active&&z.enabled&&pump.output_on,phase:reason,reason,fallback:active&&fallback&&z.sensor_failure===1,moisture,moisture_valid:moisture!==null,measurement_age_ms:moisture===null?null:1000,dry_confirmed:0,dry_required:3,threshold:z.threshold,target:z.target,pump_remaining_ms:Math.max(0,config.maxpump_seconds*1000-(Date.now()-(r.started||Date.now()))),cooldown_remaining_ms:r.stopped?Math.max(0,z.cooldown_seconds*1000-Date.now()+r.stopped):0,used_sensors:z.sensors.filter(id=>sensors[id]?.valid),last_stop:r.stopped?{reason:'command',age_ms:Date.now()-r.stopped}:null};})};}
 function route(path,method,body,reply){
 if(path==='/api/zones'&&method==='GET'){reply(200,{ok:true,boot_id:boot,zone_control:getSettings(),available:!flags.zoneUnavailable,...snapshot()});return true;}
 if(!path.startsWith('/api/zones/')){if(method==='POST'&&!path.startsWith('/api/history/'))pending=null;return false;}
 const send=(status,error,extra={})=>{reply(status,{ok:status<400,boot_id:boot,...(error?{error}:{}),...extra});return true;};
 if(path.endsWith('/prepare')){pending=null;if(!valid(body))return send(400,'invalid_zone_settings');if(flags.zoneUnavailable&&body.mode==='per_zone')return send(409,'zone_mode_unavailable');if(body.mode==='shared'&&config.mode===1&&sensors.filter(s=>s.enabled).length<3)return send(409,'shared_trimmed_requires_three_sensors');
 pending={token:token(),at:Date.now(),baseline:JSON.stringify(getSettings()),target:structuredClone(body),mask:mask(body)};return send(200,null,{confirmation:pending.token,requires_stop:!!(pending.mask&running()),valid_for_ms:30000});}
 if(path.endsWith('/commit')||path.endsWith('/cancel')){
 if(!pending||body.confirmation!==pending.token)return send(409,'zone_confirmation_mismatch');if(path.endsWith('/cancel')){pending=null;return send(200);}
 if(Date.now()-pending.at>=30000){pending=null;return send(409,'zone_confirmation_expired');}if(pending.baseline!==JSON.stringify(getSettings())){pending=null;return send(409,'zone_settings_changed');}
 if(pending.mask&running()&&!body.stop)return send(409,'zone_stop_confirmation_required');const change=pending;pending=null;
 if(change.mask){pumps.forEach(p=>{if(change.mask&(1<<p.id)){p.output_on=false;runs.forEach(r=>r.stopped=Date.now());}});tickets.clear();clearTickets();}
 if(flags.saveFailed){flags.zoneLocked=true;pumps.forEach(p=>p.output_on=false);return send(503,'zone_storage_failed');}
 setSettings(change.target);return send(200);
 }
 pending=null;
 if(path.endsWith('/ticket')){if(!Number.isInteger(body.id)||body.id<0||body.id>3||!['on','off'].includes(body.action))return send(400,'invalid_zone_request');const id=token();tickets.set(id,{...body,issued:Date.now()});return send(200,null,{ticket:id,valid_for_ms:5000});}
 if(path.endsWith('/manual')){const t=tickets.get(body.ticket);tickets.delete(body.ticket);if(!t||Date.now()-t.issued>=5000)return send(409,'expired_or_used_ticket');const c=getSettings(),z=c.zones[t.id],p=pumps[z.pump],r=runs[t.id];
 if(t.action==='on'){if(c.mode!=='per_zone')return send(409,'zone_mode_required');if(flags.zoneLocked)return send(409,'zone_control_locked');if(!z.enabled||!p.enabled)return send(409,'zone_or_pump_disabled');if(!p.output_on)r.started=Date.now();r.manual=true;p.output_on=true;}
 else {p.output_on=false;r.started=0;r.stopped=Date.now();tickets.clear();clearTickets();}return send(200);}
 return send(404,'not_found');
 }
 return {snapshot,route,cancel:()=>pending=null,invalidate:()=>tickets.clear(),expire:()=>{if(pending)pending.at=0;},settings:()=>getSettings(),runs};
};
