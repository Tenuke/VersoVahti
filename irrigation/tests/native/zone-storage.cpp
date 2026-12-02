#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct Buffer {
  uint8_t bytes[201] = {};
  size_t length = 0;
  Buffer() = default;
  explicit Buffer(size_t n) : length(n) { assert(n <= sizeof(bytes)); }
  void clear() { length = 0; }
  void resize(size_t n) { assert(n <= sizeof(bytes)); length = n; }
  size_t size() const { return length; }
  uint8_t* data() { return bytes; }
  const uint8_t* data() const { return bytes; }
  uint8_t& operator[](size_t i) { return bytes[i]; }
  uint8_t operator[](size_t i) const { return bytes[i]; }
  void assign(const uint8_t* a, const uint8_t* b) { length = size_t(b-a); assert(length <= sizeof(bytes)); memcpy(bytes,a,length); }
  bool operator==(const Buffer& b) const { return length == b.length && memcmp(bytes,b.bytes,length)==0; }
};
#include "../../zone_nvs.h"
static Buffer stored;
static bool markerMissing=true, markerReadFail=false, markerWriteFail=false;
static uint8_t markerValue=0;
static int opened=0, closed=0, sets=0, commits=0;
static bool missing=true, openFail=false, queryFail=false, readFail=false, setFail=false, commitFail=false, verifyFail=false;
static void reset() { markerMissing=true;markerReadFail=markerWriteFail=false;markerValue=0;stored.clear(); missing=true; openFail=queryFail=readFail=setFail=commitFail=verifyFail=false; opened=closed=sets=commits=0; }
esp_err_t nvs_open(const char* name,int,nvs_handle_t* handle) {
  assert(strcmp(name,"zonecfg")==0);
  if(openFail) return ESP_FAIL;
  *handle=1; ++opened; return ESP_OK;
}
void nvs_close(nvs_handle_t) { ++closed; }
esp_err_t nvs_get_blob(nvs_handle_t,const char* key,void* data,size_t* size) {
  assert(strcmp(key,"current")==0);
  if(missing) return ESP_ERR_NVS_NOT_FOUND;
  if(!data) { if(queryFail) return ESP_FAIL; *size=stored.size(); return ESP_OK; }
  if(readFail || (verifyFail && sets > 0) || *size<stored.size()) return ESP_FAIL;
  memcpy(data,stored.data(),stored.size()); *size=stored.size(); return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t,const char* key,const void* data,size_t size) {
  assert(strcmp(key,"current")==0); ++sets;
  if(setFail) return ESP_FAIL;
  // Deliberately persist before commit, modelling ambiguous failures.
  stored.assign(static_cast<const uint8_t*>(data),static_cast<const uint8_t*>(data)+size);
  missing=false; return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) { ++commits; return commitFail?ESP_FAIL:ESP_OK; }
