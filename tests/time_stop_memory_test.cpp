// Real Win32 checked reads and version resources; only GTA host bindings are fake.
#include <windows.h>
#include <array>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>
using Entity=int;using Ped=int;using Object=int;using Hash=std::uint32_t;
struct Vector3 {float x=0,y=0,z=0;};
namespace fakeMemory {
bool enhanced=true,loaded=true,exists=false,badPointer=false,badBit=false;
bool deferred=false;
bool recycled=false;
int frame=0,pendingFreeze=-1;
int requested=0,released=0,created=0,deleted=0,freezes=0;
std::array<unsigned char,512> data{};
std::array<unsigned char,512> replacement{};
void reset(){enhanced=true;loaded=true;exists=false;badPointer=false;badBit=false;deferred=false;recycled=false;frame=0;pendingFreeze=-1;requested=released=created=deleted=freezes=0;data.fill(0);data[0x2e]=2;}
void advance(){++frame;if(pendingFreeze>=0&&exists){unsigned char bit=badBit?4:2;if(pendingFreeze)data[0x2e]|=bit;else data[0x2e]&=static_cast<unsigned char>(~bit);}pendingFreeze=-1;}
}
bool IsEnhanced(){return fakeMemory::enhanced;}
BYTE* getScriptHandleBaseAddress(int handle){return handle==2&&fakeMemory::exists&&!fakeMemory::badPointer?(fakeMemory::recycled?fakeMemory::replacement.data():fakeMemory::data.data()):nullptr;}
namespace MISC {Hash GET_HASH_KEY(const char*){return 7;}int GET_FRAME_COUNT(){return fakeMemory::frame;}}
namespace STREAMING {
void REQUEST_MODEL(Hash){++fakeMemory::requested;}
bool HAS_MODEL_LOADED(Hash){return fakeMemory::loaded;}
void SET_MODEL_AS_NO_LONGER_NEEDED(Hash){++fakeMemory::released;}
}
namespace ENTITY {
bool DOES_ENTITY_EXIST(Entity e){return e==2&&fakeMemory::exists;}
void DELETE_ENTITY(Entity* e){if(*e!=2)throw std::runtime_error("unexpected delete");fakeMemory::exists=false;++fakeMemory::deleted;*e=0;}
Vector3 GET_ENTITY_COORDS(Entity,BOOL){return {};}
void SET_ENTITY_VISIBLE(Entity,BOOL,BOOL){}
void SET_ENTITY_COLLISION(Entity,BOOL,BOOL){}
void FREEZE_ENTITY_POSITION(Entity e,BOOL frozen){
    if(e!=2||!fakeMemory::exists)throw std::runtime_error("unowned freeze");
    ++fakeMemory::freezes;unsigned char bit=fakeMemory::badBit?4:2;
    if(fakeMemory::deferred){fakeMemory::pendingFreeze=frozen!=FALSE;return;}
    if(frozen)fakeMemory::data[0x2e]|=bit;else fakeMemory::data[0x2e]&=static_cast<unsigned char>(~bit);
}
}
namespace OBJECT {
Object CREATE_OBJECT_NO_OFFSET(Hash,float,float,float,BOOL,BOOL,BOOL,int){++fakeMemory::created;fakeMemory::exists=true;return 2;}
}
#include "time_stop_memory_under_test.cpp"
int checks=0;
#define CHECK(x) do{++checks;if(!(x))throw std::runtime_error(std::string(__func__)+":"+std::to_string(__LINE__)+": "+#x);}while(0)
void deferredProbe(){
    using namespace time_stop;fakeMemory::reset();fakeMemory::deferred=true;FrozenReader reader;
    CHECK(reader.poll(1,1)==Probe::Pending);
    Probe status=Probe::Pending;
    for(int i=1;i<20&&status==Probe::Pending;++i){fakeMemory::advance();status=reader.poll(1,static_cast<Tick>(i*16));CHECK(status!=Probe::Unsupported);}
    CHECK(status==Probe::Ready);CHECK(fakeMemory::deleted==1);
}
time_stop::Probe finishProbe(time_stop::FrozenReader& reader, time_stop::Tick now=16){
    auto state=time_stop::Probe::Pending;
    for(int i=0;i<50&&state==time_stop::Probe::Pending;++i){fakeMemory::advance();now+=16;state=reader.poll(1,now);}
    return state;
}
void run(){
    using namespace time_stop;
    fakeMemory::reset();FrozenReader reader;
    bool flag=false;fakeMemory::exists=true;CHECK(!reader.frozen(2,flag));fakeMemory::exists=false;
    CHECK(reader.poll(1,1)==Probe::Pending);CHECK(fakeMemory::requested==1);
    CHECK(reader.poll(1,2)==Probe::Pending);CHECK(fakeMemory::created==1);CHECK(fakeMemory::deleted==0);
    CHECK(reader.poll(1,3)==Probe::Pending);CHECK(fakeMemory::freezes==1);
    CHECK(finishProbe(reader)==Probe::Ready);CHECK(fakeMemory::created==1);CHECK(fakeMemory::deleted==1);CHECK(fakeMemory::released==1);CHECK(fakeMemory::freezes==3);
    CHECK(std::string(reader.reason())=="ready");CHECK(reader.diagnostics().find("exe_version=1.0.1158.16")!=std::string::npos);
    CHECK(reader.diagnostics().find("probe_bytes=0,2,0")!=std::string::npos);
    CHECK(!fakeMemory::exists);
    fakeMemory::exists=true;fakeMemory::data[0x2e]=2;CHECK(reader.frozen(2,flag));CHECK(flag);
    fakeMemory::data[0x2e]=0;CHECK(reader.frozen(2,flag));CHECK(!flag);
    fakeMemory::badPointer=true;CHECK(!reader.frozen(2,flag));
    reader.reset();CHECK(!reader.frozen(2,flag));
    fakeMemory::reset();fakeMemory::enhanced=false;
    CHECK(reader.poll(1,1)==Probe::Unsupported);CHECK(fakeMemory::requested==0);CHECK(fakeMemory::created==0);
    CHECK(std::string(reader.reason())=="not-enhanced");
    reader.reset();fakeMemory::reset();fakeMemory::badBit=true;fakeMemory::data[0x2e]=0;
    CHECK(reader.poll(1,1)==Probe::Pending);CHECK(reader.poll(1,2)==Probe::Pending);CHECK(finishProbe(reader)==Probe::Unsupported);
    CHECK(fakeMemory::deleted==1);CHECK(fakeMemory::released==1);CHECK(!reader.frozen(2,flag));
    CHECK(std::string(reader.reason())=="probe-freeze-timeout");
    fakeMemory::badBit=false;reader.retry();CHECK(reader.poll(1,900)==Probe::Pending);CHECK(finishProbe(reader,900)==Probe::Ready);
    CHECK(fakeMemory::created==2);
    reader.reset();fakeMemory::reset();fakeMemory::loaded=false;
    CHECK(reader.poll(1,1)==Probe::Pending);CHECK(reader.poll(1,4000)==Probe::Unsupported);
    CHECK(fakeMemory::created==0);CHECK(fakeMemory::released==1);
    CHECK(std::string(reader.reason())=="probe-model-timeout");
    reader.reset();fakeMemory::reset();CHECK(reader.poll(1,1)==Probe::Pending);reader.reset();CHECK(fakeMemory::released==1);
    fakeMemory::reset();CHECK(reader.poll(1,1)==Probe::Pending);CHECK(reader.poll(1,2)==Probe::Pending);
    fakeMemory::recycled=true;fakeMemory::advance();CHECK(reader.poll(1,18)==Probe::Unsupported);
    CHECK(std::string(reader.reason())=="probe-identity-lost");CHECK(fakeMemory::deleted==0);
    reader.reset();CHECK(fakeMemory::deleted==0);
    fakeMemory::reset();CHECK(reader.poll(1,1)==Probe::Pending);CHECK(reader.poll(1,2)==Probe::Pending);reader.reset();CHECK(fakeMemory::deleted==1);
}
int main(int argc,char**){
    try{
        if(argc>1){fakeMemory::reset();time_stop::FrozenReader reader;CHECK(reader.poll(1,1)==time_stop::Probe::Unsupported);CHECK(fakeMemory::requested==0);CHECK(std::string(reader.reason())=="unsupported-version");CHECK(reader.diagnostics().find("9999.1")!=std::string::npos);}
        else {deferredProbe();run();}
        std::cout<<"PASS: production checked reader, "<<checks<<" assertions; synthetic Native host, no GTA process\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
