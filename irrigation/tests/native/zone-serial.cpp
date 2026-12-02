#define main zoneRuntimeBaseMain
#include "zone-control-integration.cpp"
#undef main
#include "zone-test-string.h"
void cancelWebConfirmation(){zoneChanges.cancel();}
#include "../../zone_serial.h"
void confirm(){char command[64];snprintf(command,sizeof(command),"zone confirm %u",zoneChanges.id());handleZoneSerial(command);}
int main(){
 long value=999;uint32_t id=0;
 check(zoneSerialNumber("0",0,3,value) && value==0);
 const char* badNumbers[]={"","+0","-1","4","1.0"," 1","1 ","1x","99999999999999999999999999"};
 for(const char* text:badNumbers)check(!zoneSerialNumber(text,0,3,value));
 check(zoneSerialRequestId("4294967295",id) && id==UINT32_MAX);
 const char* badIds[]={"0","-1","+1","1x","4294967296","999999999999999999999999999"};
 for(const char* text:badIds)check(!zoneSerialRequestId(text,id));
 reset();handleZoneSerial("zones");check(!anyPumpRunning() && !fakeZoneWrites);
 handleZoneSerial("zone set 0 name Tomaatti 1");check(!strcmp(zoneSettings.zones[0].name,"Tomaatti 1") && fakeZoneWrites==1);
 handleZoneSerial("zone set 0 sensor1 -1");check(zoneSettings.zones[0].sensorCount==1 && zoneSettings.zones[0].sensorIds[1]== -1);
 handleZoneSerial("zone set 0 sensor1 1");check(zoneSettings.zones[0].sensorCount==2);
 handleZoneSerial("zone set 0 calculation 3");handleZoneSerial("zone set 0 weight 70");handleZoneSerial("zone set 0 failure 1");
 check(zoneSettings.zones[0].moistureMode==ZoneMoistureMode::WeightedAverage && zoneSettings.zones[0].firstWeightPercent==70 && zoneSettings.zones[0].sensorFailure==ZoneSensorFailure::UseHealthySensor);
 handleZoneSerial("zone set 0 cooldown 86400");check(zoneSettings.zones[0].cooldownSeconds==86400);
 auto before=zoneSettings;int writes=fakeZoneWrites;
 const char* invalid[]={"zone set 4 threshold 30","zone set 0 threshold 60","zone set 0 target 30","zone set 0 weight 101","zone set 0 pump 1","zone set 0 sensor0 1","zone set 0 enabled 2","zone set 0 cooldown 0","zone set 0 cooldown 86401","zone set 0 calculation 4","zone set 0 failure 2","zone set 0 fake 1","zone set 0 name ","zone set 0 weight 5x","zone set 0 weight 5 6","zone set 0 name 123456789012345678901234567890123","zone mode weird"};
 for(const char* command:invalid){handleZoneSerial(command);uint8_t a[ZONE_RECORD_SIZE],b[ZONE_RECORD_SIZE];assert(encodeZoneRecord(before,a,sizeof(a)) && encodeZoneRecord(zoneSettings,b,sizeof(b)));check(!memcmp(a,b,sizeof(a)) && fakeZoneWrites==writes);}
 reset();start();auto startTime=zoneController.zones[1].started;handleZoneSerial("zone set 0 threshold 30");
 check(pumpRunning[0] && zoneChanges.waiting() && !fakeZoneWrites);handleZoneSerial("zones");check(zoneChanges.waiting());
 confirm();check(!pumpRunning[0] && pumpRunning[1] && zoneSettings.zones[0].threshold==30 && zoneController.zones[1].started==startTime);writes=fakeZoneWrites;confirm();check(fakeZoneWrites==writes);
 reset();start();handleZoneSerial("zone set 0 threshold 30");handleZoneSerial("zone cancel");confirm();check(pumpRunning[0] && zoneSettings.zones[0].threshold==35 && !fakeZoneWrites);
 reset();start();handleZoneSerial("zone set 0 threshold 30");clockNow+=30000;confirm();check(pumpRunning[0] && !fakeZoneWrites);
 reset();start();handleZoneSerial("zone set 0 name Tomaatit");check(pumpRunning[0] && !strcmp(zoneSettings.zones[0].name,"Tomaatit") && fakeZoneWrites==1);
 reset();start();handleZoneSerial("zone mode shared");check(zoneModeSelected() && anyPumpRunning());confirm();check(!zoneModeSelected() && !anyPumpRunning());updateSystem(millis());check(state==COOLDOWN);
 reset();handleZoneSerial("zone on 0");check(pumpRunning[0] && !pumpRunning[1]);startTime=zoneController.zones[0].started;clockNow+=1000;handleZoneSerial("zone on 0");check(zoneController.zones[0].started==startTime);
 handleZoneSerial("zone on 1");check(pumpRunning[0] && pumpRunning[1]);handleZoneSerial("zone off 0");check(!pumpRunning[0] && pumpRunning[1]);
 configLoadFailed=true;handleZoneSerial("zone off 1");check(!anyPumpRunning());handleZoneSerial("zone on 0");check(!anyPumpRunning());
 reset();handleZoneSerial("zone set 0 enabled 0");handleZoneSerial("zone on 0");check(!anyPumpRunning());
 reset();zoneSettings.mode=IrrigationMode::Shared;handleZoneSerial("zone on 0");check(!anyPumpRunning());
 reset();start();auto target=zoneSettings;target.zones[0].threshold=30;check(prepareZoneChange(target,ZoneCommandChannel::Web)==ZoneChangeResult::Ready);confirm();check(anyPumpRunning() && !fakeZoneWrites && zoneChanges.waiting());
 handleZoneSerial("zone off 0");check(!zoneChanges.waiting() && !pumpRunning[0] && pumpRunning[1]);
 reset();start();handleZoneSerial("zone set 0 threshold 30");fakeZoneWriteFail=true;confirm();check(configLoadFailed && !anyPumpRunning());
 printf("PASS: %d native zone Serial parsing/confirmation checks (fake hardware)\n",checks);return 0;
}
