#pragma once
#include "zone_changes.h"

ZoneChangeCoordinator zoneChanges;
enum class ZoneCommandChannel { Internal, Serial, Web };
ZoneCommandChannel zoneChangeChannel=ZoneCommandChannel::Internal;
bool zoneSharedHoldOwnsState=false;
enum class ZonePumpResult { Applied, Invalid, WrongMode, Locked, Disabled, LegacyManual, Rejected };

void resetZoneCommandState() {
  zoneChanges=ZoneChangeCoordinator{};zoneSharedHoldOwnsState=false;
}
bool zoneSharedHoldGate(unsigned long now) {
  if(state==MANUAL) return false;
  if(zoneChanges.sharedRemaining(uint32_t(now))) {
    state=COOLDOWN;zoneSharedHoldOwnsState=true;dryReadingCounter=0;return true;
  }
  if(zoneSharedHoldOwnsState) {state=IDLE;zoneSharedHoldOwnsState=false;}
  return false;
}
unsigned long sharedCooldownRemaining(unsigned long now) {
  uint32_t hold=zoneChanges.sharedRemaining(uint32_t(now));
  if(zoneSharedHoldOwnsState)return hold;
  uint32_t elapsed=uint32_t(now-cooldownStartTime);
  uint32_t old=state==COOLDOWN && elapsed<cooldownTime ? uint32_t(cooldownTime)-elapsed : 0;
  return old>hold ? old : hold;
}
struct ZoneCommandIO {
  ZoneChangeSnapshot snapshot() {
    ZoneChangeSnapshot value;
    value.sharedCooldownMs=uint32_t(cooldownTime);
    for(int p=0;p<4;++p)if(pumpRunning[p])value.running|=uint8_t(1u<<p);
    if(!zoneModeSelected()) {
      value.sharedCooldownRemaining=uint32_t(sharedCooldownRemaining(millis()));
    }
    return value;
  }
  bool locked() {return configLoadFailed || !zoneSettingsReady || historyFormat || historyClear;}
  void stop(uint8_t mask) {
    for(int p=0;p<4;++p)if(mask&(1u<<p))stopManualPump(p);
  }
  bool save(const ZoneSettings& settings) {
    checkPumpTime();
    ZoneNvsStorage storage;
    bool ok=storage.adopt() && saveZoneSettings(storage,settings);
    checkPumpTime();return ok;
  }
  void failClosed() {
    zoneController.stopAll(ZoneReason::ConfigError,uint32_t(millis()));
    pumpsOff();state=IDLE;configLoadFailed=true;configSaveFailed=true;
    zoneSettingsLoadFailed=true;zoneSettingsReady=false;zoneBurstActive=false;
    invalidateWebPumpTickets();
  }
  void applied(bool modeChanged,uint8_t mask,uint32_t) {
    if(modeChanged) {
      state=IDLE;zoneSharedHoldOwnsState=false;zoneFrameSequence=0;
      hasAutomaticMoisture=false;dryReadingCounter=0;
    }
    if(mask) {zoneBurstActive=false;hasScheduledMeasurement=false;invalidateWebPumpTickets();}
    if(zoneModeSelected() && state!=MANUAL)syncZoneOutputs();
  }
};
ZoneChangeResult prepareZoneChange(const ZoneSettings& target,ZoneCommandChannel channel=ZoneCommandChannel::Internal) {
  ZoneCommandIO io;
  if(io.locked()){zoneChanges.cancel();return ZoneChangeResult::Locked;}
  if(target.mode==IrrigationMode::Shared && moistureMode==MOISTURE_TRIMMED_AVERAGE && countEnabledSensors()<3) {zoneChanges.cancel();return ZoneChangeResult::SharedSensors;}
  zoneChangeChannel=channel;
  return zoneChanges.prepare(zoneSettings,target,uint32_t(millis()),ZONE_CONTROL_IMPLEMENTED);
}
ZoneChangeResult commitZoneChange(uint32_t request,bool stopConfirmed,ZoneCommandChannel channel=ZoneCommandChannel::Internal) {
  if(channel!=zoneChangeChannel)return ZoneChangeResult::Expired;
  if(zoneChanges.waiting() && zoneChanges.targetMode()==IrrigationMode::Shared && moistureMode==MOISTURE_TRIMMED_AVERAGE && countEnabledSensors()<3) {zoneChanges.cancel();return ZoneChangeResult::SharedSensors;}
  ZoneCommandIO io;
  return zoneChanges.commit(request,stopConfirmed,zoneSettings,zoneController,io,uint32_t(millis()),ZONE_CONTROL_IMPLEMENTED);
}
ZonePumpResult controlZoneManual(int id,bool running) {
  if(id<0 || id>=4 || !validZoneSettings(zoneSettings))return ZonePumpResult::Invalid;
  int pump=zoneSettings.zones[id].pumpId;
  if(!running) {
    stopManualPump(pump);return ZonePumpResult::Applied;
  }
  if(configLoadFailed || !zoneSettingsReady || historyFormat || historyClear)return ZonePumpResult::Locked;
  if(!zoneModeSelected())return ZonePumpResult::WrongMode;
  if(state==MANUAL)return ZonePumpResult::LegacyManual;
  if(!zoneSettings.zones[id].enabled || !pumpEnabled[pump])return ZonePumpResult::Disabled;
  bool ok=zoneController.startManual(zoneSettings,zoneInputs(),id,uint32_t(millis()));
  checkZonePumpTime();
  return ok ? ZonePumpResult::Applied : ZonePumpResult::Rejected;
}
const char* zoneChangeName(ZoneChangeResult r) {
  switch(r) {
    case ZoneChangeResult::Ready:return "ready";
    case ZoneChangeResult::Applied:return "applied";
    case ZoneChangeResult::NeedsStop:return "zone_stop_confirmation_required";
    case ZoneChangeResult::SharedSensors:return "shared_trimmed_requires_three_sensors";
    case ZoneChangeResult::Invalid:return "invalid_zone_settings";
    case ZoneChangeResult::Expired:return "zone_confirmation_expired";
    case ZoneChangeResult::Stale:return "zone_settings_changed";
    case ZoneChangeResult::Unavailable:return "zone_mode_unavailable";
    case ZoneChangeResult::StorageError:return "zone_storage_failed";
    case ZoneChangeResult::StopFailed:return "zone_stop_failed";
    default:return "zone_settings_locked";
  }
}
const char* zonePumpName(ZonePumpResult r) {
  switch(r) {
    case ZonePumpResult::Applied:return "applied";
    case ZonePumpResult::Invalid:return "invalid_zone_id";
    case ZonePumpResult::WrongMode:return "zone_mode_required";
    case ZonePumpResult::Locked:return "zone_control_locked";
    case ZonePumpResult::Disabled:return "zone_or_pump_disabled";
    case ZonePumpResult::LegacyManual:return "stop_legacy_manual_first";
    default:return "zone_start_rejected";
  }
}
