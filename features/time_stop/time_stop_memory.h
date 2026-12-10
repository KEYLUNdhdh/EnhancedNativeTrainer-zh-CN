#pragma once
#include "../../inc/types.h"
#include "time_stop_controller.h"
#include <string>

namespace time_stop {
// Read-only CEntity layout access. Known exe version + a disposable native
// freeze/read/unfreeze probe are BOTH required before reading world entities.
class FrozenReader {
    Probe status=Probe::Pending;
    bool started=false, versionChecked=false;
    Tick began=0;
    Hash probeModel=0;
    Entity probeEntity=0;
    std::uintptr_t probeAddress=0;
    enum class Stage { LoadModel,ClearWait,FreezeWait,UnfreezeWait };
    Stage stage=Stage::LoadModel;
    Tick issuedFrame=0,issuedAt=0;
    bool rotorScanned=false;
    int rotorField=0;
    const char* statusReason="not-started";
    std::string detectedVersion="unknown";
    unsigned char probeBefore=0,probeOn=0,probeOff=0;
    bool versionAllowed();
    void findRotorField();
    void dispose();
    Probe fail(const char* reason);
public:
    FrozenReader()=default;
    FrozenReader(const FrozenReader&)=delete;
    FrozenReader& operator=(const FrozenReader&)=delete;
    Probe poll(Ped player,Tick now);
    bool frozen(Entity entity,bool& result)const;
    std::uintptr_t address(Entity entity)const;
    bool rotorSpeed(Entity entity,float& result);
    const char* reason()const{return statusReason;}
    std::string diagnostics()const;
    void retry();
    void reset();
};
}
