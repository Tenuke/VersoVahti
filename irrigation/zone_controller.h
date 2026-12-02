#pragma once
#include <stdint.h>
#include "zone_settings.h"

// Pure control state. No GPIO, NVS, clocks or display-cache reads in this module.
enum class ZonePhase { Idle, Confirming, Watering, Cooldown, Blocked, Manual };
enum class ZoneReason { Idle, Disabled, PumpDisabled, SensorDisabled, ConfigError,
  TankLow, Maintenance, SensorFault, ModuleFault, Stale, Confirming, Wet,
  Cooldown, Watering, Target, MaxTime, Command, Manual };
struct ZoneFrame {
  uint32_t sequence = 0;
  bool valid[8] = {};
  int percent[8] = {};
  uint32_t sampledAt[8] = {};
  bool moduleHealthy[2] = {true,true};
};
struct ZoneControlInputs {
  bool pumpEnabled[4] = {};
  bool sensorEnabled[8] = {};
  bool blocked = false;
  ZoneReason blockedReason = ZoneReason::ConfigError;
  uint32_t maxPumpMs = 80000;
};
struct ZoneRun {
  ZonePhase phase = ZonePhase::Idle;
  ZoneReason reason = ZoneReason::Idle;
  ZoneReason lastStop = ZoneReason::Idle;
  bool running = false;
  bool manual = false;
  bool cooldown = false;
  bool fallback = false;
  bool hasMoisture = false;
  int moisture = -1;
  uint8_t dryCount = 0;
  uint8_t sensorMask = 0;
  uint32_t started = 0;
  uint32_t budget = 0;
  uint32_t stopped = 0;
  uint32_t holdStarted = 0;
  uint32_t holdDuration = 0;
  uint32_t sampledAt = 0;
  uint32_t lastDryAt = 0;
};
class ZoneController {
  bool hasFrame = false;
  uint32_t lastFrame = 0;
  uint32_t recoveryAt[8] = {};
  bool recovering[8] = {};
  uint8_t recovered[8] = {};
  bool sensorHasValue[8] = {};
  int sensorValue[8] = {};
  uint32_t sensorTime[8] = {};
public:
  static constexpr uint32_t FreshMs = 5000;
  static constexpr uint32_t ConfirmMs = 1000;
  ZoneRun zones[4];

