// Executes the production controller through the same Host seam as the native adapter.
#include "../features/time_stop/time_stop_controller.h"
#include "../features/time_stop/time_stop_layout.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
using namespace time_stop;
int assertions=0;
#define CHECK(x) do {++assertions;if(!(x))throw std::runtime_error(std::string(__func__)+":"+std::to_string(__LINE__)+": "+#x);}while(0)
struct FakeHost : Host {
    Context c{true,false,100,1,0};
    Probe readiness=Probe::Ready;
    std::map<int,Snapshot> world;
    std::map<int,std::vector<int>> groups;
    std::vector<std::string> events;
    std::map<int,int> freezes,restores,maintains;
    int environmentStarts=0,environmentStops=0,snapshotFail=0,freezeFail=0;
    bool settleSeen=true;
    void add(int handle,Kind kind=Kind::Ped,bool frozen=false){
        Snapshot s;s.id={handle,7,static_cast<std::uintptr_t>(1000+handle),kind};s.wasFrozen=frozen;
        s.velocity={8,2,1};s.angular={0,0,3};s.health=200;s.maxHealth=200;world[handle]=s;
    }
    Context context()override{return c;}
    Probe probe()override{return readiness;}
    std::vector<Identity> entities()override{std::vector<Identity> ids;for(auto& x:world)ids.push_back(x.second.id);return ids;}
    std::vector<Identity> group(int h)override{
        std::vector<Identity> out;
        if(groups.count(h)){for(int e:groups[h])if(world.count(e))out.push_back(world[e].id);}
        else if(world.count(h))out.push_back(world[h].id);
        return out;
    }
    bool eligible(const Identity& id,const Settings& s,bool)override{
        if(id.handle==c.player)return false;
        if(!s.freezePlayerVehicle&&id.handle==c.vehicle)return false;
        return true;
    }
    bool same(const Identity& id)override{return world.count(id.handle)&&world.at(id.handle).id==id;}
    bool snapshot(const Identity& id,Snapshot& s)override{
        if(id.handle==snapshotFail)return false;
        auto options=s.options;s=world.at(id.handle);s.options=options;return true;
    }
    bool freeze(Snapshot& s)override{++freezes[s.id.handle];world.at(s.id.handle).wasFrozen=true;world.at(s.id.handle).velocity={};return s.id.handle!=freezeFail;}
    void maintain(Snapshot& s)override{++maintains[s.id.handle];world.at(s.id.handle).wasFrozen=true;}
    void restore(Snapshot& s,bool settle)override{++restores[s.id.handle];world.at(s.id.handle)=s;settleSeen=settle;}
    void environment(bool active,const Settings&)override{if(active)++environmentStarts;else ++environmentStops;}
    void event(const char* r,int=0)override{events.push_back(r);}
};
void globalFreeze(){
    FakeHost h;h.add(1);h.add(2);h.add(3,Kind::Vehicle);h.add(4,Kind::Object);Controller c(h);
    CHECK(c.phase()==Phase::Idle);CHECK(!c.worldActive());
    c.requestWorld(true,10);c.tick(10,1,1);
    CHECK(c.worldActive());CHECK(c.count()==1);CHECK(c.pendingCount()==2);CHECK(h.freezes.count(1)==0);
    c.tick(20,1,1);c.tick(30,1,1);
    CHECK(c.phase()==Phase::Frozen);CHECK(c.count()==3);CHECK(h.environmentStarts==1);
    CHECK(h.freezes[2]==1&&h.freezes[3]==1&&h.freezes[4]==1);
    c.tick(40);CHECK(h.freezes[2]==1);
    c.requestWorld(false,40);CHECK(c.phase()==Phase::Restoring);
    c.tick(50,1);CHECK(c.count()==2);CHECK(c.worldActive());
    c.requestWorld(true,50);CHECK(!c.worldRequested());CHECK(c.count()==2);
    c.tick(60,1);c.tick(70,1);
    CHECK(c.count()==0);CHECK(!c.worldActive());CHECK(h.environmentStops==1);
    for(int e:{2,3,4}){CHECK(h.restores[e]==1);CHECK(h.world[e].velocity.x==8);CHECK(h.world[e].angular.z==3);CHECK(!h.world[e].wasFrozen);}
}
void cancelCapture(){
    FakeHost h;for(int i=2;i<20;++i)h.add(i);Controller c(h);
    c.requestWorld(true,1);c.tick(1,2);CHECK(c.count()==2);CHECK(c.pendingCount()==16);
    c.requestWorld(false,2);c.tick(2);
    CHECK(c.count()==0);CHECK(c.pendingCount()==0);CHECK(h.freezes.size()==2);CHECK(h.environmentStops==1);
    c.requestWorld(true,3);c.tick(3);CHECK(c.count()==18);CHECK(h.environmentStarts==2);
    c.clear("cleanup");CHECK(c.count()==0);CHECK(h.environmentStops==2);
    c.clear("cleanup");CHECK(h.environmentStops==2);CHECK(h.restores[2]==2);
}
void unknownReader(){
    FakeHost h;h.add(2);h.readiness=Probe::Pending;Controller c(h);
    c.requestWorld(true,1);c.tick(1);CHECK(c.count()==0);CHECK(!c.worldActive());
    c.tick(2);CHECK(h.environmentStarts==0);
    h.readiness=Probe::Unsupported;c.tick(3);CHECK(c.phase()==Phase::Idle);CHECK(h.freezes.empty());
    h.readiness=Probe::Ready;c.requestWorld(true,4);c.tick(4);CHECK(c.count()==1);
    c.clear("cleanup");
}
void identityAndPreFrozen(){
    FakeHost h;h.add(2);h.add(3,Kind::Object,true);Controller c(h);
    c.requestWorld(true,1);c.tick(1);CHECK(c.count()==2);
    h.world[2].id.address+=10000;h.world[2].id.model=9;
    c.requestWorld(false,2);c.tick(2);
    CHECK(h.restores.count(2)==0);CHECK(h.world[2].id.model==9);
    CHECK(h.world[3].wasFrozen);CHECK(h.restores[3]==1);
    h.world.erase(3);c.requestWorld(true,3);c.tick(3);CHECK(c.count()==1);
    h.world.erase(2);c.clear("deleted");CHECK(h.restores.count(2)==0);
}
void targets(){
    FakeHost h;h.add(2);h.add(3,Kind::Vehicle);h.add(4);h.groups[3]={3,4};Controller c(h);
    c.toggleTarget(3,1);c.tick(1);CHECK(!c.worldActive());CHECK(c.count()==2);
    c.requestWorld(true,2);c.tick(2);CHECK(c.count()==3);
    c.requestWorld(false,3);c.tick(3);CHECK(c.count()==2);CHECK(!c.worldActive());CHECK(h.restores[2]==1);
    c.toggleTarget(3,4);c.tick(4);CHECK(c.count()==0);
    c.requestWorld(true,5);c.tick(5);c.toggleTarget(2,6);c.tick(6);
    CHECK(c.count()==2);CHECK(!c.frozen(2));
    c.tick(7);CHECK(!c.frozen(2));
    c.toggleTarget(2,8);c.tick(8);CHECK(c.frozen(2));
    c.clear("cleanup");CHECK(c.count()==0);
}
void pendingTarget(){
    FakeHost h;h.add(2);h.readiness=Probe::Pending;Controller c(h);
    c.toggleTarget(2,1);c.tick(1);CHECK(c.count()==0);
    h.readiness=Probe::Ready;c.tick(2);CHECK(c.count()==1);
    c.clear("cleanup");h.readiness=Probe::Pending;c.toggleTarget(2,3);
    h.world[2].id.address=777;h.readiness=Probe::Ready;c.tick(4);CHECK(c.count()==0);
}
void ownVehicle(){
    FakeHost h;h.add(2,Kind::Vehicle);h.add(3);h.groups[2]={2,3};Controller c(h);
    c.requestWorld(true,1);c.tick(1);CHECK(c.count()==2);
    h.c.vehicle=2;c.tick(2,128,0);CHECK(c.count()==0);CHECK(!h.world[2].wasFrozen);
    c.toggleTarget(2,3);c.tick(3);CHECK(c.count()==2);CHECK(c.frozen(2));
    c.toggleTarget(2,4);c.tick(4);CHECK(c.count()==0);
    h.c.vehicle=0;c.requestWorld(false,5);c.tick(5);
    c.requestWorld(true,6);c.tick(6);CHECK(c.count()==2);c.clear("cleanup");
}
void lifecycle(){
    FakeHost h;h.add(2);Controller c(h);c.requestWorld(true,1);c.tick(1);
    h.c.safe=false;c.tick(2);CHECK(c.count()==0);CHECK(!h.settleSeen);CHECK(h.environmentStops==1);
    h.c.safe=true;c.requestWorld(true,3);c.tick(3);h.c.playerAddress=200;c.tick(4);
    CHECK(c.count()==0);CHECK(h.environmentStops==2);
    c.requestWorld(true,5);c.tick(5);h.c.blocked=true;c.tick(6);CHECK(c.count()==0);CHECK(h.settleSeen);
    c.requestWorld(true,7);CHECK(!c.worldRequested());
}
void clocks(){
    FakeHost h;h.add(2);Controller c(h);c.tick(100);
    CHECK(c.logicalClock(100)==100);c.requestWorld(true,100);c.tick(100);
    c.tick(1100);CHECK(c.logicalClock(1100)==100);CHECK(c.logicalClock(1500)==100);
    c.requestWorld(false,1600);c.tick(1600);CHECK(c.logicalClock(1600)==100);
    c.tick(1700);CHECK(c.logicalClock(1700)==200);
    c.requestWorld(true,1800);c.tick(1800);c.tick(0xfffffff0u);CHECK(c.logicalClock(0xfffffff0u)==300);
    c.tick(0x20u);CHECK(c.logicalClock(0x20u)==300);c.clear("cleanup");
}
void durationAndSettings(){
    FakeHost h;h.add(2);Controller c(h);auto s=c.settings();
    CHECK(s.durationSeconds==0&&s.cooldownSeconds==0);CHECK(!s.freezePlayerVehicle&&!s.freezePlayerThrownItems&&!s.excludeGroupMembers);
    CHECK(s.freezeAnimations&&s.delayedDamage&&s.damageScale==1);
    s.damageScale=std::numeric_limits<float>::quiet_NaN();CHECK(!c.configure(s));
    s=c.settings();s.durationSeconds=1;s.cooldownSeconds=2;CHECK(c.configure(s));
    c.requestWorld(true,1);c.tick(1);CHECK(!c.configure(s));
    c.tick(1001);CHECK(!c.worldActive());CHECK(c.count()==0);
    c.requestWorld(true,1500);CHECK(!c.worldRequested());
    c.requestWorld(true,3001);c.tick(3001);CHECK(c.worldActive());c.clear("cleanup");
    s.durationSeconds=3601;CHECK(!c.configure(s));s.durationSeconds=0;s.effectStrength=2;CHECK(!c.configure(s));
}
void failuresAndLateSpawn(){
    FakeHost h;h.add(2);h.add(3);h.snapshotFail=2;h.freezeFail=3;Controller c(h);
    c.requestWorld(true,1);c.tick(1);CHECK(!c.frozen(2));CHECK(!c.frozen(3));CHECK(h.restores[3]==1);
    h.freezeFail=0;h.snapshotFail=0;h.add(4);h.world[4].velocity.x=std::numeric_limits<float>::infinity();c.tick(2);
    CHECK(c.frozen(2)&&c.frozen(3));CHECK(!c.frozen(4));h.add(5);c.tick(3);CHECK(c.frozen(5));c.clear("cleanup");
}
void keys(){
    KeyLatch l;CHECK(!l.sample(true,true));CHECK(!l.sample(false,true));CHECK(l.sample(true,true));
    for(int i=0;i<100;++i)CHECK(!l.sample(true,true));
    CHECK(!l.sample(false,true));CHECK(l.sample(true,true));CHECK(!l.sample(true,false));
    CHECK(!l.sample(true,true));CHECK(!l.sample(false,true));CHECK(!l.sample(true,true,true));
    CHECK(!l.sample(true,true));CHECK(!l.sample(false,true));CHECK(l.sample(true,true));
}
void readOnlyLayout(){
    unsigned char code[]={0x90,0xf3,0x0f,0x10,0x96,0x40,0x09,0,0,0xf3,0x0f,0x10,0x25,0x90};
    CHECK(rotorOffset(code,sizeof(code))==0x940);CHECK(rotorOffset(code,12)==0);
    CHECK(rotorOffset(nullptr,sizeof(code))==0);
    auto changed=std::vector<unsigned char>(code,code+sizeof(code));changed[5]=0x41;CHECK(rotorOffset(changed.data(),changed.size())==-1);
    changed.assign(code,code+sizeof(code));changed.insert(changed.end(),code,code+sizeof(code));CHECK(rotorOffset(changed.data(),changed.size())==-1);
    changed.assign(code,code+sizeof(code));changed[7]=0x7f;CHECK(rotorOffset(changed.data(),changed.size())==-1);
    changed.assign(code,code+sizeof(code));changed[5]=0x04;changed[6]=0;CHECK(rotorOffset(changed.data(),changed.size())==-1);
}
void fairMaintenance(){
    FakeHost h;for(int i=2;i<102;++i)h.add(i);Controller c(h);c.requestWorld(true,1);c.tick(1,128,1);
    for(int i=0;i<100;++i)c.tick(static_cast<Tick>(i+2),0,1);
    for(int i=2;i<102;++i)CHECK(h.maintains[i]>=1);
    c.requestWorld(false,200);for(int i=0;i<100;++i)c.tick(static_cast<Tick>(201+i),1,0);
    CHECK(c.count()==0);CHECK(h.environmentStops==1);
}
void capacityAndImmediateCleanupClock(){
    FakeHost h;for(std::size_t i=0;i<Controller::MaxEntities+5;++i)h.add(static_cast<int>(i+2));
    Controller c(h);c.requestWorld(true,100);c.tick(100,0,0);
    CHECK(c.pendingCount()==Controller::MaxEntities);CHECK(c.count()==0);CHECK(h.freezes.empty());
    c.clear("cancel",true,200);CHECK(c.pendingCount()==0);CHECK(c.logicalClock(200)==100);
    CHECK(c.logicalClock(300)==200);CHECK(h.environmentStops==1);
}
int main(){try{globalFreeze();cancelCapture();unknownReader();identityAndPreFrozen();targets();pendingTarget();ownVehicle();lifecycle();clocks();durationAndSettings();failuresAndLateSpawn();keys();readOnlyLayout();fairMaintenance();capacityAndImmediateCleanupClock();std::cout<<"PASS: production time-stop controller, "<<assertions<<" assertions; native physics not run\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
