#pragma once

enum TankLevel { TANK_CHECKING, TANK_ENOUGH, TANK_LOW };

class TankMonitor {
  bool tracking = false;
  bool lastLow = false;
  uint32_t since = 0;

public:
  TankLevel level = TANK_CHECKING;

  void update(bool enabled, bool low, uint32_t now) {
    if (!enabled) {
      tracking = false;
      level = TANK_CHECKING;
      return;
    }
    if (!tracking || low != lastLow) {
      tracking = true;
      lastLow = low;
      since = now;
    }
    if (uint32_t(now - since) >= (low ? 300000U : 30000U))
      level = low ? TANK_LOW : TANK_ENOUGH;
  }
};
