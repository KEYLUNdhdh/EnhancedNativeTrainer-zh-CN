// ROPE_TRACE_BEGIN
#include "rope_gun_trace.h"
// ROPE_TRACE_END
#include "rope_gun.h"
#include "rope_gun_policy.h"
#include "../../inc/natives.h"
#include "../../inc/enums.h"
#include "../storage/database.h"
#include "../io/translation.h"
#include "../debug/debuglog.h"
#include "../ui_support/menu_functions.h"
#include <array>
#include <map>
#include <sstream>
#include <string>

bool featureRopeGun=false;
namespace rope_gun_local {
using namespace rope_gun;
using Tick=std::uint32_t;
struct Endpoint { bool world=true,player=false;Entity entity=0;Hash model=0;int type=0;Vec point{}; };
struct Anchor { Entity entity=0;Hash model=0; };
struct Record { std::uint64_t id=0;int rope=0;Endpoint a,b;Anchor aa,ab;double length=0;bool unbreakable=true; };
struct Creation { bool active=false,modelRequested=false,created=false;Tick started=0;Record record; };
struct Probe { int handle=0;bool select=false,expired=false;Tick started=0;std::uint64_t epoch=0;Vec origin{},direction{}; };
std::vector<Record> records;
Creation creation;
Probe probe;
Endpoint pending;
bool hasPending=false,lastEnabled=false,lastBlocked=true,lastAlive=false,lastOffline=true;
Ped owner=0;Hash ownerModel=0,lastWeapon=0;
Vehicle lastVehicle=0;
int lastSeat=-2;
std::uint64_t selected=0,serial=0,epoch=0,lastKeys=0;
std::array<Edge,ActionCount> edges{};
std::array<bool,2> continuousReady{{false,false}};
Edge shot;
// Global settings: native/enhanced, break-on-shot, capacity, strength, m/s, scope.
std::array<int,6> settings{{1,1,20,3,15,0}};
Tick now(){return static_cast<Tick>(ROPE_TRACE_NATIVE("D01", MISC::GET_GAME_TIMER, ));}
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
std::string traceContext(){
    std::ostringstream out;out<<"feature="<<featureRopeGun<<" weapon="<<lastWeapon<<" player="<<owner<<" player_model="<<ownerModel
        <<" raw_vehicle="<<lastVehicle<<" seat="<<lastSeat<<" blocked="<<lastBlocked<<" offline="<<lastOffline
        <<" probe="<<probe.handle<<" epoch="<<epoch<<" has_pending="<<hasPending<<" creation_active="<<creation.active<<" ropes="<<records.size()<<" context_cached=1";
    return out.str();
}
#endif
// ROPE_TRACE_END
Vec vec(Vector3 p){return {p.x,p.y,p.z};}
Hash anchorModel(){return ROPE_TRACE_NATIVE("C01", MISC::GET_HASH_KEY, "prop_golf_ball");}
void event(const char* text,std::uint64_t id=0){std::ostringstream out;out<<"[rope-gun] t="<<now()<<" event="<<text<<" id="<<id<<" count="<<records.size();
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::state.context=traceContext();
    rope_trace::note("EVT",text,out.str(),true);
#endif
// ROPE_TRACE_END
write_text_to_log_file(out.str());}
void message(const char* key,const char* fallback){set_status_text(tr(key,fallback));}
bool livePlayer(){return owner&&ROPE_TRACE_NATIVE("D06", PLAYER::PLAYER_PED_ID, )==owner&&ROPE_TRACE_NATIVE("D06", ENTITY::DOES_ENTITY_EXIST, owner)&&
    ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_MODEL, owner)==ownerModel&&!ROPE_TRACE_NATIVE("D06", PED::IS_PED_DEAD_OR_DYING, owner,TRUE);}
