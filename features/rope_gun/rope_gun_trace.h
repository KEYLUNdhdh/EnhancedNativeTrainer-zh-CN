#pragma once

// Production builds keep synchronous Native tracing disabled.
#ifndef ENT_ROPE_DIAGNOSTICS
#define ENT_ROPE_DIAGNOSTICS 0
#endif
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <tuple>
#include <type_traits>

// Diagnostic bookkeeping only. No GTA Native is called by this logger.
namespace rope_trace {
void write(const std::string& line) noexcept;
bool physicalLeftDown() noexcept;
const char* nativeHash(const char* name) noexcept;
struct State {
    bool enabled=ENT_ROPE_DIAGNOSTICS!=0,feature=false,lastFeature=false,lastMouse=false,inputFrame=false,force=false;
    std::uint64_t frame=0,sequence=0,attemptSerial=0,inputAttempt=0,currentAttempt=0,queryAttempt=0,lastShotAttempt=0,pendingAttempt=0;
    int markerFrames=0;
    std::string context,lastInput;
};
inline State state;
inline bool capturing(){return state.enabled&&state.feature&&(state.force||state.inputFrame);}
inline std::string prefix(const char* stage,const char* edge,std::uint64_t call,const char* name){
    std::ostringstream out;out<<"[rope-trace] stage="<<stage<<" edge="<<edge<<" call="<<call
        <<" frame="<<state.frame<<" attempt="<<state.currentAttempt<<" native="<<name
        <<" hash="<<nativeHash(name)<<" "<<state.context;return out.str();
}
inline std::uint64_t pre(const char* stage,const char* name,const std::string& args,bool force=false){
    if(!capturing()&&!(force&&state.enabled&&state.feature))return 0;
    auto id=++state.sequence;write(prefix(stage,"PRE",id,name)+" args=["+args+"]");return id;
}
inline void post(const char* stage,const char* name,std::uint64_t id,const std::string& result){
    if(id)write(prefix(stage,"POST",id,name)+" "+result);
}
inline void note(const char* stage,const char* name,const std::string& fields,bool force=false){
    if(capturing()||(force&&state.enabled&&state.feature))write(prefix(stage,"STATE",0,name)+" "+fields);
}
struct Scope {
    bool oldForce;std::uint64_t oldAttempt;
    explicit Scope(bool force=true,std::uint64_t attempt=0):oldForce(state.force),oldAttempt(state.currentAttempt){
        state.force=state.force||force;if(attempt)state.currentAttempt=attempt;
    }
    ~Scope(){state.force=oldForce;state.currentAttempt=oldAttempt;}
};
struct CleanupScope {
    bool previous;
    explicit CleanupScope(bool resources):previous(state.feature){state.feature=state.feature||resources;}
    ~CleanupScope(){state.feature=previous;}
};
inline void frameStart(bool feature){
    ++state.frame;bool mouse=feature&&physicalLeftDown();
    state.inputFrame=feature&&(feature!=state.lastFeature||mouse!=state.lastMouse);
    if(feature&&mouse&&!state.lastMouse)state.inputAttempt=++state.attemptSerial;
    state.feature=feature;state.currentAttempt=state.inputAttempt;
    state.lastFeature=feature;state.lastMouse=mouse;
}
inline void shotStarted(){
    if(!state.inputFrame||!state.lastMouse||state.inputAttempt==state.lastShotAttempt)state.inputAttempt=++state.attemptSerial;
    state.currentAttempt=state.inputAttempt;state.lastShotAttempt=state.inputAttempt;state.queryAttempt=state.inputAttempt;
}
template<class T> void value(std::ostream& out,const T& v){
    if constexpr(std::is_floating_point_v<T>)out<<std::setprecision(std::numeric_limits<T>::max_digits10)<<v;
    else if constexpr(std::is_arithmetic_v<T>||std::is_pointer_v<T>||std::is_null_pointer_v<T>)out<<v;
    else {out<<"(";value(out,v.x);out<<",";value(out,v.y);out<<",";value(out,v.z);out<<")";}
}

template<class Tuple> void pointerValues(std::ostream& out,const char* name,const Tuple& args){
    if constexpr(std::tuple_size_v<Tuple> == 1){
        using First=std::tuple_element_t<0,Tuple>;
        if constexpr(std::is_pointer_v<First>&&std::is_integral_v<std::remove_pointer_t<First>>){
            if(std::strcmp(name,"PHYSICS::DOES_ROPE_EXIST")==0||std::strcmp(name,"PHYSICS::DELETE_ROPE")==0||std::strcmp(name,"ENTITY::DELETE_ENTITY")==0){
                auto p=std::get<0>(args);if(p)out<<" pointed_handle="<<*p;
            }
        }
    }
}
template<class F,class... Args> auto call(const char* stage,const char* name,F fn,Args... args)->std::invoke_result_t<F,Args...>{
    using Result=std::invoke_result_t<F,Args...>;
    if(!capturing())return fn(args...);
    std::ostringstream fields;int index=0;((fields<<(index++?",":""),value(fields,args)),...);(void)index;
    auto tuple=std::make_tuple(args...);pointerValues(fields,name,tuple);
    auto id=pre(stage,name,fields.str());
    if constexpr(std::is_void_v<Result>){fn(args...);std::ostringstream output;output<<"returned=void";pointerValues(output,name,tuple);post(stage,name,id,output.str());}
    else {
        auto result=fn(args...);std::ostringstream output;output<<"result=";value(output,result);pointerValues(output,name,tuple);
        if constexpr(sizeof...(Args)==3&&std::is_integral_v<Result>){
            using Second=std::tuple_element_t<1,std::tuple<Args...>>;
            if constexpr(std::is_pointer_v<Second>&&std::is_integral_v<std::remove_pointer_t<Second>>){
                if(std::strcmp(name,"WEAPON::GET_CURRENT_PED_WEAPON")==0&&result){
                    auto weapon=std::get<1>(std::make_tuple(args...));if(weapon)output<<" weapon="<<*weapon;
                }
            }
        }
        post(stage,name,id,output.str());return result;
    }
}
template<class Result,class... Params,class... Args> Result callArgs(const char* stage,const char* name,Result(*fn)(Params...),std::tuple<Args...> args){
    static_assert(sizeof...(Params)==sizeof...(Args),"Native argument count changed");
    // Log the actual declared Native parameter types, retaining the conversions
    // the original direct call performs (including integer literal -> float).
    return std::apply([&](auto... values){return call(stage,name,fn,static_cast<Params>(values)...);},args);
}
template<class F> bool decision(F fn,std::uint64_t id,bool& armed){
    bool trigger=fn();post("D02","shot.sample",id,std::string("trigger=")+(trigger?"1":"0")+" armed_after="+(armed?"1":"0"));return trigger;
}
}
#if ENT_ROPE_DIAGNOSTICS
#define ROPE_TRACE_NATIVE(stage, native, ...) rope_trace::callArgs(stage, #native, native, std::make_tuple(__VA_ARGS__))
#define ROPE_TRACE_DECISION(expression) rope_trace::decision([&](){return expression;},traceInput,shot.armed)

#else
#define ROPE_TRACE_NATIVE(stage, native, ...) native(__VA_ARGS__)
#define ROPE_TRACE_DECISION(expression) (expression)
#endif
