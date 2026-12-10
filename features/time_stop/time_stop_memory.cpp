// Adapted read-only layout fact from SHVDN Enhanced, not its memory writers.
// See third-party-notices/time-stop-shvdne.txt (zlib license and pinned source).
/*
Copyright (C) 2015 crosire, kagikn
Copyright (C) 2025 Chiheb-Bacha

This software is  provided 'as-is', without any express  or implied  warranty. In no event will the
authors be held liable for any damages arising from the use of this software.
Permission  is granted  to anyone  to use  this software  for  any  purpose,  including  commercial
applications, and to alter it and redistribute it freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not claim that you  wrote the
     original  software. If you use this  software  in a product, an  acknowledgment in the product
     documentation would be appreciated but is not required.
  2. Altered source versions must  be plainly  marked as such, and  must not be  misrepresented  as
     being the original software.
  3. This notice may not be removed or altered from any source distribution.

Altered version: ENT C++ read-only adapter with version admission, a native
readback probe and checked process reads; no SHVDNE memory setters are used.
*/
#include "time_stop_memory.h"
#include "time_stop_layout.h"
#include "../../inc/main.h"
#include "../../inc/natives.h"
#include "../utils.h"
#include <windows.h>
#include <vector>
#include <cmath>
#include <sstream>
#pragma comment(lib,"version.lib")