  uint32_t holdRemaining(int i,uint32_t now) const {
    const ZoneRun& r=zones[i];uint32_t elapsed=now-r.holdStarted;
    return elapsed<r.holdDuration ? r.holdDuration-elapsed : 0;
  }
  void hold(int i,uint32_t remaining,uint32_t now) {
    uint32_t old=holdRemaining(i,now);if(old>remaining)remaining=old;
    zones[i].holdStarted=now;zones[i].holdDuration=remaining;
  }
  uint32_t cooldownRemaining(const ZoneSettings& settings,int i,uint32_t now) const {
    const ZoneRun& r=zones[i];uint32_t remaining=holdRemaining(i,now);
    uint32_t duration=settings.zones[i].cooldownSeconds*1000u,elapsed=now-r.stopped;
    if(r.cooldown && elapsed<duration && duration-elapsed>remaining)remaining=duration-elapsed;
    return remaining;
  }
  void stop(int i, ZoneReason reason, uint32_t now) {
    ZoneRun& r=zones[i];
    if(r.running) {
      r.running=false; r.cooldown=true; r.stopped=now; r.lastStop=reason;
    }
    r.manual=false;
    r.dryCount=0;
    r.phase=r.cooldown ? ZonePhase::Cooldown : ZonePhase::Idle;
    r.reason=reason;
  }
  void stopAll(ZoneReason reason,uint32_t now) {
    for(int i=0;i<4;++i) stop(i,reason,now);
  }
  bool startManual(const ZoneSettings& settings,const ZoneControlInputs& input,int id,uint32_t now) {
    if(id<0 || id>=4 || !validZoneSettings(settings) || settings.mode!=IrrigationMode::PerZone ||
       input.maxPumpMs<1 || input.maxPumpMs>3600000) return false;
    const ZoneConfig& c=settings.zones[id];ZoneRun& r=zones[id];
    if(!c.enabled || !input.pumpEnabled[c.pumpId] ||
       (input.blocked && input.blockedReason!=ZoneReason::TankLow)) return false;
    if(r.running && uint32_t(now-r.started)>=r.budget) return false;
    if(!r.running) {r.started=now;r.budget=input.maxPumpMs;}
    else if(input.maxPumpMs<r.budget) r.budget=input.maxPumpMs;
    if(uint32_t(now-r.started)>=r.budget) return false;
    r.running=true;r.manual=true;r.dryCount=0;r.fallback=false;
    r.phase=ZonePhase::Manual;r.reason=ZoneReason::Manual;
    return true;
  }
  bool awaitingRecovery(int id) const { return id>=0 && id<8 && recovering[id]; }
  bool needsRecovery(const ZoneSettings& settings) const {
    if(!validZoneSettings(settings)) return false;
    for(const auto& c:settings.zones) if(c.enabled)
      for(int n=0;n<c.sensorCount;++n) if(recovering[c.sensorIds[n]] && recovered[c.sensorIds[n]]) return true;
    return false;
  }
  // A display/read failure may STOP or degrade an existing run, never start one
  // or count a dry reading. Fallback uses only the other sensor's own last fresh
  // automatic sample; its timestamp is not refreshed by this notification.
  void invalidateSensor(const ZoneSettings& settings,int id,bool moduleFault,uint32_t now) {
    if(id<0 || id>=8 || !validZoneSettings(settings)) {stopAll(ZoneReason::ConfigError,now);return;}
    for(int s=0;s<8;++s) if(s==id || (moduleFault && s/4==id/4)) {
      sensorHasValue[s]=false;recovering[s]=true;recovered[s]=0;
    }
    for(int i=0;i<4;++i) {
      const ZoneConfig& c=settings.zones[i];ZoneRun& r=zones[i];bool affected=false;
      int values[2],count=0;uint32_t oldest=0;uint8_t mask=0;
      for(int n=0;n<c.sensorCount;++n) {
        int s=c.sensorIds[n];
        if(s==id || (moduleFault && s/4==id/4)) affected=true;
        if(sensorHasValue[s] && uint32_t(now-sensorTime[s])<FreshMs) {
          values[count++]=sensorValue[s];mask|=uint8_t(1u<<n);
          uint32_t age=now-sensorTime[s];if(age>oldest)oldest=age;
        }
      }
      if(!affected) continue;
      r.dryCount=0;
      if(r.manual) {r.hasMoisture=false;r.fallback=false;continue;}
      if(r.running && !moduleFault && c.sensorFailure==ZoneSensorFailure::UseHealthySensor && count>0) {
        r.moisture=calculateZoneMoisture(values,count,c.moistureMode,c.firstWeightPercent);
        r.hasMoisture=r.moisture>=0;r.sampledAt=now-oldest;r.fallback=true;r.sensorMask=mask;
        if(r.moisture>=c.target) stop(i,ZoneReason::Target,now);
      } else {
        r.hasMoisture=false;r.moisture=-1;r.fallback=false;r.sensorMask=0;
        stop(i,moduleFault ? ZoneReason::ModuleFault : ZoneReason::SensorFault,now);
      }
    }
  }
  bool anyRunning() const {
    for(const auto& r:zones) if(r.running) return true;
    return false;
  }
  bool confirming() const {
    for(const auto& r:zones) if(r.phase==ZonePhase::Confirming) return true;
    return false;
  }
  void tick(const ZoneSettings& settings,const ZoneControlInputs& input,uint32_t now) {
    bool valid=validZoneSettings(settings) && settings.mode==IrrigationMode::PerZone &&
      input.maxPumpMs>=1 && input.maxPumpMs<=3600000;
    for(int i=0;i<4;++i) {
      const ZoneConfig& c=settings.zones[i]; ZoneRun& r=zones[i];
      if(r.cooldown && uint32_t(now-r.stopped)>=c.cooldownSeconds*1000u) r.cooldown=false;
      ZoneReason blocked=ZoneReason::Idle;
      if(!valid) blocked=ZoneReason::ConfigError;
      else if(!c.enabled) blocked=ZoneReason::Disabled;
      else if(input.blocked && !(r.manual && input.blockedReason==ZoneReason::TankLow)) blocked=input.blockedReason==ZoneReason::Idle ? ZoneReason::ConfigError : input.blockedReason;
      else if(!input.pumpEnabled[c.pumpId]) blocked=ZoneReason::PumpDisabled;
      else if(!r.manual) for(int n=0;n<c.sensorCount;++n)
        if(!input.sensorEnabled[c.sensorIds[n]]) blocked=ZoneReason::SensorDisabled;
      if(blocked!=ZoneReason::Idle) {
        stop(i,blocked,now); r.phase=ZonePhase::Blocked; r.hasMoisture=false; r.fallback=false; continue;
      }
      if(!r.running && r.dryCount && uint32_t(now-r.sampledAt)>=FreshMs) {
        r.dryCount=0;r.phase=ZonePhase::Idle;r.hasMoisture=false;
      }
      if(r.hasMoisture && uint32_t(now-r.sampledAt)>=FreshMs) r.hasMoisture=false;
      if(r.running) {
        // A later increase in a setting never grants an existing run more time.
        if(input.maxPumpMs<r.budget) r.budget=input.maxPumpMs;
        if(uint32_t(now-r.started)>=r.budget) stop(i,ZoneReason::MaxTime,now);
        else if(!r.manual && (!r.hasMoisture || uint32_t(now-r.sampledAt)>=FreshMs)) stop(i,ZoneReason::Stale,now);
      }
      if(r.running) {r.phase=r.manual ? ZonePhase::Manual : ZonePhase::Watering;r.reason=r.manual ? ZoneReason::Manual : ZoneReason::Watering;}
      else if(r.cooldown || holdRemaining(i,now)) {r.phase=ZonePhase::Cooldown;r.reason=ZoneReason::Cooldown;}
      else if(r.phase!=ZonePhase::Confirming) {r.phase=ZonePhase::Idle;
        if(r.reason!=ZoneReason::SensorFault && r.reason!=ZoneReason::ModuleFault) r.reason=ZoneReason::Idle;}
    }
  }
  // Called for complete AUTOMATIC frames only. Replayed frames cannot confirm dryness.
  void observe(const ZoneSettings& settings,const ZoneControlInputs& input,const ZoneFrame& frame,uint32_t now) {
    tick(settings,input,now);
    if(hasFrame && (frame.sequence==lastFrame || uint32_t(frame.sequence-lastFrame)>=0x80000000u)) return;
    hasFrame=true;lastFrame=frame.sequence;
    bool usable[8] = {};
    for(int id=0;id<8;++id) {
      if(!input.sensorEnabled[id]) {sensorHasValue[id]=false;recovering[id]=false;recovered[id]=0;continue;}
      bool ok=input.sensorEnabled[id] && frame.moduleHealthy[id/4] && frame.valid[id] &&
        frame.percent[id]>=0 && frame.percent[id]<=100 && uint32_t(now-frame.sampledAt[id])<FreshMs;
      if(!ok) { recovering[id]=true;recovered[id]=0; }
      else if(recovering[id]) {
        if(!recovered[id] || uint32_t(now-recoveryAt[id])>=ConfirmMs) {
          recoveryAt[id]=now;
          if(++recovered[id]>=3) {recovering[id]=false;recovered[id]=0;}
        }
      }
      usable[id]=ok && !recovering[id];
      sensorHasValue[id]=usable[id];
      if(usable[id]) {sensorValue[id]=frame.percent[id];sensorTime[id]=frame.sampledAt[id];}
    }
    for(int i=0;i<4;++i) {
      ZoneRun& r=zones[i]; const ZoneConfig& c=settings.zones[i];
      if(r.phase==ZonePhase::Blocked || r.manual) continue;
      bool moduleFault=false;int values[2],count=0;uint8_t mask=0;
      uint32_t oldestAge=0;
      for(int n=0;n<c.sensorCount;++n) {
        int id=c.sensorIds[n];
        if(!frame.moduleHealthy[id/4]) moduleFault=true;
        if(usable[id]) {values[count++]=frame.percent[id];mask|=uint8_t(1u<<n);
          uint32_t age=now-frame.sampledAt[id];if(age>oldestAge)oldestAge=age;}
      }
      r.fallback=count>0 && count<c.sensorCount;
      bool permitted=!moduleFault && count>0 && (count==c.sensorCount || c.sensorFailure==ZoneSensorFailure::UseHealthySensor);
      if(!permitted) {
        r.hasMoisture=false;r.moisture=-1;r.fallback=false;r.sensorMask=0;
        stop(i,moduleFault ? ZoneReason::ModuleFault : ZoneReason::SensorFault,now);
        continue;
      }
      r.moisture=calculateZoneMoisture(values,count,c.moistureMode,c.firstWeightPercent);
      r.hasMoisture=r.moisture>=0;r.sampledAt=now-oldestAge;
      if(mask!=r.sensorMask) {r.dryCount=0;r.sensorMask=mask;}
      if(r.running) {
        if(r.moisture>=c.target) stop(i,ZoneReason::Target,now);
      } else if(!r.cooldown && !holdRemaining(i,now)) {
        if(r.moisture<c.threshold) {
          if(!r.dryCount || uint32_t(now-r.lastDryAt)>=ConfirmMs) {
            ++r.dryCount;r.lastDryAt=now;
          }
          r.phase=ZonePhase::Confirming;r.reason=ZoneReason::Confirming;
          if(r.dryCount>=3) {
            r.running=true;r.started=now;r.budget=input.maxPumpMs;r.dryCount=0;
            r.phase=ZonePhase::Watering;r.reason=ZoneReason::Watering;
          }
        } else {r.dryCount=0;r.phase=ZonePhase::Idle;r.reason=ZoneReason::Wet;}
      }
    }
  }
};
