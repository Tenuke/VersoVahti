#pragma once

struct ConfigRestore {
  ZoneSettings zones;
  bool hasTank, tankEnabled, tankStopAuto, tankAlarm;
  bool hasQuiet, quietEnabled;
  long quietStart, quietEnd;
  long threshold, target, check, maxPump, cooldown, mode, tolerance, alarmRepeat;
  bool warnings, alarm, pumps[NUM_PUMPS], sensors[MAX_SENSORS], calibrated[MAX_SENSORS];
  long dry[MAX_SENSORS], wet[MAX_SENSORS];
  NetworkSettings network = defaultNetworkSettings();
  HistorySettings history;
};

bool restoreObject(cJSON* object, int fields) {
  return cJSON_IsObject(object) && cJSON_GetArraySize(object) == fields && webUniqueKeys(object);
}

bool restoreBool(cJSON* object, const char* key, bool& value) {
  const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
  if (!cJSON_IsBool(item)) return false;
  value = cJSON_IsTrue(item);
  return true;
}

template <size_t N>
bool restoreText(cJSON* object, const char* key, char (&value)[N]) {
  const char* text = webText(object, key);
  if (!text || strlen(text) >= N) return false;
  strcpy(value, text);
  return true;
}

bool readRestoreNetwork(cJSON* object, NetworkSettings& network) {
  bool draftSsid, draftPassword;
  long fallback, close, manual, retry;
  if (!restoreObject(object, 16) ||
      !restoreText(object, "ssid", network.ssid) ||
      !restoreText(object, "password", network.password) ||
      !restoreText(object, "draft_ssid", network.draftSsid) ||
      !restoreText(object, "draft_password", network.draftPassword) ||
      !restoreBool(object, "draft_ssid_set", draftSsid) ||
      !restoreBool(object, "draft_password_set", draftPassword) ||
      !restoreText(object, "ap_ssid", network.apSsid) ||
      !restoreText(object, "ap_password", network.apPassword) ||
      !restoreText(object, "ap_ip", network.apIp) ||
      !restoreText(object, "ap_mask", network.apMask) ||
      !restoreText(object, "auth_user", network.authUser) ||
      !restoreText(object, "auth_password", network.authPassword) ||
      !webInteger(object, "fallback_seconds", 1, 86400, fallback) ||
      !webInteger(object, "close_seconds", 1, 86400, close) ||
      !webInteger(object, "manual_seconds", 1, 86400, manual) ||
      !webInteger(object, "retry_seconds", 10, 86400, retry)) return false;
  network.draftSsidSet = draftSsid;
  network.draftPasswordSet = draftPassword;
  network.fallbackSeconds = fallback;
  network.closeSeconds = close;
  network.manualSeconds = manual;
  network.retrySeconds = retry;
  return validNetworkSettings(network);
}

bool readRestoreHistory(cJSON* object, HistorySettings& history) {
  long hours, raw, summary, events, pumps, errors;
  if (!restoreObject(object, 6) ||
      !webInteger(object, "hours", 6, 168, hours) ||
      !webInteger(object, "raw", 1, 3650, raw) ||
      !webInteger(object, "summary", 1, 3650, summary) ||
      !webInteger(object, "events", 1, 3650, events) ||
      !webInteger(object, "pumps", 1, 3650, pumps) ||
      !webInteger(object, "errors", 1, 3650, errors)) return false;
  if (hours != 6 && hours != 8 && hours != 12 && hours != 24 &&
      hours != 48 && hours != 96 && hours != 168) return false;
  history = {uint32_t(hours), uint32_t(raw), uint32_t(summary), uint32_t(events), uint32_t(pumps), uint32_t(errors)};
  return true;
}

