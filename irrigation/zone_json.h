#pragma once
#include <cJSON.h>
#include "zone_storage.h"

inline bool zoneJsonObject(const cJSON* object, int count) {
  if (!cJSON_IsObject(object) || cJSON_GetArraySize(object) != count) return false;
  for (const cJSON* a = object->child; a; a = a->next)
    for (const cJSON* b = a->next; b; b = b->next)
      if (!a->string || !b->string || !strcmp(a->string, b->string)) return false;
  return true;
}
inline bool zoneJsonInt(const cJSON* object, const char* key, int low, int high, int& value) {
  const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
  if (!cJSON_IsNumber(item) || !(item->valuedouble >= low && item->valuedouble <= high)) return false;
  value = int(item->valuedouble);
  return value == item->valuedouble;
}
inline const char* zoneJsonText(const cJSON* object, const char* key) {
  const cJSON* item = cJSON_GetObjectItemCaseSensitive(object, key);
  return cJSON_IsString(item) ? item->valuestring : nullptr;
}
inline bool readZoneJson(const cJSON* input, ZoneSettings& output) {
  if (!zoneJsonObject(input, 2)) return false;
  const char* mode = zoneJsonText(input, "mode");
  const cJSON* zones = cJSON_GetObjectItemCaseSensitive(input, "zones");
  if (!mode || (strcmp(mode, "shared") && strcmp(mode, "per_zone")) ||
      !cJSON_IsArray(zones) || cJSON_GetArraySize(zones) != 4) return false;
  ZoneSettings candidate = {};
  candidate.mode = !strcmp(mode,"shared") ? IrrigationMode::Shared : IrrigationMode::PerZone;
  for (int i=0; i<4; ++i) {
    const cJSON* item = cJSON_GetArrayItem(zones,i);
    ZoneConfig& z = candidate.zones[i];
    int id, cooldown, calculation, failure;
    const char* name = zoneJsonText(item,"name");
    const cJSON* enabled = cJSON_GetObjectItemCaseSensitive(item,"enabled");
    const cJSON* sensors = cJSON_GetObjectItemCaseSensitive(item,"sensors");
    if (!zoneJsonObject(item,11) || !name || strlen(name)>32 || !cJSON_IsBool(enabled) ||
        !zoneJsonInt(item,"id",i,i,id) || !zoneJsonInt(item,"pump",0,3,z.pumpId) ||
        !zoneJsonInt(item,"calculation",0,3,calculation) ||
        !zoneJsonInt(item,"first_weight_percent",0,100,z.firstWeightPercent) ||
        !zoneJsonInt(item,"threshold",0,100,z.threshold) ||
        !zoneJsonInt(item,"target",0,100,z.target) ||
        !zoneJsonInt(item,"cooldown_seconds",1,86400,cooldown) ||
        !zoneJsonInt(item,"sensor_failure",0,1,failure) || !cJSON_IsArray(sensors)) return false;
    z.sensorCount = cJSON_GetArraySize(sensors);
    if (z.sensorCount<1 || z.sensorCount>2) return false;
    z.sensorIds[1] = -1;
    for(int n=0;n<z.sensorCount;++n) {
      const cJSON* sensor = cJSON_GetArrayItem(sensors,n);
      if (!cJSON_IsNumber(sensor) || !(sensor->valuedouble>=0 && sensor->valuedouble<=7) ||
          int(sensor->valuedouble)!=sensor->valuedouble) return false;
      z.sensorIds[n]=int(sensor->valuedouble);
    }
    strcpy(z.name,name); z.enabled=cJSON_IsTrue(enabled); z.cooldownSeconds=uint32_t(cooldown);
    const ZoneMoistureMode modes[] = {ZoneMoistureMode::Average,ZoneMoistureMode::Driest,
      ZoneMoistureMode::Wettest,ZoneMoistureMode::WeightedAverage};
    z.moistureMode=modes[calculation];
    z.sensorFailure=failure ? ZoneSensorFailure::UseHealthySensor : ZoneSensorFailure::Block;
  }
  uint8_t encoded[ZONE_RECORD_SIZE];
  if(!encodeZoneRecord(candidate,encoded,sizeof(encoded))) return false;
  output=candidate;
  return true;
}
inline bool writeZoneJson(cJSON* output, const ZoneSettings& settings) {
  uint8_t encoded[ZONE_RECORD_SIZE];
  if(!output || !encodeZoneRecord(settings,encoded,sizeof(encoded))) return false;
  if(!cJSON_AddStringToObject(output,"mode",settings.mode==IrrigationMode::Shared ? "shared":"per_zone")) return false;
  cJSON* array=cJSON_AddArrayToObject(output,"zones");
  if(!array) return false;
  for(int i=0;i<4;++i) {
    const ZoneConfig& z=settings.zones[i];
    cJSON* item=cJSON_CreateObject();
    if(!item) return false;
    if(!cJSON_AddItemToArray(array,item)) { cJSON_Delete(item); return false; }
    // Wire IDs come from the explicit codec rather than C++ enum ordinals.
    const uint8_t* p=encoded+8+i*47;
    if(!cJSON_AddNumberToObject(item,"id",i) || !cJSON_AddBoolToObject(item,"enabled",z.enabled) ||
       !cJSON_AddStringToObject(item,"name",z.name) || !cJSON_AddNumberToObject(item,"pump",z.pumpId) ||
       !cJSON_AddNumberToObject(item,"calculation",p[38]) ||
       !cJSON_AddNumberToObject(item,"first_weight_percent",z.firstWeightPercent) ||
       !cJSON_AddNumberToObject(item,"threshold",z.threshold) || !cJSON_AddNumberToObject(item,"target",z.target) ||
       !cJSON_AddNumberToObject(item,"cooldown_seconds",z.cooldownSeconds) ||
       !cJSON_AddNumberToObject(item,"sensor_failure",p[46])) return false;
    cJSON* sensors=cJSON_AddArrayToObject(item,"sensors");
    if(!sensors) return false;
    for(int n=0;n<z.sensorCount;++n) {
      cJSON* value=cJSON_CreateNumber(z.sensorIds[n]);
      if(!value) return false;
      if(!cJSON_AddItemToArray(sensors,value)) { cJSON_Delete(value); return false; }
    }
  }
  return true;
}
