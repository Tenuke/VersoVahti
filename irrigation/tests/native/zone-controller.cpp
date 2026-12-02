#include <assert.h>
#include <stdio.h>
#include "../../zone_controller.h"
static int checks=0;
static void check(bool b){assert(b);++checks;}
struct Rig {
  ZoneSettings settings{};
  ZoneControlInputs input;
  ZoneController engine;
  ZoneFrame frame;
  Rig(){assert(initializeZoneSettings(settings,4,35,55,1));settings.mode=IrrigationMode::PerZone;
    for(auto& flag:input.pumpEnabled)flag=true;for(auto& flag:input.sensorEnabled)flag=true;}
  void sample(uint32_t now){++frame.sequence;for(int i=0;i<8;++i){frame.valid[i]=true;frame.percent[i]=20;frame.sampledAt[i]=now;} }
  void observe(uint32_t now){engine.observe(settings,input,frame,now);}
  void dry(uint32_t now){sample(now);observe(now);}
  void start(uint32_t now=0){dry(now);dry(now+1000);dry(now+2000);}
};
int main(){
  {Rig r;r.start();for(auto& z:r.engine.zones)check(z.running && z.started==2000);
    r.sample(3000);r.frame.percent[0]=r.frame.percent[1]=60;r.observe(3000);
    check(!r.engine.zones[0].running && r.engine.zones[0].lastStop==ZoneReason::Target);
    for(int i=1;i<4;++i)check(r.engine.zones[i].running && r.engine.zones[i].started==2000);
    r.input.pumpEnabled[1]=false;r.engine.tick(r.settings,r.input,3100);
    check(!r.engine.zones[1].running && r.engine.zones[2].running);}
  {Rig r;r.dry(0);r.observe(1000);check(r.engine.zones[0].dryCount==1);
    r.sample(1);r.observe(1);check(r.engine.zones[0].dryCount==1);
    r.dry(1000);check(r.engine.zones[0].dryCount==2);r.dry(2000);check(r.engine.zones[0].running);}
  {Rig r;r.dry(0);r.dry(1000);r.sample(2000);r.frame.percent[0]=r.frame.percent[1]=35;r.observe(2000);check(!r.engine.zones[0].running && r.engine.zones[0].dryCount==0);}
  {Rig r;r.dry(0);r.dry(1000);r.engine.tick(r.settings,r.input,6000);check(r.engine.zones[0].dryCount==0);r.dry(6000);check(!r.engine.zones[0].running);}
  {Rig r;r.start();r.engine.tick(r.settings,r.input,7000);check(!r.engine.anyRunning());check(r.engine.zones[0].lastStop==ZoneReason::Stale);}
  {Rig r;r.input.maxPumpMs=2500;r.start();r.input.maxPumpMs=80000;
    r.dry(3000);r.dry(4000);r.engine.tick(r.settings,r.input,4500);
    check(!r.engine.anyRunning() && r.engine.zones[0].lastStop==ZoneReason::MaxTime);}
  {Rig r;r.start();r.input.maxPumpMs=1000;r.engine.tick(r.settings,r.input,3000);check(!r.engine.anyRunning());}
  {Rig r;r.settings.zones[0].cooldownSeconds=10;r.start();r.engine.stop(0,ZoneReason::Command,2200);
    r.dry(3000);r.dry(4000);r.dry(5000);check(!r.engine.zones[0].running && r.engine.zones[1].running);
    const auto stamp=r.engine.zones[0].stopped;r.engine.stopAll(ZoneReason::Command,5500);check(r.engine.zones[0].stopped==stamp);
    r.dry(12200);r.dry(13200);r.dry(14200);check(r.engine.zones[0].running);}
  {Rig r;r.start();r.sample(3000);r.frame.valid[0]=false;r.observe(3000);
    check(!r.engine.zones[0].running && r.engine.zones[0].lastStop==ZoneReason::SensorFault);
    check(r.engine.zones[1].running && r.engine.zones[2].running);}
  {Rig r;r.settings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;r.start();
    r.sample(3000);r.frame.valid[0]=false;r.observe(3000);check(r.engine.zones[0].running && r.engine.zones[0].fallback);
    r.dry(4000);check(r.engine.zones[0].fallback);r.dry(5000);check(r.engine.zones[0].fallback);
    r.dry(6000);check(!r.engine.zones[0].fallback && r.engine.zones[0].running);
    r.sample(7000);r.frame.valid[0]=r.frame.valid[1]=false;r.observe(7000);check(!r.engine.zones[0].running);}
  {Rig r;r.settings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;r.settings.zones[0].moistureMode=ZoneMoistureMode::WeightedAverage;r.settings.zones[0].firstWeightPercent=70;
    r.sample(0);r.frame.valid[0]=false;r.frame.percent[1]=30;r.observe(0);r.sample(1000);r.frame.valid[0]=false;r.frame.percent[1]=30;r.observe(1000);r.sample(2000);r.frame.valid[0]=false;r.frame.percent[1]=30;r.observe(2000);
    check(r.engine.zones[0].running && r.engine.zones[0].moisture==30 && r.engine.zones[0].fallback);}
  {Rig r;for(auto& z:r.settings.zones)z.sensorFailure=ZoneSensorFailure::UseHealthySensor;r.start();
    r.sample(3000);r.frame.moduleHealthy[0]=false;r.observe(3000);
    check(!r.engine.zones[0].running && !r.engine.zones[1].running && r.engine.zones[2].running);
    check(r.engine.zones[0].lastStop==ZoneReason::ModuleFault);}
  {Rig r;r.settings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;r.start();r.input.sensorEnabled[0]=false;r.engine.tick(r.settings,r.input,3000);
    check(!r.engine.zones[0].running && r.engine.zones[0].reason==ZoneReason::SensorDisabled);}
  {Rig r;r.settings.zones[0].sensorCount=1;r.settings.zones[0].sensorIds[1]=-1;r.start();r.sample(3000);r.frame.valid[0]=false;r.observe(3000);check(!r.engine.zones[0].running);}
  {Rig r;r.start();r.input.blocked=true;r.input.blockedReason=ZoneReason::TankLow;r.engine.tick(r.settings,r.input,2200);check(!r.engine.anyRunning());
    r.input.blocked=false;r.dry(2300);check(!r.engine.anyRunning());}
  {Rig r;r.start();r.settings.zones[0].pumpId=8;r.engine.tick(r.settings,r.input,2200);check(!r.engine.anyRunning());}
  {Rig r;r.start(0xfffff000u);r.dry(0xfffffbb8u);r.engine.tick(r.settings,r.input,0x00002000u);check(!r.engine.anyRunning());}
  {Rig r;r.frame.sequence=0xfffffffcu;r.start();r.dry(3000);check(r.engine.zones[0].running);}
  {Rig r;r.dry(0);r.dry(1000);--r.frame.sequence;r.observe(2000);check(r.engine.zones[0].dryCount==2 && !r.engine.zones[0].running);}
  // Every mode must obey target semantics: min requires both wet, max needs one.
  for(int mode=0;mode<4;++mode){Rig r;r.settings.zones[0].moistureMode=static_cast<ZoneMoistureMode>(mode);r.start();
    r.sample(3000);r.frame.percent[0]=20;r.frame.percent[1]=80;r.observe(3000);
    check(r.engine.zones[0].running==(mode!=2));}
  // Staggered starts do not refresh an older pump's deadline.
  {Rig r;r.input.maxPumpMs=4000;
    for(uint32_t now=0;now<=5000;now+=1000){r.sample(now);if(now<2000)r.frame.percent[2]=r.frame.percent[3]=80;r.observe(now);}
    check(r.engine.zones[0].started==2000 && r.engine.zones[1].started==4000);
    r.dry(6000);check(!r.engine.zones[0].running && r.engine.zones[1].running);}
  {Rig r;r.settings.zones[0].sensorFailure=ZoneSensorFailure::UseHealthySensor;r.start();
    const auto sampled=r.engine.zones[0].sampledAt;
    r.engine.invalidateSensor(r.settings,0,false,2500);
    check(r.engine.zones[0].running && r.engine.zones[0].fallback && r.engine.zones[0].sampledAt==sampled);
    r.engine.invalidateSensor(r.settings,1,false,2600);check(!r.engine.zones[0].running);}
  {Rig r;r.start();r.engine.invalidateSensor(r.settings,0,false,2500);check(!r.engine.zones[0].running && r.engine.zones[1].running);}
  {Rig r;r.start();r.engine.invalidateSensor(r.settings,0,true,2500);check(!r.engine.zones[0].running && !r.engine.zones[1].running && r.engine.zones[2].running);}
  {Rig r;r.dry(0);r.engine.invalidateSensor(r.settings,0,false,1000);check(r.engine.zones[0].dryCount==0 && !r.engine.anyRunning());}
  {Rig r;r.start();r.input.blocked=true;r.input.blockedReason=ZoneReason::Idle;r.engine.tick(r.settings,r.input,2500);check(!r.engine.anyRunning());}

  {Rig r;r.start();auto start=r.engine.zones[0].started;r.engine.startManual(r.settings,r.input,0,2500);
    check(r.engine.zones[0].manual && r.engine.zones[0].started==start && r.engine.zones[1].running);
    r.sample(3000);r.frame.percent[0]=r.frame.percent[1]=90;r.observe(3000);check(r.engine.zones[0].running);
    r.engine.invalidateSensor(r.settings,0,true,3100);check(r.engine.zones[0].running);
    r.input.sensorEnabled[0]=false;r.engine.tick(r.settings,r.input,3200);check(r.engine.zones[0].running);
    r.input.blocked=true;r.input.blockedReason=ZoneReason::TankLow;r.engine.tick(r.settings,r.input,3300);
    check(r.engine.zones[0].running && !r.engine.zones[1].running);
    r.engine.tick(r.settings,r.input,start+r.input.maxPumpMs);check(!r.engine.zones[0].running && !r.engine.zones[0].manual);}
  {Rig r;r.input.maxPumpMs=4000;check(r.engine.startManual(r.settings,r.input,0,0));
    r.input.maxPumpMs=80000;check(r.engine.startManual(r.settings,r.input,0,2000));
    check(r.engine.zones[0].started==0 && r.engine.zones[0].budget==4000);
    r.engine.tick(r.settings,r.input,4000);check(!r.engine.zones[0].running);}
  {Rig r;check(r.engine.startManual(r.settings,r.input,0,0));r.engine.stop(0,ZoneReason::Command,1000);
    check(r.engine.zones[0].cooldown && !r.engine.zones[0].manual);
    check(r.engine.startManual(r.settings,r.input,0,1100));check(r.engine.zones[0].started==1100);}
  {Rig r;check(!r.engine.startManual(r.settings,r.input,-1,0));check(!r.engine.startManual(r.settings,r.input,4,0));
    r.input.pumpEnabled[0]=false;check(!r.engine.startManual(r.settings,r.input,0,0));
    r.input.pumpEnabled[0]=true;r.input.blocked=true;r.input.blockedReason=ZoneReason::Maintenance;
    check(!r.engine.startManual(r.settings,r.input,0,0));}
  {Rig r;check(r.engine.startManual(r.settings,r.input,0,0));r.input.blocked=true;
    r.input.blockedReason=ZoneReason::ConfigError;r.engine.tick(r.settings,r.input,1);check(!r.engine.anyRunning());}

  printf("PASS: %d native zone controller checks (pure production control, no GPIO)\n",checks);
}