bool readConfigRestore(cJSON* input, ConfigRestore& settings, bool checkpoint = false) {
  long version;
  const char* format = webText(input, "format");
  const char* id = checkpoint ? webText(input, "id") : nullptr;
  cJSON* tank = cJSON_GetObjectItemCaseSensitive(input, "tank");
  cJSON* quiet = cJSON_GetObjectItemCaseSensitive(input, "quiet_hours");
  if (!webInteger(input,"version",2,2,version) ||
      !restoreObject(input, 8 + (tank != nullptr) + (quiet != nullptr)) || !format || strcmp(format, checkpoint ? CHECKPOINT_FORMAT : "versovahti-config") ||
      (checkpoint && (!id || strlen(id) != 32))) return false;
  settings.hasTank = tank != nullptr;
  settings.hasQuiet = quiet != nullptr;
  if (quiet && (!restoreObject(quiet, 3) ||
      !restoreBool(quiet, "enabled", settings.quietEnabled) ||
      !webInteger(quiet, "start", 0, 1439, settings.quietStart) ||
      !webInteger(quiet, "end", 0, 1439, settings.quietEnd))) return false;
  if (tank && (!restoreObject(tank, 3) ||
      !restoreBool(tank, "enabled", settings.tankEnabled) ||
      !restoreBool(tank, "stop_auto", settings.tankStopAuto) ||
      !restoreBool(tank, "alarm", settings.tankAlarm))) return false;
  cJSON* irrigation = cJSON_GetObjectItemCaseSensitive(input, "irrigation");
  if (!restoreObject(irrigation, 10) ||
      !webInteger(irrigation, "threshold", 0, 100, settings.threshold) ||
      !webInteger(irrigation, "target", settings.threshold + 1, 100, settings.target) ||
      !webInteger(irrigation, "check_seconds", MIN_CHECK_SECONDS, MAX_INTERVAL_SECONDS, settings.check) ||
      !webInteger(irrigation, "maxpump_seconds", 1, MAX_PUMP_SECONDS, settings.maxPump) ||
      !webInteger(irrigation, "cooldown_seconds", 1, MAX_INTERVAL_SECONDS, settings.cooldown) ||
      !webInteger(irrigation, "mode", MOISTURE_AVERAGE, MOISTURE_MEDIAN, settings.mode) ||
      !restoreBool(irrigation, "sensor_warnings", settings.warnings) ||
      !webInteger(irrigation, "warning_tolerance", 0, 100, settings.tolerance) ||
      !restoreBool(irrigation, "alarm_output_enabled", settings.alarm) ||
      !webInteger(irrigation, "alarm_repeat_seconds", 1, 3600, settings.alarmRepeat)) return false;
  cJSON* pumps = cJSON_GetObjectItemCaseSensitive(input, "pumps");
  cJSON* sensors = cJSON_GetObjectItemCaseSensitive(input, "sensors");
  if (!cJSON_IsArray(pumps) || cJSON_GetArraySize(pumps) != NUM_PUMPS ||
      !cJSON_IsArray(sensors) || cJSON_GetArraySize(sensors) != MAX_SENSORS) return false;
  for (int i = 0; i < NUM_PUMPS; i++) {
    long id;
    cJSON* item = cJSON_GetArrayItem(pumps, i);
    if (!restoreObject(item, 2) || !webInteger(item, "id", i, i, id) ||
        !restoreBool(item, "enabled", settings.pumps[i])) return false;
  }
  int enabled = 0;
  for (int i = 0; i < MAX_SENSORS; i++) {
    long id;
    cJSON* item = cJSON_GetArrayItem(sensors, i);
    if (!restoreObject(item, 5) || !webInteger(item, "id", i, i, id) ||
        !restoreBool(item, "enabled", settings.sensors[i]) ||
        !restoreBool(item, "calibrated", settings.calibrated[i]) ||
        !webInteger(item, "dry", 0, MAX_CALIBRATION_RAW, settings.dry[i]) ||
        !webInteger(item, "wet", 0, MAX_CALIBRATION_RAW, settings.wet[i]) ||
        !isValidCalibration(settings.dry[i], settings.wet[i])) return false;
    if (!settings.calibrated[i] &&
        (settings.dry[i] != DEFAULT_DRY_VALUE || settings.wet[i] != DEFAULT_WET_VALUE)) return false;
    enabled += settings.sensors[i];
  }
  if(!readZoneJson(cJSON_GetObjectItemCaseSensitive(input,"zone_control"),settings.zones)) return false;
  if(!ZONE_CONTROL_IMPLEMENTED && settings.zones.mode!=IrrigationMode::Shared) return false;
  return (settings.zones.mode==IrrigationMode::PerZone || settings.mode != MOISTURE_TRIMMED_AVERAGE || enabled >= 3) &&
    (checkpoint || readRestoreNetwork(cJSON_GetObjectItemCaseSensitive(input, "network"), settings.network)) &&
    readRestoreHistory(cJSON_GetObjectItemCaseSensitive(input, "history"), settings.history);
}