bool owned(const Anchor& a){return a.entity&&ROPE_TRACE_NATIVE("D06", ENTITY::DOES_ENTITY_EXIST, a.entity)&&ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_TYPE, a.entity)==3&&ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_MODEL, a.entity)==a.model;}
bool auxiliary(Entity e){
    if(owned(creation.record.aa)&&creation.record.aa.entity==e)return true;
    if(owned(creation.record.ab)&&creation.record.ab.entity==e)return true;
    for(const auto& r:records)if((owned(r.aa)&&r.aa.entity==e)||(owned(r.ab)&&r.ab.entity==e))return true;
    return false;
}
bool endpointValid(const Endpoint& e){
    if(e.world)return coordinate(e.point);
    return e.entity&&ROPE_TRACE_NATIVE("D06", ENTITY::DOES_ENTITY_EXIST, e.entity)&&ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_MODEL, e.entity)==e.model&&
        ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_TYPE, e.entity)==e.type&&!ROPE_TRACE_NATIVE("D06", ENTITY::IS_ENTITY_DEAD, e.entity,FALSE)&&
        (e.type!=1||(ROPE_TRACE_NATIVE("D06", PED::IS_PED_A_PLAYER, e.entity)!=FALSE)==e.player)&&(!e.player||ROPE_TRACE_NATIVE("D06", PLAYER::PLAYER_PED_ID, )==e.entity)&&coordinate(e.point);
}
Vec point(const Endpoint& e){return e.world?e.point:vec(ROPE_TRACE_NATIVE("D09", ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS, e.entity,static_cast<float>(e.point.x),static_cast<float>(e.point.y),static_cast<float>(e.point.z)));}
bool dynamic(const Endpoint& e){return !e.world&&!ROPE_TRACE_NATIVE("M02", ENTITY::IS_ENTITY_STATIC, e.entity);}
bool ropeExists(int handle){return handle&&ROPE_TRACE_NATIVE("M01", PHYSICS::DOES_ROPE_EXIST, &handle);}
void deleteAnchor(Anchor& a){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
if(owned(a))ROPE_TRACE_NATIVE("X01", ENTITY::DELETE_ENTITY, &a.entity);a={};}
void release(Record& r){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
if(ropeExists(r.rope))ROPE_TRACE_NATIVE("X01", PHYSICS::DELETE_ROPE, &r.rope);r.rope=0;deleteAnchor(r.aa);deleteAnchor(r.ab);}
void releaseModel(){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
if(creation.modelRequested){ROPE_TRACE_NATIVE("X01", STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED, anchorModel());creation.modelRequested=false;}}
void cancelCreation(){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
release(creation.record);releaseModel();creation={};}
void cancelPending(bool discardEndpoint=true){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
++epoch;if(discardEndpoint)hasPending=false;cancelCreation();shot.armed=false;continuousReady={{false,false}};for(auto& e:edges)e.armed=false;}
void clear(const char* reason){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::CleanupScope cleanupTrace(!records.empty()||creation.active||hasPending);
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
cancelPending();for(auto& r:records)release(r);records.clear();selected=0;event(reason);}
void remove(std::uint64_t id){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    for(auto it=records.begin();it!=records.end();++it)if(it->id==id){release(*it);records.erase(it);if(selected==id)selected=0;event("removed",id);return;}
}
void failCreation(const char* reason){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
event(reason);cancelCreation();message("RopeGun.CreateFailed","Rope creation failed; the first endpoint is retained when valid.");}
Anchor makeAnchor(Vec p){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    Anchor a; a.model=anchorModel();
    a.entity=ROPE_TRACE_NATIVE("C01", OBJECT::CREATE_OBJECT_NO_OFFSET, a.model,static_cast<float>(p.x),static_cast<float>(p.y),static_cast<float>(p.z),FALSE,FALSE,FALSE,0);
    if(owned(a)){ROPE_TRACE_NATIVE("C01", ENTITY::FREEZE_ENTITY_POSITION, a.entity,TRUE);ROPE_TRACE_NATIVE("C01", ENTITY::SET_ENTITY_VISIBLE, a.entity,FALSE,FALSE);ROPE_TRACE_NATIVE("C01", ENTITY::SET_ENTITY_COLLISION, a.entity,FALSE,FALSE);}
    else a={};
    return a;
}
void advanceCreation(){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    if(!creation.active)return;
    auto& r=creation.record;
    if(now()-creation.started>=ResourceTimeout){failCreation("resource-timeout");return;}
    if(records.size()>=static_cast<std::size_t>(settings[2])){failCreation("capacity-changed");return;}
    if(!livePlayer()||!endpointValid(r.a)||!endpointValid(r.b)){failCreation("endpoint-changed");return;}
    Vec a=point(r.a),b=point(r.b);double distance=norm(b-a);
    if(!coordinate(a)||!coordinate(b)||!std::isfinite(distance)||distance<MinLength||distance>MaxLength){failCreation("length-out-of-range");return;}
    if(!creation.created){
        if(!ROPE_TRACE_NATIVE("C01", PHYSICS::ROPE_ARE_TEXTURES_LOADED, ))return;
        if(creation.modelRequested&&!ROPE_TRACE_NATIVE("C01", STREAMING::HAS_MODEL_LOADED, anchorModel()))return;
        if(r.a.world){r.aa=makeAnchor(a);if(!owned(r.aa)){failCreation("anchor-a-failed");return;}}
        if(r.b.world){r.ab=makeAnchor(b);if(!owned(r.ab)){failCreation("anchor-b-failed");return;}}
        r.length=distance;
        r.rope=ROPE_TRACE_NATIVE("C02", PHYSICS::ADD_ROPE, static_cast<float>(a.x),static_cast<float>(a.y),static_cast<float>(a.z),0,0,0,
            static_cast<float>(MaxLength),RopeType,static_cast<float>(distance),static_cast<float>(MinLength),0,FALSE,FALSE,FALSE,1,!r.unbreakable,nullptr);
        creation.created=true;
        if(!ropeExists(r.rope)){failCreation("add-rope-failed");return;}
        ROPE_TRACE_NATIVE("C03", PHYSICS::ATTACH_ENTITIES_TO_ROPE, r.rope,r.a.world?r.aa.entity:r.a.entity,r.b.world?r.ab.entity:r.b.entity,
            static_cast<float>(a.x),static_cast<float>(a.y),static_cast<float>(a.z),static_cast<float>(b.x),static_cast<float>(b.y),static_cast<float>(b.z),static_cast<float>(distance),FALSE,FALSE,nullptr,nullptr);
        ROPE_TRACE_NATIVE("C04", PHYSICS::ROPE_FORCE_LENGTH, r.rope,static_cast<float>(distance));
        releaseModel();
    }
    if(!ropeExists(r.rope)){failCreation("rope-disappeared-before-commit");return;}
    if((r.a.world&&!owned(r.aa))||(r.b.world&&!owned(r.ab))){failCreation("anchor-disappeared-before-commit");return;}
    int vertices=ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COUNT, r.rope);
    if(vertices<2)return;
    if(vertices>MaxVertices){failCreation("unsupported-vertex-count");return;}
    r.id=++serial;selected=r.id;records.push_back(r);event("created",r.id);creation={};hasPending=false;
}
void connect(const Endpoint& b){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    if(!hasPending||!endpointValid(pending)){hasPending=false;message("RopeGun.NoEndpoint","Select the first endpoint with the flare gun first.");return;}
    if(creation.active){message("RopeGun.Capacity","Rope creation is busy or the rope limit has been reached.");return;}
    if(!endpointValid(b))return;
    bool same=pending.world==b.world&&(b.world||(pending.entity==b.entity&&pending.model==b.model&&pending.type==b.type));
    if(same&&norm(pending.point-b.point)<=PointTolerance){hasPending=false;event("first-endpoint-cancelled");return;}
    if(records.size()>=static_cast<std::size_t>(settings[2])){message("RopeGun.Capacity","Rope creation is busy or the rope limit has been reached.");return;}
    double distance=norm(point(pending)-point(b));
    if(!std::isfinite(distance)||distance<MinLength||distance>MaxLength){message("RopeGun.LengthRange","Rope length must be between 0.25 and 200 metres.");return;}
    creation={};creation.active=true;creation.started=now();creation.record.a=pending;creation.record.b=b;creation.record.unbreakable=settings[1]!=0;
    if(!ROPE_TRACE_NATIVE("C01", PHYSICS::ROPE_ARE_TEXTURES_LOADED, ))ROPE_TRACE_NATIVE("C01", PHYSICS::ROPE_LOAD_TEXTURES, );
    if(pending.world||b.world){
        if(!ROPE_TRACE_NATIVE("C01", STREAMING::IS_MODEL_VALID, anchorModel())||!ROPE_TRACE_NATIVE("C01", STREAMING::IS_MODEL_IN_CDIMAGE, anchorModel())){failCreation("invalid-anchor-model");return;}
        creation.modelRequested=true;ROPE_TRACE_NATIVE("C01", STREAMING::REQUEST_MODEL, anchorModel());
    }
    event("creation-started");advanceCreation();
}
void acceptEndpoint(Entity entity,Vec hit){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    if(!coordinate(hit)){message("RopeGun.NoHit","No valid surface was hit.");return;}
    Endpoint e;e.point=hit;
    if(entity){
        if(!ROPE_TRACE_NATIVE("D06", ENTITY::DOES_ENTITY_EXIST, entity)||auxiliary(entity)){message("RopeGun.NoHit","No valid surface was hit.");return;}
        e.world=false;e.entity=entity;e.type=ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_TYPE, entity);e.model=ROPE_TRACE_NATIVE("D06", ENTITY::GET_ENTITY_MODEL, entity);
        e.player=e.type==1&&ROPE_TRACE_NATIVE("D06", PED::IS_PED_A_PLAYER, entity);
        if(e.type<1||e.type>3)return;
        e.point=vec(ROPE_TRACE_NATIVE("D07", ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS, entity,static_cast<float>(hit.x),static_cast<float>(hit.y),static_cast<float>(hit.z)));
    }
    if(!endpointValid(e))return;
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    {std::ostringstream endpointFields;endpointFields<<"second="<<hasPending<<" world="<<e.world<<" entity="<<e.entity<<" model="<<e.model<<" type="<<e.type<<" local_or_world_point="<<e.point.x<<","<<e.point.y<<","<<e.point.z;rope_trace::note("D08","endpoint-resolved",endpointFields.str());}
#endif
// ROPE_TRACE_END
    if(!hasPending){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
        std::ostringstream fields;fields<<"world="<<e.world<<" entity="<<e.entity<<" model="<<e.model<<" type="<<e.type
            <<" point="<<e.point.x<<","<<e.point.y<<","<<e.point.z;
        auto traceSave=rope_trace::pre("D08","first-endpoint-save",fields.str());
#endif
// ROPE_TRACE_END
        pending=e;hasPending=true;event("first-endpoint");
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
        rope_trace::post("D08","first-endpoint-save",traceSave,"has_pending=1");
        rope_trace::state.pendingAttempt=rope_trace::state.currentAttempt;rope_trace::state.markerFrames=2;
#endif
// ROPE_TRACE_END
    }
    else connect(e);
}
void startProbe(bool select){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::shotStarted();rope_trace::Scope traceScope(true,rope_trace::state.queryAttempt);
#endif
// ROPE_TRACE_END

    if(probe.handle||creation.active){message("RopeGun.Busy","A rope query or creation is already in progress.");return;}
    Vec origin=vec(ROPE_TRACE_NATIVE("D03", CAMERA::GET_GAMEPLAY_CAM_COORD, )),rotation=vec(ROPE_TRACE_NATIVE("D03", CAMERA::GET_GAMEPLAY_CAM_ROT, 2));
    if(!coordinate(origin)||!finite(rotation))return;
    constexpr double radians=0.017453292519943295;
    double pitch=rotation.x*radians,yaw=rotation.z*radians;
    Vec direction{-std::sin(yaw)*std::cos(pitch),std::cos(yaw)*std::cos(pitch),std::sin(pitch)},end=origin+direction*RayRange;
    probe={};probe.select=select;probe.started=now();probe.epoch=epoch;probe.origin=origin;probe.direction=direction;
    probe.handle=ROPE_TRACE_NATIVE("D04", SHAPETEST::START_SHAPE_TEST_LOS_PROBE, static_cast<float>(origin.x),static_cast<float>(origin.y),static_cast<float>(origin.z),
        static_cast<float>(end.x),static_cast<float>(end.y),static_cast<float>(end.z),31,owner,0);
    if(!probe.handle)message("RopeGun.NoHit","No valid surface was hit.");
}
void chooseRope(double visible){
    std::uint64_t best=0;Near nearest{RayRange+1,1e30};
    for(const auto& r:records){
        if(!ropeExists(r.rope)||!endpointValid(r.a)||!endpointValid(r.b))continue;
        int count=ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COUNT, r.rope);if(count<2||count>MaxVertices)continue;
        auto consider=[&](Vec a,Vec b){
            if(!coordinate(a)||!coordinate(b))return;
            Near n=raySegment(probe.origin,probe.direction,RayRange,a,b);
            if(n.depth<0.05||n.depth>visible+0.15||n.distance>SelectTolerance)return;
            if(!best||n.depth<nearest.depth-1e-5||(std::fabs(n.depth-nearest.depth)<1e-5&&
               (n.distance<nearest.distance-1e-5||(std::fabs(n.distance-nearest.distance)<1e-5&&r.id<best)))){best=r.id;nearest=n;}
        };
        Vec a=vec(ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COORD, r.rope,0));
        for(int i=1;i<count;++i){Vec b=vec(ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COORD, r.rope,i));consider(a,b);a=b;}
        consider(point(r.a),point(r.a));consider(point(r.b),point(r.b));
    }
    selected=best;if(!best)message("RopeGun.NoSelection","No rope is selected.");else event("selected",best);
}
void pollProbe(){
    if(!probe.handle)return;
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope traceScope(true,rope_trace::state.queryAttempt);
#endif
// ROPE_TRACE_END
    if(!probe.expired&&now()-probe.started>=ResourceTimeout){probe.expired=true;message("RopeGun.QueryTimeout","Rope query timed out; waiting for the engine query to finish.");}
    BOOL hit=FALSE;Vector3 position{},normal{};Entity entity=0;
    int status=ROPE_TRACE_NATIVE("D05", SHAPETEST::GET_SHAPE_TEST_RESULT, probe.handle,&hit,&position,&normal,&entity);
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    if(status==2){std::ostringstream fields;fields<<"status=2 hit="<<hit<<" entity="<<entity
        <<" position="<<position.x<<","<<position.y<<","<<position.z<<" normal="<<normal.x<<","<<normal.y<<","<<normal.z;
        rope_trace::note("D05","terminal-hit",fields.str());}
#endif
// ROPE_TRACE_END
    if(status!=0&&status!=2)return; // outputs are not valid while pending
    bool valid=status==2&&!probe.expired&&probe.epoch==epoch&&featureRopeGun&&livePlayer();
    if(valid){
        if(probe.select){double depth=hit?dot(vec(position)-probe.origin,probe.direction):RayRange;if(std::isfinite(depth)&&depth>=0)chooseRope((std::min)(RayRange,depth));}
        else if(hit)acceptEndpoint(entity,vec(position));
        else message("RopeGun.NoHit","No valid surface was hit.");
    }
    probe={};
}
void validate(){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    if(hasPending&&!endpointValid(pending))hasPending=false;
    for(auto it=records.begin();it!=records.end();){
        bool valid=ropeExists(it->rope)&&endpointValid(it->a)&&endpointValid(it->b)&&
            (!it->a.world||owned(it->aa))&&(!it->b.world||owned(it->ab));
        if(valid){Vec a=point(it->a),b=point(it->b);valid=coordinate(a)&&coordinate(b)&&norm(b-a)<=1000;}
        if(!valid){auto id=it->id;release(*it);it=records.erase(it);if(selected==id)selected=0;event("invalidated",id);}
        else ++it;
    }
}
void writeLength(Record& r,double length){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
if(std::fabs(r.length-length)<1e-6)return;r.length=length;ROPE_TRACE_NATIVE("C04", PHYSICS::ROPE_FORCE_LENGTH, r.rope,static_cast<float>(length));}
void resize(int direction,double dt){if(!direction||frameStep(dt)==0)return;for(auto& r:records)if(settings[5]||selected==r.id)writeLength(r,adjust(r.length,settings[4],dt,direction));}
void forces(){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    if(!settings[0])return;
    struct Pair { const Record* r;Force f;bool a,b; };
    std::vector<Pair> pairs;std::map<Entity,double> totals;
    double k=1600.0*settings[3],c=240.0*settings[3],cap=12000.0*settings[3],entityCap=24000.0*settings[3];
    for(const auto& r:records){
        bool a=dynamic(r.a),b=dynamic(r.b);
        if((!a&&!b)||(!r.a.world&&!r.b.world&&r.a.entity==r.b.entity))continue;
        Vec va=a?vec(ROPE_TRACE_NATIVE("M02", ENTITY::GET_ENTITY_VELOCITY, r.a.entity)):Vec{},vb=b?vec(ROPE_TRACE_NATIVE("M02", ENTITY::GET_ENTITY_VELOCITY, r.b.entity)):Vec{};
        if(!finite(va)||!finite(vb)||norm(va)>1000||norm(vb)>1000)continue;
        Force f=tension(point(r.a),point(r.b),va,vb,r.length,k,c,cap);if(f.magnitude<=0)continue;
        pairs.push_back({&r,f,a,b});if(a)totals[r.a.entity]+=f.magnitude;if(b)totals[r.b.entity]+=f.magnitude;
    }
    for(const auto& p:pairs){
        double scale=1;if(p.a)scale=(std::min)(scale,budget(totals[p.r->a.entity],entityCap));if(p.b)scale=(std::min)(scale,budget(totals[p.r->b.entity],entityCap));
        auto apply=[&](const Endpoint& e,Vec force){
            Vec offset=point(e)-vec(ROPE_TRACE_NATIVE("M02", ENTITY::GET_ENTITY_COORDS, e.entity,TRUE));force=force*scale;
            if(!finite(force)||!finite(offset))return;
            // Cfx parameter order: world force, world offset, no mass scaling;
            // external continuous FORCE (2), not impulse. Engine integrates time.
            ROPE_TRACE_NATIVE("M02", ENTITY::APPLY_FORCE_TO_ENTITY, e.entity,2,static_cast<float>(force.x),static_cast<float>(force.y),static_cast<float>(force.z),
                static_cast<float>(offset.x),static_cast<float>(offset.y),static_cast<float>(offset.z),0,FALSE,FALSE,FALSE,FALSE,TRUE);
        };
        if(p.a)apply(p.r->a,p.f.a);if(p.b)apply(p.r->b,p.f.b);
    }
}
void draw(Vec a,Vec b){if(!coordinate(a)||!coordinate(b))return;ROPE_TRACE_NATIVE("D09", GRAPHICS::DRAW_LINE, static_cast<float>(a.x),static_cast<float>(a.y),static_cast<float>(a.z),static_cast<float>(b.x),static_cast<float>(b.y),static_cast<float>(b.z),40,240,180,230);}
void highlight(){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    for(const auto& r:records)if(r.id==selected){int count=ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COUNT, r.rope);if(count<2||count>MaxVertices)continue;
        Vec a=vec(ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COORD, r.rope,0));for(int i=1;i<count;++i){Vec b=vec(ROPE_TRACE_NATIVE("M01", PHYSICS::GET_ROPE_VERTEX_COORD, r.rope,i));draw(a,b);a=b;}}
    if(hasPending){Vec p=point(pending);draw(p-Vec{0.1,0,0},p+Vec{0.1,0,0});draw(p-Vec{0,0,0.1},p+Vec{0,0,0.1});}
}
}

