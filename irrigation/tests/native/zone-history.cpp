#define main zoneRuntimeBaseMain
#include "zone-control-integration.cpp"
#undef main
#include "zone-history-record.h"
HistoryRecord captured[256];int capturedCount=0;
HistoryRecord historySnapshot(uint8_t type){HistoryRecord r={};r.type=type;r.state=uint8_t(state);for(int p=0;p<4;++p)if(pumpRunning[p])r.pumps|=1<<p;return r;}
void historyPush(HistoryRecord r){assert(capturedCount<256);captured[capturedCount++]=r;}
#define historyZonePumpTransition captureZonePumpTransition
#include "../../zone_history.h"
#undef historyZonePumpTransition
void historyReset(){zoneHistoryHook=nullptr;reset();zoneHistoryState=ZoneHistoryState{};capturedCount=0;zoneHistoryHook=captureZonePumpTransition;}
int count(uint8_t type){int n=0;for(int i=0;i<capturedCount;++i)if(captured[i].type==type)++n;return n;}
int main(){
 historyReset();historyZoneSettings();check(count(14)==4 && count(15)==4);historyZoneSettings();check(capturedCount==8);
 check(captured[0].value[0]==0 && captured[0].value[1]==0 && captured[0].value[7]==0 && captured[0].value[8]==1);
 strcpy(zoneSettings.zones[0].name,"Juuret");historyZoneSettings();check(count(14)==8 && count(15)==8);
 historyReset();start();check(count(13)==4);for(int i=0;i<capturedCount;++i)if(captured[i].type==13)check(captured[i].reason==13 && captured[i].valid&4);
 adcModules[0].values[0]=adcModules[0].values[1]=80;next();check(count(13)==5 && captured[capturedCount-1].reason==14 && captured[capturedCount-1].value[0]==0);
 stopManualPump(1);check(count(13)==6 && captured[capturedCount-1].reason==16 && captured[capturedCount-1].value[0]==1);
 historyReset();check(controlZoneManual(0,true)==ZonePumpResult::Applied);check(count(13)==1 && captured[capturedCount-1].reason==17);
 clockNow+=maxPumpTime;checkPumpTime();check(count(13)==2 && captured[capturedCount-1].reason==15);
 historyReset();start();historyZoneMeasurements();check(count(12)==4);for(int i=0;i<capturedCount;++i)if(captured[i].type==12)check((captured[i].valid&1) && captured[i].value[2]==20);
 clockNow+=5000;historyZoneMeasurements();check(count(12)==8 && !(captured[capturedCount-1].valid&1) && captured[capturedCount-1].value[2]== -1);
 historyReset();zoneSettings.mode=IrrigationMode::Shared;startManualWatering();check(count(13)==0);historyZoneMeasurements();check(count(12)==0);
 historyReset();strcpy(zoneSettings.zones[0].name,"12345678901234567890123ä");historyZoneSettings();
 check(captured[1].type==15 && captured[1].value[1]==23 && captured[1].reason==1); // Do not split UTF-8.
 historyReset();zoneSettings.zones[0].cooldownSeconds=86400;historyZoneSettings();
 check((uint32_t(uint16_t(captured[0].value[9]))|(uint32_t(uint16_t(captured[0].value[10]))<<16))==86400);
 historyReset();startManualWatering();check(count(13)==4 && captured[capturedCount-1].reason==17 && (captured[capturedCount-1].valid&16));
 clockNow+=maxPumpTime;checkPumpTime();check(count(13)==8 && captured[capturedCount-1].reason==15);
 check(sizeof(HistoryRecord)<=80);printf("PASS: %d native zone history/transition checks (unchanged record layout, fake storage)\n",checks);return 0;
}
