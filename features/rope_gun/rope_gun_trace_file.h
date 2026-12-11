#pragma once
#include <windows.h>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace rope_trace_file {
constexpr std::uint32_t HeaderBytes=4096,SlotBytes=2048,Capacity=8192;
struct Header {
    char magic[8];
    std::uint32_t version,headerBytes,slotBytes,capacity,pid,flags;
    std::uint64_t session,utcFileTime;
    volatile LONG64 published;
    std::uint64_t reserved;
};
struct alignas(64) Slot {
    volatile LONG64 committed;
    std::uint32_t length,checksum;
    char text[SlotBytes-16];
};
static_assert(sizeof(Header)==64&&offsetof(Header,published)==48,"ring header ABI");
static_assert(sizeof(Slot)==SlotBytes&&offsetof(Slot,text)==16,"ring slot ABI");
inline std::uint32_t checksum(const char* data,std::size_t count) noexcept {
    std::uint32_t hash=2166136261u;
    for(std::size_t i=0;i<count;++i)hash=(hash^static_cast<unsigned char>(data[i]))*16777619u;
    return hash;
}
// File-backed pages remain recoverable through the Windows cache after producer
// termination. This is not a promise of durability across power/system failure.
class Ring {
    HANDLE file_=INVALID_HANDLE_VALUE,mapping_=nullptr;
    unsigned char* view_=nullptr;
    std::uint64_t sequence_=0,session_=0;
    SRWLOCK lock_=SRWLOCK_INIT;
    static constexpr std::size_t Bytes=HeaderBytes+static_cast<std::size_t>(SlotBytes)*Capacity;
    static int mappingFault(EXCEPTION_POINTERS* p,const void* view) noexcept {
        if(p->ExceptionRecord->ExceptionCode!=EXCEPTION_IN_PAGE_ERROR||p->ExceptionRecord->NumberParameters<2)return EXCEPTION_CONTINUE_SEARCH;
        auto address=p->ExceptionRecord->ExceptionInformation[1];auto base=reinterpret_cast<ULONG_PTR>(view);
        return address>=base&&address-base<Bytes?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH;
    }
    bool initialize() noexcept {
        __try {
            std::memset(view_,0,Bytes); // Preallocate/touch once on enable.
            auto h=reinterpret_cast<Header*>(view_);
            std::memcpy(h->magic,"ENTRNG2",8);h->version=2;h->headerBytes=HeaderBytes;
            h->slotBytes=SlotBytes;h->capacity=Capacity;h->pid=GetCurrentProcessId();
            session_=GetTickCount64();h->session=session_;FILETIME time{};GetSystemTimeAsFileTime(&time);
            h->utcFileTime=(static_cast<std::uint64_t>(time.dwHighDateTime)<<32)|time.dwLowDateTime;
            return true;
        }__except(mappingFault(GetExceptionInformation(),view_)){return false;}
    }
    bool publish(const char* text,std::size_t length) noexcept {
        __try {
            auto slot=reinterpret_cast<Slot*>(view_+HeaderBytes)+sequence_%Capacity;
            InterlockedExchange64(&slot->committed,0);
            constexpr std::size_t limit=sizeof(slot->text)-1;
            bool truncated=length>limit;if(truncated)length=limit;
            std::memcpy(slot->text,text,length);slot->text[length]='\0';
            if(truncated){constexpr char mark[]=" [truncated]";std::memcpy(slot->text+length-(sizeof(mark)-1),mark,sizeof(mark)-1);}
            slot->length=static_cast<std::uint32_t>(length);slot->checksum=checksum(slot->text,length);
            auto sequence=static_cast<LONG64>(++sequence_);
            InterlockedExchange64(&slot->committed,sequence);
            InterlockedExchange64(&reinterpret_cast<Header*>(view_)->published,sequence);
            return true;
        }__except(mappingFault(GetExceptionInformation(),view_)){return false;}
    }
public:
    Ring()=default;Ring(const Ring&)=delete;Ring& operator=(const Ring&)=delete;
    ~Ring(){close();}
    bool open(const wchar_t* path,DWORD& error) noexcept {
        if(view_){error=ERROR_ALREADY_EXISTS;return false;}
        file_=CreateFileW(path,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file_==INVALID_HANDLE_VALUE){error=GetLastError();return false;}
        LARGE_INTEGER size{};size.QuadPart=Bytes;
        if(!SetFilePointerEx(file_,size,nullptr,FILE_BEGIN)||!SetEndOfFile(file_)){error=GetLastError();close();return false;}
        mapping_=CreateFileMappingW(file_,nullptr,PAGE_READWRITE,0,0,nullptr);
        if(!mapping_){error=GetLastError();close();return false;}
        view_=static_cast<unsigned char*>(MapViewOfFile(mapping_,FILE_MAP_WRITE|FILE_MAP_READ,0,0,Bytes));
        if(!view_){error=GetLastError();close();return false;}
        if(!initialize()){error=ERROR_WRITE_FAULT;close();return false;}
        sequence_=0;error=ERROR_SUCCESS;return true;
    }
    bool append(std::string_view text) noexcept {
        if(!view_)return false;
        AcquireSRWLockExclusive(&lock_);bool ok=publish(text.data(),text.size());ReleaseSRWLockExclusive(&lock_);return ok;
    }
    bool isOpen() const noexcept {return view_!=nullptr;}
    std::uint64_t session() const noexcept {return session_;}
    void close() noexcept {
        // No per-record file I/O or explicit flushing.
        if(view_){UnmapViewOfFile(view_);view_=nullptr;}
        if(mapping_){CloseHandle(mapping_);mapping_=nullptr;}
        if(file_!=INVALID_HANDLE_VALUE){CloseHandle(file_);file_=INVALID_HANDLE_VALUE;}
    }
};
}
