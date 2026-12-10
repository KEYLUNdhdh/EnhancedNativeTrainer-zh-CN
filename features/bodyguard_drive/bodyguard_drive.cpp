// ENT single-player bodyguard driving. Generated from features/bodyguard_drive/.
#include "bodyguard_drive.h"
#include "bodyguard_drive_policy.h"
#include "bodyguard_drive_points.h"
#include "time_stop.h"
#include "bodyguards.h"
#include "vehicle_seats.h"
#include "drive_to_marker.h"
#include "../io/translation.h"
#include "../debug/debuglog.h"
#include <algorithm>
#include <cmath>
#include <sstream>

extern std::vector<Ped> spawnedENTBodyguards;
extern bool stop_b;
extern bool featureAddRemoveWeapon;
extern bool requireRefreshOfBodyguardMainMenu;

namespace {
using namespace bodyguard_drive;
enum class Mode { Destination, Wander, Tour };
enum class Phase { Idle, Resolving, Driving, Stopping };
enum class RoadResult { Ready, Loading, NoRoad, Ambiguous };
// Native flags: no off-road, wrong-way, chase, reverse or force-straight-line.
constexpr int DailyStyle = 1 | 2 | 4 | 8 | 16 | 32 | 128 | 524288;
constexpr int StopForCars=1, StopAtLights=128, SwerveCars=4, SteerStationaryCars=8;
constexpr int StringPullingAtJunctions=33554432;
constexpr int CombatStyle = (DailyStyle & ~StopAtLights) | StringPullingAtJunctions;
constexpr int BreakthroughStyle = CombatStyle & ~(StopForCars | SwerveCars | SteerStationaryCars);
constexpr int ConfigFlags[] = {12, 17, 184, 251};
constexpr float ArrivalRadius = 18.0f;
constexpr float PassRadius = 80.0f;
constexpr float HeightTolerance = 5.0f;

struct Guard {
    Ped ped = 0;
    Hash model = 0;
    int seat = -1;
    bool saved[4]{};
    bool flagsOwned = false;
    bool shotOwned = false;
    bool shotIncompatible = false;
    bool shotSeen = false;
    bool waitNextCombat = false;
    bool shotConflict = false;
    int shotFailures = 0;
    Tick shotCooldownAt = 0;
    Ped target = 0;
    Tick shotAt = 0;
    bool fireObserved = false;
};
struct NextLeg {
    Tick requestedAt = 0;
    bool planned = false;
    bool ready = false;
    Tour tour;
    Vector3 seed{};
    Vector3 target{};
};
enum class Escape { None, Breakthrough, Detour, Suppressed };
struct EscapeContext {
    Escape state=Escape::None;
    bool anchored=false, blocked=false, resolving=false;
    Vector3 anchor{}, blockedPosition{}, progressPosition{}, temporaryTarget{};
    int breakthroughs=0, detours=0, nodeId=0;
    std::vector<int> triedNodes;
    Tick blockedAt=0, startedAt=0, progressAt=0;
};
struct Session {
    Phase phase = Phase::Idle;
    Mode mode = Mode::Destination;
    Ped player = 0;
    Guard driver;
    Vehicle vehicle = 0;
    Hash vehicleModel = 0;
    Vector3 seed{};
    Vector3 target{};
    bool knownHeight = false;
    bool navigationOwned = false;
    bool combat = false;
    Risk risk;
    bool attributesOwned=false;
    bool attributesAggressive=false;
    int requestedStyle=-1, appliedStyle=-1;
    unsigned appliedStyleGeneration=0;
    bool probeFault=false;
    Ped verifiedThreat=0;
    Hash actualTask=0;
    unsigned taskGeneration=0;
    EscapeContext escape;
    TaskWatch detourWatch;
    bool arrivalStop = false;
    float speed = 40.0f;
    Tick checked = 0;
    Tick phaseAt = 0;
    Tick progressAt = 0;
    Vector3 progressPosition{};
    float bestDistance = 0;
    int stoppedSamples = 0;
    int roadMisses = 0;
    TaskWatch watch;
    Tour tour;
    NextLeg next;
    std::vector<Guard> passengers;
};
Session session;
// Engine-query ownership outlives a route, region and even a driving session.
// A pending handle is never replaced until the native returns 0 or 2.
struct ProbeManager {
    int handle=0;
    Tick started=0, polled=0, hitAt=0;
    Vector3 position{};
    std::uint64_t owner=0, epoch=0;
    bool hit=false, evidence=false;
};
ProbeManager probe;
std::uint64_t sessionSerial=0, probeEpoch=0;
void invalidateProbeEvidence() { ++probeEpoch;probe.evidence=false;probe.hit=false; }
Mode selected = Mode::Destination;
bool selectionInitialized = false;
bool confirmLatched = false;

Hash navigationHash() { return session.actualTask; }
Tick now() { return time_stop_logical_clock(static_cast<Tick>(MISC::GET_GAME_TIMER())); }
bool live(Ped p) { return p && ENTITY::DOES_ENTITY_EXIST(p) && !PED::IS_PED_DEAD_OR_DYING(p, true); }
bool registered(Ped p) {
    return std::find(spawnedENTBodyguards.begin(), spawnedENTBodyguards.end(), p) != spawnedENTBodyguards.end();
}
bool sameGuard(const Guard& g) {
    return registered(g.ped) && live(g.ped) && ENTITY::GET_ENTITY_MODEL(g.ped) == g.model;
}
bool sameVehicle() {
    return session.vehicle && ENTITY::DOES_ENTITY_EXIST(session.vehicle) &&
        ENTITY::GET_ENTITY_MODEL(session.vehicle) == session.vehicleModel;
}
bool inSeat(const Guard& g) {
    return sameGuard(g) && sameVehicle() &&
        PED::IS_PED_SITTING_IN_VEHICLE(g.ped, session.vehicle) &&
        VEHICLE::GET_PED_IN_VEHICLE_SEAT(session.vehicle, g.seat, FALSE) == g.ped;
}
bool ownsDriver() {
    return session.driver.ped != PLAYER::PLAYER_PED_ID() && inSeat(session.driver) &&
        VEHICLE::IS_VEHICLE_DRIVEABLE(session.vehicle, FALSE);
}
bool validSession() {
    return !stop_b && ownsDriver() && session.player == PLAYER::PLAYER_PED_ID() && live(session.player) &&
        (PED::IS_PED_SITTING_IN_VEHICLE(session.player, session.vehicle) ||
         vehicle_seat_change_keeps_passenger(session.player, session.vehicle));
}
float horizontal(const Vector3& a, const Vector3& b) {
    const float x = a.x-b.x, y = a.y-b.y;
    return std::sqrt(x*x+y*y);
}
bool finite(const Vector3& p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z) &&
        std::fabs(p.x) < 10000 && std::fabs(p.y) < 10000 && std::fabs(p.z) < 2000;
}
bool atTarget(const Vector3& position, float radius) {
    return horizontal(position, session.target) <= radius &&
        std::fabs(position.z-session.target.z) <= HeightTolerance;
}
void logEvent(const char* event) {
    std::ostringstream out;
    out << "[bodyguard-drive] t=" << now() << " event=" << event
        << " mode=" << static_cast<int>(session.mode) << " driver=" << session.driver.ped
        << " vehicle=" << session.vehicle << " round=" << session.tour.round
        << " visited=" << session.tour.visited << " retry=" << session.watch.retries
        << " native_task=" << session.actualTask << " generation=" << session.taskGeneration
        << " desired_style=" << session.requestedStyle << " issued_style=" << session.appliedStyle << " escape=" << static_cast<int>(session.escape.state)
        << " breakthrough=" << session.escape.breakthroughs << " detour=" << session.escape.detours
        << " node=" << session.escape.nodeId << " anchor=" << session.escape.anchor.x << ',' << session.escape.anchor.y
        << " temporary=" << session.escape.temporaryTarget.x << ',' << session.escape.temporaryTarget.y;
    if (session.tour.region >= 0) {
        const auto& p = TourPoints[session.tour.region][session.tour.point];
        out << " region=" << p.region << " point=" << p.id;
    }
    out << " target=" << session.target.x << ',' << session.target.y << ',' << session.target.z
        << " seed=" << session.seed.x << ',' << session.seed.y << ',' << session.seed.z;
    write_text_to_log_file(out.str());
}
void refresh() { requireRefreshOfBodyguardMainMenu = true; }
std::string modeName(Mode mode) {
    switch (mode) {
    case Mode::Destination: return tr("BodyguardDrive.Destination", "To Destination");
    case Mode::Wander: return tr("BodyguardDrive.Wander", "Free Cruise");
    default: return tr("BodyguardDrive.Tour", "Map Tour");
    }
}
bool waypoint(Vector3& result) {
    if (!HUD::IS_WAYPOINT_ACTIVE()) return false;
    Blip b = HUD::GET_FIRST_BLIP_INFO_ID(HUD::GET_WAYPOINT_BLIP_ENUM_ID());
    if (!HUD::DOES_BLIP_EXIST(b) || HUD::GET_BLIP_INFO_ID_TYPE(b) != 4) return false;
    result = HUD::GET_BLIP_INFO_ID_COORD(b);
    return finite(result);
}
bool actualCombat() {
    auto fighting=[](Ped p) {
        if (!live(p)) return false;
        Ped target=static_cast<Ped>(PED::GET_PED_TARGET_FROM_COMBAT_PED(p,0));
        return target && ENTITY::DOES_ENTITY_EXIST(target) && ENTITY::IS_ENTITY_A_PED(target) &&
            PED::IS_PED_IN_COMBAT(p,target);
    };
    if (fighting(session.player)) return true;
    for (Ped p : spawnedENTBodyguards) if (fighting(p)) return true;
    return false;
}
Ped findThreat();
void updateRisk() {
    session.verifiedThreat=findThreat();
    bool wanted=PLAYER::GET_PLAYER_WANTED_LEVEL(PLAYER::PLAYER_ID())>0;
    bool fighting=actualCombat() || session.verifiedThreat!=0;
    bool before=session.risk.aggressive;
    session.risk.update(now(),wanted || fighting);
    if (before!=session.risk.aggressive) {
        invalidateProbeEvidence();
        logEvent(session.risk.aggressive ? (wanted ? "risk-enter-wanted" : "risk-enter-combat") : "risk-exit-10sec");
    }
}
int desiredStyle() {
    if (!session.risk.aggressive) return DailyStyle;
    return session.escape.state==Escape::Breakthrough ? BreakthroughStyle : CombatStyle;
}
bool activeTask(Ped p, Hash hash);
void applyDrivingProperties() {
    if (!ownsDriver() || !session.navigationOwned) return;
    session.requestedStyle=desiredStyle();
    if (!session.attributesOwned || session.attributesAggressive!=session.risk.aggressive) {
        PED::SET_DRIVER_ABILITY(session.driver.ped,1.0f);
        PED::SET_DRIVER_AGGRESSIVENESS(session.driver.ped,session.risk.aggressive ? 1.0f : 0.1f);
        session.attributesOwned=true;
        session.attributesAggressive=session.risk.aggressive;
    }
    if (!activeTask(session.driver.ped,navigationHash())) {
        session.appliedStyle=-1;session.appliedStyleGeneration=0;
        return; // leave a pending style; do not rewrite the ped every tick
    }
    if (session.appliedStyle!=session.requestedStyle || session.appliedStyleGeneration!=session.taskGeneration) {
        TASK::SET_DRIVE_TASK_DRIVING_STYLE(session.driver.ped,session.requestedStyle);
        // Native is void: this records dispatch, not engine acknowledgement.
        session.appliedStyle=session.requestedStyle;
        session.appliedStyleGeneration=session.taskGeneration;
    }
}
void acquireFlags(Guard& g) {
    if (g.flagsOwned || !inSeat(g)) return;
    for (int i=0; i<4; ++i) {
        g.saved[i] = PED::GET_PED_CONFIG_FLAG(g.ped, ConfigFlags[i], TRUE) != 0;
        if (!g.saved[i]) PED::SET_PED_CONFIG_FLAG(g.ped, ConfigFlags[i], TRUE);
    }
    g.flagsOwned = true;
}
void restoreFlags(Guard& g) {
    if (g.flagsOwned && sameGuard(g)) {
        for (int i=0; i<4; ++i) {
            // Do not overwrite a setting another feature has already changed.
            if (!g.saved[i] && PED::GET_PED_CONFIG_FLAG(g.ped, ConfigFlags[i], TRUE))
                PED::SET_PED_CONFIG_FLAG(g.ped, ConfigFlags[i], FALSE);
        }
    }
    g.flagsOwned = false;
}
bool activeTask(Ped p, Hash hash) {
    int state = TASK::GET_SCRIPT_TASK_STATUS(p, hash);
    return state == 0 || state == 1 || state == 2;
}
void clearShot(Guard& g) {
    if (g.shotOwned && inSeat(g)) {
        if (g.seat == -1) {
            // This removes only our under-driving task, never navigation.
            if (TASK::IS_DRIVEBY_TASK_UNDERNEATH_DRIVING_TASK(g.ped))
                TASK::CLEAR_DRIVEBY_TASK_UNDERNEATH_DRIVING_TASK(g.ped);
        } else if (activeTask(g.ped, DriveByTask)) {
            // Passenger shots are primary tasks. Clear only the task we issued,
            // while its exact guard, car, seat and script task still match.
            TASK::CLEAR_PED_TASKS(g.ped);
        }
    }
    g.shotOwned = false;
    g.target = 0;
    g.fireObserved = false;
    g.shotSeen = false;
}
void release() {
    invalidateProbeEvidence(); // pending engine handle remains available for draining
    if (session.attributesOwned && sameGuard(session.driver) && session.driver.ped!=PLAYER::PLAYER_PED_ID()) {
        // User-approved deterministic fallback; the fixed SDK has no getters.
        PED::SET_DRIVER_ABILITY(session.driver.ped,0.9f);
        PED::SET_DRIVER_AGGRESSIVENESS(session.driver.ped,0.1f);
    }
    clearShot(session.driver);
    restoreFlags(session.driver);
    for (auto& g : session.passengers) { clearShot(g); restoreFlags(g); }
    session = Session{};
    refresh();
}
void stopMission() {
    if (ownsDriver() && session.navigationOwned) {
        // Replace navigation once with the native Stop mission. A temporary
        // brake alone would let the old route resume after its timeout.
        TASK::TASK_VEHICLE_MISSION(session.driver.ped, session.vehicle, 0, 5,
            0.0f, DailyStyle, -1.0f, -1.0f, FALSE);
    }
    session.navigationOwned = false;
}
void beginStop(bool arrival) {
    if (session.phase == Phase::Idle || session.phase == Phase::Stopping) return;
    if (!session.navigationOwned) { logEvent("cancel-resolving"); release(); return; }
    invalidateProbeEvidence();
    session.phase = Phase::Stopping; // no recovery is possible from here
    session.phaseAt = now();
    session.arrivalStop = arrival;
    clearShot(session.driver);
    for (auto& g : session.passengers) clearShot(g);
    stopMission();
    logEvent(arrival ? "arrival-braking" : "manual-braking");
    refresh();
}
void finishWithError(const std::string& message, const char* reason) {
    logEvent(reason);
    beginStop(false);
    set_status_text(message);
}

