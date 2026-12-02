#pragma once
#include <stdint.h>
#include "zone_moisture.h"

// RAM configuration only. Never write these structs as raw NVS/history bytes.
// Legacy moisture mode IDs and existing enable flags remain separate.
enum class IrrigationMode { Shared, PerZone };
enum class ZoneSensorFailure { Block, UseHealthySensor };
struct ZoneConfig {
  bool enabled;
  char name[33]; // Up to 32 UTF-8 bytes plus NUL; transport validates UTF-8.
  int pumpId;
  int sensorIds[2];
  int sensorCount;
  ZoneMoistureMode moistureMode;
  int firstWeightPercent;
  int threshold;
  int target;
  uint32_t cooldownSeconds;
  ZoneSensorFailure sensorFailure;
};
struct ZoneSettings {
  IrrigationMode mode;
  ZoneConfig zones[4];
};

inline bool validZoneConfig(const ZoneConfig& zone) {
  bool terminated = false;
  for (int i = 0; i < 33; ++i) {
    if (zone.name[i] == '\0') { terminated = true; break; }
  }
  if (!terminated || zone.name[0] == '\0') return false;
  if (zone.pumpId < 0 || zone.pumpId >= 4) return false;
  if (zone.sensorCount < 1 || zone.sensorCount > 2) return false;
  for (int i = 0; i < zone.sensorCount; ++i) {
    if (zone.sensorIds[i] < 0 || zone.sensorIds[i] >= 8) return false;
  }
  if (zone.sensorCount == 2 && zone.sensorIds[0] == zone.sensorIds[1]) return false;
  if (zone.sensorCount == 1 && zone.sensorIds[1] != -1) return false;
  if (zone.firstWeightPercent < 0 || zone.firstWeightPercent > 100) return false;
  if (zone.moistureMode != ZoneMoistureMode::Average &&
      zone.moistureMode != ZoneMoistureMode::Driest &&
      zone.moistureMode != ZoneMoistureMode::Wettest &&
      zone.moistureMode != ZoneMoistureMode::WeightedAverage) return false;
  if (zone.sensorFailure != ZoneSensorFailure::Block &&
      zone.sensorFailure != ZoneSensorFailure::UseHealthySensor) return false;
  if (zone.threshold < 0 || zone.target > 100 || zone.threshold >= zone.target) return false;
  return zone.cooldownSeconds >= 1 && zone.cooldownSeconds <= 86400;
}

inline bool validZoneSettings(const ZoneSettings& settings) {
  if (settings.mode != IrrigationMode::Shared && settings.mode != IrrigationMode::PerZone)
    return false;
  int active = 0;
  for (int i = 0; i < 4; ++i) {
    const ZoneConfig& zone = settings.zones[i];
    // Inactive drafts must be locally valid too; only active zones reserve devices.
    if (!validZoneConfig(zone)) return false;
    if (!zone.enabled) continue;
    ++active;
    for (int j = 0; j < i; ++j) {
      const ZoneConfig& other = settings.zones[j];
      if (!other.enabled) continue;
      if (other.pumpId == zone.pumpId) return false;
      for (int a = 0; a < zone.sensorCount; ++a)
        for (int b = 0; b < other.sensorCount; ++b)
          if (zone.sensorIds[a] == other.sensorIds[b]) return false;
    }
  }
  return settings.mode == IrrigationMode::Shared || active > 0;
}

// Explicit first-time initialization, not a loader or a repair operation.
// Existing settings are untouched on invalid input. Shared mode stays selected.
// Zone enable is NOT a pump/sensor permission and never changes legacy flags.
inline bool initializeZoneSettings(ZoneSettings& settings, int activeCount,
                                   int threshold, int target, uint32_t cooldownSeconds) {
  if (activeCount < 1 || activeCount > 4) return false;
  ZoneSettings candidate = {};
  candidate.mode = IrrigationMode::Shared;
  const char* names[] = {"Laatikko 1", "Laatikko 2", "Laatikko 3", "Laatikko 4"};
  for (int i = 0; i < 4; ++i) {
    ZoneConfig& zone = candidate.zones[i];
    zone.enabled = i < activeCount;
    for (int n = 0; n < 10; ++n) zone.name[n] = names[i][n];
    zone.pumpId = i;
    zone.sensorIds[0] = 2 * i;
    zone.sensorIds[1] = 2 * i + 1;
    zone.sensorCount = 2;
    zone.moistureMode = ZoneMoistureMode::Average;
    zone.firstWeightPercent = 50;
    zone.threshold = threshold;
    zone.target = target;
    zone.cooldownSeconds = cooldownSeconds;
    zone.sensorFailure = ZoneSensorFailure::Block;
  }
  if (!validZoneSettings(candidate)) return false;
  settings = candidate;
  return true;
}
