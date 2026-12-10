#pragma once
// Independent ENT implementation of the published ZaWarudo 1.3 behavior.
// No original ZaWarudo or CHRONO implementation is incorporated.
#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <vector>

namespace time_stop {
using Tick = std::uint32_t;
struct Vec { float x=0, y=0, z=0; };
bool finite(Vec v);
float lengthSquared(Vec v);
enum class Kind { Ped=1, Vehicle=2, Object=3, Projectile=4 };
enum class Probe { Pending, Ready, Unsupported };
enum class Phase { Idle, Preparing, Frozen, Restoring };
struct Identity {
    int handle=0;
    std::uint32_t model=0;
    std::uintptr_t address=0;
    Kind kind=Kind::Object;
    bool playerOwned=false;
    bool operator==(const Identity& other) const;
};
struct Settings {
    bool freezeAnimations=true, delayedDamage=true, freezePlayerVehicle=false;
    bool freezePlayerThrownItems=false, excludeGroupMembers=false;
    bool effects=true, sounds=true, showText=true;
    unsigned durationSeconds=0, cooldownSeconds=0;
    float damageScale=1.0f, effectStrength=0.3f, volume=0.8f;
};
struct Snapshot {
    Identity id;
    Vec position{}, velocity{}, angular{};
    std::array<float,4> quaternion{{0,0,0,1}};
    bool wasFrozen=false, canRagdoll=false, animationFlag=false, blockingEvents=false, noCriticalHits=false, keepTasks=false;
    bool pedWasInVehicle=false, positionOwned=false;
    unsigned maintainedFrames=0;
    bool pedAlive=false, vehicleTrain=false, vehicleHeli=false;
    int health=0, maxHealth=0, armour=0;
    float engineHealth=0, bodyHealth=0, tankHealth=0, rotorSpeed=0;
    float engineBuffer=0,bodyBuffer=0,tankBuffer=0;
    double engineDamage=0,bodyDamage=0,tankDamage=0;
    bool vehicleDamageOwned=false;
    bool rotorKnown=false;
    bool animationsOwned=false, damageOwned=false;
    bool bufferExhausted=false;
    int bufferHealth=0, bufferMaxHealth=0;
    double damage=0;
    Vec impactVelocity{}, impactAngular{};
    bool impactObserved=false;
    Vec resumeVelocity{},resumeAngular{};
    unsigned momentumFrames=0;
    bool resumeRagdoll=false;
    bool projectileRegistered=false,projectileLocked=false,collisionProofOwned=false,originalCollisionProof=false;
    Tick projectileFirstSeen=0;
    Settings options;
};
struct Context {
    bool safe=false, blocked=false;
    std::uintptr_t playerAddress=0;
    int player=0, vehicle=0;
    int enteringVehicle=0;
};
// Both production natives and the deterministic test world implement this seam.
class Host {
public:
    virtual ~Host()=default;
    virtual Context context()=0;
    virtual Probe probe()=0;
    virtual void beginProbeAttempt(){}
    virtual Tick frameNumber()const{return 0;}
    virtual std::vector<Identity> entities()=0;
    virtual std::vector<Identity> group(int handle)=0;
    virtual bool eligible(const Identity&,const Settings&,bool world)=0;
    virtual bool same(const Identity&)=0;
    virtual bool snapshot(const Identity&,Snapshot&)=0;
    virtual bool freeze(Snapshot&)=0;
    virtual void maintain(Snapshot&)=0;
    virtual void restore(Snapshot&,bool settle)=0;
    virtual bool reapplyMomentum(Snapshot&){return false;}
    virtual void environment(bool active,const Settings&)=0;
    virtual void event(const char* reason,int handle=0)=0;
};
class Controller {
    struct Record { Snapshot state; bool restoring=false; };
    Host& host;
    Settings options;
    Phase state=Phase::Idle;
    bool requested=false, worldOwned=false, settling=true;
    bool haveClock=false, havePlayer=false;
    std::uintptr_t playerAddress=0;
    int playerHandle=0;
    Tick previous=0, paused=0, began=0, ended=0;
    bool haveEnded=false;
    bool haveMomentumFrame=false;
    Tick momentumFrame=0;
    std::map<int,Record> records;
    std::map<int,Snapshot> momentum;
    std::map<int,Identity> singles, exemptions;
    std::vector<Identity> pendingTargets;
    std::deque<Identity> pending;
    std::set<std::uintptr_t> queued;
    std::size_t cursor=0;
    void enqueue(const Identity&);
    bool desired(const Identity&);
    void releaseWorld(bool settle);
    void finishWorld();
    void capture(std::size_t budget);
    void refresh(Tick now);
    void drain(std::size_t budget);
    void processMomentum();
    void releaseVehicleGroup(int handle,bool entering);
    void toggleGroup(const std::vector<Identity>&);
public:
    static constexpr std::size_t MaxEntities=32768;
    explicit Controller(Host& h):host(h){}
    Controller(const Controller&)=delete;
    Controller& operator=(const Controller&)=delete;
    Phase phase()const{return state;}
    bool worldActive()const{return worldOwned;}
    bool worldRequested()const{return requested;}
    bool busy()const{return state==Phase::Preparing||state==Phase::Restoring;}
    std::size_t count()const{return records.size();}
    std::size_t pendingCount()const{return pending.size();}
    Tick logicalClock(Tick real)const;
    bool frozen(int handle)const{auto r=records.find(handle);return r!=records.end()&&(!r->second.state.projectileRegistered||r->second.state.projectileLocked);}
    const Settings& settings()const{return options;}
    bool configure(const Settings&);
    void requestWorld(bool enabled,Tick now);
    void toggleTarget(int handle,Tick now);
    void releaseSingles();
    void tick(Tick now,std::size_t captureBudget=MaxEntities,std::size_t maintainBudget=MaxEntities);
    void clear(const char* reason,bool settle=true);
    void clear(const char* reason,bool settle,Tick now);
};
// Physical key edge state; opening menus/focus/device changes requires release.
struct KeyLatch {
    bool armed=false;
    bool sample(bool held,bool allowed,bool reset=false){
        if(!allowed||reset){armed=false;return false;}
        if(!held){armed=true;return false;}
        if(!armed)return false;
        armed=false;return true;
    }
};
}
