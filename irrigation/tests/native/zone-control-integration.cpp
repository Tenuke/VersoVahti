#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../zone_controller.h"
#include "../../zone_storage.h"
#include "../../zone_bootstrap.h"
#include "zone-control-types.h"
uint32_t clockNow=0,offAt[4]={};
uint32_t millis(){return clockNow;}
void delay(int n){clockNow+=uint32_t(n);}
struct SerialStub {template<typename T> void print(T){} template<typename T> void println(T){} void println(){} } Serial;
const int NUM_PUMPS=4,MAX_SENSORS=8,pumpPins[4]={10,11,12,13},PUMP_ON_LEVEL=1,PUMP_OFF_LEVEL=0;
const int SENSOR_POWER_CONTROL_PIN=6,LOW=0,HIGH=1,ADS1X15_OK=0;
const unsigned long SENSOR_POWER_SETTLE_MS=1000,SENSOR_POWER_HOLD_MS=15000,SENSOR_MEASUREMENT_INTERVAL_MS=1000,ADC_CONVERSION_TIMEOUT=100;
bool pumpEnabled[4]={},pumpRunning[4]={},sensorEnabled[8]={};
void digitalWrite(int pin,int value){if(pin>=10 && pin<=13 && value==PUMP_OFF_LEVEL)offAt[pin-10]=clockNow;}
State state=IDLE;
bool configLoadFailed=false,zoneSettingsReady=true,historyFormat=false,historyClear=false,tankLow=false,i2cReady=true;
bool sensorPowerOn=false,hasScheduledMeasurement=false,hasSensorCycle=false,sensorRefreshPending=false;
unsigned long sensorPowerStarted=0,sensorPowerLastUse=0,lastMoistureSampleTime=0,lastSensorCycleTime=0,historyAutoStarted=0;
unsigned long lastCheckTime=0,pumpStartTime=0,cooldownStartTime=0,checkInterval=10800000,maxPumpTime=80000,cooldownTime=600000;
int moistureMode=0,deferredLegacyMoistureMode=-1;const int MOISTURE_TRIMMED_AVERAGE=1;
int dryReadingCounter=0,dryReadingsRequired=3,waterThreshold=35,targetMoisture=55,globalMoisture=0;
bool hasAutomaticMoisture=false,lastAutomaticCheckFailed=false;
SensorReadingCache sensorReadings[8]={};uint8_t sensorWarningCounter[8]={};
void updateSensorWarning(int,int){}
int rawToPercent(int raw,int){return raw;}
bool tankBlocksAutomatic(){return tankLow;}
void (*zoneTicketInvalidationHook)()=nullptr;
void invalidateWebPumpTickets(){if(zoneTicketInvalidationHook)zoneTicketInvalidationHook();}
void (*zoneHistoryHook)(int,bool)=nullptr;
void historyZonePumpTransition(int id,bool running){if(zoneHistoryHook)zoneHistoryHook(id,running);}
const char* lastStop=nullptr;
void recordIrrigationStop(const char* reason){lastStop=reason;}
int readGlobalMoisture(){return 20;} // Legacy calculation has separate regression coverage.
bool adcAvailable[2]={true,true};
struct ADS1115 {
  bool connected=true,failRequest[4]={};int values[4]={20,20,20,20},channel=0,error=0;
  int getError(){int result=error;error=0;return result;}
  bool isConnected(){return connected;}
  void requestADC(int c){channel=c;if(failRequest[c])error=1;}
  bool isReady(){return true;}
  int getValue(){return values[channel];}
} adcModules[2];
bool sensorWarningsEnabled=false,sensorWarningActive[8]={},configSaveFailed=false,networkSettingsReady=true,networkSaveFailed=false;
bool tankEnabled=false,tankAlarm=false;
const int TANK_LOW=1;struct {int level=0;} tankMonitor;
uint32_t alarmMask=0;
void updateAlarmConditions(uint32_t mask){alarmMask=mask;}
ZoneSettings zoneSettings{};ZoneController zoneController;
bool zoneModeSelected(){return zoneSettingsReady && zoneSettings.mode==IrrigationMode::PerZone;}
#include "zone-control-prototypes.h"
#include "../../zone_control_runtime.h"
const bool ZONE_CONTROL_IMPLEMENTED=true; // Exercise the enabled capability with deterministic fake hardware.
bool zoneSettingsLoadFailed=false,fakeZoneStored=false,fakeZoneWriteFail=false;
int fakeZoneWrites=0;
uint8_t fakeZoneRecord[ZONE_RECORD_SIZE]={};
struct ZoneNvsStorage {
 ZoneLoadResult adoption(){return fakeZoneStored?ZoneLoadResult::Loaded:ZoneLoadResult::Missing;}
 bool reset(const ZoneSettings& value){uint8_t data[ZONE_RECORD_SIZE];return encodeZoneRecord(value,data,sizeof(data)) && replace(data,sizeof(data));}
 bool adopt(){return true;}
 ZoneLoadResult read(uint8_t* data,size_t& size){if(!fakeZoneStored)return ZoneLoadResult::Missing;assert(size>=ZONE_RECORD_SIZE);memcpy(data,fakeZoneRecord,ZONE_RECORD_SIZE);size=ZONE_RECORD_SIZE;return ZoneLoadResult::Loaded;}
 bool replace(const uint8_t* data,size_t size){++fakeZoneWrites;if(fakeZoneWriteFail)return false;assert(size==ZONE_RECORD_SIZE);memcpy(fakeZoneRecord,data,size);fakeZoneStored=true;return true;}
};
#include "../../zone_commands_runtime.h"
#include "zone-control-functions.h"
static int checks=0;
#define check(b) do { if(!(b)) { fprintf(stderr,"Failed line %d: %s\n",__LINE__,#b);assert(false); } ++checks; } while(0)
void reset(){
 moistureMode=0;deferredLegacyMoistureMode=-1;
 resetZoneCommandState();fakeZoneStored=fakeZoneWriteFail=zoneSettingsLoadFailed=false;fakeZoneWrites=0;
 clockNow=0;zoneController=ZoneController{};assert(initializeZoneSettings(zoneSettings,4,35,55,600));zoneSettings.mode=IrrigationMode::PerZone;
 state=IDLE;configLoadFailed=false;zoneSettingsReady=true;historyFormat=historyClear=tankLow=false;i2cReady=true;
 sensorPowerOn=hasScheduledMeasurement=hasSensorCycle=sensorRefreshPending=false;
 sensorPowerStarted=sensorPowerLastUse=lastMoistureSampleTime=lastSensorCycleTime=lastCheckTime=pumpStartTime=cooldownStartTime=0;
 zoneBurstActive=false;zoneFrameSequence=0;maxPumpTime=80000;
 for(int i=0;i<4;++i){pumpEnabled[i]=true;pumpRunning[i]=false;offAt[i]=0;}
 for(int i=0;i<8;++i){sensorEnabled[i]=true;sensorReadings[i]={};}
 adcModules[0]=ADS1115{};adcModules[1]=ADS1115{};adcAvailable[0]=adcAvailable[1]=true;
}
void next(){clockNow+=1000;updateSystem(millis());updateSensorPower();}
void start(){updateSystem(millis());check(!anyPumpRunning() && sensorPowerOn);next();next();check(!anyPumpRunning());next();check(anyPumpRunning());}
int main(){
 reset();start();for(int i=0;i<4;++i)check(pumpRunning[i]);
 uint32_t firstStart=zoneController.zones[1].started;
 adcModules[0].values[0]=adcModules[0].values[1]=60;next();
 check(!pumpRunning[0] && pumpRunning[1] && zoneController.zones[1].started==firstStart);
 reset();start();adcModules[0].values[0]=-1;next();check(!pumpRunning[0] && pumpRunning[1] && pumpRunning[2]);
 reset();zoneSettings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;start();
 adcModules[0].values[0]=-1;next();check(pumpRunning[0] && zoneController.zones[0].fallback);
 adcModules[0].values[1]=-1;next();check(!pumpRunning[0]);
 reset();for(auto& z:zoneSettings.zones)z.sensorFailure=ZoneSensorFailure::UseHealthySensor;
 start();adcModules[0].failRequest[0]=true;next();
 check(!pumpRunning[0] && !pumpRunning[1] && pumpRunning[2] && pumpRunning[3]);
 check(zoneController.zones[1].lastStop==ZoneReason::ModuleFault); // Later channel success must not clear round fault.
 reset();start();tankLow=true;updateSystem(millis());check(!anyPumpRunning());check(lastStop && !strcmp(lastStop,"tank_low"));
 reset();start();historyClear=true;checkPumpTime();check(!anyPumpRunning());
 reset();start();pumpEnabled[1]=false;checkPumpTime();check(!pumpRunning[1] && pumpRunning[0]);
 reset();start();sensorEnabled[0]=false;checkPumpTime();check(!pumpRunning[0] && pumpRunning[1]);
 reset();start();stopManualPump(0);check(!pumpRunning[0] && pumpRunning[1]);updateSystem(millis());check(!pumpRunning[0] && pumpRunning[1]);
 reset();start();stopManualWatering();updateSystem(millis());check(!anyPumpRunning());
 reset();start();auto baseline=pumpStartTime;clockNow+=10;startManualWatering();
 check(state==MANUAL && pumpStartTime==baseline && !zoneController.anyRunning());
 clockNow=uint32_t(baseline+maxPumpTime);checkPumpTime();check(!anyPumpRunning());
 // Safety checks are called inside real smoothed ADC sampling, not just loop.
 reset();maxPumpTime=1000;start();clockNow=zoneController.zones[0].started+999;int raw,percent;
 readSensorMoisture(0,raw,percent);check(!anyPumpRunning());
 check(uint32_t(offAt[0]-zoneController.zones[0].started)<=1002);
 // Display measurements can stop on a failure but never confirm/start a pump.
 reset();updateSystem(millis());clockNow=1000;updateSystem(millis());check(zoneController.zones[0].dryCount==1);
 for(int n=0;n<4;++n){clockNow+=1000;readSensorMoisture(0,raw,percent);}
 check(!anyPumpRunning() && zoneController.zones[0].dryCount==1);
 reset();start();configLoadFailed=true;updateSystem(millis());check(!anyPumpRunning());
 // Inactive drafts may share assignments; they must not override active outputs.
 reset();zoneSettings.zones[3].enabled=false;zoneSettings.zones[3].pumpId=0;zoneSettings.zones[3].sensorIds[0]=0;zoneSettings.zones[3].sensorIds[1]=1;
 start();check(pumpRunning[0] && pumpRunning[1] && pumpRunning[2] && !pumpRunning[3]);
 reset();start();i2cReady=false;readSensorMoisture(0,raw,percent);check(!anyPumpRunning());
 reset();zoneSettings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;start();
 auto autoStamp=uint32_t(sensorReadings[1].lastSuccessTime);adcModules[0].values[0]=-1;
 readSensorMoisture(0,raw,percent);check(pumpRunning[0] && zoneController.zones[0].sampledAt==autoStamp);
 adcModules[0].values[1]=-1;readSensorMoisture(1,raw,percent);check(!pumpRunning[0] && pumpRunning[1]);
 reset();zoneSettings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;start();
 adcModules[0].values[0]=-1;next();collectAlarmConditions();check(alarmMask&1u);
 adcModules[0].values[0]=20;next();collectAlarmConditions();check(alarmMask&1u);
 next();collectAlarmConditions();check(alarmMask&1u);
 next();collectAlarmConditions();check(!(alarmMask&1u) && !zoneController.zones[0].fallback);
 reset();for(int i=1;i<4;++i){zoneSettings.zones[i].enabled=false;zoneSettings.zones[i].pumpId=0;}
 start();adcModules[0].values[0]=adcModules[0].values[1]=60;next();
 check(!anyPumpRunning() && lastStop && !strcmp(lastStop,"target_reached"));
 reset();sensorEnabled[7]=false;start();collectAlarmConditions();check(!(alarmMask&(1u<<7)));
 sensorEnabled[7]=true;collectAlarmConditions();check(!(alarmMask&(1u<<7)));
 next();collectAlarmConditions();check(!(alarmMask&(1u<<7)));

 reset();start();auto originalStart=zoneController.zones[0].started;
 check(controlZoneManual(0,true)==ZonePumpResult::Applied);
 check(zoneController.zones[0].manual && zoneController.zones[0].started==originalStart && pumpRunning[1]);
 check(controlZoneManual(0,true)==ZonePumpResult::Applied && zoneController.zones[0].started==originalStart);
 check(controlZoneManual(0,false)==ZonePumpResult::Applied && !pumpRunning[0] && pumpRunning[1]);
 reset();zoneSettings.mode=IrrigationMode::Shared;startManualWatering();
 auto target=zoneSettings;target.mode=IrrigationMode::PerZone;
 check(prepareZoneChange(target)==ZoneChangeResult::Ready);
 auto request=zoneChanges.id();check(commitZoneChange(request,false)==ZoneChangeResult::NeedsStop && anyPumpRunning());
 check(commitZoneChange(request,true)==ZoneChangeResult::Applied && !anyPumpRunning());
 check(zoneModeSelected() && zoneController.holdRemaining(0,millis())==600000);
 check(commitZoneChange(request,true)==ZoneChangeResult::Expired && fakeZoneWrites==1);
 target=zoneSettings;target.mode=IrrigationMode::Shared;
 check(prepareZoneChange(target)==ZoneChangeResult::Ready);check(commitZoneChange(zoneChanges.id(),false)==ZoneChangeResult::Applied);
 updateSystem(millis());check(state==COOLDOWN && !anyPumpRunning());
 clockNow=600001;updateSystem(millis());check(!anyPumpRunning() && state==CHECK);
 reset();start();target=zoneSettings;target.zones[0].threshold=20;
 check(prepareZoneChange(target)==ZoneChangeResult::Ready);fakeZoneWriteFail=true;
 check(commitZoneChange(zoneChanges.id(),true)==ZoneChangeResult::StorageError);
 check(configLoadFailed && !anyPumpRunning() && zoneSettings.zones[0].threshold==35);


 reset();start();moistureMode=MOISTURE_TRIMMED_AVERAGE;for(int i=2;i<8;++i)sensorEnabled[i]=false;
 target=zoneSettings;target.mode=IrrigationMode::Shared;
 check(prepareZoneChange(target)==ZoneChangeResult::SharedSensors && pumpRunning[0] && !fakeZoneWrites);
 target=zoneSettings;strcpy(target.zones[0].name,"Oma laatikko");check(prepareZoneChange(target)==ZoneChangeResult::Ready);
 check(commitZoneChange(zoneChanges.id(),false)==ZoneChangeResult::Applied && pumpRunning[0]);
 reset();moistureMode=MOISTURE_TRIMMED_AVERAGE;target=zoneSettings;target.mode=IrrigationMode::Shared;
 check(prepareZoneChange(target)==ZoneChangeResult::Ready);for(int i=2;i<8;++i)sensorEnabled[i]=false;
 check(commitZoneChange(zoneChanges.id(),true)==ZoneChangeResult::SharedSensors && !fakeZoneWrites);

 reset();auto saved=zoneSettings;assert(encodeZoneRecord(saved,fakeZoneRecord,ZONE_RECORD_SIZE));fakeZoneStored=true;
 deferredLegacyMoistureMode=MOISTURE_TRIMMED_AVERAGE;moistureMode=0;
 check(loadZoneConfiguration() && zoneModeSelected() && moistureMode==MOISTURE_TRIMMED_AVERAGE && deferredLegacyMoistureMode== -1);
 reset();saved=zoneSettings;saved.mode=IrrigationMode::Shared;assert(encodeZoneRecord(saved,fakeZoneRecord,ZONE_RECORD_SIZE));fakeZoneStored=true;
 deferredLegacyMoistureMode=MOISTURE_TRIMMED_AVERAGE;moistureMode=0;
 check(loadZoneConfiguration() && !zoneModeSelected() && moistureMode==0 && deferredLegacyMoistureMode== -1);

 reset();deferredLegacyMoistureMode=MOISTURE_TRIMMED_AVERAGE;moistureMode=0;saved=zoneSettings;
 check(persistRestoredZones(saved) && deferredLegacyMoistureMode== -1);check(loadZoneConfiguration() && moistureMode==0 && zoneModeSelected());
 printf("PASS: %d native ADC/pump/control integration checks (real firmware functions, fake hardware)\n",checks);
 return 0;
}
