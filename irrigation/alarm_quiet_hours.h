#pragma once
#include <time.h>

// Finland: standard time UTC+2, summer time UTC+3.
const char DEVICE_TIME_ZONE[] = "EET-2EEST,M3.5.0/3,M10.5.0/4";
const int DEFAULT_QUIET_START = 22 * 60;
const int DEFAULT_QUIET_END = 7 * 60;
bool alarmQuietEnabled = false;
int alarmQuietStart = DEFAULT_QUIET_START;
int alarmQuietEnd = DEFAULT_QUIET_END;

bool deviceTimeKnown(time_t now) { return now > 1700000000; }

bool alarmQuietWindow(int minute, int start, int end) {
  if (start == end) return true;
  if (start < end) return minute >= start && minute < end;
  return minute >= start || minute < end;
}

int alarmLocalMinute(time_t now) {
  if (!deviceTimeKnown(now)) return -1;
  static time_t cachedMinute = -1;
  static int cachedLocal = -1;
  const time_t minute = now / 60;
  if (minute != cachedMinute) {
    struct tm local;
    cachedLocal = localtime_r(&now, &local) ? local.tm_hour * 60 + local.tm_min : -1;
    cachedMinute = minute;
  }
  return cachedLocal;
}

bool alarmQuietMuted() {
  if (!alarmQuietEnabled) return false;
  int minute = alarmLocalMinute(time(nullptr));
  return minute < 0 || alarmQuietWindow(minute, alarmQuietStart, alarmQuietEnd);
}
