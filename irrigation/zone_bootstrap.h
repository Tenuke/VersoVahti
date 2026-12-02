#pragma once
#include "zone_storage.h"

// Persistent adoption is written BEFORE the first blob. Power loss may block
// startup, but can never silently reset an adopted zone system to shared mode.
template <typename IO>
bool loadOrInitializeZones(IO& io, ZoneSettings& output, int threshold, int target, uint32_t cooldown) {
  ZoneLoadResult adoption=io.adoption();
  if(adoption!=ZoneLoadResult::Loaded && adoption!=ZoneLoadResult::Missing) return false;
  ZoneSettings candidate;
  ZoneLoadResult result=loadZoneSettings(io,candidate);
  if(result==ZoneLoadResult::Loaded) {
    if(adoption==ZoneLoadResult::Missing && !io.adopt()) return false;
  } else if(result==ZoneLoadResult::Missing && adoption==ZoneLoadResult::Missing) {
    if(!initializeZoneSettings(candidate,4,threshold,target,cooldown) ||
       !io.adopt() || !saveZoneSettings(io,candidate)) return false;
  } else return false;
  output=candidate;
  return true;
}