void requestRoad(const Vector3& seed) {
    PATH::REQUEST_PATH_NODES_IN_AREA_THIS_FRAME(seed.x-300, seed.y-300, seed.x+300, seed.y+300);
    STREAMING::REQUEST_COLLISION_AT_COORD(seed.x, seed.y, seed.z);
}
RoadResult resolveRoad(const Vector3& seed, bool knownHeight, Vector3& road) {
    if (!PATH::ARE_NODES_LOADED_FOR_AREA(seed.x-300,seed.y-300,seed.x+300,seed.y+300))
        return RoadResult::Loading;
    Vector3 roadProbe = seed;
    float ground = 0;
    // Never consume the out parameter unless the native succeeds. A waypoint's
    // usual zero Z carries no elevation information; do not treat it as sea level.
    if (!knownHeight && MISC::GET_GROUND_Z_FOR_3D_COORD(seed.x,seed.y,1000,&ground,FALSE,FALSE)) {
        roadProbe.z = ground;
        knownHeight = std::isfinite(ground);
    }
    bool found = false, ambiguous = false;
    float best = 1000000;
    for (int n=1; n<=12; ++n) {
        int id = PATH::GET_NTH_CLOSEST_VEHICLE_NODE_ID(roadProbe.x,roadProbe.y,roadProbe.z,n,1,3.0f,5.0f);
        if (!PATH::IS_VEHICLE_NODE_ID_VALID(id) || !PATH::GET_VEHICLE_NODE_IS_GPS_ALLOWED(id) ||
            PATH::GET_VEHICLE_NODE_IS_SWITCHED_OFF(id)) continue;
        Vector3 p{};
        PATH::GET_VEHICLE_NODE_POSITION(id, &p);
        int density=0, flags=0;
        if (!finite(p) || horizontal(p, seed) > 250 ||
            !PATH::GET_VEHICLE_NODE_PROPERTIES(p.x,p.y,p.z,&density,&flags)) continue;
        // Off-road, switched off, tunnels/interiors, dead ends, water.
        if (flags & (1 | 8 | 16 | 32 | 1024)) continue;
        if (knownHeight && std::fabs(p.z-roadProbe.z) > 15.0f) continue;
        float score = horizontal(p, seed) + (knownHeight ? 3*std::fabs(p.z-roadProbe.z) : 0);
        if (!knownHeight && found && std::fabs(score-best) < 30 && std::fabs(p.z-road.z) > HeightTolerance)
            ambiguous = true;
        if (score < best) { best = score; road = p; found = true; }
    }
    if (ambiguous) return RoadResult::Ambiguous;
    return found ? RoadResult::Ready : RoadResult::NoRoad;
}
bool onTourRoad(const Vector3& pos) {
    if (!PATH::IS_POINT_ON_ROAD(pos.x,pos.y,pos.z,session.vehicle)) return false;
    Vector3 road{};
    if (resolveRoad(pos,true,road)!=RoadResult::Ready) return false;
    return horizontal(pos,road)<=12.0f && std::fabs(pos.z-road.z)<=3.0f;
}
void setTourSeed() {
    if(session.escape.state==Escape::Breakthrough) session.escape.state=Escape::None;
    session.escape.blocked=false;invalidateProbeEvidence();
    applyDrivingProperties();
    session.next = NextLeg{};
    const auto& p = TourPoints[session.tour.region][session.tour.point];
    session.seed = {};
    session.seed.x = p.x; session.seed.y = p.y; session.seed.z = p.z;
    session.knownHeight = true;
    session.phase = Phase::Resolving;
    session.phaseAt = now();
    session.roadMisses = 0;
    session.watch = TaskWatch{};
    logEvent("resolve-tour-seed");
}
bool selectRegion(Tour& tour, const Vector3& pos) {
    std::vector<std::pair<float,int>> candidates;
    for (int r=0; r<RegionCount; ++r) if (tour.eligible(r)) {
        Vector3 p{};
        p.x = TourPoints[r][0].x; p.y = TourPoints[r][0].y;
        candidates.push_back({horizontal(pos,p),r});
    }
    if (candidates.empty()) {
        if (!tour.retryDeferred()) return false;
        return selectRegion(tour,pos);
    }
    if (candidates.size() > 1) {
        candidates.erase(std::remove_if(candidates.begin(),candidates.end(),[&tour](const std::pair<float,int>& p) {
            return p.second == tour.lastRegion;
        }),candidates.end());
    }
    std::sort(candidates.begin(),candidates.end());
    int count = static_cast<int>(candidates.size());
    if (count > 3) count = 3;
    int i = MISC::GET_RANDOM_INT_IN_RANGE(0,count);
    tour.select(candidates[i].second,static_cast<unsigned>(MISC::GET_RANDOM_INT_IN_RANGE(0,2)));
    return true;
}
bool chooseRegion() {
    int pass=session.tour.pass;
    if (!selectRegion(session.tour,ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE))) return false;
    if (pass!=session.tour.pass) logEvent("retry-deferred-regions");
    setTourSeed();
    return true;
}
void prepareNextLeg(const Vector3& pos) {
    if (horizontal(pos,session.target)>800) return;
    if (!session.next.planned) {
        // Planning on a copy cannot credit an area before the car passes it.
        Tour planned=session.tour;
        planned.arrive();
        if (!selectRegion(planned,pos)) return;
        session.next.planned=true;
        session.next.requestedAt=now();
        session.next.tour=planned;
        const auto& p=TourPoints[planned.region][planned.point];
        session.next.seed.x=p.x;session.next.seed.y=p.y;session.next.seed.z=p.z;
    }
    if (!session.next.ready && elapsed(now(),session.next.requestedAt)<ResolveTimeout) {
        requestRoad(session.next.seed);
        session.next.ready=resolveRoad(session.next.seed,true,session.next.target)==RoadResult::Ready;
    }
}
void failedLeg(const char* reason) {
    logEvent(reason);
    clearShot(session.driver);
    if (session.mode == Mode::Tour) {
        if (session.tour.alternate()) { setTourSeed(); return; }
        logEvent("defer-region-unvisited");
        if (chooseRegion()) return;
        finishWithError(tr("BodyguardDrive.NoRoutes", "No usable tour routes remain. Check the driving log."),"tour-exhausted");
    } else {
        finishWithError(tr("BodyguardDrive.Interrupted", "Driving could not be restored. Stopping."),"recovery-exhausted");
    }
}
bool issueDrive(bool newLeg, bool temporary=false) {
    if (!validSession()) return false;
    invalidateProbeEvidence();
    // Deliberate navigation replacement owns removal of its attached shot.
    // Do not classify that replacement as a P09 engine incompatibility.
    if (session.driver.shotOwned) {
        clearShot(session.driver);
        session.driver.shotConflict=false;
    }
    if (newLeg && session.escape.state==Escape::Breakthrough) session.escape.state=Escape::None;
    acquireFlags(session.driver);
    updateRisk();
    int style = desiredStyle();
    session.actualTask=!temporary && session.mode==Mode::Wander ? WanderTask : LongRangeTask;
    ++session.taskGeneration;
    const Vector3& goal=temporary ? session.escape.temporaryTarget : session.target;
    if (session.actualTask == WanderTask)
        TASK::TASK_VEHICLE_DRIVE_WANDER(session.driver.ped,session.vehicle,session.speed,style);
    else
        TASK::TASK_VEHICLE_DRIVE_TO_COORD_LONGRANGE(session.driver.ped,session.vehicle,
            goal.x,goal.y,goal.z,session.speed,style,8.0f);
    session.navigationOwned = true;
    applyDrivingProperties();
    session.phase = Phase::Driving;
    if (temporary) session.detourWatch.sent(now());
    else session.watch.sent(now());
    if (newLeg) {
        session.watch.retries = 0;
        session.progressAt = now();
        session.progressPosition = ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE);
        session.bestDistance = horizontal(session.progressPosition,session.target);
    }
    logEvent(newLeg ? "drive-new-leg" : "restore-same-leg");
    return true;
}
// Poll once per maintenance interval even while idle/stopping/resolving.
// Timeout prevents new probes for the owning session, but cannot cancel an
// engine query. Keep draining that single handle; never reuse late evidence.
void pollProbe() {
    if (!probe.handle || elapsed(now(),probe.polled)<CheckInterval) return;
    probe.polled=now();
    bool ownerActive=probe.owner==sessionSerial && session.phase!=Phase::Idle;
    if (elapsed(now(),probe.started)>=2000 && ownerActive) session.probeFault=true;
    BOOL hit=FALSE;Vector3 end{},normal{};Entity entity=0;
    int result=SHAPETEST::GET_SHAPE_TEST_RESULT(probe.handle,&hit,&end,&normal,&entity);
    if (result!=0 && result!=2) return;
    probe.handle=0; // only the engine's terminal states release ownership
    probe.evidence=false;
    if (result!=2 || !ownerActive || probe.epoch!=probeEpoch || session.probeFault ||
        session.phase!=Phase::Driving || !validSession() || !session.risk.aggressive) return;
    Vector3 pos=ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE);
    probe.evidence=elapsed(now(),probe.started)<2000 && horizontal(pos,probe.position)<3;
    probe.hit=hit && entity!=session.vehicle && entity!=session.player && entity!=session.driver.ped &&
        (!entity || ENTITY::DOES_ENTITY_EXIST(entity)) && std::fabs(normal.z)<0.7f;
    probe.hitAt=now();
}
int frontObstacle(const Vector3& pos) {
    if (session.probeFault) return -1;
    if (!probe.handle) {
        Vector3 forward=ENTITY::GET_ENTITY_FORWARD_VECTOR(session.vehicle),lo{},hi{};
        MISC::GET_MODEL_DIMENSIONS(session.vehicleModel,&lo,&hi);
        float start=hi.y+0.8f;
        probe.handle=SHAPETEST::START_SHAPE_TEST_CAPSULE(pos.x+forward.x*start,pos.y+forward.y*start,pos.z+0.6f,
            pos.x+forward.x*(start+8),pos.y+forward.y*(start+8),pos.z+0.6f,0.75f,1|2|16,session.vehicle,7);
        probe.started=now();probe.polled=now();probe.position=pos;
        probe.owner=sessionSerial;probe.epoch=probeEpoch;
    }
    return probe.evidence && elapsed(now(),probe.hitAt)<=800 ? (probe.hit ? 1 : 0) : -1;
}
void returnToMain(bool suppress) {
    auto& e=session.escape;
    e.state=suppress ? Escape::Suppressed : Escape::None;
    e.resolving=false;e.blocked=false;invalidateProbeEvidence();
    issueDrive(false);
    // Keep the original leg's retry budget; rebase only its progress clock.
    session.progressAt=now();session.progressPosition=ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE);
    session.bestDistance=horizontal(session.progressPosition,session.target);
    logEvent(suppress ? "escape-suppressed-return-main" : "detour-return-main");
}
void beginDetour() {
    auto& e=session.escape;
    if (!session.risk.aggressive) { returnToMain(false); return; }
    if (e.detours>=3) { returnToMain(true); return; }
    invalidateProbeEvidence();
    ++e.detours;e.state=Escape::Detour;e.resolving=true;
    e.startedAt=now();e.progressAt=now();e.nodeId=0;
    e.progressPosition=ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE);
    session.detourWatch=TaskWatch{};
    applyDrivingProperties();logEvent("detour-resolve");
}
bool chooseDetourNode(const Vector3& pos) {
    auto& e=session.escape;
    if (!PATH::ARE_NODES_LOADED_FOR_AREA(pos.x-200,pos.y-200,pos.x+200,pos.y+200)) return false;
    // Bounded local probes: lateral/back alternatives 40..160m away. A native
    // road node is only a candidate, never proof that a route is traversable.
    constexpr float offsets[8][2]={{80,0},{-80,0},{0,80},{0,-80},{120,80},{-120,80},{120,-80},{-120,-80}};
    for (const auto& offset : offsets) for(int n=1;n<=3;++n) {
        int id=PATH::GET_NTH_CLOSEST_VEHICLE_NODE_ID(pos.x+offset[0],pos.y+offset[1],pos.z,n,1,3,5);
        if (!PATH::IS_VEHICLE_NODE_ID_VALID(id) || !PATH::GET_VEHICLE_NODE_IS_GPS_ALLOWED(id) ||
            PATH::GET_VEHICLE_NODE_IS_SWITCHED_OFF(id) ||
            std::find(e.triedNodes.begin(),e.triedNodes.end(),id)!=e.triedNodes.end()) continue;
        Vector3 point{};PATH::GET_VEHICLE_NODE_POSITION(id,&point);
        int density=0,flags=0;
        if (!finite(point) || horizontal(pos,point)<40 || horizontal(pos,point)>180 ||
            std::fabs(point.z-pos.z)>10 || !PATH::GET_VEHICLE_NODE_PROPERTIES(point.x,point.y,point.z,&density,&flags) ||
            (flags & (1|8|16|32|1024))) continue;
        e.triedNodes.push_back(id);e.nodeId=id;e.temporaryTarget=point;
        e.resolving=false;e.progressPosition=pos;e.progressAt=now();
        issueDrive(false,true);logEvent("detour-issued");return true;
    }
    return false;
}
bool escapeTick(const Vector3& pos, Tick time) {
    auto& e=session.escape;
    if (e.anchored && horizontal(pos,e.anchor)>=100 && e.state!=Escape::Detour) {
        e=EscapeContext{};invalidateProbeEvidence();applyDrivingProperties();logEvent("escape-region-reset-100m");
    }
    if (e.state==Escape::Detour) {
        if (e.resolving) {
            if (!session.risk.aggressive) { returnToMain(false);return true; }
            if (!chooseDetourNode(pos) && elapsed(time,e.startedAt)>=ResolveTimeout) {
                logEvent("detour-no-local-node");beginDetour();
            }
            return true;
        }
        if (horizontal(pos,e.temporaryTarget)<=18 && std::fabs(pos.z-e.temporaryTarget.z)<=5 && onTourRoad(pos)) {
            logEvent("detour-arrived");returnToMain(e.detours>=3);return true;
        }
        if (horizontal(pos,e.progressPosition)>=3) { e.progressPosition=pos;e.progressAt=time; }
        if (elapsed(time,e.progressAt)>=10000 || elapsed(time,e.startedAt)>=60000) {
            logEvent("detour-timeout");beginDetour();return true;
        }
        Recovery recovery=session.detourWatch.observe(time,TASK::GET_SCRIPT_TASK_STATUS(session.driver.ped,navigationHash()));
        if (recovery!=Recovery::None && session.driver.shotOwned) {
            bool incompatible=session.driver.shotConflict;clearShot(session.driver);
            if (incompatible) session.driver.shotIncompatible=true;
            else { ++session.driver.shotFailures;session.driver.shotCooldownAt=time; }
        }
        if (recovery==Recovery::Exhausted) { logEvent("detour-task-exhausted");beginDetour(); }
        else if (recovery==Recovery::Reissue) issueDrive(false,true);
        return true; // original goal, tour ledger and watchdog cannot run here
    }
    if (!session.risk.aggressive || e.state==Escape::Suppressed) {
        if (e.state==Escape::Breakthrough) { e.state=Escape::None;applyDrivingProperties();logEvent("breakthrough-calm"); }
        e.blocked=false;invalidateProbeEvidence();return false;
    }
    if (TASK::GET_SCRIPT_TASK_STATUS(session.driver.ped,navigationHash())!=1) {
        e.blocked=false; // ordinary task recovery has priority
        if(e.state==Escape::Breakthrough) {e.state=Escape::None;applyDrivingProperties();}
        return false;
    }
    int obstacle=frontObstacle(pos);
    if (e.state==Escape::Breakthrough) {
        if (obstacle==0 || horizontal(pos,e.blockedPosition)>=3) {
            e.state=Escape::None;e.blocked=false;applyDrivingProperties();logEvent("breakthrough-cleared");return false;
        }
        if (elapsed(time,e.startedAt)>=10000) {
            e.state=Escape::None;e.blocked=false;applyDrivingProperties();logEvent("breakthrough-timeout");
            if(e.breakthroughs>=3) beginDetour();else issueDrive(false);
            return true;
        }
        return false; // normal task-loss and long stall checks remain available
    }
    if (obstacle!=1) { e.blocked=false;return false; }
    if (!e.blocked || horizontal(pos,e.blockedPosition)>=3) {
        e.blocked=true;e.blockedAt=time;e.blockedPosition=pos;return false;
    }
    if (elapsed(time,e.blockedAt)<3000) return false;
    if (!e.anchored) {e.anchored=true;e.anchor=pos;}
    if (e.breakthroughs>=3) {beginDetour();return true;}
    ++e.breakthroughs;e.state=Escape::Breakthrough;e.startedAt=time;
    applyDrivingProperties();logEvent("breakthrough-enter");return true;
}

