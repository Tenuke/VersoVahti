#pragma once

// Adapter runs only on the control/loop task. Boot, restore and commands share
// the ZONE_CONTROL_IMPLEMENTED capability and the same configuration checks.
bool zoneBurstActive=false;
uint32_t zoneFrameSequence=0;

ZoneControlInputs zoneInputs() {
  ZoneControlInputs input;
  for(int i=0;i<4;++i) input.pumpEnabled[i]=pumpEnabled[i];
  for(int i=0;i<8;++i) input.sensorEnabled[i]=sensorEnabled[i];
  input.maxPumpMs=uint32_t(maxPumpTime);
  input.blocked=configLoadFailed || !zoneSettingsReady || historyFormat || historyClear || tankBlocksAutomatic();
  input.blockedReason=(configLoadFailed || !zoneSettingsReady) ? ZoneReason::ConfigError :
    (historyFormat || historyClear) ? ZoneReason::Maintenance : ZoneReason::TankLow;
  return input;
}
const char* zoneStopReason(ZoneReason reason) {
  switch(reason) {
    case ZoneReason::MaxTime:return "max_time";
    case ZoneReason::Target:return "target_reached";
    case ZoneReason::SensorFault:case ZoneReason::ModuleFault:case ZoneReason::Stale:return "sensor_error";
    case ZoneReason::TankLow:return "tank_low";
    case ZoneReason::ConfigError:return "config_error";
    case ZoneReason::PumpDisabled:return "pump_disabled";
    default:return "command";
  }
}
void syncZoneOutputs() {
  bool desired[4]={};bool before=anyPumpRunning();bool changed=false;
  const char* stopReason="command";
  for(int i=0;i<4;++i) {
    int pump=zoneSettings.zones[i].pumpId;
    if(pump>=0 && pump<4) {
      desired[pump]=desired[pump] || zoneController.zones[i].running;
      if(zoneSettings.zones[i].enabled && pumpRunning[pump] && !zoneController.zones[i].running) stopReason=zoneStopReason(zoneController.zones[i].lastStop);
    }
  }
  for(int i=0;i<4;++i) if(pumpRunning[i]!=desired[i]) {setPumpOutput(i,desired[i]);changed=true;}
  if(changed) invalidateWebPumpTickets();
  bool after=anyPumpRunning();
  if(!before && after) pumpStartTime=millis(); // Legacy display/manual takeover baseline only.
  if(before && !after) recordIrrigationStop(stopReason);
  bool cooldown=false;for(const auto& r:zoneController.zones) if(r.cooldown)cooldown=true;
  state=after ? WATERING : (zoneBurstActive || zoneController.confirming()) ? CHECK : cooldown ? COOLDOWN : IDLE;
  hasAutomaticMoisture=false; // There is no single zone moisture controlling every pump.
  dryReadingCounter=0;
}
void checkZonePumpTime() {
  if(state==MANUAL) return;
  zoneController.tick(zoneSettings,zoneInputs(),uint32_t(millis()));
  syncZoneOutputs();
}
void handleZoneSensorFailure(int id) {
  if(!zoneModeSelected()) return;
  if(!i2cReady) {
    zoneController.invalidateSensor(zoneSettings,0,true,uint32_t(millis()));
    zoneController.invalidateSensor(zoneSettings,4,true,uint32_t(millis()));
  } else zoneController.invalidateSensor(zoneSettings,id,!adcAvailable[id/4],uint32_t(millis()));
  if(state!=MANUAL) syncZoneOutputs();
}
// Suspend engine ownership before handing outputs to the existing manual path.
// Do not change global state or the legacy timer: takeover must not extend it.
void suspendZoneAutomatic() {
  zoneController.stopAll(ZoneReason::Command,uint32_t(millis()));
  zoneBurstActive=false;
}
void stopZonePump(int pump) {
  for(int i=0;i<4;++i) if(zoneSettings.zones[i].pumpId==pump)
    zoneController.stop(i,ZoneReason::Command,uint32_t(millis()));
}
void updateZoneSystem(unsigned long now) {
  if(state==MANUAL) return; // Existing manual watchdog stays in checkPumpTime.
  ZoneControlInputs input=zoneInputs();
  zoneController.tick(zoneSettings,input,uint32_t(now));
  if(input.blocked) {zoneBurstActive=false;syncZoneOutputs();return;}
  syncZoneOutputs();
  bool due=!hasScheduledMeasurement || uint32_t(now-lastCheckTime)>=checkInterval;
  bool fast=zoneController.anyRunning() || zoneController.confirming() || zoneBurstActive;
  if(!due && !fast) return;
  if(countEnabledSensors()==0) {
    lastCheckTime=now;hasScheduledMeasurement=true;zoneBurstActive=false;syncZoneOutputs();return;
  }
  zoneBurstActive=true;
  syncZoneOutputs(); // CHECK keeps the existing sensor supply on during settling.
  if(!sensorPowerReady()) return;
  if(hasScheduledMeasurement && uint32_t(now-lastMoistureSampleTime)<SENSOR_MEASUREMENT_INTERVAL_MS) return;
  ZoneFrame frame;frame.sequence=++zoneFrameSequence;
  historyAutoStarted=millis();
  for(int id=0;id<8;++id) {
    if(!sensorEnabled[id]) continue;
    int raw,percent;
    bool ok=readSensorMoisture(id,raw,percent);
    frame.sampledAt[id]=uint32_t(millis());frame.valid[id]=ok;
    if(ok)frame.percent[id]=percent;
    else if(!adcAvailable[id/4]) frame.moduleHealthy[id/4]=false; // Latch across the entire round.
  }
  if(!i2cReady) frame.moduleHealthy[0]=frame.moduleHealthy[1]=false;
  now=millis();
  zoneController.observe(zoneSettings,zoneInputs(),frame,uint32_t(now));
  lastMoistureSampleTime=lastCheckTime=lastSensorCycleTime=now;
  hasSensorCycle=hasScheduledMeasurement=true;
  sensorRefreshPending=false; // Full round serves a pending display request, too.
  zoneBurstActive=zoneController.confirming() || zoneController.needsRecovery(zoneSettings);
  syncZoneOutputs();
}
