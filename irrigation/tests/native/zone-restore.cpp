#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "../../zone_json.h"
#include "zone-restore-fixture.h"
const int NUM_PUMPS=4, MAX_SENSORS=8, MIN_CHECK_SECONDS=900, MAX_INTERVAL_SECONDS=86400, MAX_PUMP_SECONDS=3600;
const int MOISTURE_AVERAGE=0, MOISTURE_TRIMMED_AVERAGE=1, MOISTURE_MEDIAN=2;
const int DEFAULT_DRY_VALUE=24000, DEFAULT_WET_VALUE=12000, MAX_CALIBRATION_RAW=32767;
const unsigned SEC=1000;
bool validNetworkSettings(const NetworkSettings&) { return true; } // Network validator has separate regression coverage.
bool isValidCalibration(long a,long b) { return a>=0 && a<=32767 && b>=0 && b<=32767 && labs(a-b)>=100; }
int waterThreshold=35,targetMoisture=55,moistureMode=0,sensorWarningTolerance=10,alarmRepeatSeconds=30;
unsigned checkInterval=10800000,maxPumpTime=80000,cooldownTime=600000;
bool sensorWarningsEnabled=false,alarmOutputEnabled=false,alarmQuietEnabled=false,tankEnabled=false,tankStopAuto=false,tankAlarm=false;
int alarmQuietStart=1320,alarmQuietEnd=420;
bool pumpEnabled[4]={},sensorEnabled[8]={},sensorCalibrated[8]={};
struct Calibration { int dry=24000,wet=12000; } sensorCalibration[8];
NetworkSettings networkSettings=defaultNetworkSettings();
HistorySettings historySettings;
bool zoneSettingsReady=true;
ZoneSettings zoneSettings{};
bool ZONE_CONTROL_IMPLEMENTED=false; // Exercise both capability states against the real reader.
#include "zone-restore-functions.h"
#include "../../config_backup.h"
#include "../../config_restore_reader.h"
#include "zone-restore-body.h"
using nvs_handle_t=int;using esp_err_t=int;
const int ESP_OK=0,ESP_ERR_NVS_NOT_FOUND=1,NVS_READONLY=0,NVS_READWRITE=1;
struct Job { char body[12289]; } webJob{};
char journalData[12289]{};
bool pending=false,erasing=false,configLoadFailed=false;
int failStep=0,operations=0;
int nvs_open(const char* name,int,nvs_handle_t* handle){assert(!strcmp(name,"restore"));*handle=1;return ESP_OK;}
void nvs_close(nvs_handle_t){}
int nvs_get_blob(nvs_handle_t,const char* key,void* data,size_t* size){
  assert(!strcmp(key,"pending"));if(!pending)return ESP_ERR_NVS_NOT_FOUND;
  size_t n=strlen(journalData)+1;if(data){assert(*size>=n);memcpy(data,journalData,n);}*size=n;return ESP_OK;
}
int nvs_erase_key(nvs_handle_t,const char* key){assert(!strcmp(key,"pending"));if(failStep==5)return 2;erasing=true;return ESP_OK;}
int nvs_commit(nvs_handle_t){if(failStep==6)return 2;if(erasing)pending=false;return ESP_OK;}
bool saveConfig(){++operations;return failStep!=1;}
bool saveRestoredHistory(const HistorySettings&){++operations;return failStep!=2;}
bool storeNetworkSettings(const NetworkSettings&){++operations;return failStep!=3;}
bool persistRestoredZones(const ZoneSettings& s){++operations;if(failStep==4)return false;zoneSettings=s;return true;}
#include "zone-restore-replay.h"
static int checks=0;
void check(bool b) { assert(b); ++checks; }
cJSON* backup(bool checkpoint=false) {
  cJSON* result=cJSON_CreateObject();
  check(webConfigBackup(result,checkpoint?"0123456789abcdef0123456789abcdef":nullptr));
  cJSON* value=cJSON_DetachItemFromObjectCaseSensitive(result,checkpoint?"checkpoint":"backup");
  cJSON_Delete(result);return value;
}
int main() {
  check(initializeZoneSettings(zoneSettings,4,35,55,600));
  zoneSettings.zones[0].firstWeightPercent=70;
  zoneSettings.zones[0].moistureMode=ZoneMoistureMode::WeightedAverage;
  strcpy(zoneSettings.zones[0].name,"Tomaatit \xc3\xa4");
  ConfigRestore restored{};
  cJSON* v2=backup();
  check(readConfigRestore(v2,restored));
  check(restored.zones.zones[0].firstWeightPercent==70 && restored.zones.mode==IrrigationMode::Shared);
  check(restored.target==55 && !restored.pumps[0] && restored.dry[0]==24000);
  cJSON* cp=backup(true);check(readConfigRestore(cp,restored,true));check(!readConfigRestore(cp,restored,false));
  cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(cp,"version"),1);check(!readConfigRestore(cp,restored,true));cJSON_Delete(cp);
  cJSON* old=cJSON_Duplicate(v2,true);
  cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(old,"version"),1);
  cJSON_DeleteItemFromObjectCaseSensitive(old,"zone_control");
  check(!readConfigRestore(old,restored));cJSON_Delete(old);
  for(int version=0;version<4;++version) {
    if(version==2)continue;
    cJSON* broken=cJSON_Duplicate(v2,true);cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(broken,"version"),version);
    check(!readConfigRestore(broken,restored));cJSON_Delete(broken);
  }
  cJSON* broken=cJSON_Duplicate(v2,true);cJSON_DeleteItemFromObjectCaseSensitive(broken,"zone_control");check(!readConfigRestore(broken,restored));cJSON_Delete(broken);
  broken=cJSON_Duplicate(v2,true);cJSON_AddNumberToObject(broken,"version",2);check(!readConfigRestore(broken,restored));cJSON_Delete(broken);
  broken=cJSON_Duplicate(v2,true);cJSON_AddNumberToObject(broken,"unknown",1);check(!readConfigRestore(broken,restored));cJSON_Delete(broken);
  broken=cJSON_Duplicate(v2,true);
  cJSON_ReplaceItemInObjectCaseSensitive(cJSON_GetObjectItemCaseSensitive(broken,"zone_control"),"mode",cJSON_CreateString("per_zone"));
  check(!readConfigRestore(broken,restored)); // No unimplemented pump mode may enter through restore.
  ZONE_CONTROL_IMPLEMENTED=true;check(readConfigRestore(broken,restored));check(restored.zones.mode==IrrigationMode::PerZone);
  cJSON* legacyMode=cJSON_GetObjectItemCaseSensitive(cJSON_GetObjectItemCaseSensitive(broken,"irrigation"),"mode");cJSON_SetNumberValue(legacyMode,1);
  cJSON* sensorArray=cJSON_GetObjectItemCaseSensitive(broken,"sensors");for(int i=0;i<2;++i)cJSON_ReplaceItemInObjectCaseSensitive(cJSON_GetArrayItem(sensorArray,i),"enabled",cJSON_CreateTrue());
  check(readConfigRestore(broken,restored)); // Two sensors suffice for selected PerZone despite dormant Shared trimmed mode.
  cJSON_ReplaceItemInObjectCaseSensitive(cJSON_GetObjectItemCaseSensitive(broken,"zone_control"),"mode",cJSON_CreateString("shared"));check(!readConfigRestore(broken,restored));
  cJSON_Delete(broken);

  // Replay the actual parser and actual journal function after each write failure.
  char* journalText=cJSON_PrintUnformatted(v2);check(journalText!=nullptr);
  for(int step=1;step<=6;++step) {
    strcpy(journalData,journalText);pending=true;erasing=false;failStep=step;operations=0;configLoadFailed=true;
    check(!replayConfigRestore());check(pending && configLoadFailed);
    erasing=false;failStep=0; // reboot retries the identical committed journal
    check(replayConfigRestore());check(!pending && !configLoadFailed);
    check(zoneSettings.zones[0].firstWeightPercent==70);
  }
  strcpy(journalData,"{bad-json}");pending=true;check(!replayConfigRestore());check(pending);
  cJSON_free(journalText);
  check(webRestoreBody("{\"zone_control\":{\"zones\":[{\"sensors\":[0,1]}]}}"));
  check(!webRestoreBody("{\"x\":[[[[[0]]]]]}"));
  check(!webRestoreBody("{\"x\":\"\\u0000\"}"));
  // Maximum JSON escaping of bounded names still fits the HTTP response and request.
  for(auto& z:zoneSettings.zones) { memset(z.name,1,32);z.name[32]=0; }
  cJSON_Delete(v2);v2=backup();char* text=cJSON_Print(v2);
  check(text && strlen(text)<=12288);cJSON* parsed=cJSON_Parse(text);check(readConfigRestore(parsed,restored));
  cJSON_Delete(parsed);cJSON_free(text);cJSON_Delete(v2);
  zoneSettingsReady=false;cJSON* result=cJSON_CreateObject();check(!webConfigBackup(result));cJSON_Delete(result);
  printf("PASS: %d native production backup/restore checks (real cJSON, network validation stubbed)\n",checks);
}
