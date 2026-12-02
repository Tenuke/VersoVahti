#define main zoneRuntimeBaseMain
#include "zone-control-integration.cpp"
#undef main
#include "zone-test-string.h"
#include <math.h>
#include "../../zone_json.h"
struct {int status=200;} webJob;
const unsigned long WEB_TICKET_MS=5000;
char zoneWebChangeToken[33]={},webConfirmation[33]={},webConfirmationAction[16]={};
uint32_t zoneWebChangeRequest=0;
bool factoryResetPending=false,wifiClearPending=false;
#include "zone-web-functions.h"
unsigned nonce=0;
void webRandomToken(char* token){snprintf(token,33,"%032u",++nonce);}
#include "../../zone_status.h"
#include "../../zone_web.h"
cJSON* output=nullptr;
void webReset(){reset();zoneTicketInvalidationHook=invalidateZoneTickets;invalidateWebPumpTickets();cancelWebConfirmation();if(output)cJSON_Delete(output);output=nullptr;}
void call(const char* path,cJSON* input){if(output)cJSON_Delete(output);output=cJSON_CreateObject();webJob.status=200;check(webZonePost(path,input,output));cJSON_Delete(input);}
void request(const char* path,const char* input){cJSON* value=cJSON_Parse(input);assert(value);call(path,value);}
void prepare(const ZoneSettings& settings){cJSON* value=cJSON_CreateObject();assert(writeZoneJson(value,settings));call("/api/zones/prepare",value);}
void commit(const char* token,bool stop){cJSON* value=cJSON_CreateObject();cJSON_AddStringToObject(value,"confirmation",token);cJSON_AddBoolToObject(value,"stop",stop);call("/api/zones/commit",value);}
void copyToken(char* target,const char* key){const char* p=webText(output,key);assert(p);strcpy(target,p);}
void use(const char* ticket){cJSON* input=cJSON_CreateObject();cJSON_AddStringToObject(input,"ticket",ticket);call("/api/zones/manual",input);}
int main(){
 char token[33],second[33];
 webReset();cJSON* read=cJSON_CreateObject();webZoneState(read);check(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(read,"available")));check(!anyPumpRunning() && !fakeZoneWrites);cJSON_Delete(read);
 zoneSettingsReady=false;read=cJSON_CreateObject();webZoneState(read);check(webJob.status==503);cJSON_Delete(read);
 webReset();start();auto target=zoneSettings;target.zones[0].threshold=30;
 prepare(target);copyToken(token,"confirmation");check(webJob.status==200 && cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(output,"requires_stop")) && !fakeZoneWrites && pumpRunning[0]);
 check(commitZoneChange(zoneChanges.id(),true,ZoneCommandChannel::Serial)==ZoneChangeResult::Expired && pumpRunning[0]);
 commit(token,false);check(webJob.status==409 && pumpRunning[0] && !fakeZoneWrites);
 commit(token,true);check(webJob.status==200 && !pumpRunning[0] && pumpRunning[1] && fakeZoneWrites==1 && zoneSettings.zones[0].threshold==30);
 auto started=zoneController.zones[1].started;commit(token,true);check(webJob.status==409 && fakeZoneWrites==1 && zoneController.zones[1].started==started);
 webReset();start();target=zoneSettings;strcpy(target.zones[0].name,"Juuristo");prepare(target);copyToken(token,"confirmation");commit(token,false);check(webJob.status==200 && pumpRunning[0] && !strcmp(zoneSettings.zones[0].name,"Juuristo"));
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");clockNow+=30000;commit(token,true);check(webJob.status==409 && !fakeZoneWrites && zoneSettings.zones[0].threshold==35);
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");zoneSettings.zones[0].target=60;commit(token,true);check(webJob.status==409 && !fakeZoneWrites);
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");prepare(target);copyToken(second,"confirmation");commit(token,true);check(webJob.status==409 && !fakeZoneWrites);commit(second,false);check(webJob.status==200 && fakeZoneWrites==1);
 webReset();cJSON* invalid=cJSON_CreateObject();assert(writeZoneJson(invalid,zoneSettings));cJSON_SetNumberValue(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(invalid,"zones"),0),"pump"),1);call("/api/zones/prepare",invalid);check(webJob.status==400 && !fakeZoneWrites);
 request("/api/zones/prepare","{}");check(webJob.status==400 && !fakeZoneWrites);
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");request("/api/zones/commit","{\"confirmation\":false,\"stop\":true}");check(webJob.status==409 && !fakeZoneWrites);
 cJSON* cancel=cJSON_CreateObject();cJSON_AddStringToObject(cancel,"confirmation",token);call("/api/zones/cancel",cancel);check(webJob.status==200);commit(token,true);check(webJob.status==409 && !fakeZoneWrites);
 // Recheck actual pump state at commit, including watering begun after preview.
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");start();commit(token,false);check(webJob.status==409 && pumpRunning[0]);commit(token,true);check(webJob.status==200 && !pumpRunning[0] && pumpRunning[1]);
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");historyClear=true;commit(token,true);check(webJob.status==409 && !fakeZoneWrites);
 webReset();start();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");fakeZoneWriteFail=true;commit(token,true);check(webJob.status==503 && configLoadFailed && !anyPumpRunning());
 // A ticket binds the exact area and action. Starting twice preserves the timer.
 webReset();request("/api/zones/ticket","{\"id\":1,\"action\":\"on\"}");copyToken(token,"ticket");use(token);check(webJob.status==200 && pumpRunning[1] && !pumpRunning[0]);started=zoneController.zones[1].started;
 clockNow+=1000;use(token);check(webJob.status==409 && zoneController.zones[1].started==started);
 request("/api/zones/ticket","{\"id\":1,\"action\":\"on\"}");copyToken(token,"ticket");use(token);check(webJob.status==200 && zoneController.zones[1].started==started);
 request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");copyToken(token,"ticket");stopManualPump(1);use(token);check(webJob.status==409 && !anyPumpRunning());
 webReset();request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");copyToken(token,"ticket");clockNow+=5000;use(token);check(webJob.status==409 && !anyPumpRunning());
 webReset();request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");copyToken(token,"ticket");pumpEnabled[0]=false;use(token);check(webJob.status==409 && !anyPumpRunning());
 webReset();request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");copyToken(token,"ticket");request("/api/zones/manual","{\"ticket\":\"x\",\"id\":1}");check(webJob.status==400 && !anyPumpRunning());use(token);check(webJob.status==200 && pumpRunning[0]);
 request("/api/zones/ticket","{\"id\":0,\"action\":\"off\"}");copyToken(token,"ticket");configLoadFailed=true;use(token);check(webJob.status==200 && !anyPumpRunning());
 webReset();for(int i=0;i<4;++i){request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");check(webJob.status==200);}request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");check(webJob.status==429 && !anyPumpRunning());
 const char* invalidRequests[]={"{\"id\":-1,\"action\":\"on\"}","{\"id\":4,\"action\":\"on\"}","{\"id\":0.5,\"action\":\"on\"}","{\"id\":0,\"action\":\"toggle\"}"};for(const char* invalid:invalidRequests){request("/api/zones/ticket",invalid);check(webJob.status==400);}
 webReset();target=zoneSettings;target.zones[0].threshold=30;prepare(target);copyToken(token,"confirmation");request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");commit(token,true);check(webJob.status==409 && !fakeZoneWrites);
 webReset();request("/api/zones/ticket","{\"id\":0,\"action\":\"on\"}");copyToken(token,"ticket");invalidateWebPumpTickets();use(token);check(webJob.status==409 && !anyPumpRunning());

 // A GET snapshot must preserve actual control state/timing and report each zone.
 webReset();start();auto snapshotStarted=zoneController.zones[0].started;
 read=cJSON_CreateObject();webZoneRuntime(read);cJSON* rows=cJSON_GetObjectItemCaseSensitive(read,"zone_runtime");
 check(cJSON_GetArraySize(rows)==4 && !strcmp(webText(read,"irrigation_mode"),"per_zone"));
 cJSON* first=cJSON_GetArrayItem(rows,0);check(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(first,"output_on")));
 check(!strcmp(webText(first,"phase"),"watering") && zoneController.zones[0].started==snapshotStarted && pumpRunning[0]);
 check(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(first,"moisture_valid")) && cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(first,"used_sensors"))==2);cJSON_Delete(read);
 clockNow+=5000;read=cJSON_CreateObject();webZoneRuntime(read);first=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(read,"zone_runtime"),0);
 check(!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(first,"moisture_valid")) && pumpRunning[0]);cJSON_Delete(read); // GET does not tick.
 webReset();check(controlZoneManual(0,true)==ZonePumpResult::Applied);clockNow+=1000;
 check(controlZoneManual(1,true)==ZonePumpResult::Applied && zonePumpRemaining(0,clockNow)==79000 && zonePumpRemaining(1,clockNow)==80000);
 check(zonePumpRemaining(-1,clockNow)==0 && zonePumpRemaining(4,clockNow)==0);
 webReset();zoneSettings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;start();adcModules[0].values[0]=-1;next();
 read=cJSON_CreateObject();webZoneRuntime(read);first=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(read,"zone_runtime"),0);
 check(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(first,"fallback")) && cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(first,"used_sensors"))==1);cJSON_Delete(read);
 stopManualPump(0);read=cJSON_CreateObject();webZoneRuntime(read);first=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(read,"zone_runtime"),0);
 check(!strcmp(webText(cJSON_GetObjectItemCaseSensitive(first,"last_stop"),"reason"),"command"));check(cJSON_GetObjectItemCaseSensitive(first,"cooldown_remaining_ms")->valuedouble>0);cJSON_Delete(read);
 webReset();startManualWatering();read=cJSON_CreateObject();webZoneRuntime(read);first=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(read,"zone_runtime"),0);
 check(cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(read,"legacy_manual")) && !strcmp(webText(first,"phase"),"legacy_manual"));cJSON_Delete(read);
 webReset();zoneSettings.mode=IrrigationMode::Shared;read=cJSON_CreateObject();webZoneRuntime(read);first=cJSON_GetArrayItem(cJSON_GetObjectItemCaseSensitive(read,"zone_runtime"),0);
 check(!strcmp(webText(first,"phase"),"shared") && cJSON_IsNull(cJSON_GetObjectItemCaseSensitive(first,"moisture")));cJSON_Delete(read);

 // Conservative combined response budget, including worst-case escaped names.
 webReset();for(auto& z:zoneSettings.zones){memset(z.name,'"',32);z.name[32]='\0';z.cooldownSeconds=86400;}
 read=cJSON_CreateObject();webZoneRuntime(read);assert(writeZoneJson(cJSON_AddObjectToObject(read,"zone_control"),zoneSettings));
 char* printed=cJSON_PrintUnformatted(read);check(printed && strlen(printed)+5126<12288);cJSON_free(printed);cJSON_Delete(read);
 if(output)cJSON_Delete(output);
 printf("PASS: %d native zone API/confirmation/ticket checks (real JSON, fake hardware)\n",checks);
}