void clear_rope_gun(const char* reason){rope_gun_local::clear(reason);}
void set_rope_gun(bool enabled){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::state.feature=featureRopeGun||enabled;
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END
featureRopeGun=enabled;if(!enabled)clear_rope_gun("disabled");else rope_gun_local::cancelPending();
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::state.feature=enabled;
#endif
// ROPE_TRACE_END
}
void reset_rope_gun(){set_rope_gun(false);rope_gun_local::settings={{1,1,20,3,15,0}};}
int rope_gun_setting(int index){return index>=0&&index<6?rope_gun_local::settings[index]:0;}
void set_rope_gun_setting(int index,int value){
    constexpr int lo[]={0,0,1,1,1,0},hi[]={1,1,64,5,50,1};
    if(index>=0&&index<6)rope_gun_local::settings[index]=std::clamp(value,lo[index],hi[index]);
}
std::vector<std::uint64_t> rope_gun_ids(){std::vector<std::uint64_t> ids;for(const auto& r:rope_gun_local::records)ids.push_back(r.id);return ids;}
std::uint64_t rope_gun_selected(){return rope_gun_local::selected;}
bool select_rope_gun_id(std::uint64_t id){for(const auto& r:rope_gun_local::records)if(r.id==id){rope_gun_local::selected=id;return true;}return false;}
double rope_gun_length(std::uint64_t id){for(const auto& r:rope_gun_local::records)if(r.id==id)return r.length;return 0;}
int rope_gun_endpoint_type(std::uint64_t id,bool second){for(const auto& r:rope_gun_local::records)if(r.id==id){const auto& e=second?r.b:r.a;return e.world?0:(e.player?4:e.type);}return -1;}
bool set_rope_gun_length(double length){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    using namespace rope_gun_local;
    if(!featureRopeGun||!std::isfinite(length)||length<MinLength||length>MaxLength)return false;
    validate();bool found=false;for(auto& r:records)if(settings[5]||r.id==selected){writeLength(r,length);found=true;}if(found)event("length-set",settings[5]?0:selected);return found;
}
void rope_gun_action(int action){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope lifecycleTrace;
#endif
// ROPE_TRACE_END

    using namespace rope_gun_local;
    if(!featureRopeGun||!livePlayer())return;
    if(action==Scope)settings[5]=!settings[5];
    else if(action==Select)startProbe(true);
    else if(action==Self){
        if(probe.handle){message("RopeGun.Busy","A rope query or creation is already in progress.");return;}
        Endpoint e;e.world=false;e.entity=owner;e.model=ownerModel;e.type=1;e.player=true;e.point={0,0,0.35};connect(e);
    }
    else if(action==DeleteSelected)remove(selected);
    else if(action==DeleteLatest){if(!records.empty())remove(records.back().id);}
    else if(action==DeleteAll)clear("delete-all");
}
bool rope_gun_suppresses_fire(){
    Ped p=ROPE_TRACE_NATIVE("D01", PLAYER::PLAYER_PED_ID, );Hash weapon=0;
    return featureRopeGun&&ROPE_TRACE_NATIVE("D01", ENTITY::DOES_ENTITY_EXIST, p)&&!ROPE_TRACE_NATIVE("D01", PED::IS_PED_DEAD_OR_DYING, p,TRUE)&&
        ROPE_TRACE_NATIVE("D01", WEAPON::GET_CURRENT_PED_WEAPON, p,&weapon,TRUE)&&weapon==ROPE_TRACE_NATIVE("D01", MISC::GET_HASH_KEY, "WEAPON_FLAREGUN");
}
void suppress_rope_gun_fire(){
    if(!rope_gun_suppresses_fire())return;
    ROPE_TRACE_NATIVE("D01", PLAYER::DISABLE_PLAYER_FIRING, ROPE_TRACE_NATIVE("D01", PLAYER::PLAYER_ID, ),TRUE);
    for(int group=0;group<=2;++group)for(int c:{INPUT_ATTACK,INPUT_ATTACK2,INPUT_VEH_ATTACK,INPUT_VEH_ATTACK2,INPUT_VEH_PASSENGER_ATTACK,INPUT_VEH_FLY_ATTACK,INPUT_VEH_FLY_ATTACK2,INPUT_VEH_FLY_ATTACK_CAMERA})ROPE_TRACE_NATIVE("D01", PAD::DISABLE_CONTROL_ACTION, group,c,TRUE);
}
void update_rope_gun(bool offline){
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::frameStart(featureRopeGun);
    if(rope_trace::state.feature)rope_trace::state.context=rope_gun_local::traceContext();
#endif
// ROPE_TRACE_END

    using namespace rope_gun_local;
    Ped p=ROPE_TRACE_NATIVE("D01", PLAYER::PLAYER_PED_ID, );bool alive=ROPE_TRACE_NATIVE("D01", ENTITY::DOES_ENTITY_EXIST, p)&&!ROPE_TRACE_NATIVE("D01", PED::IS_PED_DEAD_OR_DYING, p,TRUE);
    Hash model=alive?ROPE_TRACE_NATIVE("D01", ENTITY::GET_ENTITY_MODEL, p):0,weapon=0;if(alive)ROPE_TRACE_NATIVE("D01", WEAPON::GET_CURRENT_PED_WEAPON, p,&weapon,TRUE);
    bool blocked=!offline||rope_controls_blocked();std::uint64_t keys=rope_keys_signature();
    Vehicle vehicle=alive?ROPE_TRACE_NATIVE("D01", PED::GET_VEHICLE_PED_IS_IN, p,FALSE):0;
    int seat=-2;if(vehicle&&ROPE_TRACE_NATIVE("D01", ENTITY::DOES_ENTITY_EXIST, vehicle))for(int i=-1;i<ROPE_TRACE_NATIVE("D01", VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS, ROPE_TRACE_NATIVE("D01", ENTITY::GET_ENTITY_MODEL, vehicle))-1;++i)if(ROPE_TRACE_NATIVE("D01", VEHICLE::GET_PED_IN_VEHICLE_SEAT, vehicle,i,FALSE)==p){seat=i;break;}
    bool identityChanged=p!=owner||model!=ownerModel||alive!=lastAlive;
    bool reset=identityChanged||featureRopeGun!=lastEnabled||blocked!=lastBlocked||keys!=lastKeys||weapon!=lastWeapon||vehicle!=lastVehicle||seat!=lastSeat||offline!=lastOffline;
    if(identityChanged||(!offline&&lastOffline)||(!featureRopeGun&&lastEnabled))clear("player-feature-or-session-changed");
    else if(reset)cancelPending(weapon!=lastWeapon||vehicle!=lastVehicle||seat!=lastSeat||featureRopeGun!=lastEnabled);
    owner=p;ownerModel=model;lastAlive=alive;lastEnabled=featureRopeGun;lastBlocked=blocked;lastKeys=keys;lastWeapon=weapon;lastVehicle=vehicle;lastSeat=seat;lastOffline=offline;
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    if(rope_trace::state.feature)rope_trace::state.context=traceContext();
    if(rope_trace::state.inputFrame)rope_trace::note("D01","input-context",rope_trace::state.context);
#endif
// ROPE_TRACE_END
    pollProbe(); // stale handles are drained even after cancellation/disable
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    rope_trace::Scope postHitTrace(rope_trace::state.markerFrames>0,rope_trace::state.pendingAttempt);
#endif
// ROPE_TRACE_END
    if(!featureRopeGun||!alive||!offline)return;
    validate();advanceCreation();suppress_rope_gun_fire();
    bool fire=rope_gun_suppresses_fire(),held=false;
    for(int g=0;g<=2;++g)for(int c:{!vehicle?INPUT_ATTACK:(seat==-1?INPUT_VEH_ATTACK:INPUT_VEH_PASSENGER_ATTACK),!vehicle?INPUT_ATTACK2:(seat==-1?INPUT_VEH_ATTACK2:INPUT_VEH_PASSENGER_ATTACK)})held=ROPE_TRACE_NATIVE("D02", PAD::IS_DISABLED_CONTROL_PRESSED, g,c)||held;
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    std::ostringstream inputFields;inputFields<<traceContext()<<" held="<<held<<" reset="<<reset<<" fire="<<fire
        <<" armed="<<shot.armed<<" physical_lmb="<<rope_trace::state.lastMouse;
    bool traceInputChanged=inputFields.str()!=rope_trace::state.lastInput;
    auto traceInput=traceInputChanged?rope_trace::pre("D02","shot.sample",inputFields.str(),true):0;
    rope_trace::state.lastInput=inputFields.str();
#endif
// ROPE_TRACE_END
    if(ROPE_TRACE_DECISION(shot.sample(held,reset||blocked||!fire)))startProbe(false);
    bool releaseGate=reset||blocked;
    std::array<bool,ActionCount> down{};
    for(int i=0;i<ActionCount;++i){down[i]=rope_action_held(i);bool trigger=edges[i].sample(down[i],releaseGate);if(i<2&&!down[i]&&!releaseGate)continuousReady[i]=true;if(trigger&&i>=Scope)rope_gun_action(i);}
    if(!blocked&&!reset){int direction=static_cast<int>(continuousReady[Loosen]&&down[Loosen])-static_cast<int>(continuousReady[Tighten]&&down[Tighten]);resize(direction,ROPE_TRACE_NATIVE("D01", MISC::GET_FRAME_TIME, ));}
    if(frameStep(ROPE_TRACE_NATIVE("D01", MISC::GET_FRAME_TIME, ))>0)forces();
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    {rope_trace::Scope markerTrace(rope_trace::state.markerFrames>0,rope_trace::state.pendingAttempt);
#endif
// ROPE_TRACE_END
    highlight();
// ROPE_TRACE_BEGIN
#if ENT_ROPE_DIAGNOSTICS
    }if(rope_trace::state.markerFrames>0)--rope_trace::state.markerFrames;
#endif
// ROPE_TRACE_END

}
void add_rope_gun_settings(std::vector<StringPairSettingDBRow>* rows){for(int i=0;i<6;++i)rows->push_back({"rope_gun_"+std::to_string(i),std::to_string(rope_gun_setting(i))});}
void load_rope_gun_settings(std::vector<StringPairSettingDBRow>* rows){
    for(const auto& row:*rows)for(int i=0;i<6;++i)if(row.name=="rope_gun_"+std::to_string(i)){
        try{std::size_t n=0;int value=std::stoi(row.value,&n);if(n==row.value.size())set_rope_gun_setting(i,value);}catch(const std::exception&){}
    }
}