namespace time_stop {
namespace {
bool readByte(std::uintptr_t location,unsigned char& value){
    SIZE_T got=0;
    return location&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<LPCVOID>(location),&value,sizeof(value),&got)&&got==sizeof(value);
}
bool readBlock(std::uintptr_t location,void* destination,std::size_t n){
    SIZE_T got=0;
    return location&&ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<LPCVOID>(location),destination,n,&got)&&got==n;
}
}
bool FrozenReader::versionAllowed(){
    if(!IsEnhanced()){statusReason="not-enhanced";return false;}
    statusReason="executable-version-unavailable";
    wchar_t path[MAX_PATH]{};
    DWORD pathLength=GetModuleFileNameW(nullptr,path,MAX_PATH);
    if(!pathLength||pathLength>=MAX_PATH)return false;
    DWORD ignored=0;DWORD n=GetFileVersionInfoSizeW(path,&ignored);
    if(!n||n>1024*1024)return false;
    std::vector<unsigned char> data(n);
    if(!GetFileVersionInfoW(path,0,n,data.data()))return false;
    VS_FIXEDFILEINFO* info=nullptr;UINT length=0;
    if(!VerQueryValueW(data.data(),L"\\",reinterpret_cast<void**>(&info),&length)||!info||length<sizeof(*info))return false;
    std::ostringstream version;version<<HIWORD(info->dwFileVersionMS)<<'.'<<LOWORD(info->dwFileVersionMS)<<'.'<<HIWORD(info->dwFileVersionLS)<<'.'<<LOWORD(info->dwFileVersionLS);
    detectedVersion=version.str();statusReason="unsupported-version";
    // Layout is a candidate only: each running version must still pass the
    // native readback probe. Unknown versions never read a guessed world field.
    return HIWORD(info->dwFileVersionMS)==1&&LOWORD(info->dwFileVersionMS)==0&&
        ((HIWORD(info->dwFileVersionLS)==1013&&LOWORD(info->dwFileVersionLS)==34)||
         (HIWORD(info->dwFileVersionLS)==1158&&LOWORD(info->dwFileVersionLS)==16));
}
std::uintptr_t FrozenReader::address(Entity entity)const{
    return entity?reinterpret_cast<std::uintptr_t>(getScriptHandleBaseAddress(entity)):0;
}
bool FrozenReader::frozen(Entity entity,bool& result)const{
    if(status!=Probe::Ready)return false;
    auto base=address(entity);unsigned char flags=0;
    if(!base||!readByte(base+0x2e,flags))return false;
    result=(flags&2u)!=0;return true;
}
void FrozenReader::findRotorField(){
    rotorScanned=true;rotorField=0;
    auto base=reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
    IMAGE_DOS_HEADER dos{};IMAGE_NT_HEADERS64 nt{};
    if(!readBlock(base,&dos,sizeof(dos))||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<=0||dos.e_lfanew>1024*1024||
       !readBlock(base+dos.e_lfanew,&nt,sizeof(nt))||nt.Signature!=IMAGE_NT_SIGNATURE||nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||nt.FileHeader.NumberOfSections>128)return;
    std::uintptr_t sections=base+dos.e_lfanew+sizeof(DWORD)+sizeof(IMAGE_FILE_HEADER)+nt.FileHeader.SizeOfOptionalHeader;
    int found=0;
    for(unsigned i=0;i<nt.FileHeader.NumberOfSections;++i){
        IMAGE_SECTION_HEADER section{};
        if(!readBlock(sections+i*sizeof(section),&section,sizeof(section)))return;
        if(!(section.Characteristics&IMAGE_SCN_CNT_CODE))continue;
        std::size_t n=section.Misc.VirtualSize;
        if(!n||n>256u*1024u*1024u||section.VirtualAddress>=nt.OptionalHeader.SizeOfImage||n>nt.OptionalHeader.SizeOfImage-section.VirtualAddress)return;
        std::vector<unsigned char> code(n);
        if(!readBlock(base+section.VirtualAddress,code.data(),n))return;
        int offset=rotorOffset(code.data(),code.size());
        if(offset<0||(offset&&found))return;
        if(offset)found=offset;
    }
    rotorField=found;
}
bool FrozenReader::rotorSpeed(Entity entity,float& result){
    if(status!=Probe::Ready)return false;
    if(!rotorScanned)findRotorField();
    auto base=address(entity);
    if(!rotorField||!base||!readBlock(base+rotorField,&result,sizeof(result)))return false;
    return std::isfinite(result)&&result>=0&&result<=2;
}
void FrozenReader::dispose(){
    if(probeEntity&&ENTITY::DOES_ENTITY_EXIST(probeEntity))ENTITY::DELETE_ENTITY(&probeEntity);
    probeEntity=0;
    if(probeModel)STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(probeModel);
    probeModel=0;
}
Probe FrozenReader::poll(Ped player,Tick now){
    if(status!=Probe::Pending)return status;
    if(!versionChecked){versionChecked=true;if(!versionAllowed()){status=Probe::Unsupported;return status;}}
    if(!started){started=true;began=now;statusReason="loading-probe-model";probeModel=MISC::GET_HASH_KEY("prop_beachball_02");STREAMING::REQUEST_MODEL(probeModel);return status;}
    if(static_cast<Tick>(now-began)>3000){dispose();statusReason="probe-model-timeout";status=Probe::Unsupported;return status;}
    if(!STREAMING::HAS_MODEL_LOADED(probeModel))return status;
    Vector3 p=ENTITY::GET_ENTITY_COORDS(player,TRUE);
    probeEntity=OBJECT::CREATE_OBJECT_NO_OFFSET(probeModel,p.x,p.y,p.z-10.0f,FALSE,FALSE,FALSE,0);
    if(!probeEntity){dispose();statusReason="probe-object-create-failed";status=Probe::Unsupported;return status;}
    ENTITY::SET_ENTITY_VISIBLE(probeEntity,FALSE,FALSE);
    ENTITY::SET_ENTITY_COLLISION(probeEntity,FALSE,FALSE);
    ENTITY::FREEZE_ENTITY_POSITION(probeEntity,FALSE);
    auto base=address(probeEntity);
    bool ok=false;statusReason="probe-address-null";
    if(base){statusReason="probe-baseline-read-failed";if(readByte(base+0x2e,probeBefore)){statusReason="probe-baseline-frozen";ok=!(probeBefore&2u);}}
    if(ok){
        ENTITY::FREEZE_ENTITY_POSITION(probeEntity,TRUE);
        ok=readByte(base+0x2e,probeOn)&&(probeOn&2u);statusReason="probe-freeze-readback-failed";
        ENTITY::FREEZE_ENTITY_POSITION(probeEntity,FALSE);
        bool offOk=readByte(base+0x2e,probeOff)&&!(probeOff&2u);
        if(ok&&!offOk)statusReason="probe-unfreeze-readback-failed";
        ok=offOk&&ok;
    }
    if(ok)statusReason="ready";
    dispose();status=ok?Probe::Ready:Probe::Unsupported;return status;
}
std::string FrozenReader::diagnostics()const{
    std::ostringstream out;out<<"reader="<<(status==Probe::Ready?"ready":status==Probe::Pending?"pending":"unsupported")<<" reason="<<statusReason<<" exe_version="<<detectedVersion
        <<" frozen_offset=0x2e mask=0x02 probe_bytes="<<static_cast<unsigned>(probeBefore)<<','<<static_cast<unsigned>(probeOn)<<','<<static_cast<unsigned>(probeOff);
    return out.str();
}
void FrozenReader::reset(){dispose();status=Probe::Pending;started=false;versionChecked=false;rotorScanned=false;rotorField=0;statusReason="not-started";detectedVersion="unknown";probeBefore=probeOn=probeOff=0;}
}
