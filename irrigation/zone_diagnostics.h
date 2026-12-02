#pragma once
#include "zone_controller.h"
inline int zoneCalculationId(ZoneMoistureMode mode) {
  switch(mode){case ZoneMoistureMode::Average:return 0;case ZoneMoistureMode::Driest:return 1;case ZoneMoistureMode::Wettest:return 2;case ZoneMoistureMode::WeightedAverage:return 3;}return -1;
}
// Stable transport/history reason IDs. Never persist C++ enum ordinals.
inline uint8_t zoneReasonId(ZoneReason r) {
  switch(r) {
    case ZoneReason::Idle:return 0;case ZoneReason::Disabled:return 1;
    case ZoneReason::PumpDisabled:return 2;case ZoneReason::SensorDisabled:return 3;
    case ZoneReason::ConfigError:return 4;case ZoneReason::TankLow:return 5;
    case ZoneReason::Maintenance:return 6;case ZoneReason::SensorFault:return 7;
    case ZoneReason::ModuleFault:return 8;case ZoneReason::Stale:return 9;
    case ZoneReason::Confirming:return 10;case ZoneReason::Wet:return 11;
    case ZoneReason::Cooldown:return 12;case ZoneReason::Watering:return 13;
    case ZoneReason::Target:return 14;case ZoneReason::MaxTime:return 15;
    case ZoneReason::Command:return 16;case ZoneReason::Manual:return 17;
  }
  return 4;
}
inline const char* zoneReasonName(ZoneReason r) {
  switch(r) {
    case ZoneReason::Idle:return "idle";case ZoneReason::Disabled:return "disabled";
    case ZoneReason::PumpDisabled:return "pump_disabled";case ZoneReason::SensorDisabled:return "sensor_disabled";
    case ZoneReason::ConfigError:return "config_error";case ZoneReason::TankLow:return "tank_low";
    case ZoneReason::Maintenance:return "maintenance";case ZoneReason::SensorFault:return "sensor_error";
    case ZoneReason::ModuleFault:return "module_error";case ZoneReason::Stale:return "stale";
    case ZoneReason::Confirming:return "confirming";case ZoneReason::Wet:return "wet";
    case ZoneReason::Cooldown:return "cooldown";case ZoneReason::Watering:return "watering";
    case ZoneReason::Target:return "target_reached";case ZoneReason::MaxTime:return "max_time";
    case ZoneReason::Command:return "command";case ZoneReason::Manual:return "manual";
  }
  return "config_error";
}
inline const char* zonePhaseName(ZonePhase phase) {
  switch(phase) {
    case ZonePhase::Idle:return "idle";case ZonePhase::Confirming:return "confirming";
    case ZonePhase::Watering:return "watering";case ZonePhase::Cooldown:return "cooldown";
    case ZonePhase::Blocked:return "blocked";case ZonePhase::Manual:return "manual";
  }
  return "blocked";
}
