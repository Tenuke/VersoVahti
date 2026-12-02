#pragma once
#include <LittleFS.h>
#include <esp_timer.h>
#include <esp_heap_caps.h>
#include <time.h>
#include <algorithm>
#include <atomic>
#include <unistd.h>
#include <errno.h>
#include "history_storage.h"
// Versioned, CRC protected records; flash I/O belongs exclusively to historyTask.
struct HistoryRecord {
  uint32_t magic, sequence, boot;
  uint64_t uptime, utc;
  int16_t value[14]; // soil0..7, global, temperature*100, RH*100, th, target, mode
  uint16_t valid;
  uint8_t type, pumps, state, reason;
  uint32_t crc;
};
static_assert(sizeof(HistoryRecord) <= 80, "history record budget");
struct HistorySettings { uint32_t hours=12, rawDays=7, summaryDays=365, eventDays=7, pumpDays=365, errorDays=7; };
HistorySettings historySettings;
unsigned long historyAutoStarted=0;
HistoryRecord* historyRecords=nullptr;
uint32_t historyFloor=1;
uint32_t historyCapacity=0, historyBoot=0;
std::atomic<uint32_t> historyNext{1}, historySaved{0};
uint32_t historyDiskSlots=0, historyDiskNext=0;
std::atomic<uint32_t> historyDrops{0};
std::atomic<uint32_t> historyLastSave{0};
uint64_t historyLastSoil=0, historyLastRoom=0, historyLastSummary=0;
std::atomic<bool> historyMounted{false}, historyError{false}, historyForce{false}, historyFormat{false}, historyClear{false};
std::atomic<bool> historyMaintenanceError{false};
portMUX_TYPE historyMux=portMUX_INITIALIZER_UNLOCKED;
TaskHandle_t historyTaskHandle=nullptr;
uint32_t historyCrc(const HistoryRecord& record) {
  const uint8_t* p=(const uint8_t*)&record; uint32_t crc=0xffffffff;
  for(size_t i=0;i<offsetof(HistoryRecord,crc);i++) {crc^=p[i]; for(int b=0;b<8;b++) crc=(crc>>1)^((crc&1)?0xedb88320:0);}
  return ~crc;
}
uint64_t historyNow() { return esp_timer_get_time()/1000000ULL; }
uint64_t historyUtc() { time_t t=time(nullptr); return deviceTimeKnown(t) ? (uint64_t)t : 0; }
bool historyGet(uint32_t sequence, HistoryRecord& r) {
  if(!historyRecords) return false;
  portENTER_CRITICAL(&historyMux);
  if(sequence<historyFloor) { portEXIT_CRITICAL(&historyMux); return false; }
  r=historyRecords[sequence%historyCapacity]; portEXIT_CRITICAL(&historyMux);
  return r.sequence==sequence && r.magic==0x56534831;
}
void historyPush(HistoryRecord r) {
  if(!historyRecords) return;
  r.magic=0x56534831; r.boot=historyBoot; r.uptime=historyNow(); r.utc=historyUtc();
  portENTER_CRITICAL(&historyMux);
  r.sequence=historyNext++; r.crc=historyCrc(r);
  if(r.sequence>historySaved+historyCapacity) historyDrops++;
  historyRecords[r.sequence%historyCapacity]=r;
  if(historyNext-historySaved>historyCapacity*9/10) historyForce=true;
  portEXIT_CRITICAL(&historyMux);
}
HistoryRecord historySnapshot(uint8_t type) {
  HistoryRecord r={}; r.type=type; r.state=(uint8_t)state;
  for(int i=0;i<8;i++) if(sensorEnabled[i]&&sensorReadings[i].hasReading&&sensorReadings[i].lastAttemptValid && (unsigned long)(sensorReadings[i].lastSuccessTime-historyAutoStarted)<10000UL) {r.valid|=1<<i;r.value[i]=sensorReadings[i].percent;}
  if(hasAutomaticMoisture) {r.valid|=1<<8;r.value[8]=globalMoisture;}
  if(roomReadingValid(millis())) {r.valid|=(1<<9)|(1<<10);r.value[9]=lroundf(roomTemperature*100);r.value[10]=lroundf(roomHumidity*100);}
  r.value[11]=waterThreshold;r.value[12]=targetMoisture;r.value[13]=moistureMode;
  for(int i=0;i<4;i++) if(pumpRunning[i]) r.pumps|=1<<i;
  return r;
}
#include "zone_history.h"

