#pragma once
#include "zone_bootstrap.h"
#include "zone_controller.h"

// Commands, status, history and browser flows are integrated and regression tested.
const bool ZONE_CONTROL_IMPLEMENTED = true;
ZoneSettings zoneSettings = {};
ZoneController zoneController;
bool zoneSettingsReady = false;
bool zoneSettingsLoadFailed = false;
int deferredLegacyMoistureMode=-1; // Preserve dormant Shared mode after a PerZone boot.

bool zoneModeSelected() { return zoneSettingsReady && zoneSettings.mode==IrrigationMode::PerZone; }

bool loadZoneConfiguration() {
  ZoneNvsStorage io;
  bool ok = !configLoadFailed && loadOrInitializeZones(io,zoneSettings,
    waterThreshold,targetMoisture,uint32_t(cooldownTime/1000));
  if(ok && zoneSettings.mode==IrrigationMode::PerZone && deferredLegacyMoistureMode>=0)moistureMode=deferredLegacyMoistureMode;
  deferredLegacyMoistureMode=-1;
  zoneSettingsReady=ok;
  zoneSettingsLoadFailed=!ok || (!ZONE_CONTROL_IMPLEMENTED && zoneSettings.mode!=IrrigationMode::Shared);
  if(zoneSettingsLoadFailed) {
    configLoadFailed=true;
    Serial.println("[ZONES] Settings unavailable or mode unsupported; watering blocked.");
  }
  return !zoneSettingsLoadFailed;
}

// Only called as part of an explicitly confirmed, committed restore journal. It
// uses a fully validated replacement; a storage error leaves the journal for retry.
bool persistRestoredZones(const ZoneSettings& candidate) {
  if(!ZONE_CONTROL_IMPLEMENTED && candidate.mode!=IrrigationMode::Shared) return false;
  ZoneNvsStorage io;
  if(!io.reset(candidate)) return false;
  zoneSettings=candidate;
  deferredLegacyMoistureMode=-1;
  zoneSettingsReady=true;
  zoneSettingsLoadFailed=false;
  return true;
}

// Explicitly confirmed factory recovery may replace a corrupt zone record.
bool resetZoneConfiguration() {
  ZoneSettings defaults; ZoneNvsStorage io;
  bool ok=initializeZoneSettings(defaults,4,waterThreshold,targetMoisture,uint32_t(cooldownTime/1000)) && io.reset(defaults);
  if(ok) {zoneSettings=defaults;deferredLegacyMoistureMode=-1;}
  zoneSettingsReady=ok; zoneSettingsLoadFailed=!ok;
  if(!ok) configLoadFailed=true;
  return ok;
}
