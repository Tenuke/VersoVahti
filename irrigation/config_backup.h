#pragma once

// Called by the authenticated export job in loop. Export only configuration,
// without live measurements, pump output states or session data.
const char CHECKPOINT_FORMAT[] = "versovahti-checkpoint";

bool webConfigBackup(cJSON* result, const char* checkpointId = nullptr) {
  cJSON* backup = cJSON_AddObjectToObject(result, checkpointId ? "checkpoint" : "backup");
  if (!backup ||
      !cJSON_AddStringToObject(backup, "format", checkpointId ? CHECKPOINT_FORMAT : "versovahti-config") ||
      !cJSON_AddNumberToObject(backup, "version", 2) ||
      (checkpointId && !cJSON_AddStringToObject(backup, "id", checkpointId))) return false;

  if (!zoneSettingsReady || !writeZoneJson(cJSON_AddObjectToObject(backup,"zone_control"),zoneSettings)) return false;

  cJSON* irrigation = cJSON_AddObjectToObject(backup, "irrigation");
  if (!irrigation || !webIrrigationSettings(irrigation) ||
      !cJSON_AddBoolToObject(irrigation, "alarm_output_enabled", alarmOutputEnabled) ||
      !cJSON_AddNumberToObject(irrigation, "alarm_repeat_seconds", alarmRepeatSeconds)) return false;

  cJSON* pumps = cJSON_AddArrayToObject(backup, "pumps");
  cJSON* sensors = cJSON_AddArrayToObject(backup, "sensors");
  if (!pumps || !sensors) return false;
  for (int i = 0; i < NUM_PUMPS; i++) {
    cJSON* pump = cJSON_CreateObject();
    if (!pump) return false;
    cJSON_AddItemToArray(pumps, pump);
    if (!cJSON_AddNumberToObject(pump, "id", i) ||
        !cJSON_AddBoolToObject(pump, "enabled", pumpEnabled[i])) return false;
  }
  for (int i = 0; i < MAX_SENSORS; i++) {
    cJSON* sensor = cJSON_CreateObject();
    if (!sensor) return false;
    cJSON_AddItemToArray(sensors, sensor);
    if (!cJSON_AddNumberToObject(sensor, "id", i) ||
        !cJSON_AddBoolToObject(sensor, "enabled", sensorEnabled[i]) ||
        !cJSON_AddBoolToObject(sensor, "calibrated", sensorCalibrated[i]) ||
        !cJSON_AddNumberToObject(sensor, "dry", sensorCalibration[i].dry) ||
        !cJSON_AddNumberToObject(sensor, "wet", sensorCalibration[i].wet)) return false;
  }

  if (!webHistorySettings(cJSON_AddObjectToObject(backup, "history"))) return false;
  cJSON* quiet = cJSON_AddObjectToObject(backup, "quiet_hours");
  if (!quiet || !cJSON_AddBoolToObject(quiet, "enabled", alarmQuietEnabled) ||
      !cJSON_AddNumberToObject(quiet, "start", alarmQuietStart) ||
      !cJSON_AddNumberToObject(quiet, "end", alarmQuietEnd)) return false;
  cJSON* tank = cJSON_AddObjectToObject(backup, "tank");
  if (!tank || !cJSON_AddBoolToObject(tank, "enabled", tankEnabled) ||
      !cJSON_AddBoolToObject(tank, "stop_auto", tankStopAuto) ||
      !cJSON_AddBoolToObject(tank, "alarm", tankAlarm)) return false;
  if (checkpointId) return true;

  cJSON* network = cJSON_AddObjectToObject(backup, "network");
  return network &&
    cJSON_AddStringToObject(network, "ssid", networkSettings.ssid) &&
    cJSON_AddStringToObject(network, "password", networkSettings.password) &&
    cJSON_AddStringToObject(network, "draft_ssid", networkSettings.draftSsid) &&
    cJSON_AddStringToObject(network, "draft_password", networkSettings.draftPassword) &&
    cJSON_AddBoolToObject(network, "draft_ssid_set", networkSettings.draftSsidSet) &&
    cJSON_AddBoolToObject(network, "draft_password_set", networkSettings.draftPasswordSet) &&
    cJSON_AddStringToObject(network, "ap_ssid", networkSettings.apSsid) &&
    cJSON_AddStringToObject(network, "ap_password", networkSettings.apPassword) &&
    cJSON_AddStringToObject(network, "ap_ip", networkSettings.apIp) &&
    cJSON_AddStringToObject(network, "ap_mask", networkSettings.apMask) &&
    cJSON_AddStringToObject(network, "auth_user", networkSettings.authUser) &&
    cJSON_AddStringToObject(network, "auth_password", networkSettings.authPassword) &&
    cJSON_AddNumberToObject(network, "fallback_seconds", networkSettings.fallbackSeconds) &&
    cJSON_AddNumberToObject(network, "close_seconds", networkSettings.closeSeconds) &&
    cJSON_AddNumberToObject(network, "manual_seconds", networkSettings.manualSeconds) &&
    cJSON_AddNumberToObject(network, "retry_seconds", networkSettings.retrySeconds);
}
