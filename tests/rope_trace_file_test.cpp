// Real Windows sink linked unchanged, replacing only ENT's module path binding.
#include <windows.h>
#include <iostream>
#include <string>
#include <chrono>
#include "../features/rope_gun/rope_gun_trace.h"
#include "../features/rope_gun/rope_gun_trace_file.h"
std::string logBase;
std::string GetCurrentModulePath(){return logBase;}
int fatalCall(int,float,float,float){RaiseException(0xE0425247,EXCEPTION_NONCONTINUABLE,0,nullptr);return 0;}
int terminateCall(int,float,float,float){TerminateProcess(GetCurrentProcess(),79);return 0;}
int normalCall(int,float,float,float){return 7;}
int waitCall(int,float,float,float){std::cout<<"WAITING_NATIVE"<<std::endl;Sleep(INFINITE);return 0;}
int main(int argc,char** argv){
    SetErrorMode(SEM_NOGPFAULTERRORBOX|SEM_FAILCRITICALERRORS);
    if(argc!=3)return 2;
    logBase=argv[2];if(logBase.back()!='\\')logBase+='\\';
    rope_trace::state.feature=true;rope_trace::state.force=true;rope_trace::state.currentAttempt=1;rope_trace::state.context="fixture=real-windows-ring";
    const std::string mode=argv[1];
    if(mode=="error"){
        std::wstring missing(logBase.begin(),logBase.end());missing+=L"missing-parent\\test.log";
        rope_trace_file::Ring ring;DWORD error=0;bool ok=ring.open(missing.c_str(),error);
        if(ok||error==0)return 3;std::cout<<"write_failure_observed="<<error<<'\n';return 0;
    }
    if(mode=="disabled")rope_trace::state.feature=false;
    if(mode=="wrap"||mode=="benchmark"){
        int count=mode=="wrap"?9000:10000;
        // Warm up mapping allocation separately from the call-path measurement.
        rope_trace::call("D07","ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS",normalCall,2,1.0f,2.0f,3.0f);
        auto start=std::chrono::steady_clock::now();
        for(int i=0;i<count;++i)rope_trace::call("M02","ENTITY::APPLY_FORCE_TO_ENTITY",normalCall,2,1.0f,2.0f,3.0f);
        double microseconds=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
        std::cout<<"call_pairs="<<count<<" microseconds_per_pair="<<microseconds/count<<std::endl;
    }
    auto fn=(mode=="seh"||mode=="wrap")?fatalCall:(mode=="terminate"?terminateCall:(mode=="live"?waitCall:normalCall));
    int result=rope_trace::call("D07","ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS",fn,2,1.0f,2.0f,3.0f);
    return result==7?0:4;
}
