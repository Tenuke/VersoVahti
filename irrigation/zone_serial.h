#pragma once
#include <errno.h>
#include <stdlib.h>
#include <string.h>

// Serial and Web share validation and execution. A pending Serial change may
// only be confirmed in Serial, before its original 30-second deadline.
bool zoneSerialNumber(const String& text,long low,long high,long& value) {
  const char* p=text.c_str();
  if(!*p || (*p=='-' && low>=0))return false;
  const char* digit=*p=='-' ? p+1:p;
  if(!*digit)return false;
  for(;*digit;++digit)if(*digit<'0' || *digit>'9')return false;
  errno=0;char* end=nullptr;long parsed=strtol(p,&end,10);
  if(errno || *end || parsed<low || parsed>high)return false;
  value=parsed;return true;
}
bool zoneSerialRequestId(const String& text,uint32_t& value) {
  if(!text.length())return false;
  for(unsigned int i=0;i<text.length();++i)if(text[i]<'0' || text[i]>'9')return false;
  errno=0;char* end=nullptr;unsigned long parsed=strtoul(text.c_str(),&end,10);
  if(errno || *end || parsed>UINT32_MAX || !parsed)return false;
  value=uint32_t(parsed);return true;
}
void printZoneConfiguration() {
  Serial.print("Irrigation mode: ");Serial.println(zoneSettings.mode==IrrigationMode::Shared ? "shared":"per_zone");
  if(!ZONE_CONTROL_IMPLEMENTED)Serial.println("Per-zone activation is locked until integration is complete.");
  if(!zoneSettingsReady){Serial.println("Error: zone settings unavailable; watering locked");return;}
  for(int i=0;i<4;++i) {
    const ZoneConfig& z=zoneSettings.zones[i];
    Serial.print("Zone ");Serial.print(i);Serial.print(": ");Serial.print(z.name);
    Serial.print(" enabled=");Serial.print(z.enabled?1:0);Serial.print(" pump=");Serial.print(z.pumpId);
    Serial.print(" sensors=");Serial.print(z.sensorIds[0]);
    if(z.sensorCount==2){Serial.print(",");Serial.print(z.sensorIds[1]);}
    Serial.print(" calculation=");Serial.print(int(z.moistureMode));
    Serial.print(" weight=");Serial.print(z.firstWeightPercent);
    Serial.print(" threshold=");Serial.print(z.threshold);Serial.print(" target=");Serial.print(z.target);
    Serial.print(" cooldown_s=");Serial.print(z.cooldownSeconds);
    Serial.print(" failure=");Serial.println(z.sensorFailure==ZoneSensorFailure::Block?0:1);
  }
}
void reportZoneChange(ZoneChangeResult result) {
  Serial.println(zoneChangeName(result));
  if(result==ZoneChangeResult::NeedsStop) {
    Serial.print("Stop affected watering and apply? Type 'zone confirm ");
    Serial.print(zoneChanges.id());Serial.println("' within the original 30 s, or 'zone cancel'.");
  }
}
void submitZoneSerial(const ZoneSettings& target) {
  ZoneChangeResult result=prepareZoneChange(target,ZoneCommandChannel::Serial);
  if(result==ZoneChangeResult::Ready)result=commitZoneChange(zoneChanges.id(),false,ZoneCommandChannel::Serial);
  reportZoneChange(result);
}
bool setZoneSerialField(ZoneConfig& z,const String& key,const String& text) {
  if(key=="name") {
    if(!text.length() || text.length()>32)return false;
    strcpy(z.name,text.c_str());return true; // Codec validates UTF-8 before effects.
  }
  long value;
  if(!zoneSerialNumber(text,-1,86400,value))return false;
  if(key=="enabled"){if(value<0 || value>1)return false;z.enabled=value==1;}
  else if(key=="pump"){if(value<0 || value>3)return false;z.pumpId=int(value);}
  else if(key=="sensor0"){if(value<0 || value>7)return false;z.sensorIds[0]=int(value);}
  else if(key=="sensor1") {
    if(value< -1 || value>7)return false;
    z.sensorIds[1]=int(value);z.sensorCount=value<0?1:2;
  }
  else if(key=="calculation") {
    const ZoneMoistureMode modes[]={ZoneMoistureMode::Average,ZoneMoistureMode::Driest,ZoneMoistureMode::Wettest,ZoneMoistureMode::WeightedAverage};
    if(value<0 || value>3)return false;z.moistureMode=modes[value];
  }
  else if(key=="weight"){if(value<0 || value>100)return false;z.firstWeightPercent=int(value);}
  else if(key=="threshold"){if(value<0 || value>100)return false;z.threshold=int(value);}
  else if(key=="target"){if(value<0 || value>100)return false;z.target=int(value);}
  else if(key=="cooldown"){if(value<1)return false;z.cooldownSeconds=uint32_t(value);}
  else if(key=="failure"){if(value<0 || value>1)return false;z.sensorFailure=value?ZoneSensorFailure::UseHealthySensor:ZoneSensorFailure::Block;}
  else return false;
  return true;
}
void handleZoneSerial(const String& command) {
  if(command=="zones"){printZoneConfiguration();return;}
  if(command=="zone cancel"){cancelWebConfirmation();Serial.println("Zone change cancelled.");return;}
  if(command.startsWith("zone confirm ")) {
    uint32_t request;
    if(!zoneSerialRequestId(command.substring(13),request)){Serial.println("Error: invalid zone confirmation");return;}
    reportZoneChange(commitZoneChange(request,true,ZoneCommandChannel::Serial));return;
  }
  cancelWebConfirmation();
  if(command.startsWith("zone on ") || command.startsWith("zone off ")) {
    bool running=command.startsWith("zone on ");long id;
    if(!zoneSerialNumber(command.substring(running?8:9),0,3,id)){Serial.println("Error: zone id must be 0-3");return;}
    Serial.println(zonePumpName(controlZoneManual(int(id),running)));return;
  }
  if(command.startsWith("zone mode ")) {
    String mode=command.substring(10);ZoneSettings target=zoneSettings;
    if(mode=="shared")target.mode=IrrigationMode::Shared;
    else if(mode=="per_zone")target.mode=IrrigationMode::PerZone;
    else {Serial.println("Error: expected shared or per_zone");return;}
    submitZoneSerial(target);return;
  }
  if(command.startsWith("zone set ")) {
    int separator=command.indexOf(' ',9);long id;
    if(separator<0 || !zoneSerialNumber(command.substring(9,separator),0,3,id)){Serial.println("Error: invalid zone set id");return;}
    int valueAt=command.indexOf(' ',separator+1);
    if(valueAt<0){Serial.println("Error: zone set requires a key and value");return;}
    ZoneSettings target=zoneSettings;
    if(!setZoneSerialField(target.zones[id],command.substring(separator+1,valueAt),command.substring(valueAt+1))) {
      Serial.println("Error: invalid zone field or value");return;
    }
    submitZoneSerial(target);return;
  }
  Serial.println("Error: unknown zone command; see help");
}
