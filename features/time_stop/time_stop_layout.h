#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace time_stop {
// SHVDNE Enhanced rotor getter instruction shape. A match is evidence only on
// an admitted executable version. Multiple/invalid matches are rejected.
inline int rotorOffset(const unsigned char* bytes,std::size_t n){
    int result=0;
    if(!bytes)return 0;
    for(std::size_t i=0;i+12<=n;++i){
        if(bytes[i]!=0xf3||bytes[i+1]!=0x0f||bytes[i+2]!=0x10||bytes[i+3]!=0x96||
           bytes[i+8]!=0xf3||bytes[i+9]!=0x0f||bytes[i+10]!=0x10||bytes[i+11]!=0x25)continue;
        std::int32_t offset=0;std::memcpy(&offset,bytes+i+4,sizeof(offset));
        if(result||offset<0x200||offset>0x4000||(offset%4))return -1;
        result=offset;
    }
    return result;
}
}
