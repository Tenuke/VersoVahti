#pragma once
#include "zone_controller.h"
#include "zone_storage.h"

// One pending exact change shared by all command channels; no GPIO/NVS here.
enum class ZoneChangeResult { Ready, Applied, NeedsStop, Invalid, Expired,
  Stale, Unavailable, StorageError, StopFailed, Locked, SharedSensors };
struct ZoneChangeSnapshot {
  uint8_t running = 0;
  uint32_t sharedCooldownRemaining = 0;
  uint32_t sharedCooldownMs = 0;
};
inline bool sameZoneFunction(const ZoneConfig& a,const ZoneConfig& b) {
  return a.enabled==b.enabled && a.pumpId==b.pumpId && a.sensorCount==b.sensorCount &&
    a.sensorIds[0]==b.sensorIds[0] && a.sensorIds[1]==b.sensorIds[1] &&
    a.moistureMode==b.moistureMode && a.firstWeightPercent==b.firstWeightPercent &&
    a.threshold==b.threshold && a.target==b.target && a.cooldownSeconds==b.cooldownSeconds &&
    a.sensorFailure==b.sensorFailure;
}
class ZoneChangeCoordinator {
  ZoneSettings candidate = {};
  uint8_t baseline[ZONE_RECORD_SIZE] = {};
  bool pending = false;
  uint32_t sequence = 0,issued = 0;
  uint32_t holdSince[4] = {}, holdDuration[4] = {};
public:
  static constexpr uint32_t LifetimeMs=30000;
  void cancel() {pending=false;}
  bool waiting() const {return pending;}
  IrrigationMode targetMode() const {return candidate.mode;}
  uint32_t id() const {return sequence;}
  uint32_t remaining(int pump,uint32_t now) const {
    uint32_t elapsed=now-holdSince[pump];return elapsed<holdDuration[pump] ? holdDuration[pump]-elapsed : 0;
  }
  uint32_t sharedRemaining(uint32_t now) const {
    uint32_t longest=0;for(int p=0;p<4;++p){uint32_t r=remaining(p,now);if(r>longest)longest=r;}return longest;
  }
  void extendSharedCooldown(uint32_t previous,uint32_t next,uint32_t now) {
    if(next<=previous)return;
    for(int p=0;p<4;++p){uint32_t left=remaining(p,now);if(left){uint32_t extended=left+next-previous;holdSince[p]=now;holdDuration[p]=extended>86400000u?86400000u:extended;}}
  }
  uint8_t affected(const ZoneSettings& current) const {
    if(candidate.mode!=current.mode) return 15;
    uint8_t mask=0;
    for(int i=0;i<4;++i) if((current.zones[i].enabled || candidate.zones[i].enabled) && !sameZoneFunction(current.zones[i],candidate.zones[i]))
      mask|=uint8_t((1u<<current.zones[i].pumpId)|(1u<<candidate.zones[i].pumpId));
    return mask && current.mode==IrrigationMode::Shared ? 15 : mask;
  }
  ZoneChangeResult prepare(const ZoneSettings& current,const ZoneSettings& target,uint32_t now,bool allowPerZone) {
    cancel();uint8_t encoded[ZONE_RECORD_SIZE];
    if(!encodeZoneRecord(current,baseline,sizeof(baseline)) || !encodeZoneRecord(target,encoded,sizeof(encoded)))return ZoneChangeResult::Invalid;
    if(!allowPerZone && target.mode==IrrigationMode::PerZone)return ZoneChangeResult::Unavailable;
    candidate=target;issued=now;if(++sequence==0)++sequence;pending=true;return ZoneChangeResult::Ready;
  }
  // IO: snapshot(), stop(mask), locked(), save(settings), failClosed(), applied(modeChanged,mask,now).
  // Serial execution in the control task prevents an automatic start between stop and apply.
  template <typename IO>
  ZoneChangeResult commit(uint32_t request,bool stopConfirmed,ZoneSettings& current,
                           ZoneController& controller,IO& io,uint32_t now,bool allowPerZone) {
    if(!pending || request!=sequence)return ZoneChangeResult::Expired;
    if(uint32_t(now-issued)>=LifetimeMs){cancel();return ZoneChangeResult::Expired;}
    uint8_t encoded[ZONE_RECORD_SIZE];
    if(!encodeZoneRecord(current,encoded,sizeof(encoded)) || memcmp(encoded,baseline,sizeof(encoded))) {cancel();return ZoneChangeResult::Stale;}
    if(!allowPerZone && candidate.mode==IrrigationMode::PerZone){cancel();return ZoneChangeResult::Unavailable;}
    if(io.locked()){cancel();return ZoneChangeResult::Locked;}
    uint8_t target[ZONE_RECORD_SIZE];
    if(!encodeZoneRecord(candidate,target,sizeof(target))){cancel();return ZoneChangeResult::Invalid;}
    if(!memcmp(target,baseline,sizeof(target))){cancel();return ZoneChangeResult::Applied;}
    uint8_t mask=affected(current);
    ZoneChangeSnapshot snapshot=io.snapshot();
    if((snapshot.running&mask) && !stopConfirmed)return ZoneChangeResult::NeedsStop;
    cancel(); // Consumed before any effects. Replaying cannot stop/write again.
    bool modeChanged=current.mode!=candidate.mode;
    uint32_t holds[4];
    for(int p=0;p<4;++p)holds[p]=remaining(p,now);
    if(current.mode==IrrigationMode::Shared) {
      for(int p=0;p<4;++p){
        if(snapshot.sharedCooldownRemaining>holds[p])holds[p]=snapshot.sharedCooldownRemaining;
        if((snapshot.running&mask) && snapshot.sharedCooldownMs>holds[p])holds[p]=snapshot.sharedCooldownMs;
      }
    } else for(int i=0;i<4;++i) {
      int p=current.zones[i].pumpId;uint32_t value=controller.cooldownRemaining(current,i,now);
      if(snapshot.running&mask&(1u<<p)) {
        uint32_t oldWait=current.zones[i].cooldownSeconds*1000u,newWait=candidate.mode==IrrigationMode::Shared?snapshot.sharedCooldownMs:candidate.zones[i].cooldownSeconds*1000u;
        if(oldWait>value)value=oldWait;
        if(newWait>value)value=newWait;
      } else if(controller.zones[i].cooldown) {
        uint32_t elapsed=now-controller.zones[i].stopped,duration=candidate.mode==IrrigationMode::Shared?snapshot.sharedCooldownMs:candidate.zones[i].cooldownSeconds*1000u;
        if(elapsed<duration && duration-elapsed>value)value=duration-elapsed;
      }
      if(value && !(snapshot.running&(1u<<p)) && !controller.zones[i].cooldown) {
        uint32_t oldDuration=current.zones[i].cooldownSeconds*1000u;
        uint32_t newDuration=candidate.mode==IrrigationMode::Shared?snapshot.sharedCooldownMs:candidate.zones[i].cooldownSeconds*1000u;
        if(newDuration>oldDuration){uint32_t extended=value+newDuration-oldDuration;value=extended>86400000u?86400000u:extended;}
      }
      if(!sameZoneFunction(current.zones[i],candidate.zones[i])) {
        int nextPump=candidate.zones[i].pumpId;if(value>holds[nextPump])holds[nextPump]=value;
      }
      if(value>holds[p])holds[p]=value;
    }
    if(modeChanged && current.mode==IrrigationMode::Shared)for(const auto& z:candidate.zones)if(z.enabled) {
      uint32_t duration=z.cooldownSeconds*1000u,value=0;
      if(snapshot.running&mask)value=duration;
      else if(snapshot.sharedCooldownRemaining && duration>snapshot.sharedCooldownMs) {
        value=snapshot.sharedCooldownRemaining+duration-snapshot.sharedCooldownMs;
        if(value>86400000u)value=86400000u;
      }
      if(value>holds[z.pumpId])holds[z.pumpId]=value;
    }
    if(candidate.mode==IrrigationMode::Shared && (snapshot.running&mask))
      for(int p=0;p<4;++p)if(snapshot.sharedCooldownMs>holds[p])holds[p]=snapshot.sharedCooldownMs;
    if(mask) {
      io.stop(mask);
      if(io.snapshot().running&mask){io.failClosed();return ZoneChangeResult::StopFailed;}
    }
    if(!io.save(candidate)){io.failClosed();return ZoneChangeResult::StorageError;}
    if(modeChanged)controller=ZoneController{};
    else for(int i=0;i<4;++i) if(!sameZoneFunction(current.zones[i],candidate.zones[i]))controller.zones[i]=ZoneRun{};
    current=candidate;
    if(mask)for(int p=0;p<4;++p){holdSince[p]=now;holdDuration[p]=holds[p];}
    for(int i=0;i<4;++i) if(holds[current.zones[i].pumpId])controller.hold(i,holds[current.zones[i].pumpId],now);
    io.applied(modeChanged,mask,now);
    return ZoneChangeResult::Applied;
  }
};