void historyLoadSettings() {
  Preferences p;if(!p.begin("history",true)) return;
  historySettings.hours=p.getUInt("hours",12);historySettings.rawDays=p.getUInt("raw",7);
  historySettings.summaryDays=p.getUInt("summary",365);historySettings.eventDays=p.getUInt("events",7);
  historySettings.pumpDays=p.getUInt("pumps",365);historySettings.errorDays=p.getUInt("errors",7);p.end();
  historySettings.rawDays=constrain(historySettings.rawDays,1U,3650U);
  historySettings.summaryDays=constrain(historySettings.summaryDays,1U,3650U);
  historySettings.eventDays=constrain(historySettings.eventDays,1U,3650U);
  historySettings.pumpDays=constrain(historySettings.pumpDays,1U,3650U);
  historySettings.errorDays=constrain(historySettings.errorDays,1U,3650U);
  uint32_t h=historySettings.hours;
  if(h!=6&&h!=8&&h!=12&&h!=24&&h!=48&&h!=96&&h!=168) historySettings.hours=12;
}
String historySet(const String& key, long value) {
  if(value<1||value>3650) return "history: days must be 1-3650";
  HistorySettings candidate=historySettings;
  if(key=="hours") {
    if(value!=6&&value!=8&&value!=12&&value!=24&&value!=48&&value!=96&&value!=168) return "history: invalid save interval";
    // Conservatively reserve 80 records/hour plus event margin; never silently shorten.
    if((uint64_t)value*80+256>historyCapacity) return "history: insufficient RAM for this interval";
    candidate.hours=value;
  } else if(key=="raw") candidate.rawDays=value;
  else if(key=="summary") candidate.summaryDays=value;
  else if(key=="events") candidate.eventDays=value;
  else if(key=="pumps") candidate.pumpDays=value;
  else if(key=="errors") candidate.errorDays=value;
  else return "history: unknown setting";
  Preferences p;if(!p.begin("history",false)) return "history: settings storage unavailable";
  bool ok=p.putUInt(key.c_str(),value)==4;p.end();if(!ok)return "history: settings save failed";
  portENTER_CRITICAL(&historyMux);historySettings=candidate;portEXIT_CRITICAL(&historyMux);
  return "";
}
bool historyRetained(const HistoryRecord& r) {
  HistorySettings settings;portENTER_CRITICAL(&historyMux);settings=historySettings;portEXIT_CRITICAL(&historyMux);
  uint32_t days=(r.type==7||r.type==11||r.type==14||r.type==15)?std::max(settings.rawDays,std::max(settings.summaryDays,settings.pumpDays)):(r.type==4||r.type==8||r.type==9)?settings.summaryDays:r.type==5?settings.pumpDays:(r.type==3||r.type==13)?settings.eventDays:r.type==6?settings.errorDays:settings.rawDays;
  uint64_t now=historyUtc();
  if(now&&r.utc&&now>=r.utc)return now-r.utc<(uint64_t)days*86400;
  if(r.boot==historyBoot)return historyNow()-r.uptime<(uint64_t)days*86400;
  return true; // Unknown wall time: never invent ages across boots.
}
// POSIX calls expose sync/close failures hidden by Arduino File::flush/close.
struct HistoryFileIO {
  FILE* open(const char* path) { return fopen(path,"wb"); }
  size_t write(FILE* file,const void* data,size_t size) { return fwrite(data,1,size,file); }
  int flush(FILE* file) { return fflush(file); }
  int sync(FILE* file) { return fsync(fileno(file)); }
  int close(FILE* file) { return fclose(file); }
  int rename(const char* from,const char* to) { return ::rename(from,to); }
  int remove(const char* path) { return ::remove(path); }
  bool missing() { return errno==ENOENT; }
  void pause() { vTaskDelay(1); }
};