bool hostile(Ped p) {
    if (!p || !ENTITY::DOES_ENTITY_EXIST(p) || !ENTITY::IS_ENTITY_A_PED(p) || !live(p) || p == session.player || registered(p)) return false;
    if (PED::GET_PED_RELATIONSHIP_GROUP_HASH(p) == PED::GET_PED_RELATIONSHIP_GROUP_HASH(session.driver.ped) ||
        PED::IS_PED_GROUP_MEMBER(p,PLAYER::GET_PLAYER_GROUP(PLAYER::PLAYER_ID()))) return false;
    if (PED::GET_RELATIONSHIP_BETWEEN_PEDS(p,session.player) <= 2) return false;
    if (horizontal(ENTITY::GET_ENTITY_COORDS(p,TRUE),ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE)) > 100) return false;
    if (PED::IS_PED_IN_COMBAT(p,session.player)) return true;
    for (Ped g : spawnedENTBodyguards) if (live(g) && PED::IS_PED_IN_COMBAT(p,g)) return true;
    return false;
}
Ped findThreat() {
    // Only already-acquired combat targets; no world scan, aiming-at or mere
    // relationship hostility is enough to open fire on a bystander.
    Ped p = static_cast<Ped>(PED::GET_PED_TARGET_FROM_COMBAT_PED(session.player,0));
    if (hostile(p)) return p;
    for (Ped g : spawnedENTBodyguards) if (live(g)) {
        p = static_cast<Ped>(PED::GET_PED_TARGET_FROM_COMBAT_PED(g,0));
        if (hostile(p)) return p;
    }
    if (hostile(session.driver.target)) return session.driver.target;
    for (const auto& g : session.passengers) if (hostile(g.target)) return g.target;
    return 0;
}
bool armed(Ped ped) { return (!featureAddRemoveWeapon || c_armed) && WEAPON::IS_PED_ARMED(ped,4); }
void updateShot(Guard& g, Ped target) {
    if (!target) {
        clearShot(g);
        g.shotFailures=0; g.waitNextCombat=false;
        return;
    }
    if (!inSeat(g) || !armed(g.ped) || g.shotIncompatible) { clearShot(g); return; }
    // Between tour legs, only attach/update driver shooting while our previous
    // navigation is actually performing. Passengers have independent tasks.
    if (g.seat == -1 && session.phase == Phase::Resolving &&
        (!session.navigationOwned || TASK::GET_SCRIPT_TASK_STATUS(g.ped,
            navigationHash()) != 1)) {
        clearShot(g);
        return;
    }
    if (g.waitNextCombat || g.shotFailures>=3 ||
        (g.shotFailures && elapsed(now(),g.shotCooldownAt)<10000)) return;
    if (g.shotOwned) {
        if (!g.fireObserved && PED::IS_PED_SHOOTING(g.ped)) {
            // Diagnostics distinguish an issued task from a native shooting
            // observation. Human review still checks visible fire and motion.
            bool navigating=activeTask(session.driver.ped,navigationHash());
            std::ostringstream out;
            out << "[bodyguard-drive] t=" << now() << " event=fire-observed actor=" << g.ped
                << " seat=" << g.seat << " target=" << g.target << " navigation=" << navigating
                << " vehicle_speed=" << ENTITY::GET_ENTITY_SPEED(session.vehicle);
            write_text_to_log_file(out.str());
            g.fireObserved=true;
        }
        bool present = g.seat == -1 ? TASK::IS_DRIVEBY_TASK_UNDERNEATH_DRIVING_TASK(g.ped) != 0 : activeTask(g.ped,DriveByTask);
        if (present) g.shotSeen=true;
        // Strong conflict evidence: our just-issued shot is now the primary
        // task in place of the previously verified navigation task. Task loss
        // alone is not enough to attribute an interruption to shooting.
        if (g.seat == -1 && activeTask(g.ped,navigationHash()))
            g.shotConflict=false;
        if (g.seat == -1 && elapsed(now(),g.shotAt)<=5000 &&
            !activeTask(g.ped,navigationHash()) &&
            activeTask(g.ped,DriveByTask)) g.shotConflict=true;
        if (!present && elapsed(now(),g.shotAt) >= IssueInterval) {
            if (g.shotConflict) return; // navigation recovery owns this case
            bool completed=g.shotSeen;
            clearShot(g);
            if (g.seat != -1) restoreFlags(g);
            if (completed) g.waitNextCombat=true;
            else { ++g.shotFailures; g.shotCooldownAt=now(); }
            logEvent(completed ? "shot-ended-await-next-combat" : "shot-unavailable-cooldown");
            return;
        }
        if (g.target != target) {
            TASK::SET_DRIVEBY_TASK_TARGET(g.ped,target,0,0,0,0);
            g.target = target;
        }
        return;
    }
    // Do not overwrite someone else's drive-by or a passenger's scripted task.
    if (TASK::IS_DRIVEBY_TASK_UNDERNEATH_DRIVING_TASK(g.ped) || PED::IS_PED_DOING_DRIVEBY(g.ped) ||
        (g.seat != -1 && activeTask(g.ped,AnyTask))) return;
    if (g.seat == -1 && (!activeTask(g.ped,navigationHash()) ||
        elapsed(now(),session.escape.state==Escape::Detour && !session.escape.resolving ? session.detourWatch.issued : session.watch.issued) < IssueInterval)) return;
    acquireFlags(g);
    TASK::TASK_DRIVE_BY(g.ped,target,0,0,0,0,100.0f,PED::GET_PED_ACCURACY(g.ped),TRUE,
        MISC::GET_HASH_KEY("FIRING_PATTERN_BURST_FIRE_DRIVEBY"));
    g.shotOwned = true;
    g.target = target;
    g.shotAt = now();
    g.shotConflict = false;
    logEvent(g.seat == -1 ? "driver-shot-issued" : "passenger-shot-issued");
}
void combatTick() {
    Ped threat = session.verifiedThreat;
    bool combat = threat != 0;
    if (combat != session.combat) {
        session.combat = combat;
        logEvent(combat ? "combat-enter" : "combat-exit");
    }
    updateShot(session.driver,threat);
    for (auto it=session.passengers.begin(); it!=session.passengers.end();) {
        if (vehicle_seat_change_reserves(it->ped) || !inSeat(*it)) { clearShot(*it); restoreFlags(*it); it=session.passengers.erase(it); }
        else { updateShot(*it,threat); if (!threat) restoreFlags(*it); ++it; }
    }
    int seats = VEHICLE::GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS(session.vehicle);
    for (int seat=0; seat<seats; ++seat) {
        Ped p=VEHICLE::GET_PED_IN_VEHICLE_SEAT(session.vehicle,seat,FALSE);
        if (vehicle_seat_change_reserves(p)) continue;
        if (!registered(p) || !live(p) || !PED::IS_PED_HUMAN(p) || p == session.player) continue;
        if (std::any_of(session.passengers.begin(),session.passengers.end(),[p](const Guard& g){return g.ped==p;})) continue;
        Guard g;
        g.ped=p; g.model=ENTITY::GET_ENTITY_MODEL(p); g.seat=seat;
        session.passengers.push_back(g);
        updateShot(session.passengers.back(),threat);
    }
}
void start() {
    Ped player=PLAYER::PLAYER_PED_ID();
    if (!live(player) || !PED::IS_PED_SITTING_IN_ANY_VEHICLE(player)) {
        set_status_text(tr("BodyguardDrive.NotSeated", "Sit in a passenger seat first.")); return;
    }
    Vehicle vehicle=PED::GET_VEHICLE_PED_IS_IN(player,FALSE);
    if (vehicle_seat_change_in_vehicle(vehicle)) {
        set_status_text(tr("VehicleSeats.Busy", "A seat change is already in progress."));return;
    }
    Ped driver=VEHICLE::GET_PED_IN_VEHICLE_SEAT(vehicle,-1,FALSE);
    if (driver == player) { set_status_text(tr("BodyguardDrive.PlayerDriving", "You are in the driver seat.")); return; }
    if (!registered(driver)) { set_status_text(tr("BodyguardDrive.NotGuard", "The driver must be an ENT bodyguard.")); return; }
    if (!live(driver) || !PED::IS_PED_HUMAN(driver) || !PED::IS_PED_SITTING_IN_VEHICLE(driver,vehicle)) { set_status_text(tr("BodyguardDrive.InvalidDriver", "The driver must be a living human bodyguard.")); return; }
    if (!VEHICLE::IS_VEHICLE_DRIVEABLE(vehicle,FALSE) || !VEHICLE::IS_THIS_MODEL_A_CAR(ENTITY::GET_ENTITY_MODEL(vehicle))) {
        set_status_text(tr("BodyguardDrive.InvalidCar", "A driveable road car is required.")); return;
    }
    if (stop_b) { set_status_text(tr("BodyguardDrive.FollowStopped", "Enable bodyguard following first.")); return; }
    if (chauffeur_conflicts_with_bodyguard_drive(driver,vehicle)) {
        set_status_text(tr("BodyguardDrive.ChauffeurBusy", "End the current chauffeur service first.")); return;
    }
    Vector3 destination{};
    if (selected == Mode::Destination && !waypoint(destination)) {
        set_status_text(tr("BodyguardDrive.NoWaypoint", "Please mark a destination on the map first.")); return;
    }
    session=Session{};
    ++sessionSerial;invalidateProbeEvidence();
    session.player=player; session.mode=selected;
    session.driver.ped=driver; session.driver.model=ENTITY::GET_ENTITY_MODEL(driver);
    session.vehicle=vehicle; session.vehicleModel=ENTITY::GET_ENTITY_MODEL(vehicle);
    int index=TelChauffeur_speed_IndexN;
    if (index < 0 || index >= static_cast<int>(TEL_CHAUFFEUR_SPEED_VALUES.size())) index=1;
    session.speed=static_cast<float>(TEL_CHAUFFEUR_SPEED_VALUES[index]);
    session.checked=now(); session.phaseAt=now();
    if (selected == Mode::Wander) issueDrive(true);
    else if (selected == Mode::Tour) chooseRegion();
    else {
        session.phase=Phase::Resolving;
        session.seed=destination; // immutable copy, never reread the user's blip
        session.knownHeight=std::fabs(destination.z) > 1.0f;
    }
    logEvent("session-start");
    set_status_text(tr("BodyguardDrive.Started", "Bodyguard driving started: ") + modeName(selected));
    refresh();
}
class DriveItem : public MenuItem<int> {
public:
    DriveItem() { value=0; updateCaption(); }
    void updateCaption() {
        if (session.phase == Phase::Idle)
            caption=tr("BodyguardDrive.Label", "Bodyguard Driving")+"  << "+modeName(selected)+" >>";
        else caption=tr("BodyguardDrive.Stop", "Stop Bodyguard Driving")+" ("+modeName(session.mode)+")";
    }
    bool isAbsorbingLeftAndRightEvents() override { return true; }
    void change(int delta) {
        if (session.phase != Phase::Idle) return;
        selected=static_cast<Mode>((static_cast<int>(selected)+delta+3)%3);
        updateCaption();
    }
    void handleLeftPress() override { change(-1); }
    void handleRightPress() override { change(1); }
    bool onConfirm() override {
        if (!confirmLatched) {
            confirmLatched=true;
            if (session.phase == Phase::Idle) start(); else beginStop(false);
            updateCaption();
        }
        return true; // never fall through to the parent's row-index dispatch
    }
};
}

