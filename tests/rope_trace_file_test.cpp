// Real Windows sink linked unchanged, replacing only ENT's module path binding.
#include <windows.h>
#include <iostream>
#include <string>
#include "../features/rope_gun/rope_gun_trace.h"
#include "../features/rope_gun/rope_gun_trace_file.h"
std::string logBase;
std::string GetCurrentModulePath(){return logBase;}
int fatalCall(int,float,float,float){RaiseException(0xE0425247,EXCEPTION_NONCONTINUABLE,0,nullptr);return 0;}
int terminateCall(int,float,float,float){TerminateProcess(GetCurrentProcess(),79);return 0;}
int normalCall(int,float,float,float){return 7;}
int main(int argc,char** argv){
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    if(argc!=3)return 2;
    logBase=argv[2];if(logBase.back()!='\\')logBase+='\\';
    rope_trace::state.force=true;rope_trace::state.currentAttempt=1;rope_trace::state.context="fixture=real-windows-sink";
    const std::string mode=argv[1];
    if(mode=="error"){
        std::wstring missing(logBase.begin(),logBase.end());missing+=L"missing-parent\\test.log";
        DWORD error=0;bool ok=rope_trace_file::append(missing,"must fail",error);
        if(ok||error==0)return 3;std::cout<<"write_failure_observed="<<error<<'\n';return 0;
    }
    auto fn=mode=="seh"?fatalCall:(mode=="terminate"?terminateCall:normalCall);
    int result=rope_trace::call("D07","ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS",fn,2,1.0f,2.0f,3.0f);
    return result==7?0:4;
}
