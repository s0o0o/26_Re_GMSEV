// Test build only. One row per client and request; Python reads after all peers close.
#pragma once
namespace mass_probe {
struct Row { long long dequeue, beforeLock, locked, reply; };
inline long long now() {
    LARGE_INTEGER value;
    QueryPerformanceCounter(&value);
    return value.QuadPart;
}
inline thread_local long long dequeued=0;
inline Row* mapping() {
    static auto data=[]() -> Row* {
        char name[120]{};
        auto len=GetEnvironmentVariableA("GMSEV_PROBE",name,sizeof name);
        if(!len || len>=sizeof name) return nullptr;
        HANDLE handle=OpenFileMappingA(FILE_MAP_WRITE,FALSE,name);
        if(!handle) return nullptr;
        auto view=MapViewOfFile(handle,FILE_MAP_WRITE,0,0,120000*sizeof(Row));
        CloseHandle(handle);
        return static_cast<Row*>(view);
    }();
    return data;
}
inline void record(int id,unsigned token,long long before,long long locked) {
    if(id<0 || id>=1000 || token<1 || token>120) return;
    if(auto data=mapping()) data[id*120+token-1]={dequeued,before,locked,now()};
}
}
