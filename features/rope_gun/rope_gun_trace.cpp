#include "rope_gun_trace.h"
#if ENT_ROPE_DIAGNOSTICS
#include "rope_gun_trace_file.h"
#include "../utils.h"
#include <iomanip>

namespace rope_trace {
bool physicalLeftDown() noexcept {return (GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;}
void write(const std::string& line) noexcept {
    try {
        // ENT's existing module-relative path; never use the game's CWD.
        const std::string directory=GetCurrentModulePath()+"Enhanced Native Trainer";
        if(!CreateDirectoryA(directory.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS){
            OutputDebugStringA("[rope-trace] cannot create diagnostic log directory\n");return;
        }
        const std::string filename=directory+"\\rope-first-shot-trace.log";
        int length=MultiByteToWideChar(CP_ACP,0,filename.c_str(),-1,nullptr,0);
        if(!length){OutputDebugStringA("[rope-trace] log path conversion failed\n");return;}
        std::wstring path(static_cast<std::size_t>(length),L'\0');
        if(!MultiByteToWideChar(CP_ACP,0,filename.c_str(),-1,&path[0],length))return;
        path.resize(static_cast<std::size_t>(length-1));
        SYSTEMTIME time{};GetSystemTime(&time);
        static const ULONGLONG session=GetTickCount64();
        std::ostringstream out;out<<"utc="<<time.wYear<<"-"<<std::setfill('0')<<std::setw(2)<<time.wMonth<<"-"<<std::setw(2)<<time.wDay
            <<"T"<<std::setw(2)<<time.wHour<<":"<<std::setw(2)<<time.wMinute<<":"<<std::setw(2)<<time.wSecond<<"."<<std::setw(3)<<time.wMilliseconds
            <<"Z session="<<session<<" tick_ms="<<GetTickCount64()<<" pid="<<GetCurrentProcessId()<<" thread="<<GetCurrentThreadId()<<" "<<line<<"\r\n";
        DWORD error=0;
        if(!rope_trace_file::append(path,out.str(),error)){
            std::ostringstream message;message<<"[rope-trace] durable log append failed error="<<error<<"\n";
            OutputDebugStringA(message.str().c_str());
        }
    }catch(...){OutputDebugStringA("[rope-trace] diagnostic sink failed\n");}
}
// Hash table is derived from the pinned SDK, not obtained with another Native.
const char* nativeHash(const char* name) noexcept {
    struct Entry {const char* name;const char* hash;};
    static const Entry entries[]={
        {"CAMERA::GET_GAMEPLAY_CAM_COORD","0x14D6F5678D8F1B37"},
        {"CAMERA::GET_GAMEPLAY_CAM_ROT","0x837765A25378F0BB"},
        {"ENTITY::DOES_ENTITY_EXIST","0x7239B21A38F536BA"},
        {"ENTITY::GET_ENTITY_MODEL","0x9F47B058362C84B5"},
        {"ENTITY::GET_ENTITY_TYPE","0x8ACD366038D14505"},
        {"ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS","0x2274BC1C4885E333"},
        {"ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS","0x1899F328B0E12848"},
        {"ENTITY::IS_ENTITY_DEAD","0x5F9532F3B5CC2551"},
        {"GRAPHICS::DRAW_LINE","0x6B7256074AE34680"},
        {"MISC::GET_FRAME_TIME","0x15C40837039FFAF7"},
        {"MISC::GET_GAME_TIMER","0x9CD27B0045628463"},
        {"MISC::GET_HASH_KEY","0xD24D37CC275948CC"},
        {"PAD::DISABLE_CONTROL_ACTION","0xFE99B66D079CF6BC"},
        {"PAD::IS_DISABLED_CONTROL_PRESSED","0xE2587F8CBBD87B1D"},
        {"PED::GET_VEHICLE_PED_IS_IN","0x9A9112A0FE9A4713"},
        {"PED::IS_PED_A_PLAYER","0x12534C348C6CB68B"},
        {"PED::IS_PED_DEAD_OR_DYING","0x3317DEDB88C95038"},
        {"PLAYER::DISABLE_PLAYER_FIRING","0x5E6CC07646BBEAB8"},
        {"PLAYER::PLAYER_ID","0x4F8644AF03D0E0D6"},
        {"PLAYER::PLAYER_PED_ID","0xD80958FC74E988A6"},
        {"SHAPETEST::GET_SHAPE_TEST_RESULT","0x3D87450E15D98694"},
        {"SHAPETEST::START_SHAPE_TEST_LOS_PROBE","0x7EE9F5D83DD4F90E"},
        {"VEHICLE::GET_PED_IN_VEHICLE_SEAT","0xBB40DD2270B65366"},
        {"VEHICLE::GET_VEHICLE_MODEL_NUMBER_OF_SEATS","0x2AD93716F184EDA4"},
        {"WEAPON::GET_CURRENT_PED_WEAPON","0x3A87E44BB9A01D54"},
    };
    for(const auto& entry:entries)if(std::strcmp(name,entry.name)==0)return entry.hash;
    return "n/a";
}
}

#endif // ENT_ROPE_DIAGNOSTICS
