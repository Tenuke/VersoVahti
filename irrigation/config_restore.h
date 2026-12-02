#pragma once
#include "config_restore_reader.h"

bool stageConfigRestore(const char* body) {
  Preferences journal;
  if (!journal.begin("restore", false)) return false;
  size_t size = strlen(body) + 1;
  return journal.putBytes("pending", body, size) == size;
}

void queueConfigRestore(const ConfigRestore& settings, const char* body, cJSON* result) {
  if (anyPumpRunning()) webError(result, 409, "stop_watering_before_restore");
  else if (historyCapacity && (uint64_t)settings.history.hours * 80 + 256 > historyCapacity)
    webError(result, 409, "restore_history_capacity");
  else if (!stageConfigRestore(body)) webError(result, 503, "restore_stage_failed");
  else {
    restorePending = true;
    webJob.status = 202;
  }
}

void webSaveCheckpoint(cJSON* input, cJSON* result) {
  if (cJSON_GetArraySize(input)) { webError(result, 400, "expected_empty_object"); return; }
  if (configLoadFailed) { webError(result, 503, "backup_settings_unavailable"); return; }
  if (anyPumpRunning()) { webError(result, 409, "stop_watering_before_checkpoint"); return; }
  char id[33];
  webRandomToken(id);
  bool built = webConfigBackup(result, id);
  cJSON* checkpoint = cJSON_GetObjectItemCaseSensitive(result, "checkpoint");
  char* text = built ? cJSON_PrintUnformatted(checkpoint) : nullptr;
  cJSON_DeleteItemFromObjectCaseSensitive(result, "checkpoint");
  if (!text) { webError(result, 503, "out_of_memory"); return; }
  Preferences storage;
  bool saved = strlen(text) <= WEB_RESTORE_SIZE && storage.begin("checkpoint", false) &&
    storage.putString("current", text) == strlen(text);
  cJSON_free(text);
  if (!saved) webError(result, 503, "checkpoint_storage_failed");
}

void webReadCheckpoint(cJSON* input, cJSON* result, bool apply) {
  const char* id = apply ? webText(input, "id") : nullptr;
  if (cJSON_GetArraySize(input) != (apply ? 1 : 0) || (apply && (!id || strlen(id) != 32))) {
    webError(result, 400, "invalid_checkpoint_request");
    return;
  }
  nvs_handle_t storage;
  esp_err_t error = nvs_open("checkpoint", NVS_READONLY, &storage);
  size_t size = 0;
  std::unique_ptr<char[]> text;
  if (error == ESP_OK) {
    error = nvs_get_str(storage, "current", nullptr, &size);
    if (error == ESP_OK) {
      if (size > 0 && size <= WEB_RESTORE_SIZE + 1) text.reset(new (std::nothrow) char[size]);
      error = text ? nvs_get_str(storage, "current", text.get(), &size) : ESP_FAIL;
    }
    nvs_close(storage);
  }
  if (error == ESP_ERR_NVS_NOT_FOUND) { webError(result, 404, "checkpoint_missing"); return; }
  if (error != ESP_OK) { webError(result, 503, "checkpoint_storage_failed"); return; }

  cJSON* checkpoint = webRestoreBody(text.get()) ?
    cJSON_ParseWithLengthOpts(text.get(), size, nullptr, true) : nullptr;
  ConfigRestore settings{};
  if (!readConfigRestore(checkpoint, settings, true)) webError(result, 503, "checkpoint_storage_failed");
  else if (!apply) {
    if (cJSON_AddItemToObject(result, "checkpoint", checkpoint)) return;
    webError(result, 503, "out_of_memory");
  } else if (!webTokenMatches(webText(checkpoint, "id"), id)) {
    webError(result, 409, "checkpoint_changed");
  } else queueConfigRestore(settings, text.get(), result);
  cJSON_Delete(checkpoint);
}

bool saveRestoredHistory(const HistorySettings& settings) {
  Preferences storage;
  if (!storage.begin("history", false)) return false;
  return storage.putUInt("hours", settings.hours) == 4 &&
    storage.putUInt("raw", settings.rawDays) == 4 &&
    storage.putUInt("summary", settings.summaryDays) == 4 &&
    storage.putUInt("events", settings.eventDays) == 4 &&
    storage.putUInt("pumps", settings.pumpDays) == 4 &&
    storage.putUInt("errors", settings.errorDays) == 4;
}

// Replay before starting control or networking. The journal stays committed
// until all legacy settings have been saved. Retrying repeats the same writes.
bool replayConfigRestore() {
  nvs_handle_t journal;
  esp_err_t error = nvs_open("restore", NVS_READONLY, &journal);
  if (error == ESP_ERR_NVS_NOT_FOUND) return true;
  if (error != ESP_OK) return false;
  size_t size = 0;
  error = nvs_get_blob(journal, "pending", nullptr, &size);
  if (error == ESP_ERR_NVS_NOT_FOUND) { nvs_close(journal); return true; }
  if (error != ESP_OK || !size || size > sizeof(webJob.body) ||
      nvs_get_blob(journal, "pending", webJob.body, &size) != ESP_OK ||
      webJob.body[size - 1] != '\0' || strlen(webJob.body) != size - 1 ||
      !webRestoreBody(webJob.body)) {
    nvs_close(journal);
    memset(webJob.body, 0, sizeof(webJob.body));
    return false;
  }
  nvs_close(journal);
  ConfigRestore settings{};
  cJSON* input = cJSON_ParseWithLengthOpts(webJob.body, size, nullptr, true);
  const char* format = webText(input, "format");
  bool checkpoint = format && strcmp(format, CHECKPOINT_FORMAT) == 0;
  bool valid = readConfigRestore(input, settings, checkpoint);
  cJSON_Delete(input);
  memset(webJob.body, 0, sizeof(webJob.body));
  if (!valid) return false;

  waterThreshold = settings.threshold;
  targetMoisture = settings.target;
  checkInterval = settings.check * SEC;
  maxPumpTime = settings.maxPump * SEC;
  cooldownTime = settings.cooldown * SEC;
  moistureMode = settings.mode;
  sensorWarningsEnabled = settings.warnings;
  sensorWarningTolerance = settings.tolerance;
  alarmOutputEnabled = settings.alarm;
  alarmRepeatSeconds = settings.alarmRepeat;
  if (settings.hasQuiet) {
    alarmQuietEnabled = settings.quietEnabled;
    alarmQuietStart = settings.quietStart;
    alarmQuietEnd = settings.quietEnd;
  }
  if (settings.hasTank) {
    tankEnabled = settings.tankEnabled;
    tankStopAuto = settings.tankStopAuto;
    tankAlarm = settings.tankAlarm;
  }
  for (int i = 0; i < NUM_PUMPS; i++) pumpEnabled[i] = settings.pumps[i];
  for (int i = 0; i < MAX_SENSORS; i++) {
    sensorEnabled[i] = settings.sensors[i];
    sensorCalibrated[i] = settings.calibrated[i];
    sensorCalibration[i].dry = settings.dry[i];
    sensorCalibration[i].wet = settings.wet[i];
  }
  bool saved = saveConfig() && saveRestoredHistory(settings.history) &&
    (checkpoint || storeNetworkSettings(settings.network)) && persistRestoredZones(settings.zones);
  if (!saved || nvs_open("restore", NVS_READWRITE, &journal) != ESP_OK) return false;
  bool finished = nvs_erase_key(journal, "pending") == ESP_OK &&
    nvs_commit(journal) == ESP_OK;
  nvs_close(journal);
  if (finished) configLoadFailed = false;
  return finished;
}