esp_err_t nvs_get_u8(nvs_handle_t,const char* key,uint8_t* value) {
  assert(!strcmp(key,"adopted"));if(markerReadFail)return ESP_FAIL;
  if(markerMissing)return ESP_ERR_NVS_NOT_FOUND;*value=markerValue;return ESP_OK;
}
esp_err_t nvs_set_u8(nvs_handle_t,const char* key,uint8_t value) {
  assert(!strcmp(key,"adopted"));if(markerWriteFail)return ESP_FAIL;
  markerMissing=false;markerValue=value;return ESP_OK;
}
bool configLoadFailed=false;
int waterThreshold=35,targetMoisture=55,moistureMode=0;
unsigned long cooldownTime=600000;
struct SerialStub { void println(const char*) {} } Serial;
#include "../../zone_runtime.h"
static int checks=0;
static void check(bool value) { assert(value); ++checks; }
static Buffer encode(const ZoneSettings& s) {
  Buffer result(ZONE_RECORD_SIZE);
  check(encodeZoneRecord(s,result.data(),result.size())); return result;
}
static void fixCrc(Buffer& b) { zoneWrite32(b.data()+196,zoneCrc32(b.data(),196)); }
int main() {
  ZoneNvsStorage io;
  ZoneSettings original{}, target{};
  check(initializeZoneSettings(original,4,35,55,600));
  check(initializeZoneSettings(target,2,20,80,1234));
  original.mode=IrrigationMode::PerZone;
  original.zones[0].moistureMode=ZoneMoistureMode::WeightedAverage;
  original.zones[0].firstWeightPercent=70;
  original.zones[1].sensorCount=1; original.zones[1].sensorIds[1]=-1;
  original.zones[1].sensorFailure=ZoneSensorFailure::UseHealthySensor;
  strcpy(original.zones[0].name,"Juuristo \xc3\xa4");
  const auto wire=encode(original), sentinel=encode(target);
  check(wire.size()==200 && wire[4]==1 && wire[5]==1 && wire[6]==4);
  check(zoneCrc32(reinterpret_cast<const uint8_t*>("123456789"),9)==0xcbf43926u);
  reset(); check(loadZoneSettings(io,target)==ZoneLoadResult::Missing); check(encode(target)==sentinel);
  check(saveZoneSettings(io,original)); check(opened==closed && sets==1 && commits==1);
  check(loadZoneSettings(io,target)==ZoneLoadResult::Loaded); check(encode(target)==wire);
  for(size_t i=0;i<wire.size();++i) {
    auto bad=wire; bad[i]^=1;
    check(decodeZoneRecord(bad.data(),bad.size(),target)!=ZoneLoadResult::Loaded);
    check(encode(target)==wire);
  }
  for(size_t size=0;size<ZONE_RECORD_SIZE;++size)
    check(decodeZoneRecord(wire.data(),size,target)==ZoneLoadResult::Invalid);
  check(decodeZoneRecord(nullptr,200,target)==ZoneLoadResult::Invalid);
  // Valid CRC is not enough: enforce canonical bytes and semantic constraints.
  const int offsets[] = {7,8+33,8+34,8+35,8+36,8+37,8+38,8+39,8+40,8+41,8+46};
  for(const auto offset: offsets) {
    auto bad=wire; bad[offset]=254; fixCrc(bad);
    check(decodeZoneRecord(bad.data(),bad.size(),target)==ZoneLoadResult::Invalid);
  }
  auto duplicate=wire; duplicate[8+47+34]=0; fixCrc(duplicate);
  check(decodeZoneRecord(duplicate.data(),duplicate.size(),target)==ZoneLoadResult::Invalid);
  auto padding=wire; padding[8+32]=1; fixCrc(padding);
  check(decodeZoneRecord(padding.data(),padding.size(),target)==ZoneLoadResult::Invalid);
  const char* invalidNames[] = {"\xc0\xaf", "\xed\xa0\x80", "\xf4\x90\x80\x80", "\xe2\x82"};
  for(const char* invalid: invalidNames) {
    auto s=original; strcpy(s.zones[0].name,invalid);
    uint8_t out[200]; memset(out,0x5a,sizeof(out));
    check(!encodeZoneRecord(s,out,sizeof(out))); check(out[0]==0x5a);
  }
  for(int mode=0;mode<4;++mode) {
    auto s=original; s.zones[0].moistureMode=static_cast<ZoneMoistureMode>(mode);
    s.zones[0].cooldownSeconds=86400;
    auto bytes=encode(s); check(decodeZoneRecord(bytes.data(),bytes.size(),target)==ZoneLoadResult::Loaded);
    check(encode(target)==bytes);
  }
  uint8_t small[199]={}; check(!encodeZoneRecord(original,small,sizeof(small)));
  check(!encodeZoneRecord(original,nullptr,200));
  const auto targetBefore=encode(target);
  for(int fault=0;fault<6;++fault) {
    reset(); stored=wire; missing=false;
    openFail=fault==0; queryFail=fault==1; readFail=fault==2;
    if(fault==3) stored.resize(201);
    if(fault==4) stored.resize(17);
    if(fault==5) stored[4]=99;
    const auto result=loadZoneSettings(io,target);
    check(result!=ZoneLoadResult::Loaded && result!=ZoneLoadResult::Missing);
    check(encode(target)==targetBefore); check(opened==closed); check(!saveZoneSettings(io,original)); check(sets==0);
  }
  for(int fault=0;fault<4;++fault) {
    reset(); stored=wire; missing=false;
    openFail=fault==0; setFail=fault==1; commitFail=fault==2; verifyFail=fault==3;
    check(!saveZoneSettings(io,original)); check(opened==closed);
  }
  reset(); auto bad=original; bad.zones[0].target=1;
  check(!saveZoneSettings(io,bad)); check(sets==0 && opened==0);
  reset(); stored=wire; missing=false; commitFail=true;
  check(!saveZoneSettings(io,original)); commitFail=false;
  check(loadZoneSettings(io,target)==ZoneLoadResult::Loaded); // No false rollback promise.
  check(encode(target)==wire);

  reset();configLoadFailed=false;
  check(loadZoneConfiguration());check(zoneSettingsReady && !zoneSettingsLoadFailed);
  check(!markerMissing && markerValue==1 && sets==1);
  check(opened==closed);
  const auto initial=encode(zoneSettings);
  check(loadZoneConfiguration());check(sets==1 && encode(zoneSettings)==initial);
  stored[20]^=1;configLoadFailed=false;
  check(!loadZoneConfiguration());check(configLoadFailed && !zoneSettingsReady);
  // Explicit confirmed restore recovers a corrupt blob, automatic loading cannot.
  ZoneSettings shared{};check(initializeZoneSettings(shared,4,20,80,1234));
  check(persistRestoredZones(shared));check(zoneSettingsReady && encode(zoneSettings)==encode(shared));
  check(configLoadFailed); // Only replay completion is allowed to unlock legacy state.
  check(persistRestoredZones(original));check(zoneSettings.mode==IrrigationMode::PerZone); // The integrated mode now restores normally.
  reset();markerMissing=false;markerValue=1;configLoadFailed=false;
  check(!loadZoneConfiguration());check(configLoadFailed && sets==0);
  reset();markerWriteFail=true;configLoadFailed=false;
  check(!loadZoneConfiguration());check(configLoadFailed && sets==0 && opened==closed);
  reset();markerReadFail=true;configLoadFailed=false;
  check(!loadZoneConfiguration());check(configLoadFailed && sets==0 && opened==closed);
  reset();markerMissing=false;markerValue=2;configLoadFailed=false;
  check(!loadZoneConfiguration());check(configLoadFailed && sets==0);
  // Factory is explicit: may repair an invalid marker as well as a bad blob.
  check(resetZoneConfiguration());check(zoneSettingsReady && markerValue==1);
  reset();commitFail=true;configLoadFailed=false;
  check(!resetZoneConfiguration());check(configLoadFailed && !zoneSettingsReady && opened==closed);
  reset();readFail=true;configLoadFailed=false;
  check(!resetZoneConfiguration());check(configLoadFailed && !zoneSettingsReady && opened==closed);
  printf("PASS: %d native zone storage checks (mock NVS, real C++ codec/adapter)\n",checks);
}
