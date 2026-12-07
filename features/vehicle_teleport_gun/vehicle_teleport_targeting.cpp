#include "vehicle_teleport_targeting.h"
#include "../../inc/main.h"
#include "../../inc/natives.h"
#include <chrono>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace vehicle_teleport_targeting {
namespace geo=vehicle_teleport_geometry;
namespace {
constexpr int InitialCapacity=128,MaxCapacity=4096,ModelCacheCapacity=256;
constexpr double BlockerGap=0.1,PoseTolerance=0.002;
std::unordered_map<Hash,geo::Bounds> modelBounds;
struct VerificationTimer {
    double& elapsed;
    std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    ~VerificationTimer(){elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();}
};
geo::Vec3 vec(Vector3 v){return {v.x,v.y,v.z};}
bool identity(Vehicle v,Hash model){return v&&model&&ENTITY::DOES_ENTITY_EXIST(v)&&ENTITY::IS_ENTITY_A_VEHICLE(v)&&ENTITY::GET_ENTITY_MODEL(v)==model;}
bool vehicle(Vehicle v,Hash model){return identity(v,model)&&!ENTITY::IS_ENTITY_DEAD(v,FALSE);}
bool dimensions(Hash model,geo::Bounds& result){
    auto found=modelBounds.find(model);
    if(found!=modelBounds.end()){result=found->second;return true;}
    Vector3 lo{},hi{};MISC::GET_MODEL_DIMENSIONS(model,&lo,&hi);result={vec(lo),vec(hi)};
    if(!geo::valid(result))return false;
    if(modelBounds.size()>=ModelCacheCapacity)modelBounds.clear();
    modelBounds.emplace(model,result);return true;
}
bool interval(Vehicle v,Hash model,Ray ray,geo::Interval& hit,Diagnostics* diagnostic,bool* geometryValid=nullptr){
    if(geometryValid)*geometryValid=false;
    if(!identity(v,model))return false; // Wrecks remain possible geometric blockers.
    geo::Bounds bounds;if(!dimensions(model,bounds))return false;
    Vector3 forward{},right{},up{},position{};ENTITY::GET_ENTITY_MATRIX(v,&forward,&right,&up,&position);
    const geo::Vec3 f=vec(forward),r=vec(right),u=vec(up),p=vec(position);
    if(!geo::finite(f)||!geo::finite(r)||!geo::finite(u)||!geo::finite(p)||
       std::fabs(geo::dot(f,f)-1)>PoseTolerance||std::fabs(geo::dot(r,r)-1)>PoseTolerance||std::fabs(geo::dot(u,u)-1)>PoseTolerance||
       std::fabs(geo::dot(f,r))>PoseTolerance||std::fabs(geo::dot(f,u))>PoseTolerance||std::fabs(geo::dot(r,u))>PoseTolerance)return false;
    // This sphere is about the entity origin, not the model-box centre; it
    // encloses off-centre models and cannot discard a long vehicle by its centre.
    // A row-sum bound on the Gram matrix is conservative even for the small
    // orthogonality errors accepted above; do not underbound large models.
    double fr=std::fabs(geo::dot(f,r)),fu=std::fabs(geo::dot(f,u)),ru=std::fabs(geo::dot(r,u));
    double scale=std::sqrt((std::max)({geo::dot(f,f)+fr+fu,geo::dot(r,r)+fr+ru,geo::dot(u,u)+fu+ru}));
    double radius=geo::originRadius(bounds)*scale+BlockerGap;
    if(!std::isfinite(radius))return false;
    if(geometryValid)*geometryValid=true;
    if(!geo::broadPhase(ray,p,radius))return false;
    if(diagnostic)++diagnostic->broadCandidates;
    geo::Vec3 end=ray.origin+ray.direction*ray.limit;
    Vector3 localOrigin=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(v,static_cast<float>(ray.origin.x),static_cast<float>(ray.origin.y),static_cast<float>(ray.origin.z));
    Vector3 localEnd=ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(v,static_cast<float>(end.x),static_cast<float>(end.y),static_cast<float>(end.z));
    if(!geo::finite(vec(localOrigin))||!geo::finite(vec(localEnd))||ray.limit<=0){if(geometryValid)*geometryValid=false;return false;}
    Ray local{vec(localOrigin),(vec(localEnd)-vec(localOrigin))*(1.0/ray.limit),ray.limit};
    if(std::fabs(geo::dot(local.direction,local.direction)-1)>PoseTolerance){if(geometryValid)*geometryValid=false;return false;}
    if(diagnostic)++diagnostic->obbTests;
    bool intersects=geo::intersect(local,bounds,hit);
    if(intersects&&diagnostic)++diagnostic->obbHits;
    return intersects;
}
bool visible(geo::Interval hit,Blocker blocker){
    // Reject a box overlapping a known obstacle, not merely an entry point
    // fractionally in front of it. The full interval must be clearly in front.
    return !blocker.known || hit.exit+BlockerGap<blocker.depth;
}
bool blockBySource(Vehicle source,Ray ray,Blocker& blocker){
    if(!source)return true;
    if(!ENTITY::DOES_ENTITY_EXIST(source))return false;
    geo::Interval hit;bool validGeometry=false;
    if(interval(source,ENTITY::GET_ENTITY_MODEL(source),ray,hit,nullptr,&validGeometry) && (!blocker.known||hit.enter<blocker.depth))blocker={true,hit.enter};
    return validGeometry;
}
}
Ray snapshot(Vector3 origin,Vector3 direction){
    geo::Vec3 d=vec(direction);double length=std::sqrt(geo::dot(d,d));
    return {vec(origin),length>0 ? d*(1.0/length) : geo::Vec3{},2000};
}
bool obstruction(Ray ray,bool hit,Vector3 position,Blocker& blocker){
    blocker={false,ray.limit};if(!hit)return true;
    if(!geo::finite(vec(position)))return false;
    geo::Vec3 delta=vec(position)-ray.origin;double depth=geo::dot(delta,ray.direction);
    geo::Vec3 transverse=delta-ray.direction*depth;
    if(!std::isfinite(depth)||depth<0||depth>ray.limit+BlockerGap||geo::dot(transverse,transverse)>BlockerGap*BlockerGap)return false;
    blocker={true,(std::min)(depth,ray.limit)};return true;
}
Pick scan(Ray ray,Vehicle source,Blocker blocker,Diagnostics& diagnostic){
    auto start=std::chrono::steady_clock::now();diagnostic=Diagnostics{};diagnostic.method="obb";
    Pick chosen;chosen.blocker=blocker;
    auto finish=[&](){diagnostic.scanMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();return chosen;};
    if(!geo::valid(ray)){diagnostic.rejection="obb-invalid-ray";return finish();}
    std::vector<Vehicle> pool(InitialCapacity);
    int count=0;
    for(;;){
        count=worldGetAllVehicles(pool.data(),static_cast<int>(pool.size()));
        if(count<0||count>static_cast<int>(pool.size())){diagnostic.poolTruncated=true;diagnostic.rejection="pool-invalid-count";return finish();}
        if(count<static_cast<int>(pool.size()))break;
        if(pool.size()>=MaxCapacity){diagnostic.poolCount=count;diagnostic.poolTruncated=true;diagnostic.rejection="pool-truncated";return finish();}
        pool.resize(pool.size()*2);
    }
    diagnostic.poolCount=count;
    if(!blockBySource(source,ray,blocker)){diagnostic.rejection="obb-source-geometry-unknown";return finish();}
    chosen.blocker=blocker;diagnostic.blockerDepth=blocker.depth;
    double nearest=std::numeric_limits<double>::infinity();geo::Interval selectedInterval;std::unordered_set<Vehicle> seen;
    for(int i=0;i<count;++i){
        Vehicle v=pool[i];if(!v||v==source||!seen.insert(v).second||!ENTITY::DOES_ENTITY_EXIST(v))continue;
        if(ENTITY::IS_ENTITY_A_VEHICLE(v))chosen.scene.push_back(v);
        Hash model=ENTITY::GET_ENTITY_MODEL(v);geo::Interval hit;
        if(!interval(v,model,ray,hit,&diagnostic))continue;
        if(hit.enter<nearest || (hit.enter==nearest&&(!chosen.vehicle||v<chosen.vehicle))){nearest=hit.enter;chosen.vehicle=v;chosen.model=model;selectedInterval=hit;}
    }
    diagnostic.selected=chosen.vehicle;diagnostic.entryDepth=chosen.vehicle ? nearest : -1;
    if(!chosen.vehicle)diagnostic.rejection="obb-no-visible-candidate";
    else if(!vehicle(chosen.vehicle,chosen.model)){diagnostic.rejection="obb-nearest-vehicle-not-targetable";chosen.vehicle=0;}
    else if(!visible(selectedInterval,blocker)){diagnostic.rejection="obb-nearest-candidate-occluded";chosen.vehicle=0;}
    return finish();
}
bool revalidate(const Pick& pick,Ray ray,Vehicle source,Blocker freshBlocker,Diagnostics& diagnostic){
    VerificationTimer timer{diagnostic.verificationMs};
    if(!vehicle(pick.vehicle,pick.model)){diagnostic.rejection="obb-target-identity-changed";return false;}
    Blocker blocker=pick.blocker;
    if(freshBlocker.known&&(!blocker.known||freshBlocker.depth<blocker.depth))blocker=freshBlocker;
    if(!blockBySource(source,ray,blocker)){diagnostic.rejection="obb-source-geometry-unknown";return false;}
    diagnostic.blockerDepth=blocker.depth;
    geo::Interval hit;
    if(!interval(pick.vehicle,pick.model,ray,hit,nullptr)){diagnostic.rejection="obb-target-geometry-changed";return false;}
    if(!visible(hit,blocker)){diagnostic.rejection="obb-target-occluded";return false;}
    // Re-read the original complete pool snapshot's current poses. An object
    // moving ahead of our lock can veto it, but can never become a new target.
    for(Vehicle v:pick.scene){
        if(v==pick.vehicle||v==source||!ENTITY::DOES_ENTITY_EXIST(v))continue;
        geo::Interval other;
        if(interval(v,ENTITY::GET_ENTITY_MODEL(v),ray,other,nullptr) &&
           (other.enter<hit.enter || (other.enter==hit.enter&&v<pick.vehicle))){diagnostic.rejection="obb-new-front-vehicle";return false;}
    }
    diagnostic.entryDepth=hit.enter;return true;
}
std::string fields(const Diagnostics& diagnostic){
    std::ostringstream out;out<<" detection_method="<<diagnostic.method<<" pool_count="<<diagnostic.poolCount
       <<" pool_truncated="<<diagnostic.poolTruncated<<" broad_phase_candidates="<<diagnostic.broadCandidates
       <<" obb_tests="<<diagnostic.obbTests<<" obb_hits="<<diagnostic.obbHits<<" blocker_depth="<<diagnostic.blockerDepth
       <<" selected_entry_depth="<<diagnostic.entryDepth<<" selected_vehicle="<<diagnostic.selected
       <<" scan_elapsed_ms="<<diagnostic.scanMs<<" verification_elapsed_ms="<<diagnostic.verificationMs<<" rejection_reason="<<diagnostic.rejection;
    return out.str();
}
void resetModelCache(){modelBounds.clear();}
}