MenuItem<int>* make_bodyguard_drive_menu_item() {
    if (!selectionInitialized) {
        Vector3 p{};
        selected=waypoint(p) ? Mode::Destination : Mode::Tour;
        selectionInitialized=true;
    }
    return new DriveItem();
}
bool bodyguard_drive_owns_vehicle(Vehicle v) {
    return session.phase != Phase::Idle && v && v == session.vehicle;
}
bool bodyguard_drive_conflicts(Ped p, Vehicle v) {
    return session.phase != Phase::Idle && ((p && p == session.driver.ped) || bodyguard_drive_owns_vehicle(v));
}
bool bodyguard_drive_controls(Ped p) {
    if (vehicle_seat_change_reserves(p)) return true;
    if (session.phase == Phase::Idle) return false;
    if (p == session.driver.ped) return session.driver.flagsOwned && inSeat(session.driver);
    for (const auto& g : session.passengers) if (g.ped==p && g.flagsOwned && inSeat(g)) return true;
    return false;
}
void cancel_bodyguard_drive(const char* reason) {
    if (session.phase == Phase::Idle) return;
    // Called before dismissal/reset mutates the registry. Never task a new
    // driver, a reassigned guard, a recycled model or the player taking over.
    session.phase=Phase::Stopping;
    logEvent(reason);
    clearShot(session.driver);
    stopMission();
    release();
}
void bodyguard_drive_before_dismiss(Ped ped) {
    if (session.phase == Phase::Idle) return;
    if (session.driver.ped==ped) { cancel_bodyguard_drive("driver-dismissed"); return; }
    for (auto it=session.passengers.begin(); it!=session.passengers.end(); ++it) if (it->ped==ped) {
        clearShot(*it); restoreFlags(*it); session.passengers.erase(it); break;
    }
}
void bodyguard_drive_release_seat_passenger(Ped ped) {
    // The transaction calls this before vacating. Never cancel the driver
    // through the passenger-only interface.
    if (ped!=session.driver.ped) bodyguard_drive_before_dismiss(ped);
}
void maintain_bodyguard_drive() {
    if (time_stop_world_active()) return;
    pollProbe();
    // Keyboard selection is already release-triggered. Only poll the level-
    // triggered controller accept; get_button_state would consume keyboard
    // release events belonging to this menu or another row.
    if (confirmLatched && !PAD::IS_DISABLED_CONTROL_PRESSED(2,INPUT_FRONTEND_ACCEPT)) confirmLatched=false;
    if (session.phase == Phase::Idle) return;
    if (!validSession()) {
        cancel_bodyguard_drive("conditions-invalid");
        set_status_text(tr("BodyguardDrive.Invalidated", "Bodyguard driving ended: driver, passenger or vehicle changed."));
        return;
    }
    if (session.phase == Phase::Resolving) requestRoad(session.seed);
    if (session.phase == Phase::Driving && session.next.planned && !session.next.ready && elapsed(now(),session.next.requestedAt)<ResolveTimeout) requestRoad(session.next.seed);
    if (session.escape.state==Escape::Detour && session.escape.resolving) {
        Vector3 pos=ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE);
        PATH::REQUEST_PATH_NODES_IN_AREA_THIS_FRAME(pos.x-200,pos.y-200,pos.x+200,pos.y+200);
    }
    Tick time=now();
    if (elapsed(time,session.checked)<CheckInterval) return;
    session.checked=time;
    Vector3 pos=ENTITY::GET_ENTITY_COORDS(session.vehicle,TRUE);
    if (session.phase == Phase::Stopping) {
        if (ENTITY::GET_ENTITY_SPEED(session.vehicle)<0.5f) ++session.stoppedSamples;
        else session.stoppedSamples=0;
        if (session.stoppedSamples>=2 || elapsed(time,session.phaseAt)>8000) {
            bool stopped=session.stoppedSamples>=2, arrival=session.arrivalStop;
            logEvent(stopped ? "stopped" : "stop-timeout");
            release();
            if (stopped) set_status_text(arrival ? tr("BodyguardDrive.Arrived", "Destination reached.") : tr("BodyguardDrive.Stopped", "Bodyguard driving stopped."));
            else set_status_text(tr("BodyguardDrive.StopTimeout", "Driving cancelled; smooth stop could not be confirmed."));
        }
        return;
    }
    updateRisk();
    applyDrivingProperties();
    if (session.phase == Phase::Resolving) {
        // Keep combat cleanup and passenger retaliation on the same 400ms
        // cadence during streamed-route retries. Initial resolution has not
        // acquired control yet and must preserve the existing guard tasks.
        if (session.navigationOwned) combatTick();
        Vector3 road{};
        RoadResult result=resolveRoad(session.seed,session.knownHeight,road);
        if (result==RoadResult::Ready) { session.target=road; issueDrive(true); return; }
        if (result==RoadResult::Loading) {
            session.roadMisses=0;
            // Streaming failure is never scored as a bad/visited region.
            if (elapsed(time,session.phaseAt)>=ResolveTimeout) {
                if (session.mode==Mode::Tour) failedLeg("nodes-loading-timeout");
                else finishWithError(tr("BodyguardDrive.NodesLoading", "Road nodes did not load. Try again when the area is available."),"nodes-loading-timeout");
            }
        } else if (++session.roadMisses>=3) {
            if (session.mode==Mode::Tour) failedLeg(result==RoadResult::Ambiguous ? "ambiguous-road-layer" : "no-road-node");
            else finishWithError(result==RoadResult::Ambiguous ? tr("BodyguardDrive.AmbiguousRoad", "Road elevation is ambiguous. Mark a clear ground-level road.") : tr("BodyguardDrive.NoRoad", "No suitable paved road was found near the destination."),"destination-unresolved");
        }
        return;
    }
    if (escapeTick(pos,time)) { combatTick();return; }
    // Arrival/next-leg decisions precede task-loss recovery.
    if (session.mode==Mode::Destination && atTarget(pos,ArrivalRadius)) { beginStop(true); return; }
    if (session.mode==Mode::Tour) prepareNextLeg(pos);
    if (session.mode==Mode::Tour && atTarget(pos,PassRadius)) {
        Vector3 local{};
        RoadResult result=resolveRoad(session.target,true,local);
        if (result==RoadResult::Ready && horizontal(local,session.target)<=30 && std::fabs(local.z-session.target.z)<=HeightTolerance && onTourRoad(pos)) {
            logEvent("region-passed");
            if ((session.tour.visited | (1u << session.tour.region)) == (1u << RegionCount)-1)
                logEvent("round-complete"); // completed round number before rollover
            NextLeg prepared=session.next;
            session.tour.arrive();
            clearShot(session.driver);
            if (prepared.planned) { session.tour=prepared.tour; setTourSeed(); }
            else if (!chooseRegion()) { failedLeg("no-next-region"); return; }
            // A ready next region can be assigned in this tick, before the old
            // task's 8m stopping range. Otherwise bounded resolving follows.
            if (prepared.ready) { session.target=prepared.target; issueDrive(true); }
            else {
                requestRoad(session.seed);
                if (resolveRoad(session.seed,true,local)==RoadResult::Ready) { session.target=local; issueDrive(true); }
            }
            return;
        }
        // Remain unvisited while local verification is unavailable.
    }
    if (session.mode==Mode::Wander) {
        if (horizontal(pos,session.progressPosition)>30) {
            session.progressPosition=pos; session.progressAt=time;
        }
        if (elapsed(time,session.progressAt)>300000 && elapsed(time,session.watch.issued)>=IssueInterval) {
            if (session.watch.retries>=MaxRetries) { failedLeg("wander-stall-exhausted"); return; }
            ++session.watch.retries;
            clearShot(session.driver);
            logEvent("wander-stall-retry");
            issueDrive(false);
            session.progressPosition=pos; session.progressAt=time;
            return;
        }
    }
    if (session.mode!=Mode::Wander) {
        float distance=horizontal(pos,session.target);
        if (distance < session.bestDistance-20 || horizontal(pos,session.progressPosition)>30) {
            session.bestDistance=distance; session.progressPosition=pos; session.progressAt=time;
        }
        // A five-minute window with neither displacement nor approach is a
        // failed leg, not a single zero-speed observation at a traffic light.
        if (elapsed(time,session.progressAt)>300000) { failedLeg("no-progress-5min"); return; }
    }
    Hash hash=navigationHash();
    Recovery recovery=session.watch.observe(time,TASK::GET_SCRIPT_TASK_STATUS(session.driver.ped,hash));
    if (recovery!=Recovery::None && session.driver.shotOwned) {
        clearShot(session.driver);
        if (session.driver.shotConflict) {
            session.driver.shotIncompatible=true;
            logEvent("driver-shot-incompatible-primary-replacement");
        } else {
            ++session.driver.shotFailures; session.driver.shotCooldownAt=time;
            logEvent("navigation-lost-shot-cooldown");
        }
    }
    if (recovery==Recovery::Exhausted) { failedLeg("task-retries-exhausted"); return; }
    if (recovery==Recovery::Reissue) { issueDrive(false); return; }
    combatTick();
}