void historyWorker(void*) {
  HistoryRecord batch[32];
  HistoryFileIO io;
  while(true) {
    if(historyFormat) {
      historyMounted=LittleFS.begin(true);
      if(historyMounted) historyDiskSlots=std::max((size_t)1,std::min((size_t)4096,LittleFS.totalBytes()/4096/2));
      historyError=!historyMounted;
      historyFormat=false;
    }
    if(historyClear) {
      bool cleared=historyMounted && historyClearFiles(io,historyDiskSlots);
      if(cleared) {
        portENTER_CRITICAL(&historyMux);
        historyFloor=historyNext;
        historySaved=historyNext-1;
        portEXIT_CRITICAL(&historyMux);
      }
      historyMaintenanceError=!cleared;
      historyClear=false; // Failure must not leave watering permanently locked.
      if(!cleared) { vTaskDelay(pdMS_TO_TICKS(1000)); continue; }
    }
    uint64_t now=historyNow();
    uint32_t next,saved,hours;
    bool force;
    portENTER_CRITICAL(&historyMux);
    next=historyNext; saved=historySaved; hours=historySettings.hours;
    force=historyForce.exchange(false); // Consume before work; preserve later requests.
    portEXIT_CRITICAL(&historyMux);
    if(!historyMounted) {
      if(force) historyForce=true;
    } else if((force||now-historyLastSave>=(uint64_t)hours*3600)&&next>saved+1) {
      uint32_t first=std::max(saved+1,next>historyCapacity?next-historyCapacity:1U);
      bool ok=true;
      while(first<next&&ok) {
        size_t count=0;
        uint32_t last=first;
        while(first<next&&count<32) {
          HistoryRecord r;
          if(historyGet(first,r)) batch[count++]=r;
          last=first++;
        }
        if(!count) continue;
        char path[48];
        snprintf(path,sizeof(path),"/littlefs/vh%03lu.bin",(unsigned long)historyDiskNext);
        ok=historyWriteBatch(io,"/littlefs/vh.tmp",path,batch,count*sizeof(HistoryRecord));
        if(ok) {
          historyDiskNext=(historyDiskNext+1)%historyDiskSlots;
          portENTER_CRITICAL(&historyMux);
          historySaved=last;
          portEXIT_CRITICAL(&historyMux);
        }
        vTaskDelay(1);
      }
      historyError=!ok;
      if(ok) historyLastSave=now;
      else historyForce=true; // Retry without acknowledging an unsuccessful batch.
    } else if(force&&next==saved+1) historyLastSave=now;
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
void setupHistory() {
  historyBoot=esp_random();
  historyCapacity=std::min((size_t)65536,heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM)/2/sizeof(HistoryRecord));
  historyRecords=historyCapacity>=256?(HistoryRecord*)heap_caps_calloc(historyCapacity,sizeof(HistoryRecord),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT):nullptr;
  if(!historyRecords){
    size_t free=ESP.getFreeHeap();historyCapacity=free>131072?std::min((size_t)2048,(free-131072)/sizeof(HistoryRecord)):0;
    if(historyCapacity>=256)historyRecords=(HistoryRecord*)calloc(historyCapacity,sizeof(HistoryRecord));
  }
  if(!historyRecords){historyCapacity=0;historyError=true;return;}
  historyLoadSettings();
  // Mount without format. First initialization is a separately confirmed user action.
  historyMounted=LittleFS.begin(false);historyError=!historyMounted;
  historyDiskSlots=historyMounted?std::min((size_t)4096,LittleFS.totalBytes()/4096/2):128;
  if(!historyDiskSlots)historyDiskSlots=1;
  uint32_t maxSeq=0,maxSlot=0;
  if(historyMounted)for(uint32_t i=0;i<historyDiskSlots;i++) {
    char path[32];snprintf(path,sizeof(path),"/vh%03lu.bin",(unsigned long)i);File f=LittleFS.open(path,"r");if(!f)continue;
    HistoryRecord r;
    while(f.read((uint8_t*)&r,sizeof(r))==sizeof(r))if(r.magic==0x56534831&&r.crc==historyCrc(r)){
      auto& dest=historyRecords[r.sequence%historyCapacity];if(r.sequence>dest.sequence)dest=r;
      if(r.sequence>maxSeq){maxSeq=r.sequence;maxSlot=i;}
    }
    f.close();
  }
  historyNext=maxSeq+1;historySaved=maxSeq;historyDiskNext=(maxSlot+1)%historyDiskSlots;historyLastSave=historyNow();
  if((uint64_t)historySettings.hours*80+256>historyCapacity)historyError=true;
  if(xTaskCreate(historyWorker,"history",6144,nullptr,1,&historyTaskHandle)!=pdPASS)historyError=true;

}
void updateHistory() {
  static uint64_t lastAuto=UINT64_MAX,lastRoom=UINT64_MAX,lastTick=0,lastDay=0;
  static int64_t sum[11]={};static uint32_t samples[11]={};
  static int16_t minima[11]={},maxima[11]={};
  static uint32_t pumpSeconds[4]={},pumpStarts[4]={};static uint32_t previousAlarm=0;static bool roomWasValid=false;

  static uint8_t pumps=0;
  static int32_t previousSettings[35]={};
  static bool settingsRecorded=false;
  static bool ntpStarted=false;
  if (stationConnected && !ntpStarted) {
    configTzTime(DEVICE_TIME_ZONE, "pool.ntp.org", "time.google.com");
    ntpStarted = true;
  }
  historyZoneSettings();
  uint64_t now=historyNow();HistoryRecord r=historySnapshot(1);
  if(lastTick)for(int i=0;i<4;i++)if(pumps&(1<<i))pumpSeconds[i]+=now-lastTick;
  lastTick=now;
  for(int i=0;i<4;i++)if((r.pumps&(1<<i))&&!(pumps&(1<<i)))pumpStarts[i]++;
  uint32_t otherAlarms = alarmActive & ~(1UL << 20); // Tank transitions are recorded separately.
  if(otherAlarms!=previousAlarm){HistoryRecord event=r;event.type=6;event.reason=otherAlarms?1:0;historyPush(event);previousAlarm=otherAlarms;}
  if(r.pumps!=pumps){if(!zoneModeSelected()){r.type=3;r.reason=r.pumps?1:(millis()-pumpStartTime>=maxPumpTime)?3:state==COOLDOWN?(hasAutomaticMoisture&&globalMoisture>=targetMoisture?2:hasAutomaticMoisture?3:4):5;historyPush(r);}pumps=r.pumps;}
  if(hasScheduledMeasurement&&lastAuto!=lastMoistureSampleTime){
    if(now-historyLastSoil>=60||lastAuto==UINT64_MAX){historyLastSoil=now;historyPush(historySnapshot(1));historyZoneMeasurements();}
    lastAuto=lastMoistureSampleTime;
    for(int i=0;i<=8;i++)if(r.valid&(1<<i)){if(!samples[i])minima[i]=maxima[i]=r.value[i];minima[i]=std::min(minima[i],r.value[i]);maxima[i]=std::max(maxima[i],r.value[i]);sum[i]+=r.value[i];samples[i]++;}
  }
  if(roomWasValid&&!roomLastAttemptValid){HistoryRecord invalid=historySnapshot(2);invalid.valid&=~((1<<9)|(1<<10));historyPush(invalid);}
  roomWasValid=roomLastAttemptValid;
  if(roomHasReading&&lastRoom!=roomSuccessTime){
    if(now-historyLastRoom>=300||lastRoom==UINT64_MAX){historyLastRoom=now;historyPush(historySnapshot(2));}
    lastRoom=roomSuccessTime;
    for(int i=9;i<=10;i++)if(r.valid&(1<<i)){if(!samples[i])minima[i]=maxima[i]=r.value[i];minima[i]=std::min(minima[i],r.value[i]);maxima[i]=std::max(maxima[i],r.value[i]);sum[i]+=r.value[i];samples[i]++;}
  }
  // Exact field comparison also detects reversed DRY/WET pairs.
  int32_t currentSettings[35]={waterThreshold,targetMoisture,moistureMode};
  for(int i=0;i<8;i++) {
    currentSettings[3+i*4]=sensorCalibration[i].dry;
    currentSettings[4+i*4]=sensorCalibration[i].wet;
    currentSettings[5+i*4]=sensorEnabled[i];
    currentSettings[6+i*4]=sensorCalibrated[i];
  }
  if(!settingsRecorded || !std::equal(currentSettings,currentSettings+35,previousSettings)) {
    historyPush(historySnapshot(7));
    std::copy(currentSettings,currentSettings+35,previousSettings);
    settingsRecorded=true;
  }
  if(now-historyLastSummary>=3600){
    for(int type: {4,8,9}){HistoryRecord summary=r;summary.type=type;summary.valid=0;
      for(int i=0;i<11;i++)if(samples[i]){summary.valid|=1<<i;summary.value[i]=type==4?sum[i]/samples[i]:type==8?minima[i]:maxima[i];}
      historyPush(summary);
    }
    memset(samples,0,sizeof(samples));memset(sum,0,sizeof(sum));historyLastSummary=now;
  }
  if(now-lastDay>=86400){HistoryRecord day=r;day.type=5;day.valid=15;for(int i=0;i<4;i++){day.value[i]=std::min<uint32_t>(32767,pumpSeconds[i]/10);day.value[i+4]=std::min<uint32_t>(32767,pumpStarts[i]);pumpSeconds[i]=pumpStarts[i]=0;}historyPush(day);lastDay=now;}

}

bool historyCommand(const String& c) {
  if(c == "history save") {
    if(!historyMounted || !historyTaskHandle) Serial.println("Error: history storage unavailable");
    else {historyForce=true;Serial.println("History save queued");}
    return true;
  }
  if(!c.startsWith("history set "))return false;
  int split=c.indexOf(' ',12);char* tail=nullptr;
  if(split<0){Serial.println("history set <key> <integer>");return true;}
  String argument=c.substring(split+1);errno=0;long value=strtol(argument.c_str(),&tail,10);
  if(errno||tail==argument.c_str()||*tail){Serial.println("Invalid history integer");return true;}
  String error=historySet(c.substring(12,split),value);Serial.println(error.length()?error:"History setting saved");return true;
}

void historySetTime(long stamp) {timeval tv={(time_t)stamp,0};settimeofday(&tv,nullptr);historyPush(historySnapshot(11));}
