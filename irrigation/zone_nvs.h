#pragma once
#include <nvs.h>
#include "zone_storage.h"

// One independent blob; never writes legacy irrigation or restore namespaces.
// NVS is responsible for power-loss recovery of a blob replacement. This adapter
// does not promise a transaction across legacy keys plus this blob.
struct ZoneNvsStorage {
  ZoneLoadResult adoption() {
    nvs_handle_t h; esp_err_t error=nvs_open("zonecfg",NVS_READONLY,&h);
    if(error==ESP_ERR_NVS_NOT_FOUND) return ZoneLoadResult::Missing;
    if(error!=ESP_OK) return ZoneLoadResult::StorageError;
    uint8_t value=0; error=nvs_get_u8(h,"adopted",&value); nvs_close(h);
    if(error==ESP_ERR_NVS_NOT_FOUND) return ZoneLoadResult::Missing;
    if(error!=ESP_OK) return ZoneLoadResult::StorageError;
    return value==1 ? ZoneLoadResult::Loaded : ZoneLoadResult::Invalid;
  }
  bool adopt() {
    ZoneLoadResult result=adoption();
    if(result==ZoneLoadResult::Loaded) return true;
    if(result!=ZoneLoadResult::Missing) return false;
    nvs_handle_t h; if(nvs_open("zonecfg",NVS_READWRITE,&h)!=ESP_OK) return false;
    bool ok=nvs_set_u8(h,"adopted",1)==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h); return ok && adoption()==ZoneLoadResult::Loaded;
  }
  // Only for confirmed factory/restore recovery paths, with pumps stopped.
  bool reset(const ZoneSettings& defaults) {
    uint8_t data[ZONE_RECORD_SIZE];
    if(!encodeZoneRecord(defaults,data,sizeof(data))) return false;
    nvs_handle_t h; if(nvs_open("zonecfg",NVS_READWRITE,&h)!=ESP_OK) return false;
    bool ok=nvs_set_u8(h,"adopted",1)==ESP_OK && nvs_commit(h)==ESP_OK &&
      nvs_set_blob(h,"current",data,sizeof(data))==ESP_OK && nvs_commit(h)==ESP_OK;
    nvs_close(h);
    ZoneSettings verify;
    uint8_t actual[ZONE_RECORD_SIZE];
    return ok && adoption()==ZoneLoadResult::Loaded && loadZoneSettings(*this,verify)==ZoneLoadResult::Loaded &&
      encodeZoneRecord(verify,actual,sizeof(actual)) && !memcmp(data,actual,sizeof(data));
  }
  ZoneLoadResult read(uint8_t* data, size_t& size) {
    nvs_handle_t handle;
    esp_err_t error = nvs_open("zonecfg", NVS_READONLY, &handle);
    if (error == ESP_ERR_NVS_NOT_FOUND) return ZoneLoadResult::Missing;
    if (error != ESP_OK) return ZoneLoadResult::StorageError;
    size_t length = 0;
    error = nvs_get_blob(handle, "current", nullptr, &length);
    if (error == ESP_ERR_NVS_NOT_FOUND) { nvs_close(handle); return ZoneLoadResult::Missing; }
    if (error != ESP_OK || length > size) { nvs_close(handle); return ZoneLoadResult::StorageError; }
    error = nvs_get_blob(handle, "current", data, &length);
    nvs_close(handle);
    if (error != ESP_OK) return ZoneLoadResult::StorageError;
    size = length;
    return ZoneLoadResult::Loaded;
  }
  bool replace(const uint8_t* data, size_t size) {
    nvs_handle_t handle;
    if (nvs_open("zonecfg", NVS_READWRITE, &handle) != ESP_OK) return false;
    bool ok = nvs_set_blob(handle, "current", data, size) == ESP_OK && nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
  }
};
