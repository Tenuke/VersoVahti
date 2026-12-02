#pragma once
#include "zone_diagnostics.h"
// Read-only, loop-owned diagnostics. No ADC reads, ticks, or output changes.
uint32_t zonePumpRemaining(int pump,uint32_t now) {
  if(pump<0 || pump>=4 || !pumpRunning[pump])return 0;
  if(!zoneModeSelected() || state==MANUAL) {
    uint32_t elapsed=now-uint32_t(pumpStartTime);
    return elapsed<maxPumpTime ? uint32_t(maxPumpTime)-elapsed:0;
  }
  for(int i=0;i<4;++i)if(zoneSettings.zones[i].enabled && zoneSettings.zones[i].pumpId==pump) {
    const ZoneRun& r=zoneController.zones[i];uint32_t elapsed=now-r.started;
    return r.running && elapsed<r.budget ? r.budget-elapsed:0;
  }
  return 0;
}
void webZoneRuntime(cJSON* result) {
  uint32_t now=uint32_t(millis());bool active=zoneModeSelected(),legacy=active && state==MANUAL;
  cJSON_AddStringToObject(result,"irrigation_mode",zoneSettings.mode==IrrigationMode::PerZone?"per_zone":"shared");
  cJSON_AddBoolToObject(result,"zone_control_available",ZONE_CONTROL_IMPLEMENTED);
  cJSON_AddBoolToObject(result,"zone_settings_ready",zoneSettingsReady);
  cJSON_AddBoolToObject(result,"legacy_manual",legacy);
  cJSON* rows=cJSON_AddArrayToObject(result,"zone_runtime");
  if(!zoneSettingsReady || !validZoneSettings(zoneSettings))return;
  for(int i=0;i<4;++i) {
    const ZoneConfig& c=zoneSettings.zones[i];const ZoneRun& r=zoneController.zones[i];
    cJSON* item=cJSON_CreateObject();cJSON_AddItemToArray(rows,item);
    cJSON_AddNumberToObject(item,"id",i);cJSON_AddStringToObject(item,"name",c.name);
    cJSON_AddBoolToObject(item,"enabled",c.enabled);cJSON_AddNumberToObject(item,"pump",c.pumpId);
    bool running=active && c.enabled && pumpRunning[c.pumpId];
    cJSON_AddBoolToObject(item,"output_on",running);
    cJSON_AddStringToObject(item,"phase",!active?"shared":legacy?"legacy_manual":zonePhaseName(r.phase));
    const char* reason=!active?"shared":configLoadFailed?"config_error":legacy?"legacy_manual":zoneReasonName(r.reason);
    cJSON_AddStringToObject(item,"reason",reason);
    cJSON_AddBoolToObject(item,"fallback",active && !legacy && r.fallback);
    bool sampled=active && !legacy && r.moisture>=0;
    cJSON_AddBoolToObject(item,"moisture_valid",sampled && r.hasMoisture && uint32_t(now-r.sampledAt)<ZoneController::FreshMs);
    if(sampled) {cJSON_AddNumberToObject(item,"moisture",r.moisture);cJSON_AddNumberToObject(item,"measurement_age_ms",uint32_t(now-r.sampledAt));}
    else {cJSON_AddNullToObject(item,"moisture");cJSON_AddNullToObject(item,"measurement_age_ms");}
    cJSON_AddNumberToObject(item,"dry_confirmed",active && !legacy?r.dryCount:0);
    cJSON_AddNumberToObject(item,"dry_required",3);
    cJSON_AddNumberToObject(item,"threshold",c.threshold);cJSON_AddNumberToObject(item,"target",c.target);
    cJSON_AddNumberToObject(item,"pump_remaining_ms",running?zonePumpRemaining(c.pumpId,now):0);
    cJSON_AddNumberToObject(item,"cooldown_remaining_ms",active?zoneController.cooldownRemaining(zoneSettings,i,now):0);
    cJSON* used=cJSON_AddArrayToObject(item,"used_sensors");
    if(sampled)for(int n=0;n<c.sensorCount;++n)if(r.sensorMask&(1u<<n))cJSON_AddItemToArray(used,cJSON_CreateNumber(c.sensorIds[n]));
    if(active && r.lastStop!=ZoneReason::Idle) {
      cJSON* stop=cJSON_AddObjectToObject(item,"last_stop");cJSON_AddStringToObject(stop,"reason",zoneReasonName(r.lastStop));
      cJSON_AddNumberToObject(stop,"age_ms",uint32_t(now-r.stopped));
    } else cJSON_AddNullToObject(item,"last_stop");
  }
}
