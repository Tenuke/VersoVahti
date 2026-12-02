#pragma once
#include "zone_diagnostics.h"
#include "zone_storage.h"
// Additive record types; HistoryRecord layout, magic, CRC and old types stay intact.
// 12 sample, 13 physical output transition, 14 settings, 15 name prefix (24 UTF-8 bytes).
struct ZoneHistoryState {bool recorded=false;uint8_t settings[ZONE_RECORD_SIZE]={};};
ZoneHistoryState zoneHistoryState;
HistoryRecord historyZoneSnapshot(uint8_t type,int id) {
  HistoryRecord record=historySnapshot(type);const ZoneConfig& c=zoneSettings.zones[id];const ZoneRun& r=zoneController.zones[id];
  bool active=zoneModeSelected(),legacy=active && state==MANUAL;
  bool fresh=active && !legacy && r.hasMoisture && uint32_t(millis()-r.sampledAt)<ZoneController::FreshMs;
  record.valid=uint16_t((fresh?1:0)|(active && r.fallback?2:0)|(pumpRunning[c.pumpId]?4:0)|(r.manual?8:0)|(legacy?16:0));
  record.reason=zoneReasonId(r.reason);
  int16_t values[14]={int16_t(id),int16_t(c.pumpId),int16_t(fresh?r.moisture:-1),int16_t(c.threshold),int16_t(c.target),
    int16_t(zoneCalculationId(c.moistureMode)),int16_t(c.firstWeightPercent),int16_t(c.sensorIds[0]),int16_t(c.sensorIds[1]),
    int16_t(c.cooldownSeconds&65535u),int16_t(c.cooldownSeconds>>16),int16_t(c.sensorFailure==ZoneSensorFailure::UseHealthySensor),
    int16_t(c.enabled),int16_t(zoneSettings.mode==IrrigationMode::PerZone)};
  memcpy(record.value,values,sizeof(values));return record;
}
void historyZoneSettings() {
  uint8_t encoded[ZONE_RECORD_SIZE];
  if(!zoneSettingsReady || !encodeZoneRecord(zoneSettings,encoded,sizeof(encoded)))return;
  if(zoneHistoryState.recorded && !memcmp(encoded,zoneHistoryState.settings,sizeof(encoded)))return;
  memcpy(zoneHistoryState.settings,encoded,sizeof(encoded));zoneHistoryState.recorded=true;
  for(int id=0;id<4;++id) {
    historyPush(historyZoneSnapshot(14,id));
    HistoryRecord name=historySnapshot(15);memset(name.value,0,sizeof(name.value));name.valid=0;
    const char* text=zoneSettings.zones[id].name;size_t length=strlen(text),count=length>24?24:length;
    if(length>24)while(count && (uint8_t(text[count])&0xc0)==0x80)--count;
    name.value[0]=int16_t(id);name.value[1]=int16_t(count);name.reason=length>count?1:0;
    for(size_t n=0;n<count;++n)name.value[2+n/2]=int16_t(uint16_t(name.value[2+n/2])|(uint16_t(uint8_t(text[n]))<<((n%2)*8)));
    historyPush(name);
  }
}
void historyZonePumpTransition(int pump,bool running) {
  if(!zoneModeSelected())return;
  historyZoneSettings(); // Names/mapping precede events, including the first command after boot.
  for(int id=0;id<4;++id)if(zoneSettings.zones[id].enabled && zoneSettings.zones[id].pumpId==pump) {
    const ZoneRun& r=zoneController.zones[id];HistoryRecord record=historyZoneSnapshot(13,id);
    ZoneReason reason=running ? (r.running && !r.manual ? ZoneReason::Watering:ZoneReason::Manual) :
      state==MANUAL ? (uint32_t(millis()-pumpStartTime)>=maxPumpTime?ZoneReason::MaxTime:ZoneReason::Command):r.lastStop;
    record.reason=zoneReasonId(reason);
    if(running && !r.running)record.valid|=16; // Legacy manual start before global state assignment.
    historyPush(record);
  }
}
void historyZoneMeasurements() {
  if(!zoneModeSelected())return;
  for(int id=0;id<4;++id)if(zoneSettings.zones[id].enabled)historyPush(historyZoneSnapshot(12,id));
}
