#include <assert.h>
#include <stdio.h>
#include "../../zone_changes.h"
static int checks=0;
#define check(x) do {if(!(x)){fprintf(stderr,"Failed line %d: %s\n",__LINE__,#x);assert(false);}++checks;}while(0)
struct IO {
 ZoneChangeSnapshot value;bool lock=false,writeFail=false,stopFail=false;int stops=0,writes=0,applies=0,failures=0;uint8_t stopped=0;
 ZoneChangeSnapshot snapshot(){return value;}
 bool locked(){return lock;}
 void stop(uint8_t mask){++stops;stopped|=mask;if(!stopFail)value.running&=uint8_t(~mask);}
 bool save(const ZoneSettings&){++writes;return !writeFail;}
 void failClosed(){++failures;lock=true;value.running=0;}
 void applied(bool,uint8_t,uint32_t){++applies;}
};
struct Rig {
 ZoneSettings current{},target{};ZoneController controller;ZoneChangeCoordinator commands;IO io;
 Rig(){assert(initializeZoneSettings(current,4,35,55,600));target=current;io.value.sharedCooldownMs=600000;}
 ZoneChangeResult prepare(uint32_t now=0,bool allow=true){return commands.prepare(current,target,now,allow);}
 ZoneChangeResult commit(bool confirm=false,uint32_t now=1,bool allow=true){return commands.commit(commands.id(),confirm,current,controller,io,now,allow);}
};
int main(){
 {Rig r;r.target.mode=IrrigationMode::PerZone;r.io.value.running=15;r.io.value.sharedCooldownMs=600000;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit()==ZoneChangeResult::NeedsStop);check(r.io.stops==0 && r.io.writes==0);
  check(r.commit(true)==ZoneChangeResult::Applied);check(!r.io.value.running && r.current.mode==IrrigationMode::PerZone);
  for(int i=0;i<4;++i)check(r.controller.holdRemaining(i,2)==599999);
  check(r.commit(true)==ZoneChangeResult::Expired && r.io.writes==1);}
 {Rig r;r.target.mode=IrrigationMode::PerZone;check(r.prepare(0,false)==ZoneChangeResult::Unavailable);check(!r.commands.waiting());}
 {Rig r;r.target.mode=IrrigationMode::PerZone;r.io.value.sharedCooldownRemaining=300000;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit()==ZoneChangeResult::Applied);
  check(r.controller.holdRemaining(2,1001)==299000);
  r.target=r.current;r.target.mode=IrrigationMode::Shared;check(r.prepare(2000)==ZoneChangeResult::Ready);check(r.commit(false,2001)==ZoneChangeResult::Applied);
  check(r.commands.sharedRemaining(3001)==297000);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);r.io.value.running=1;
  check(r.commit()==ZoneChangeResult::NeedsStop);check(r.io.writes==0);}
 {Rig r;r.current.mode=r.target.mode=IrrigationMode::PerZone;r.controller.zones[1].running=true;r.controller.zones[1].started=123;r.controller.zones[1].budget=80000;
  r.io.value.running=3;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true)==ZoneChangeResult::Applied);
  check(r.io.value.running==2 && r.controller.zones[1].running && r.controller.zones[1].started==123 && r.controller.zones[1].budget==80000);}
 {Rig r;r.current.mode=r.target.mode=IrrigationMode::PerZone;r.controller.zones[0].cooldown=true;r.controller.zones[0].stopped=0;
  r.target.zones[0].cooldownSeconds=1;check(r.prepare(1000)==ZoneChangeResult::Ready);check(r.commit(false,1001)==ZoneChangeResult::Applied);
  check(r.controller.holdRemaining(0,1002)==598998);}
 {Rig r;r.io.value.running=15;strcpy(r.target.zones[0].name,"Tomaatit");check(r.prepare()==ZoneChangeResult::Ready);check(r.commit()==ZoneChangeResult::Applied);
  check(r.io.stops==0 && r.io.value.running==15 && !strcmp(r.current.zones[0].name,"Tomaatit"));}
 {Rig r;r.current.zones[3].enabled=r.target.zones[3].enabled=false;r.current.zones[3].pumpId=0;r.target.zones[3].pumpId=1;r.io.value.running=3;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit()==ZoneChangeResult::Applied);check(r.io.stops==0);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);r.current.zones[1].target=60;
  check(r.commit(true)==ZoneChangeResult::Stale && r.io.stops==0 && r.io.writes==0);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true,ZoneChangeCoordinator::LifetimeMs)==ZoneChangeResult::Expired && r.io.writes==0);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare(0xfffffff0u)==ZoneChangeResult::Ready);check(r.commit(false,10)==ZoneChangeResult::Applied);}
 {Rig r;r.target.zones[0].pumpId=1;check(r.prepare()==ZoneChangeResult::Invalid && !r.commands.waiting());}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);r.commands.cancel();check(r.commit(true)==ZoneChangeResult::Expired);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);r.io.writeFail=true;r.io.value.running=3;
  check(r.commit(true)==ZoneChangeResult::StorageError);check(r.current.zones[0].threshold==35 && r.io.failures==1 && !r.io.value.running);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);r.io.stopFail=true;r.io.value.running=1;
  check(r.commit(true)==ZoneChangeResult::StopFailed && r.io.writes==0 && r.io.failures==1);}
 {Rig r;check(r.prepare()==ZoneChangeResult::Ready);check(r.commit()==ZoneChangeResult::Applied);check(r.io.writes==0 && r.io.stops==0);}
 {Rig r;r.target.zones[0].threshold=20;check(r.prepare()==ZoneChangeResult::Ready);r.io.lock=true;check(r.commit(true)==ZoneChangeResult::Locked && r.io.stops==0);}
 {Rig r;r.target.mode=IrrigationMode::PerZone;check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true,1,false)==ZoneChangeResult::Unavailable && r.io.writes==0);}
 // A manual override must not discard a carried automatic cooldown.
 {Rig r;r.current.mode=IrrigationMode::PerZone;ZoneControlInputs input;input.pumpEnabled[0]=true;
  r.controller.hold(0,600000,0);check(r.controller.startManual(r.current,input,0,1000));r.controller.stop(0,ZoneReason::Command,2000);
  check(r.controller.holdRemaining(0,3000)==597000);}
 {Rig r;r.current.mode=r.target.mode=IrrigationMode::PerZone;r.controller.zones[0].cooldown=true;
  r.target.zones[0].pumpId=1;r.target.zones[1].pumpId=0;
  check(r.prepare(1000)==ZoneChangeResult::Ready);check(r.commit(false,1001)==ZoneChangeResult::Applied);
  check(r.controller.holdRemaining(0,1002)==598998 && r.controller.holdRemaining(1,1002)==598998);}
 {Rig r;r.current.mode=r.target.mode=IrrigationMode::PerZone;r.controller.zones[0].cooldown=true;
  r.target.zones[0].cooldownSeconds=1000;check(r.prepare(1000)==ZoneChangeResult::Ready);
  check(r.commit(false,1001)==ZoneChangeResult::Applied);check(r.controller.holdRemaining(0,1002)==998998);}

 {Rig r;r.target.mode=IrrigationMode::PerZone;r.target.zones[0].cooldownSeconds=1000;r.io.value.running=1;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true)==ZoneChangeResult::Applied);check(r.controller.holdRemaining(0,1)==1000000);}
 {Rig r;r.target.mode=IrrigationMode::PerZone;r.target.zones[0].cooldownSeconds=1000;r.io.value.sharedCooldownRemaining=300000;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(false)==ZoneChangeResult::Applied);check(r.controller.holdRemaining(0,1)==700000);}
 {Rig r;r.current.mode=r.target.mode=IrrigationMode::PerZone;for(auto& z:r.current.zones)z.cooldownSeconds=10;r.target=r.current;r.target.mode=IrrigationMode::Shared;r.io.value.running=1;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true)==ZoneChangeResult::Applied);check(r.commands.sharedRemaining(1)==600000);}
 {Rig r;r.current.mode=IrrigationMode::PerZone;for(auto& z:r.current.zones)z.cooldownSeconds=10;r.target=r.current;r.target.mode=IrrigationMode::Shared;
  r.controller.zones[0].cooldown=true;r.controller.zones[0].stopped=1000;
  check(r.prepare(2000)==ZoneChangeResult::Ready);check(r.commit(false,2001)==ZoneChangeResult::Applied);check(r.commands.sharedRemaining(2001)==598999);}
 {Rig r;r.io.value.running=1;r.target.mode=IrrigationMode::PerZone;check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true)==ZoneChangeResult::Applied);
  r.commands.extendSharedCooldown(600000,1000000,1001);check(r.commands.sharedRemaining(1001)==999000);
  r.commands.extendSharedCooldown(1000000,1,1001);check(r.commands.sharedRemaining(1001)==999000);}
 {Rig r;r.current.mode=r.target.mode=IrrigationMode::PerZone;r.current.zones[0].cooldownSeconds=10;r.target=r.current;r.target.zones[0].cooldownSeconds=20;r.controller.hold(0,10000,0);
  check(r.prepare(1000)==ZoneChangeResult::Ready);check(r.commit(false,1001)==ZoneChangeResult::Applied);check(r.controller.holdRemaining(0,1001)==18999);}

 {Rig r;r.io.value.running=1;r.target.mode=IrrigationMode::PerZone;
  check(r.prepare(0xffffff00u)==ZoneChangeResult::Ready);check(r.commit(true,0xfffffff0u)==ZoneChangeResult::Applied);
  r.commands.extendSharedCooldown(600000,1000000,100);check(r.commands.sharedRemaining(100)==999884);}
 {Rig r;r.io.value.running=1;r.target.mode=IrrigationMode::PerZone;r.target.zones[0].cooldownSeconds=86400;
  check(r.prepare()==ZoneChangeResult::Ready);check(r.commit(true)==ZoneChangeResult::Applied);
  r.commands.extendSharedCooldown(1000,86400000,1);check(r.commands.sharedRemaining(1)==86400000);}
 printf("PASS: %d native zone change/confirmation checks (pure coordinator, fake I/O)\n",checks);
}
