#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../zone_json.h"
#include "../../zone_bootstrap.h"
static int checks=0;
static void check(bool b) { assert(b); ++checks; }
struct Wire { uint8_t data[200]; };
static Wire encode(const ZoneSettings& s) { Wire w; check(encodeZoneRecord(s,w.data,200)); return w; }
static bool same(const ZoneSettings& a,const ZoneSettings& b) { Wire x=encode(a), y=encode(b); return !memcmp(x.data,y.data,200); }
static ZoneSettings defaults() { ZoneSettings s{}; check(initializeZoneSettings(s,4,35,55,600)); return s; }
static cJSON* json(const ZoneSettings& s) { cJSON* j=cJSON_CreateObject(); check(writeZoneJson(j,s)); return j; }
struct IO {
  ZoneLoadResult marker=ZoneLoadResult::Missing, readStatus=ZoneLoadResult::Missing;
  bool adoptFail=false, writeFail=false; int writes=0;
  uint8_t bytes[200]{};
  ZoneLoadResult adoption() { return marker; }
  bool adopt() { if(adoptFail)return false; marker=ZoneLoadResult::Loaded;return true; }
  ZoneLoadResult read(uint8_t* data,size_t& size) { if(readStatus!=ZoneLoadResult::Loaded)return readStatus; assert(size>=200);memcpy(data,bytes,200);size=200;return readStatus; }
  bool replace(const uint8_t* data,size_t size) { ++writes;assert(size==200);if(writeFail)return false;memcpy(bytes,data,size);readStatus=ZoneLoadResult::Loaded;return true; }
};
static int allocations=0, failAt=-1;
static void* allocate(size_t n) { return allocations++==failAt?nullptr:malloc(n); }
int main() {
  ZoneSettings s=defaults(), restored=defaults();
  s.mode=IrrigationMode::PerZone;
  s.zones[0].moistureMode=ZoneMoistureMode::WeightedAverage; s.zones[0].firstWeightPercent=70;
  s.zones[1].sensorCount=1;s.zones[1].sensorIds[1]=-1;
  strcpy(s.zones[0].name,"Tomaatit \xc3\xa4");
  cJSON* j=json(s); char* text=cJSON_PrintUnformatted(j);
  check(text!=nullptr); cJSON* parsed=cJSON_Parse(text);
  check(readZoneJson(parsed,restored) && same(s,restored));
  cJSON_free(text); cJSON_Delete(parsed);
  const char* keys[]={"id","enabled","name","pump","sensors","calculation","first_weight_percent","threshold","target","cooldown_seconds","sensor_failure"};
  for(const char* key:keys) {
    cJSON* broken=cJSON_Duplicate(j,true);
    cJSON* zone=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(broken,"zones"),0);
    cJSON_DeleteItemFromObjectCaseSensitive(zone,key);
    ZoneSettings before=restored;
    check(!readZoneJson(broken,restored));check(same(before,restored));cJSON_Delete(broken);
  }
  for(const char* key:keys) {
    cJSON* broken=cJSON_Duplicate(j,true);
    cJSON* zone=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(broken,"zones"),0);
    cJSON_ReplaceItemInObjectCaseSensitive(zone,key,cJSON_CreateNull());
    check(!readZoneJson(broken,restored));cJSON_Delete(broken);
  }
  cJSON* zone=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(j,"zones"),0);
  cJSON_AddNumberToObject(zone,"threshold",20);check(!readZoneJson(j,restored));
  cJSON_Delete(j);
  j=json(s); zone=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(j,"zones"),0);
  cJSON_ReplaceItemInObjectCaseSensitive(zone,"pump",cJSON_CreateNumber(0.5));check(!readZoneJson(j,restored));cJSON_Delete(j);
  j=json(s); cJSON_ReplaceItemInObjectCaseSensitive(j,"mode",cJSON_CreateString("future"));check(!readZoneJson(j,restored));cJSON_Delete(j);
  j=json(s); cJSON* zones=cJSON_GetObjectItemCaseSensitive(j,"zones");cJSON_DeleteItemFromArray(zones,3);check(!readZoneJson(j,restored));cJSON_Delete(j);
  check(!readZoneJson(nullptr,restored));check(!writeZoneJson(nullptr,s));
  // Allocation failure may leave a partial output tree; it must still be deletable.
  cJSON_Hooks hooks{allocate,free};cJSON_InitHooks(&hooks);
  for(int failure=0;failure<180;++failure) {
    allocations=0;failAt=failure;cJSON* out=cJSON_CreateObject();
    bool ok=writeZoneJson(out,s);
    if(failure<allocations) check(!ok);
    cJSON_Delete(out);
  }
  cJSON_InitHooks(nullptr);
  IO legacy;ZoneSettings target=defaults();
  check(loadOrInitializeZones(legacy,target,20,80,1234));
  check(target.mode==IrrigationMode::Shared && target.zones[0].threshold==20 && target.zones[0].cooldownSeconds==1234);
  check(legacy.marker==ZoneLoadResult::Loaded && legacy.writes==1);
  check(loadOrInitializeZones(legacy,target,10,90,55));check(target.zones[0].threshold==20 && legacy.writes==1);
  IO missing;missing.marker=ZoneLoadResult::Loaded;ZoneSettings before=target;
  check(!loadOrInitializeZones(missing,target,35,55,600));check(same(before,target));check(missing.writes==0);
  IO interrupted;interrupted.writeFail=true;
  check(!loadOrInitializeZones(interrupted,target,35,55,600));check(interrupted.marker==ZoneLoadResult::Loaded);
  interrupted.writeFail=false;check(!loadOrInitializeZones(interrupted,target,35,55,600));
  IO markFail;markFail.adoptFail=true;check(!loadOrInitializeZones(markFail,target,35,55,600));check(markFail.writes==0);
  IO io; io.marker=ZoneLoadResult::StorageError;check(!loadOrInitializeZones(io,target,35,55,600));check(io.writes==0);
  io=IO{};io.readStatus=ZoneLoadResult::StorageError;check(!loadOrInitializeZones(io,target,35,55,600));check(io.writes==0);
  io=IO{};Wire w=encode(s);memcpy(io.bytes,w.data,200);io.readStatus=ZoneLoadResult::Loaded;
  check(loadOrInitializeZones(io,target,35,55,600));check(same(s,target));check(io.writes==0 && io.marker==ZoneLoadResult::Loaded);
  printf("PASS: %d C++ zone JSON/bootstrap checks (real cJSON, fake storage)\n",checks);
}
