#include "time_stop_controller.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

namespace time_stop {
bool finite(Vec v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
float lengthSquared(Vec v){return v.x*v.x+v.y*v.y+v.z*v.z;}
bool Identity::operator==(const Identity& o)const{return handle==o.handle&&model==o.model&&address==o.address&&kind==o.kind;}
Tick Controller::logicalClock(Tick real)const{
    return real-paused-((haveClock&&worldOwned)?static_cast<Tick>(real-previous):0);
}
bool Controller::configure(const Settings& s){
    if(worldOwned||!records.empty()||state!=Phase::Idle)return false;
    if(!std::isfinite(s.damageScale)||s.damageScale<0||s.damageScale>10||
       !std::isfinite(s.effectStrength)||s.effectStrength<0||s.effectStrength>1||
       !std::isfinite(s.volume)||s.volume<0||s.volume>1||
       s.durationSeconds>3600||s.cooldownSeconds>3600)return false;
    options=s;return true;
}
void Controller::enqueue(const Identity& id){
    if(!id.handle||id.handle==playerHandle||!id.address||records.count(id.handle)||queued.count(id.address))return;
    if(records.size()+pending.size()>=MaxEntities){host.event("capacity",id.handle);return;}
    queued.insert(id.address);pending.push_back(id);
}
bool Controller::desired(const Identity& id){
    auto selected=singles.find(id.handle);
    bool single=selected!=singles.end()&&selected->second==id;
    Settings effective=options;if(single)effective.freezePlayerVehicle=true;
    if(!host.eligible(id,effective,worldOwned))return false;
    auto excluded=exemptions.find(id.handle);
    if(excluded!=exemptions.end()&&excluded->second==id)return false;
    return worldOwned||single;
}
void Controller::requestWorld(bool enable,Tick now){
    if(enable){
        if(requested||worldOwned||state==Phase::Restoring)return;
        auto c=host.context();
        if(!c.safe||c.blocked){host.event("context-blocked");return;}
        if(haveEnded&&static_cast<Tick>(now-ended)<options.cooldownSeconds*1000u){host.event("cooldown");return;}
        host.beginProbeAttempt();
        requested=true;state=Phase::Preparing;host.event("prepare");
    }else{
        requested=false;
        if(worldOwned)releaseWorld(true);
        else if(state==Phase::Preparing){state=Phase::Idle;host.event("prepare-cancelled");}
    }
}
void Controller::releaseWorld(bool settle){
    requested=false;state=Phase::Restoring;settling=settle;
    pending.clear();queued.clear();exemptions.clear();
    for(auto& item:records){auto s=singles.find(item.first);item.second.restoring=s==singles.end()||!(s->second==item.second.state.id);}
    host.event("restore-start");
}
void Controller::finishWorld(){
    if(!worldOwned)return;
    for(auto& item:records)if(item.second.restoring)return;
    host.environment(false,options);worldOwned=false;state=Phase::Idle;
    ended=previous;haveEnded=true;host.event("restored");
}
void Controller::toggleTarget(int handle,Tick now){
    if(state==Phase::Restoring)return;
    auto c=host.context();if(!c.safe||c.blocked)return;
    if(!handle){releaseSingles();return;}
    auto ids=host.group(handle);
    host.beginProbeAttempt();
    auto p=host.probe();
    if(p==Probe::Pending){pendingTargets=ids;host.event("reader-not-ready");return;}
    if(p==Probe::Unsupported){host.event("unsupported-reader");return;}
    toggleGroup(ids);(void)now;
}
void Controller::toggleGroup(const std::vector<Identity>& ids){
    bool release=false;
    for(auto& id:ids)if(records.count(id.handle)&&records.at(id.handle).state.id==id){release=true;break;}
    for(auto& id:ids){
        if(release){
            singles.erase(id.handle);if(worldOwned)exemptions[id.handle]=id;
            auto r=records.find(id.handle);if(r!=records.end()&&r->second.state.id==id)r->second.restoring=true;
        }else{
            exemptions.erase(id.handle);singles[id.handle]=id;enqueue(id);
        }
    }
    host.event(release?"target-release":"target-freeze",ids.empty()?0:ids.front().handle);
}
void Controller::releaseSingles(){
    pendingTargets.clear();
    singles.clear();
    for(auto& item:records)if(!worldOwned)item.second.restoring=true;
    if(!worldOwned){pending.clear();queued.clear();}
    host.event("targets-release");
}
void Controller::capture(std::size_t budget){
    while(budget--&&!pending.empty()){
        auto id=pending.front();pending.pop_front();queued.erase(id.address);
        if(!host.same(id)||!desired(id))continue;
        Snapshot s;s.id=id;s.options=options;
        if(!host.snapshot(id,s)){host.event("snapshot-rejected",id.handle);continue;}
        if(!finite(s.position)||!finite(s.velocity)||!finite(s.angular)){host.event("nonfinite-snapshot",id.handle);continue;}
        // The undo record exists before the first mutation, including partial freeze failure.
        auto result=records.emplace(id.handle,Record{s,false});
        if(!result.second)continue;
        if(!host.freeze(result.first->second.state)){result.first->second.restoring=true;host.event("freeze-failed",id.handle);}
    }
}
void Controller::drain(std::size_t budget){
    for(auto it=records.begin();it!=records.end()&&budget;){
        if(!it->second.restoring){++it;continue;}
        --budget;auto& s=it->second.state;
        if(host.same(s.id)){
            host.restore(s,settling);
            if(settling&&s.momentumFrames&&!s.wasFrozen)momentum[s.id.handle]=s;
        }
        else host.event("identity-lost",s.id.handle);
        it=records.erase(it);
    }
    if(state==Phase::Restoring)finishWorld();
}
void Controller::processMomentum(){
    if(momentum.empty())return;
    const Tick frame=host.frameNumber();
    if(haveMomentumFrame&&momentumFrame==frame)return;
    haveMomentumFrame=true;momentumFrame=frame;
    for(auto it=momentum.begin();it!=momentum.end();){
        auto& s=it->second;
        // Handle reuse, refreezing and a new seat/teleport owner cancel replay.
        bool finished=records.count(it->first)||!host.same(s.id)||!host.reapplyMomentum(s);
        if(!finished){--s.momentumFrames;finished=s.momentumFrames==0;}
        if(finished)it=momentum.erase(it);else ++it;
    }
}
void Controller::releaseVehicleGroup(int handle,bool entering){
    for(const auto& id:host.group(handle)){
        auto single=singles.find(id.handle);
        if(!entering&&single!=singles.end()&&single->second==id)continue;
        if(entering)singles.erase(id.handle);
        auto r=records.find(id.handle);
        if(r==records.end()||!(r->second.state.id==id))continue;
        auto& snapshot=r->second.state;
        if(host.same(id)){
            host.restore(snapshot,settling);
            if(settling&&snapshot.momentumFrames&&!snapshot.wasFrozen)momentum[id.handle]=snapshot;
        }
        records.erase(r);
    }
}
void Controller::refresh(Tick now){
    if(worldOwned&&requested)for(auto& id:host.entities())enqueue(id);
    for(auto& item:singles)enqueue(item.second);
    if(worldOwned&&requested&&options.durationSeconds&&static_cast<Tick>(now-began)>=options.durationSeconds*1000u)releaseWorld(true);
}
void Controller::tick(Tick now,std::size_t captureBudget,std::size_t maintainBudget){
    if(haveClock&&worldOwned)paused+=static_cast<Tick>(now-previous);
    previous=now;haveClock=true;
    auto c=host.context();
    bool identityChanged=havePlayer&&playerAddress!=c.playerAddress;
    if(!c.safe||identityChanged){clear(identityChanged?"player-changed":"unsafe-session",false);havePlayer=false;return;}
    playerAddress=c.playerAddress;playerHandle=c.player;havePlayer=true;
    if(c.blocked&&(worldOwned||requested||!records.empty()||!momentum.empty())){clear("conflicting-feature",true);return;}
    if(!pendingTargets.empty()){
        auto p=host.probe();
        if(p!=Probe::Pending){
            auto ids=std::move(pendingTargets);pendingTargets.clear();
            if(p==Probe::Ready){
                bool valid=true;for(auto& id:ids)valid=host.same(id)&&valid;
                if(valid)toggleGroup(ids);
            }else host.event("unsupported-reader");
        }
    }
    if(state==Phase::Preparing&&requested&&!worldOwned){
        auto p=host.probe();
        if(p==Probe::Unsupported){requested=false;state=Phase::Idle;host.event("unsupported-reader");return;}
        if(p==Probe::Pending)return;
        worldOwned=true;began=now;host.environment(true,options);host.event("world-freeze");
    }
    if(state!=Phase::Restoring)refresh(now);
    // Entry starts before a stable seat exists. Thaw the complete vehicle,
    // occupant and trailer group now, independent of bulk restoration budgets.
    if(c.enteringVehicle)releaseVehicleGroup(c.enteringVehicle,true);
    if(c.vehicle&&!options.freezePlayerVehicle)releaseVehicleGroup(c.vehicle,false);
    if(state!=Phase::Restoring)capture(captureBudget);
    if(state==Phase::Preparing&&worldOwned&&pending.empty())state=Phase::Frozen;
    // Ped movement overrides last only one frame. Production visits EVERY
    // tracked entity each tick; explicit smaller budgets are test-only seams.
    if(!records.empty()){
        auto it=records.begin();std::advance(it,static_cast<std::ptrdiff_t>(cursor%records.size()));
        std::size_t count=std::min(maintainBudget,records.size());
        while(count--){
            auto current=it++;if(it==records.end())it=records.begin();
            auto& r=current->second;
            if(!r.restoring){
                if(!host.same(r.state.id)||!desired(r.state.id))r.restoring=true;
                else host.maintain(r.state);
            }
            ++cursor;
        }
    }
    processMomentum();
    drain(captureBudget);
}
void Controller::clear(const char* reason,bool settle){
    pending.clear();queued.clear();singles.clear();exemptions.clear();pendingTargets.clear();momentum.clear();
    for(auto& item:records)if(host.same(item.second.state.id))host.restore(item.second.state,settle);
    records.clear();
    if(worldOwned)host.environment(false,options);
    worldOwned=false;requested=false;state=Phase::Idle;cursor=0;settling=true;haveMomentumFrame=false;
    host.event(reason);
}
void Controller::clear(const char* reason,bool settle,Tick real){
    if(haveClock&&worldOwned)paused+=static_cast<Tick>(real-previous);
    previous=real;haveClock=true;clear(reason,settle);
}
}
