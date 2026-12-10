#pragma once
#include <windows.h>
#include <string>

namespace rope_trace_file {
// No CRT stream or destructor is relied upon for persistence. Every completed
// append has passed WriteFile and FlushFileBuffers before this function returns.
inline bool append(const std::wstring& path,const std::string& payload,DWORD& error) noexcept {
    HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,FILE_SHARE_READ,nullptr,
        OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_WRITE_THROUGH,nullptr);
    if(file==INVALID_HANDLE_VALUE){error=GetLastError();return false;}
    LARGE_INTEGER end{};
    if(!SetFilePointerEx(file,end,nullptr,FILE_END)){error=GetLastError();CloseHandle(file);return false;}
    DWORD written=0;BOOL ok=WriteFile(file,payload.data(),static_cast<DWORD>(payload.size()),&written,nullptr);
    if(!ok||written!=payload.size()){error=ok?ERROR_WRITE_FAULT:GetLastError();CloseHandle(file);return false;}
    ok=FlushFileBuffers(file);error=ok?ERROR_SUCCESS:GetLastError();
    if(!CloseHandle(file)&&ok){error=GetLastError();return false;}
    return ok!=FALSE;
}
}
