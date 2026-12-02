#pragma once
#include <nvs.h>

// Keep legacy key names and types. Missing keys are normal for old firmware;
// every other read error is latched until end(), even if later reads succeed.
class CheckedConfigReader {
  nvs_handle_t handle = 0;
  bool opened = false;
  bool readFailed = false;
  bool accept(esp_err_t error) {
    if (error != ESP_OK && error != ESP_ERR_NVS_NOT_FOUND) readFailed = true;
    return error == ESP_OK;
  }
public:
  bool begin(const char* name, bool) {
    readFailed = false;
    opened = nvs_open(name, NVS_READONLY, &handle) == ESP_OK;
    return opened;
  }
  bool failed() const { return readFailed; }
  void end() { if (opened) nvs_close(handle); opened = false; }
  int32_t getInt(const char* key, int32_t fallback) {
    int32_t value = fallback;
    return accept(nvs_get_i32(handle, key, &value)) ? value : fallback;
  }
  uint32_t getUInt(const char* key, uint32_t fallback) {
    uint32_t value = fallback;
    return accept(nvs_get_u32(handle, key, &value)) ? value : fallback;
  }
  uint32_t getULong(const char* key, uint32_t fallback) { return getUInt(key, fallback); }
  bool getBool(const char* key, bool fallback) {
    uint8_t value = fallback ? 1 : 0;
    return accept(nvs_get_u8(handle, key, &value)) ? value == 1 : fallback;
  }
  // Only used for packed uint32 calibration keys.
  bool isKey(const char* key) {
    uint32_t value = 0;
    return accept(nvs_get_u32(handle, key, &value));
  }
};
