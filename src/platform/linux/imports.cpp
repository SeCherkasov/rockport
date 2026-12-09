// Native implementations of the legacy 32-bit service boundary.
// This is linked into an ELF process; no Windows loader or DLL is used.
#include <SDL2/SDL.h>
#include "platform/heap.h"
#include "platform/perf_capture.h"
#include "game/input/replay/bench_audio.h"
#include "platform/win32/render_fp_environment.h"
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdarg>
#include <ctime>
#include <cwctype>
#include <dlfcn.h>
#include <locale.h>
#include <list>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fcntl.h>
#include <glob.h>
#include <mutex>
#include <memory>
#include <pthread.h>
#include <poll.h>
#include <sys/timerfd.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <thread>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "core/log.h"
#include "core/config.h"
#include "platform/legacy_abi.h"

namespace nfs::replay { [[noreturn]] void BenchFailure(const char* reason); }

namespace {
using U=unsigned;
U Tick();
template<class T=void> T* Ptr(U p) { return reinterpret_cast<T*>(p); }
template<class T> U Word(T* p) { return reinterpret_cast<U>(p); }
thread_local U lastError=0;
U Error(int value=errno) { lastError=value==ENOENT?2:value==EACCES?5:value==EEXIST?183:value; return 0; }
std::string Path(const char* text) {
    std::string s=text?text:""; std::replace(s.begin(),s.end(),'\\','/');
    if(s.size()>2 && s[1]==':') s.erase(0,2);
    if(std::filesystem::exists(s))return s;
    // Retail assets and generated save names use Windows case semantics.
    std::filesystem::path out=s.starts_with('/')?"/":".";
    for(const auto& part:std::filesystem::path(s).relative_path()) {
        auto exact=out/part;
        if(std::filesystem::exists(exact)) {out=exact;continue;}
        std::error_code error; bool found=false;
        for(const auto& entry:std::filesystem::directory_iterator(out,error)) {
            if(strcasecmp(entry.path().filename().c_str(),part.c_str())==0) {out=entry.path();found=true;break;}
        }
        if(!found)out/=part;
    }
    return out.string();
}
std::string LegacyPath(std::string path){
    if(path.starts_with('/'))path="C:"+path;
    std::replace(path.begin(),path.end(),'/','\\');return path;
}
U CopyPath(const std::string& path,U out,U size){
    if(size<=path.size())return path.size()+1;
    memcpy(Ptr(out),path.c_str(),path.size()+1);return path.size();
}
struct Handle;
std::mutex handleRegistryMutex;
std::unordered_set<Handle*> liveHandles;
struct Handle {
    enum Kind {File,Event,Semaphore,Mutex,Thread,Timer,Search,Process} kind;
    std::atomic<U> references{1};
    int fd=-1; std::mutex mutex; std::condition_variable changed;
    bool manual=false,signal=false,finished=false,closed=false; U owner=0,recursion=0; long count=0,maximum=0;
    U code=259,id=0; std::thread thread; std::vector<std::string> paths; size_t next=0;
    explicit Handle(Kind k):kind(k){std::lock_guard lock(handleRegistryMutex);liveHandles.insert(this);}
    ~Handle(){if(fd>=0)close(fd);if(thread.joinable())thread.detach();}
};
Handle* H(U v) {return Ptr<Handle>(v);}
void ReleaseHandle(Handle* h){
    bool destroy;
    {std::lock_guard lock(handleRegistryMutex);destroy=h->references.fetch_sub(1)==1;if(destroy)liveHandles.erase(h);}
    if(destroy)delete h;
}
Handle* RetainHandle(U value){
    std::lock_guard lock(handleRegistryMutex);auto* h=H(value);
    if(!liveHandles.contains(h))return nullptr;
    h->references.fetch_add(1);return h;
}
thread_local Handle* currentThreadHandle=nullptr;
Handle* CurrentThreadHandle(){
    if(!currentThreadHandle){currentThreadHandle=new Handle(Handle::Thread);currentThreadHandle->id=syscall(SYS_gettid);}
    return currentThreadHandle;
}
U FileDescriptor(int fd) { if(fd<0){Error();return ~0u;}auto* h=new Handle(Handle::File);h->fd=fd;return Word(h);}
bool TimerReady(Handle* h){pollfd descriptor{h->fd,POLLIN,0};return h->signal||poll(&descriptor,1,0)>0;}
void ConsumeTimer(Handle* h){unsigned long long expirations;read(h->fd,&expirations,sizeof(expirations));h->signal=h->manual;}
U Wait(Handle* h,U timeout) {
    if(!h || h==reinterpret_cast<Handle*>(~0u))return ~0u;
    if(h->kind==Handle::Timer){
        U start=Tick();
        for(;;){
            {std::lock_guard lock(h->mutex);if(TimerReady(h)){ConsumeTimer(h);return 0;}}
            U elapsed=Tick()-start;if(timeout!=~0u&&elapsed>=timeout)return 258;
            pollfd descriptor{h->fd,POLLIN,0};
            int result=poll(&descriptor,1,timeout==~0u?-1:std::min<U>(timeout-elapsed,0x7fffffffu));
            if(result<0&&errno!=EINTR)return ~0u;
        }
    }
    std::unique_lock lock(h->mutex);
    auto ready=[&]{return h->kind==Handle::Thread?h->finished:h->kind==Handle::Semaphore?h->count>0:(h->signal||(h->kind==Handle::Mutex&&h->owner==static_cast<U>(syscall(SYS_gettid))));};
    if(timeout==~0u)h->changed.wait(lock,ready);
    else if(!h->changed.wait_for(lock,std::chrono::milliseconds(timeout),ready))return 258;
    if(h->kind==Handle::Mutex){h->owner=syscall(SYS_gettid);++h->recursion;h->signal=false;}
    else if(h->kind==Handle::Semaphore)--h->count;
    else if(h->kind!=Handle::Thread && !h->manual)h->signal=false;
    return 0;
}
U FillFind(Handle* h,U entry) {
    if(h->next==h->paths.size()) {lastError=18;return 0;}
    const auto& name=h->paths[h->next++];struct stat st{};if(stat(name.c_str(),&st))return Error();
    auto* out=Ptr<unsigned char>(entry); memset(out,0,320);
    *reinterpret_cast<U*>(out)=S_ISDIR(st.st_mode)?16:32;
    *reinterpret_cast<U*>(out+28)=static_cast<U>(static_cast<unsigned long long>(st.st_size)>>32);
    *reinterpret_cast<U*>(out+32)=st.st_size;
    snprintf(reinterpret_cast<char*>(out+44),260,"%s",std::filesystem::path(name).filename().c_str());return 1;
}
struct Message {U window,message,first,second,time;int x,y;};
std::deque<Message> messages;
using WindowProc=int NFS_PLATFORM_CALL(void*,U,U,int);
WindowProc* windowProc=nullptr;
SDL_Window* activeWindow=nullptr;
// Legacy workers can still query time while the main thread tears SDL down.
U Tick(){
    static const auto epoch=std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-epoch).count();
}
U TextControlCharacter(SDL_Keycode key) {
    switch (key) {
        case SDLK_BACKSPACE: return '\b';
        case SDLK_RETURN:
        case SDLK_KP_ENTER: return '\r';
        case SDLK_ESCAPE: return '\x1b';
        default: return 0;
    }
}
void Pump() {
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        Message m{};m.window=Word(activeWindow);m.time=Tick();
        if(event.type==SDL_QUIT)m.message=0x12;
        else if(event.type==SDL_WINDOWEVENT) {
            // Capability probes own temporary SDL windows. Their focus/size
            // events must never activate or suspend the game's window.
            if(!activeWindow || event.window.windowID!=SDL_GetWindowID(activeWindow))continue;
            if(event.window.event==SDL_WINDOWEVENT_CLOSE)m.message=0x10;
            else if(event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED||event.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
                m.message=0x1c;m.first=event.window.event==SDL_WINDOWEVENT_FOCUS_GAINED;
                messages.push_back(m);m.message=6;
            }
            else if(event.window.event==SDL_WINDOWEVENT_SIZE_CHANGED||event.window.event==SDL_WINDOWEVENT_SHOWN||event.window.event==SDL_WINDOWEVENT_RESTORED||event.window.event==SDL_WINDOWEVENT_MINIMIZED){
                int width,height;SDL_GetWindowSize(activeWindow,&width,&height);
                m.message=5;m.first=event.window.event==SDL_WINDOWEVENT_MINIMIZED;m.second=width|(height<<16);
            }
            else continue;
        } else if(event.type==SDL_TEXTINPUT) {
            // The reconstructed ANSI window procedure consumes WM_CHAR bytes.
            const auto* text=reinterpret_cast<const unsigned char*>(event.text.text);
            while(*text){
                U code=*text++;unsigned extra=0;
                if((code&0xe0)==0xc0){code&=0x1f;extra=1;}
                else if((code&0xf0)==0xe0){code&=0x0f;extra=2;}
                else if((code&0xf8)==0xf0){code&=7;extra=3;}
                while(extra--&&*text)code=(code<<6)|(*text++&0x3f);
                m.message=0x102;m.first=code<256?code:'?';messages.push_back(m);
            }
            continue;
        } else if(event.type==SDL_KEYDOWN || event.type==SDL_KEYUP) {
            m.message=event.type==SDL_KEYDOWN?0x100:0x101;
            auto key=event.key.keysym.sym;
            m.first=key>=SDLK_a && key<=SDLK_z?key-32:key==SDLK_RETURN?13:key==SDLK_ESCAPE?27:key==SDLK_UP?38:key==SDLK_DOWN?40:key==SDLK_LEFT?37:key==SDLK_RIGHT?39:key;
            m.second=1|(event.key.keysym.scancode<<16);
            const U character = TextControlCharacter(key);
            if (character != 0) {
                m.first = character;
                // SDL_TEXTINPUT only supplies committed text. Preserve the
                // key message and queue its ANSI control character in order.
                if (event.type == SDL_KEYDOWN) {
                    messages.push_back(m);
                    m.message = 0x102; // WM_CHAR
                }
            }
        } else continue;
        messages.push_back(m);
    }
}
#define FN(name,...) U NFS_PLATFORM_CALL I_##name(__VA_ARGS__)
FN(GetLastError){return lastError;}
FN(SetLastError,U value){lastError=value;return 0;}
FN(GetTickCount){return Tick();}
FN(timeGetTime){return Tick();}
FN(timeBeginPeriod,U){return 0;}
FN(timeEndPeriod,U){return 0;}
FN(Sleep,U ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));return 0;}
FN(SleepEx,U ms,U){return I_Sleep(ms);}
FN(QueryPerformanceFrequency,U out){*Ptr<long long>(out)=1000000000LL;return 1;}
FN(QueryPerformanceCounter,U out){*Ptr<long long>(out)=std::chrono::steady_clock::now().time_since_epoch().count();return 1;}
FN(GetCurrentThreadId){return syscall(SYS_gettid);}
FN(GetCurrentProcessId){return getpid();}
FN(GetCurrentProcess){return ~0u;}
FN(GetCurrentThread){return ~1u;}
FN(IsDebuggerPresent){return 0;}
FN(OutputDebugStringA,U text){if(text)fputs(Ptr<char>(text),stderr);return 0;}
FN(SetErrorMode,U){return 0;}
FN(GetVersionExA,U out){auto* p=Ptr<U>(out);p[1]=5;p[2]=1;p[3]=2600;p[4]=2;return 1;}
FN(GetSystemInfo,U out){auto* p=Ptr<U>(out);memset(p,0,36);p[1]=4096;p[2]=0x10000;p[3]=0xbfffffff;p[4]=~0u;p[5]=std::thread::hardware_concurrency();p[6]=586;p[7]=0x10000;return 0;}
FN(GlobalMemoryStatusEx,U out){auto* p=Ptr<unsigned char>(out);memset(p+4,0,60);*reinterpret_cast<U*>(p+4)=20;for(U offset:{8u,16u,24u,32u,40u,48u})*reinterpret_cast<unsigned long long*>(p+offset)=1024ULL*1024*1024;return 1;}
FN(GetProcessHeap){return 1;}
FN(HeapAlloc,U heap,U flags,U size){return Word(nfs::platform::AllocateHeap(Ptr(heap),flags,size));}
FN(HeapFree,U heap,U,U ptr){return nfs::platform::FreeHeap(Ptr(heap),Ptr(ptr));}
FN(GlobalAlloc,U flags,U size){return I_HeapAlloc(1,flags&0x40?8:0,size);}
FN(GlobalFree,U ptr){I_HeapFree(1,0,ptr);return 0;}
std::mutex allocationMutex;std::unordered_map<U,U> virtualAllocations;
FN(VirtualAlloc,U address,U size,U type,U protection){
    int access=protection==1?PROT_NONE:PROT_READ|PROT_WRITE;
    if(protection&0xf0)access|=PROT_EXEC;
    U rounded=(size+4095)&~4095u;
    if(address&&(type&0x1000)&&!(type&0x2000)){
        auto start=address&~4095u;
        if(mprotect(Ptr(start),(address+size-start+4095)&~4095u,access)==0)return address;
    }
    if(!(type&0x1000))access=PROT_NONE;
    void* result=mmap(Ptr(address),rounded,access,MAP_PRIVATE|MAP_ANONYMOUS|(address?MAP_FIXED_NOREPLACE:0),-1,0);
    if(result==MAP_FAILED){Error();return 0;}
    std::lock_guard lock(allocationMutex);virtualAllocations[Word(result)]=rounded;return Word(result);
}
FN(VirtualFree,U address,U size,U type){
    if(type&0x4000)return mprotect(Ptr(address),(size+4095)&~4095u,PROT_NONE)==0;
    std::lock_guard lock(allocationMutex);auto found=virtualAllocations.find(address);
    if(found==virtualAllocations.end())return Error(EINVAL);
    U bytes=found->second;if(munmap(Ptr(address),bytes))return Error();
    virtualAllocations.erase(found);return 1;
}
FN(VirtualProtect,U address,U size,U protection,U previous){if(previous)*Ptr<U>(previous)=4;int access=protection==1?PROT_NONE:PROT_READ|PROT_WRITE;if(protection&0xf0)access|=PROT_EXEC;auto start=address&~4095u;return mprotect(Ptr(start),(address+size-start+4095)&~4095u,access)==0;}
FN(CreateFileA,U name,U access,U,U,U disposition,U,U){auto path=Path(Ptr<char>(name));int flags=(access&0x40000000)?((access&0x80000000)?O_RDWR:O_WRONLY):O_RDONLY;if(disposition==1)flags|=O_CREAT|O_EXCL;else if(disposition==2)flags|=O_CREAT|O_TRUNC;else if(disposition==4)flags|=O_CREAT;else if(disposition==5)flags|=O_TRUNC;return FileDescriptor(open(path.c_str(),flags,0666));}
FN(ReadFile,U handle,U buffer,U count,U done,U overlap){auto* h=H(handle);ssize_t n;if(overlap){auto* request=Ptr<U>(overlap);n=pread(h->fd,Ptr(buffer),count,request[2]);request[0]=0;request[1]=n<0?0:n;}else n=read(h->fd,Ptr(buffer),count);if(done)*Ptr<U>(done)=n<0?0:n;return n<0?Error():1;}
FN(WriteFile,U handle,U buffer,U count,U done,U overlap){auto* h=H(handle);ssize_t n=overlap?pwrite(h->fd,Ptr(buffer),count,Ptr<U>(overlap)[2]):write(h->fd,Ptr(buffer),count);if(done)*Ptr<U>(done)=n<0?0:n;return n<0?Error():1;}
FN(CloseHandle,U handle){if(handle==~0u||handle==~1u)return 1;if(!handle)return Error(EBADF);ReleaseHandle(H(handle));return 1;}
FN(SetFilePointer,U handle,U distance,U high,U origin){long long position=static_cast<int>(distance);if(high)position=(static_cast<long long>(*Ptr<int>(high))<<32)|distance;position=lseek(H(handle)->fd,position,origin);if(position<0){Error();return ~0u;}if(high)*Ptr<U>(high)=position>>32;return position;}
FN(GetFileSize,U handle,U high){struct stat st{};if(fstat(H(handle)->fd,&st)){Error();return ~0u;}if(high)*Ptr<U>(high)=static_cast<unsigned long long>(st.st_size)>>32;return st.st_size;}
FN(SetEndOfFile,U handle){auto* h=H(handle);return ftruncate(h->fd,lseek(h->fd,0,SEEK_CUR))?Error():1;}
FN(FlushFileBuffers,U handle){return fsync(H(handle)->fd)?Error():1;}
FN(GetCurrentDirectoryA,U size,U out){char current[4096];if(!getcwd(current,sizeof(current)))return Error();return CopyPath(LegacyPath(current),out,size);}
FN(SetCurrentDirectoryA,U name){return chdir(Path(Ptr<char>(name)).c_str())?Error():1;}
FN(CreateDirectoryA,U name,U){return mkdir(Path(Ptr<char>(name)).c_str(),0777)?Error():1;}
FN(RemoveDirectoryA,U name){return rmdir(Path(Ptr<char>(name)).c_str())?Error():1;}
FN(DeleteFileA,U name){return unlink(Path(Ptr<char>(name)).c_str())?Error():1;}
FN(MoveFileA,U from,U to){return rename(Path(Ptr<char>(from)).c_str(),Path(Ptr<char>(to)).c_str())?Error():1;}
FN(GetFileAttributesA,U name){struct stat st{};if(stat(Path(Ptr<char>(name)).c_str(),&st)){Error();return ~0u;}return S_ISDIR(st.st_mode)?16:32;}
FN(GetFileType,U){return 1;}
FN(GetLogicalDrives){return 4;}
FN(GetDriveTypeA,U){return 3;}
FN(GetLongPathNameA,U name,U out,U size){return CopyPath(LegacyPath(Path(Ptr<char>(name))),out,size);}
FN(GetFullPathNameA,U name,U size,U out,U last){auto s=LegacyPath(std::filesystem::absolute(Path(Ptr<char>(name))).string());U result=CopyPath(s,out,size);if(result<size&&last)*Ptr<U>(last)=out+s.find_last_of('\\')+1;return result;}
FN(GetDiskFreeSpaceExA,U name,U available,U total,U freeBytes){struct statvfs st{};if(statvfs(Path(Ptr<char>(name)).c_str(),&st))return Error();if(available)*Ptr<unsigned long long>(available)=st.f_bavail*static_cast<unsigned long long>(st.f_frsize);if(total)*Ptr<unsigned long long>(total)=st.f_blocks*static_cast<unsigned long long>(st.f_frsize);if(freeBytes)*Ptr<unsigned long long>(freeBytes)=st.f_bfree*static_cast<unsigned long long>(st.f_frsize);return 1;}
FN(FindFirstFileA,U pattern,U out){glob_t result{};auto normalized=Path(Ptr<char>(pattern));if(normalized.ends_with("*.*"))normalized.resize(normalized.size()-2);if(glob(normalized.c_str(),0,nullptr,&result)){lastError=2;return ~0u;}auto* h=new Handle(Handle::Search);for(size_t i=0;i<result.gl_pathc;++i)h->paths.emplace_back(result.gl_pathv[i]);globfree(&result);FillFind(h,out);return Word(h);}
FN(FindNextFileA,U handle,U out){return FillFind(H(handle),out);}
FN(FindClose,U handle){if(!handle||handle==~0u){lastError=6;return 0;}ReleaseHandle(H(handle));return 1;}
FN(CreateEventA,U,U manual,U initial,U){auto* h=new Handle(Handle::Event);h->manual=manual;h->signal=initial;return Word(h);}
FN(SetEvent,U handle){auto* h=H(handle);{std::lock_guard lock(h->mutex);h->signal=true;}h->changed.notify_all();return 1;}
FN(ResetEvent,U handle){auto* h=H(handle);std::lock_guard lock(h->mutex);h->signal=false;return 1;}
FN(WaitForSingleObject,U handle,U timeout){return Wait(H(handle),timeout);}
FN(WaitForMultipleObjects,U count,U handles,U all,U timeout){
    if(!count||count>64)return Error(EINVAL),~0u;
    const auto start=Tick();
    std::vector<Handle*> ordered;
    if(all){
        for(U i=0;i<count;++i){auto* h=H(Ptr<U>(handles)[i]);if(!h||h==H(~0u))return Error(EINVAL),~0u;ordered.push_back(h);}
        std::sort(ordered.begin(),ordered.end(),std::less<Handle*>{});
        if(std::adjacent_find(ordered.begin(),ordered.end())!=ordered.end())return Error(EINVAL),~0u;
    }
    for(;;){
        if(!all){for(U i=0;i<count;++i)if(Wait(H(Ptr<U>(handles)[i]),0)==0)return i;}
        else {
            // Wait-all consumes signals only when every object is ready.
            // A stable lock order also permits overlapping concurrent waits.
            std::vector<std::unique_lock<std::mutex>> locks;
            for(auto* h:ordered)locks.emplace_back(h->mutex);
            U owner=syscall(SYS_gettid);
            bool ready=std::all_of(ordered.begin(),ordered.end(),[&](Handle* h){return h->kind==Handle::Timer?TimerReady(h):h->kind==Handle::Thread?h->finished:h->kind==Handle::Semaphore?h->count>0:(h->signal||(h->kind==Handle::Mutex&&h->owner==owner));});
            if(ready){for(auto* h:ordered){if(h->kind==Handle::Timer)ConsumeTimer(h);else if(h->kind==Handle::Mutex){h->owner=owner;++h->recursion;h->signal=false;}else if(h->kind==Handle::Semaphore)--h->count;else if(h->kind!=Handle::Thread&&!h->manual)h->signal=false;}return 0;}
        }
        if(timeout!=~0u&&Tick()-start>=timeout)return 258;
        I_Sleep(1);
    }
}
FN(CreateWaitableTimerA,U,U manual,U){auto* h=new Handle(Handle::Timer);h->manual=manual;h->fd=timerfd_create(CLOCK_REALTIME,TFD_CLOEXEC|TFD_NONBLOCK);if(h->fd<0){ReleaseHandle(h);Error();return 0;}return Word(h);}
FN(SetWaitableTimer,U handle,U due,U period,U routine,U,U){
    if(routine){lastError=50;return 0;}
    auto* h=H(handle);long long ticks=*Ptr<long long>(due);itimerspec timer{};int flags=0;
    if(ticks<0){unsigned long long delay=static_cast<unsigned long long>(-(ticks+1))+1;timer.it_value.tv_sec=delay/10000000;timer.it_value.tv_nsec=delay%10000000*100;}
    else {flags=TFD_TIMER_ABSTIME;long long unixTicks=ticks-116444736000000000LL;if(unixTicks<=0)timer.it_value.tv_nsec=1;else{timer.it_value.tv_sec=unixTicks/10000000;timer.it_value.tv_nsec=unixTicks%10000000*100;}}
    timer.it_interval.tv_sec=period/1000;timer.it_interval.tv_nsec=period%1000*1000000;
    std::lock_guard lock(h->mutex);h->signal=false;return timerfd_settime(h->fd,flags,&timer,nullptr)?Error():1;
}
FN(CreateSemaphoreA,U,U initial,U maximum,U){auto* h=new Handle(Handle::Semaphore);h->count=initial;h->maximum=maximum;return Word(h);}
FN(ReleaseSemaphore,U handle,U count,U previous){auto* h=H(handle);{std::lock_guard lock(h->mutex);if(previous)*Ptr<U>(previous)=h->count;if(h->count+count>h->maximum)return Error(EINVAL);h->count+=count;}h->changed.notify_all();return 1;}
FN(CreateMutexA,U,U owner,U){auto* h=new Handle(Handle::Mutex);h->signal=!owner;if(owner){h->owner=syscall(SYS_gettid);h->recursion=1;}return Word(h);}
FN(ReleaseMutex,U handle){auto* h=H(handle);{std::lock_guard lock(h->mutex);if(h->owner!=static_cast<U>(syscall(SYS_gettid))||!h->recursion)return Error(EPERM);if(--h->recursion)return 1;h->owner=0;h->signal=true;}h->changed.notify_all();return 1;}
FN(InitializeCriticalSection,U section){auto* mutex=new std::recursive_mutex;*Ptr<std::recursive_mutex*>(section)=mutex;return 0;}
FN(EnterCriticalSection,U section){(*Ptr<std::recursive_mutex*>(section))->lock();return 0;}
FN(LeaveCriticalSection,U section){(*Ptr<std::recursive_mutex*>(section))->unlock();return 0;}
FN(DeleteCriticalSection,U section){delete *Ptr<std::recursive_mutex*>(section);return 0;}
FN(InterlockedIncrement,U value){return __atomic_add_fetch(Ptr<U>(value),1,__ATOMIC_SEQ_CST);}
FN(InterlockedDecrement,U value){return __atomic_sub_fetch(Ptr<U>(value),1,__ATOMIC_SEQ_CST);}
std::atomic<U> nextTls{0};thread_local void* tls[1088]{};
FN(TlsAlloc){auto slot=nextTls++;return slot<1088?slot:~0u;}
FN(TlsGetValue,U slot){lastError=slot<1088?0:87;return slot<1088?Word(tls[slot]):0;}
FN(TlsSetValue,U slot,U value){if(slot>=1088)return 0;tls[slot]=Ptr(value);return 1;}
extern "C" void nfs_linux_initialize_thread();
FN(CreateThread,U,U stack,U entry,U argument,U flags,U id){
    auto* h=new Handle(Handle::Thread);h->references=2;h->signal=!(flags&4);
    h->thread=std::thread([=]{
        nfs_linux_initialize_thread();currentThreadHandle=h;
        {std::unique_lock lock(h->mutex);h->id=syscall(SYS_gettid);h->changed.notify_all();h->changed.wait(lock,[&]{return h->signal;});}
        using Entry=U NFS_PLATFORM_CALL(void*);U code=reinterpret_cast<Entry*>(entry)(Ptr(argument));
        {std::lock_guard lock(h->mutex);h->code=code;h->finished=true;h->changed.notify_all();}
        currentThreadHandle=nullptr;ReleaseHandle(h);
    });
    {std::unique_lock lock(h->mutex);h->changed.wait(lock,[&]{return h->id!=0;});if(id)*Ptr<U>(id)=h->id;}
    (void)stack;return Word(h);
}
FN(ResumeThread,U handle){I_SetEvent(handle);return 1;}
FN(GetExitCodeThread,U handle,U out){
    if(!out||!handle||handle==~0u){lastError=6;return 0;}
    auto* h=handle==~1u?CurrentThreadHandle():H(handle);
    if(h->kind!=Handle::Thread){lastError=6;return 0;}
    // The worker publishes its exit code under the same mutex.
    std::lock_guard lock(h->mutex);*Ptr<U>(out)=h->code;return 1;
}
FN(GetThreadPriority,U){return 0;}
FN(SetThreadPriority,U,U){return 1;}
FN(GetPriorityClass,U){return 0x20;}
FN(SetPriorityClass,U,U){return 1;}
FN(GetProcessAffinityMask,U,U process,U system){if(process)*Ptr<U>(process)=~0u;if(system)*Ptr<U>(system)=~0u;return 1;}
FN(SetProcessAffinityMask,U,U){return 1;}
FN(SetThreadAffinityMask,U,U){return ~0u;}
extern "C" unsigned nfs_linux_set_exception_filter(unsigned);
FN(SetUnhandledExceptionFilter,U filter){return nfs_linux_set_exception_filter(filter);}
FN(InterlockedExchange,U value,U replacement){return __atomic_exchange_n(Ptr<U>(value),replacement,__ATOMIC_SEQ_CST);}
FN(GetModuleHandleA,U){return 1;}
FN(GetModuleFileNameA,U,U out,U size){char path[4096];auto n=readlink("/proc/self/exe",path,sizeof(path)-1);if(n<0)return Error();path[n]=0;return CopyPath(LegacyPath(path),out,size);}
FN(GetACP){return 1252;}
FN(GetOEMCP){return 437;}
FN(GetCPInfo,U,U out){memset(Ptr(out),0,20);*Ptr<U>(out)=1;return 1;}
FN(IsValidCodePage,U){return 1;}
FN(IsValidLocale,U,U){return 1;}
FN(GetUserDefaultLCID){return 0x409;}
FN(MultiByteToWideChar,U,U,U in,U count,U out,U capacity){int n=static_cast<int>(count);if(n<0)n=strlen(Ptr<char>(in))+1;if(!out)return n;if(capacity<static_cast<U>(n))return Error(EINVAL);for(int i=0;i<n;++i)Ptr<unsigned short>(out)[i]=Ptr<unsigned char>(in)[i];return n;}
FN(WideCharToMultiByte,U,U,U in,U count,U out,U capacity,U,U used){int n=static_cast<int>(count);if(n<0){n=0;while(Ptr<unsigned short>(in)[n++]);}if(!out)return n;if(capacity<static_cast<U>(n))return Error(EINVAL);for(int i=0;i<n;++i)Ptr<char>(out)[i]=Ptr<unsigned short>(in)[i]<256?Ptr<unsigned short>(in)[i]:'?';if(used)*Ptr<U>(used)=0;return n;}
FN(GetStdHandle,U which){static U handles[3]={FileDescriptor(dup(0)),FileDescriptor(dup(1)),FileDescriptor(dup(2))};return which==static_cast<U>(-10)?handles[0]:which==static_cast<U>(-11)?handles[1]:handles[2];}
FN(SetHandleCount,U count){return count;}
FN(GetConsoleMode,U,U out){if(out)*Ptr<U>(out)=0;return 0;}
FN(SHGetFolderPathA,U,U,U,U,U out){const char* home=getenv("XDG_DATA_HOME");std::string path=home?home:std::string(getenv("HOME")?getenv("HOME"):".")+"/.local/share";path+="/rockport";std::filesystem::create_directories(path);strcpy(Ptr<char>(out),LegacyPath(path).c_str());return 0;}
// Persist the game's registry-shaped settings in the user's Linux config tree.
std::mutex registryMutex;
std::unordered_map<U,std::string> registryKeys;
U nextRegistryKey=1;
std::string RegistryComponent(const char* text){
    static const char hex[]="0123456789abcdef";std::string result;
    for(const auto* p=reinterpret_cast<const unsigned char*>(text?text:"");*p;++p){unsigned c=tolower(*p);result+=hex[c>>4];result+=hex[c&15];}
    return result.empty()?"default":result;
}
std::string RegistryPath(U key){
    if(key>=0x80000000u&&key<=0x80000006u){
        const char* config=getenv("XDG_CONFIG_HOME");
        std::string base=config?config:std::string(getenv("HOME")?getenv("HOME"):".")+"/.config";
        return base+"/rockport/settings/"+std::to_string(key);
    }
    auto found=registryKeys.find(key);return found==registryKeys.end()?"":found->second;
}
U OpenRegistry(U parent,U name,U out,bool create){
    std::lock_guard lock(registryMutex);auto path=RegistryPath(parent);if(path.empty()||!out)return 87;
    std::string sub=Ptr<char>(name)?Ptr<char>(name):"";std::replace(sub.begin(),sub.end(),'\\','/');
    for(const auto& part:std::filesystem::path(sub))path+="/"+RegistryComponent(part.c_str());
    std::error_code error;if(create)std::filesystem::create_directories(path,error);
    if(error)return 5;if(!std::filesystem::is_directory(path,error))return 2;
    U key=nextRegistryKey++;registryKeys.emplace(key,std::move(path));*Ptr<U>(out)=key;return 0;
}
FN(RegOpenKeyA,U parent,U name,U out){return OpenRegistry(parent,name,out,false);}
FN(RegOpenKeyExA,U parent,U name,U,U,U out){return OpenRegistry(parent,name,out,false);}
FN(RegCreateKeyA,U parent,U name,U out){return OpenRegistry(parent,name,out,true);}
FN(RegCloseKey,U key){std::lock_guard lock(registryMutex);return registryKeys.erase(key)?0:6;}
FN(RegQueryValueExA,U key,U name,U,U type,U data,U size){
    std::lock_guard lock(registryMutex);auto path=RegistryPath(key);if(path.empty())return 6;if(!size)return 87;
    path+="/"+RegistryComponent(Ptr<char>(name));FILE* file=fopen(path.c_str(),"rb");if(!file)return 2;
    U storedType=0;bool ok=fread(&storedType,4,1,file)==1;fseek(file,0,SEEK_END);long end=ftell(file);
    if(!ok||end<4){fclose(file);return 13;}U bytes=end-4,capacity=*Ptr<U>(size);*Ptr<U>(size)=bytes;if(type)*Ptr<U>(type)=storedType;
    if(!data){fclose(file);return 0;}if(capacity<bytes){fclose(file);return 234;}
    fseek(file,4,SEEK_SET);ok=fread(Ptr(data),1,bytes,file)==bytes;fclose(file);return ok?0:13;
}
FN(RegSetValueExA,U key,U name,U,U type,U data,U size){
    std::lock_guard lock(registryMutex);auto path=RegistryPath(key);if(path.empty())return 6;if(size&&!data)return 87;
    path+="/"+RegistryComponent(Ptr<char>(name));auto temporary=path+".tmp";FILE* file=fopen(temporary.c_str(),"wb");if(!file)return 5;
    bool ok=fwrite(&type,4,1,file)==1&&fwrite(Ptr(data),1,size,file)==size;
    if(fclose(file))ok=false;if(!ok||rename(temporary.c_str(),path.c_str())){unlink(temporary.c_str());return 5;}return 0;
}
FN(RegisterClassExA,U description){windowProc=Ptr<WindowProc>(Ptr<U>(description)[2]);return 1;}
FN(CreateWindowExA,U,U,U title,U,U x,U y,U width,U height,U,U,U,U){U flags=SDL_WINDOW_SHOWN|SDL_WINDOW_RESIZABLE|(nfs::ConfiguredRenderBackend()==nfs::RenderBackend::OpenGL?SDL_WINDOW_OPENGL:SDL_WINDOW_VULKAN);if(width==0||width>16384)width=1280;if(height==0||height>16384)height=720;activeWindow=SDL_CreateWindow(Ptr<char>(title),x==0x80000000u?SDL_WINDOWPOS_CENTERED:x,y==0x80000000u?SDL_WINDOWPOS_CENTERED:y,width,height,flags);if(!activeWindow){nfs::LogError("SDL window: %s",SDL_GetError());return 0;}SDL_StartTextInput();return Word(activeWindow);}
FN(DestroyWindow,U window){if(windowProc)windowProc(Ptr(window),2,0,0);SDL_DestroyWindow(Ptr<SDL_Window>(window));activeWindow=nullptr;return 1;}
FN(GetClientRect,U window,U out){auto* r=Ptr<int>(out);r[0]=r[1]=0;SDL_GetWindowSize(Ptr<SDL_Window>(window),r+2,r+3);return 1;}
FN(GetWindowRect,U window,U out){I_GetClientRect(window,out);auto* r=Ptr<int>(out);SDL_GetWindowPosition(Ptr<SDL_Window>(window),r,r+1);r[2]+=r[0];r[3]+=r[1];return 1;}
FN(AdjustWindowRect,U,U,U){return 1;}
FN(ShowWindow,U window,U mode){if(mode)SDL_ShowWindow(Ptr<SDL_Window>(window));else SDL_HideWindow(Ptr<SDL_Window>(window));return 1;}
FN(UpdateWindow,U){return 1;}
// Vulkan/GL own presentation; these records acknowledge the SDL expose event.
FN(BeginPaint,U window,U paint){memset(Ptr(paint),0,64);*Ptr<U>(paint)=window;I_GetClientRect(window,paint+8);return window;}
FN(EndPaint,U,U){return 1;}

FN(SetWindowPos,U window,U,U x,U y,U width,U height,U flags){if(!(flags&2))SDL_SetWindowPosition(Ptr<SDL_Window>(window),x,y);if(!(flags&1))SDL_SetWindowSize(Ptr<SDL_Window>(window),width,height);return 1;}
FN(SetWindowLongA,U,U index,U value){if(index==static_cast<U>(-4)){auto old=Word(windowProc);windowProc=Ptr<WindowProc>(value);return old;}return 0;}
FN(PeekMessageA,U out,U,U,U,U remove){Pump();if(messages.empty())return 0;*Ptr<Message>(out)=messages.front();if(remove&1)messages.pop_front();return 1;}
FN(GetMessageA,U out,U window,U first,U last){while(!I_PeekMessageA(out,window,first,last,1))SDL_Delay(1);return Ptr<Message>(out)->message!=0x12;}
FN(TranslateMessage,U){return 1;}
FN(DispatchMessageA,U message){const auto& m=*Ptr<Message>(message);return windowProc?(*windowProc)(Ptr(m.window),m.message,m.first,m.second):0;}
FN(PostQuitMessage,U result){messages.push_back({0,0x12,result,0,Tick(),0,0});return 0;}
FN(PostMessageA,U window,U message,U first,U second){messages.push_back({window,message,first,second,Tick(),0,0});return 1;}
FN(DefWindowProcA,U window,U message,U,U){if(message==0x10)I_PostQuitMessage(0);(void)window;return 0;}
FN(GetDesktopWindow){return Word(activeWindow);}
FN(GetForegroundWindow){return Word(activeWindow);}
FN(SetForegroundWindow,U window){SDL_RaiseWindow(Ptr<SDL_Window>(window));return 1;}
FN(SetFocus,U window){return I_SetForegroundWindow(window);}
FN(ShowCursor,U visible){
    if (::nfs::ConfiguredScreenMode() == ::nfs::ScreenMode::Borderless) visible=0;
    return SDL_ShowCursor(visible?SDL_ENABLE:SDL_DISABLE);
}
FN(IsIconic,U window){return (SDL_GetWindowFlags(Ptr<SDL_Window>(window))&SDL_WINDOW_MINIMIZED)!=0;}
FN(SetCapture,U){SDL_CaptureMouse(SDL_TRUE);return Word(activeWindow);}
FN(ReleaseCapture){SDL_CaptureMouse(SDL_FALSE);return 1;}
FN(GetCursorPos,U out){SDL_GetGlobalMouseState(Ptr<int>(out),Ptr<int>(out)+1);return 1;}
FN(SetCursor,U){return 0;}
FN(LoadIconA,U,U){return 0;}
FN(LoadCursorA,U,U){return 0;}
FN(MessageBoxA,U,U text,U title,U){fprintf(stderr,"%s: %s\n",Ptr<char>(title),Ptr<char>(text));return 1;}
FN(GetKeyState,U key){SDL_Keycode k=key>='A'&&key<='Z'?key+32:key==38?SDLK_UP:key==40?SDLK_DOWN:key==37?SDLK_LEFT:key==39?SDLK_RIGHT:key;int n;const auto* state=SDL_GetKeyboardState(&n);auto scan=SDL_GetScancodeFromKey(k);return scan<n&&state[scan]?0x8000:0;}
// The game sends a zero-delta mouse INPUT to keep its active cursor alive.
FN(SendInput,U count,U records,U size){
    if(size!=28){lastError=87;return 0;}
    U sent=0;
    for(;sent<count;++sent){
        auto* input=Ptr<U>(records+sent*size);
        if(input[0]!=0||input[4]!=1){lastError=50;break;}
        int x,y;SDL_GetMouseState(&x,&y);
        if(input[1]||input[2])SDL_WarpMouseInWindow(activeWindow,x+static_cast<int>(input[1]),y+static_cast<int>(input[2]));
        else {SDL_Event event{};event.type=SDL_MOUSEMOTION;event.motion.windowID=SDL_GetWindowID(activeWindow);event.motion.x=x;event.motion.y=y;if(SDL_PushEvent(&event)<0)break;}
    }
    return sent;
}
FN(GetKeyboardLayout,U){return 0x409;}
// Win32 virtual keys and DirectInput scan codes occupy different namespaces.
U ScanVirtualKey(U scan) {
    static constexpr unsigned char keys[128] = {
        0,27,'1','2','3','4','5','6','7','8','9','0',0xbd,0xbb,8,9,
        'Q','W','E','R','T','Y','U','I','O','P',0xdb,0xdd,13,17,'A','S',
        'D','F','G','H','J','K','L',0xba,0xde,0xc0,16,0xdc,'Z','X','C','V',
        'B','N','M',0xbc,0xbe,0xbf,16,0x6a,18,32,20,0x70,0x71,0x72,0x73,0x74,
        0x75,0x76,0x77,0x78,0x79,0x90,0x91,0x67,0x68,0x69,0x6d,0x64,0x65,0x66,0x6b,0x61,
        0x62,0x63,0x60,0x6e,0,0,0,0x7a,0x7b
    };
    switch(scan) {
    case 0x9c: return 13; case 0x9d: return 17; case 0xb5: return 0x6f;
    case 0xb7: return 0x2c; case 0xb8: return 18; case 0xc7: return 0x24;
    case 0xc8: return 0x26; case 0xc9: return 0x21; case 0xcb: return 0x25;
    case 0xcd: return 0x27; case 0xcf: return 0x23; case 0xd0: return 0x28;
    case 0xd1: return 0x22; case 0xd2: return 0x2d; case 0xd3: return 0x2e;
    case 0xdb: return 0x5b; case 0xdc: return 0x5c; case 0xdd: return 0x5d;
    default: return scan < 128 ? keys[scan] : 0;
    }
}
FN(MapVirtualKeyA,U code,U kind){
    if(kind==1||kind==3) return ScanVirtualKey((code&0xff)|((code&0xff00)?0x80:0));
    if(kind==0||kind==4) {
        for(U scan=1;scan<256;++scan) if(ScanVirtualKey(scan)==code)
            return kind==4&&scan>=128?0xe000|(scan&0x7f):scan;
        return 0;
    }
    if(kind==2) return code>=32&&code<=126?code:0;
    return 0;
}
FN(MapVirtualKeyExA,U code,U kind,U){return I_MapVirtualKeyA(code,kind);}
FN(wvsprintfA,U out,U format,U args){return vsprintf(Ptr<char>(out),Ptr<char>(format),reinterpret_cast<va_list>(args));}
FN(IsBadReadPtr,U pointer,U size){return !pointer && size;}
FN(IsBadWritePtr,U pointer,U size){return !pointer && size;}
FN(ExitProcess,U code){nfs::LogInfo("Linux process exit: %u",code);nfs::platform::perf::Flush();nfs::LogShutdown();exit(code);}
FN(TerminateProcess,U,U code){_exit(code);}
FN(ExitThread,U code){auto* h=currentThreadHandle;if(h){{std::lock_guard lock(h->mutex);h->code=code;h->finished=true;h->changed.notify_all();}currentThreadHandle=nullptr;ReleaseHandle(h);}pthread_exit(Ptr(code));}

FN(GetStringTypeA,U,U,U text,U count,U out){for(U i=0;i<count;++i){auto c=Ptr<unsigned char>(text)[i];Ptr<unsigned short>(out)[i]=(isupper(c)?1:0)|(islower(c)?2:0)|(isdigit(c)?4:0)|(isspace(c)?8:0)|(ispunct(c)?16:0)|(iscntrl(c)?32:0)|(isxdigit(c)?128:0)|(isalpha(c)?256:0);}return 1;}
FN(GetStringTypeW,U,U text,U count,U out){for(U i=0;i<count;++i){auto c=Ptr<unsigned short>(text)[i];unsigned char b=c<256?c:'?';I_GetStringTypeA(0,0,Word(&b),1,out+i*2);}return 1;}
FN(LCMapStringA,U,U flags,U src,U count,U out,U capacity){if(static_cast<int>(count)<0)count=strlen(Ptr<char>(src))+1;if(!capacity)return count;if(capacity<count)return 0;for(U i=0;i<count;++i)Ptr<char>(out)[i]=(flags&0x100)?tolower(Ptr<unsigned char>(src)[i]):(flags&0x200)?toupper(Ptr<unsigned char>(src)[i]):Ptr<char>(src)[i];return count;}
FN(LCMapStringW,U,U flags,U src,U count,U out,U capacity){
    if(static_cast<int>(count)<0){count=0;while(Ptr<unsigned short>(src)[count++]);}
    if(flags&0x400){lastError=87;return 0;}
    if(!capacity)return count;
    if(capacity<count){lastError=122;return 0;}
    for(U i=0;i<count;++i){auto c=Ptr<unsigned short>(src)[i];Ptr<unsigned short>(out)[i]=(flags&0x100)?towlower(c):(flags&0x200)?towupper(c):c;}
    return count;
}
template<class Char> U CompareText(U flags,U left,U leftSize,U right,U rightSize){
    auto* a=Ptr<Char>(left);auto* b=Ptr<Char>(right);
    if(static_cast<int>(leftSize)<0){leftSize=0;while(a[leftSize])++leftSize;}
    if(static_cast<int>(rightSize)<0){rightSize=0;while(b[rightSize])++rightSize;}
    for(U i=0;i<std::min(leftSize,rightSize);++i){U x=a[i],y=b[i];if(flags&1){x=towlower(x);y=towlower(y);}if(x!=y)return x<y?1:3;}
    return leftSize==rightSize?2:leftSize<rightSize?1:3;
}
FN(CompareStringA,U,U flags,U left,U leftSize,U right,U rightSize){return CompareText<unsigned char>(flags,left,leftSize,right,rightSize);}
FN(CompareStringW,U,U flags,U left,U leftSize,U right,U rightSize){return CompareText<unsigned short>(flags,left,leftSize,right,rightSize);}
FN(GetLocaleInfoA,U,U type,U out,U capacity){const char* value=type==0x1004?"1252":type==14?".":type==15?",":type==0x1009?"3;0":"";U n=strlen(value)+1;if(!capacity)return n;if(capacity<n)return 0;memcpy(Ptr(out),value,n);return n;}
FN(GetLocaleInfoW,U locale,U type,U out,U capacity){char tmp[80];auto n=I_GetLocaleInfoA(locale,type,Word(tmp),sizeof(tmp));if(!capacity)return n;if(capacity<n)return 0;for(U i=0;i<n;++i)Ptr<unsigned short>(out)[i]=tmp[i];return n;}
FN(GetTimeZoneInformation,U out){memset(Ptr(out),0,172);return 0;}
FN(GetSystemTimeAsFileTime,U out){auto now=std::chrono::system_clock::now().time_since_epoch();*Ptr<unsigned long long>(out)=std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()/100+116444736000000000ULL;return 0;}
FN(GetSystemTime,U out){timespec stamp{};clock_gettime(CLOCK_REALTIME,&stamp);time_t now=stamp.tv_sec;tm value{};gmtime_r(&now,&value);auto* p=Ptr<unsigned short>(out);p[0]=value.tm_year+1900;p[1]=value.tm_mon+1;p[2]=value.tm_wday;p[3]=value.tm_mday;p[4]=value.tm_hour;p[5]=value.tm_min;p[6]=value.tm_sec;p[7]=stamp.tv_nsec/1000000;return 0;}
FN(SystemTimeToFileTime,U in,U out){auto* p=Ptr<unsigned short>(in);tm t{};t.tm_year=p[0]-1900;t.tm_mon=p[1]-1;t.tm_mday=p[3];t.tm_hour=p[4];t.tm_min=p[5];t.tm_sec=p[6];*Ptr<unsigned long long>(out)=(static_cast<long long>(timegm(&t))+11644473600LL)*10000000+p[7]*10000;return 1;}
FN(FileTimeToLocalFileTime,U in,U out){*Ptr<unsigned long long>(out)=*Ptr<unsigned long long>(in);return 1;}
FN(FileTimeToSystemTime,U in,U out){time_t now=static_cast<long long>(*Ptr<unsigned long long>(in)/10000000)-11644473600LL;tm value{};gmtime_r(&now,&value);auto* p=Ptr<unsigned short>(out);p[0]=value.tm_year+1900;p[1]=value.tm_mon+1;p[2]=value.tm_wday;p[3]=value.tm_mday;p[4]=value.tm_hour;p[5]=value.tm_min;p[6]=value.tm_sec;p[7]=0;return 1;}
FN(SetEnvironmentVariableA,U name,U value){return value?setenv(Ptr<char>(name),Ptr<char>(value),1)==0:unsetenv(Ptr<char>(name))==0;}
FN(WSAStartup,U,U out){memset(Ptr(out),0,400);*Ptr<unsigned short>(out)=0x202;return 0;}
FN(WSACleanup){return 0;}
U WinsockError(int error){
    // Winsock error numbers are not Linux errno values.
    switch(error){
    case 0:return 0;
    case EINTR:return 10004;
    case EACCES:return 10013;
    case EFAULT:return 10014;
    case EINVAL:return 10022;
    case EMFILE:return 10024;
    case EAGAIN:return 10035;
    case EINPROGRESS:return 10036;
    case EALREADY:return 10037;
    case EBADF:case ENOTSOCK:return 10038;
    case EDESTADDRREQ:return 10039;
    case EMSGSIZE:return 10040;
    case EPROTOTYPE:return 10041;
    case ENOPROTOOPT:return 10042;
    case EPROTONOSUPPORT:return 10043;
    case ESOCKTNOSUPPORT:return 10044;
    case EOPNOTSUPP:return 10045;
    case EPFNOSUPPORT:return 10046;
    case EAFNOSUPPORT:return 10047;
    case EADDRINUSE:return 10048;
    case EADDRNOTAVAIL:return 10049;
    case ENETDOWN:return 10050;
    case ENETUNREACH:return 10051;
    case ENETRESET:return 10052;
    case ECONNABORTED:return 10053;
    case ECONNRESET:return 10054;
    case ENOBUFS:return 10055;
    case EISCONN:return 10056;
    case ENOTCONN:return 10057;
    case ESHUTDOWN:return 10058;
    case ETIMEDOUT:return 10060;
    case ECONNREFUSED:return 10061;
    case EHOSTDOWN:return 10064;
    case EHOSTUNREACH:return 10065;
    default:return 10107;
    }
}
thread_local U socketLastError=0;
U SocketStatus(U error){socketLastError=error;return ~0u;}
U SocketFailure(int error=errno){return SocketStatus(WinsockError(error));}
U SocketResult(ssize_t result){return result<0?SocketFailure():static_cast<U>(result);}
FN(WSAGetLastError){return socketLastError;}
FN(Netbios,U block){
    // No NetBIOS environment exists on Linux. Complete the NCB with an error;
    // callers must not consume an adapter-status buffer after this result.
    constexpr U badAddress=0x07,environmentNotDefined=0x34;
    if(!block)return badAddress;
    auto* ncb=Ptr<unsigned char>(block);
    ncb[0x01]=environmentNotDefined; // ncb_retcode in the 32-bit NCB.
    ncb[0x31]=environmentNotDefined; // ncb_cmd_cplt.
    return environmentNotDefined;
}
FN(socket,U family,U type,U protocol){return SocketResult(::socket(family,type,protocol));}
FN(ioctlsocket,U socket,U command,U argument){
    // The game uses Win32 FIONBIO, not the host ioctl request number.
    if(!argument)return SocketFailure(EFAULT);
    if(command!=0x8004667eu)return SocketFailure(EOPNOTSUPP);
    return SocketResult(::ioctl(socket,FIONBIO,Ptr<int>(argument)));
}
FN(setsockopt,U socket,U level,U name,U value,U size){
    int nativeLevel,nativeName;
    if(level==0xffffu&&name==0x20u){
        nativeLevel=SOL_SOCKET;nativeName=SO_BROADCAST;
    }else if(level==0u&&name==4u){
        nativeLevel=IPPROTO_IP;nativeName=IP_TTL;
    }else{return SocketFailure(ENOPROTOOPT);}
    return SocketResult(::setsockopt(socket,nativeLevel,nativeName,Ptr(value),size));
}
U CloseSocketReceives(U socket);
FN(closesocket,U socket){return CloseSocketReceives(socket);}
FN(bind,U socket,U address,U size){return SocketResult(::bind(socket,Ptr<sockaddr>(address),size));}
FN(connect,U socket,U address,U size){return SocketResult(::connect(socket,Ptr<sockaddr>(address),size));}
FN(listen,U socket,U backlog){return SocketResult(::listen(socket,backlog));}
FN(shutdown,U socket,U how){return SocketResult(::shutdown(socket,how));}
FN(send,U socket,U data,U size,U flags){return SocketResult(::send(socket,Ptr(data),size,flags));}
FN(recv,U socket,U data,U size,U flags){return SocketResult(::recv(socket,Ptr(data),size,flags));}
FN(sendto,U socket,U data,U size,U flags,U address,U addressSize){
    if(static_cast<int>(size)<0)return SocketFailure(EINVAL);
    if(flags!=0)return SocketFailure(EOPNOTSUPP);
    return SocketResult(::sendto(socket,Ptr(data),size,0,Ptr<sockaddr>(address),addressSize));
}
FN(recvfrom,U socket,U data,U size,U flags,U address,U addressSize){
    if(static_cast<int>(size)<0)return SocketFailure(EINVAL);
    if(flags!=0)return SocketFailure(EOPNOTSUPP);
    if(address&&(!addressSize||*Ptr<int>(addressSize)<0))return SocketFailure(EFAULT);
    iovec buffer{Ptr(data),size};
    msghdr message{};
    message.msg_iov=&buffer;message.msg_iovlen=1;
    if(address){message.msg_name=Ptr(address);message.msg_namelen=*Ptr<socklen_t>(addressSize);}
    const auto received=::recvmsg(socket,&message,0);
    if(received<0)return SocketFailure();
    if(address)*Ptr<socklen_t>(addressSize)=message.msg_namelen;
    // Linux reports a successful prefix copy; Winsock rejects truncated UDP.
    if(message.msg_flags&MSG_TRUNC)return SocketFailure(EMSGSIZE);
    return static_cast<U>(received);
}
FN(getsockname,U socket,U address,U size){
    static_assert(sizeof(socklen_t)==4);
    if(!size||!address||*Ptr<int>(size)<0)return SocketFailure(EFAULT);
    return SocketResult(::getsockname(socket,Ptr<sockaddr>(address),Ptr<socklen_t>(size)));
}
FN(WSAIoctl,U socket,U command,U input,U inputSize,U output,U outputSize,U written,U overlapped,U completion){
    if(command!=0xc8000014u||overlapped||completion)return SocketFailure(EOPNOTSUPP);
    if(!input||!output||!written||inputSize<sizeof(sockaddr_in)||outputSize<sizeof(sockaddr_in)){
        return SocketFailure(EFAULT);
    }
    sockaddr_in destination{};memcpy(&destination,Ptr(input),sizeof(destination));
    if(destination.sin_family!=AF_INET)return SocketFailure(EAFNOSUPPORT);
    // The caller supplies an unbound UDP socket. A separate route probe avoids
    // connecting or binding that socket as a side effect of an address query.
    int type=0;socklen_t typeSize=sizeof(type);
    if(::getsockopt(socket,SOL_SOCKET,SO_TYPE,&type,&typeSize)<0)return SocketFailure();
    if(type!=SOCK_DGRAM)return SocketFailure(EOPNOTSUPP);
    const int probe=::socket(AF_INET,SOCK_DGRAM,0);
    if(probe<0)return SocketFailure();
    sockaddr_in local{};socklen_t localSize=sizeof(local);
    int result=::connect(probe,reinterpret_cast<sockaddr*>(&destination),sizeof(destination));
    if(result==0)result=::getsockname(probe,reinterpret_cast<sockaddr*>(&local),&localSize);
    const int error=errno;::close(probe);
    if(result<0)return SocketFailure(error);
    local.sin_port=0;
    memcpy(Ptr(output),&local,sizeof(local));*Ptr<U>(written)=sizeof(local);
    return 0;
}
FN(gethostname,U out,U size){return SocketResult(::gethostname(Ptr<char>(out),size));}
struct WinsockHostEntry {
    char* name;char** aliases;short family,length;char** addresses;
};
static_assert(sizeof(WinsockHostEntry)==16&&offsetof(WinsockHostEntry,addresses)==12);
FN(gethostbyname,U name){
    auto* host=::gethostbyname(Ptr<char>(name));
    if(!host){socketLastError=h_errno==TRY_AGAIN?11002:h_errno==NO_RECOVERY?11003:h_errno==NO_DATA?11004:11001;return 0;}
    // POSIX uses two ints here; the game's Winsock record uses two shorts.
    thread_local WinsockHostEntry result;
    result={host->h_name,host->h_aliases,static_cast<short>(host->h_addrtype),
            static_cast<short>(host->h_length),host->h_addr_list};
    return Word(&result);
}
FN(GetOverlappedResult,U,U request,U done,U){if(done)*Ptr<U>(done)=Ptr<U>(request)[1];return Ptr<U>(request)[0]==0;}
FN(SetFileTime,U,U,U,U){lastError=50;return 0;}
FN(SetFileAttributesA,U,U){lastError=50;return 0;}
FN(LoadLibraryA,U name){const char* text=Ptr<char>(name);nfs::LogWarn("Linux: unavailable optional module %s",text);lastError=126;return 0;}
FN(FreeLibrary,U){return 1;}
FN(GetProcAddress,U,U){lastError=127;return 0;}
FN(UnhandledExceptionFilter,U){return 0;}
struct WinsockBuffer {U size,data;};
static_assert(sizeof(WinsockBuffer)==8);
struct SocketReceive {
    U socket=0,overlapped=0,address=0,addressSize=0,capacity=0;
    U bytes=0,flags=0,error=0;
    bool completed=false;
    Handle* event=nullptr;
    std::vector<iovec> buffers;
    ~SocketReceive(){if(event)ReleaseHandle(event);}

    void Publish(){
        if(overlapped){
            Ptr<U>(overlapped)[0]=error==0?0:error==10040?0x80000005u:error==995?0xc0000120u:0xc0000001u;
            Ptr<U>(overlapped)[1]=bytes;
        }
        if(event)I_SetEvent(Word(event));
    }
    bool Try(bool nonblocking){
        if(completed)return true;
        msghdr message{};
        message.msg_iov=buffers.data();message.msg_iovlen=buffers.size();
        if(address){message.msg_name=Ptr(address);message.msg_namelen=capacity;}
        const auto result=::recvmsg(socket,&message,nonblocking?MSG_DONTWAIT:0);
        if(result<0){
            const int nativeError=errno;
            if(nativeError==EAGAIN&&nonblocking)return false;
            error=WinsockError(nativeError);
        }else{
            bytes=static_cast<U>(result);
            if(address)*Ptr<socklen_t>(addressSize)=message.msg_namelen;
            if(message.msg_flags&MSG_TRUNC)error=10040;
        }
        completed=true;Publish();return true;
    }
};
std::mutex socketReceiveMutex;
// Submission order matters when more than one receive targets the same socket.
std::list<std::unique_ptr<SocketReceive>> socketReceives;
auto FindSocketReceive(U overlapped){
    return std::find_if(socketReceives.begin(),socketReceives.end(),
        [=](const auto& request){return request->overlapped==overlapped;});
}
template<class Match> void CancelSocketReceives(Match matches){
    for(auto it=socketReceives.begin();it!=socketReceives.end();){
        auto& request=**it;
        if(!matches(request)){++it;continue;}
        if(!request.completed){request.completed=true;request.error=995;request.Publish();}
        it=socketReceives.erase(it);
    }
}
U CloseSocketReceives(U socket){
    std::lock_guard lock(socketReceiveMutex);
    CancelSocketReceives([=](const auto& request){return request.socket==socket;});
    // Remove requests before close permits the descriptor number to be reused.
    return SocketResult(::close(socket));
}
void PumpSocketReceives(){
    std::lock_guard lock(socketReceiveMutex);
    for(auto& request:socketReceives)request->Try(true);
}
U ReceiveSocket(U socket,U buffers,U count,U received,U flags,U address,U addressSize,U overlapped,U completion){
    if(completion)return SocketFailure(EOPNOTSUPP);
    if(!buffers||!flags||(!overlapped&&!received))return SocketFailure(EFAULT);
    if(!count||count>64)return SocketFailure(EINVAL);
    if(*Ptr<U>(flags)!=0)return SocketFailure(EOPNOTSUPP);
    if(address&&(!addressSize||*Ptr<int>(addressSize)<0))return SocketFailure(EFAULT);
    auto request=std::make_unique<SocketReceive>();
    request->socket=socket;request->overlapped=overlapped;
    request->address=address;request->addressSize=addressSize;
    if(address)request->capacity=*Ptr<U>(addressSize);
    for(U i=0;i<count;++i){
        const auto& buffer=Ptr<WinsockBuffer>(buffers)[i];
        if(buffer.size&&!buffer.data)return SocketFailure(EFAULT);
        // WSABUF descriptors may be stack locals; only payload storage is borrowed.
        request->buffers.push_back({Ptr(buffer.data),buffer.size});
    }
    if(!overlapped){
        request->Try(false);
        if(request->error)return SocketStatus(request->error);
        *Ptr<U>(received)=request->bytes;*Ptr<U>(flags)=request->flags;return 0;
    }
    const U event=Ptr<U>(overlapped)[4]&~1u;
    if(event){
        request->event=RetainHandle(event);
        if(!request->event||request->event->kind!=Handle::Event)return SocketStatus(10006);
    }
    std::lock_guard lock(socketReceiveMutex);
    // A close may have cancelled the event while submission retained its handle.
    if(request->event&&request->event->closed)return SocketStatus(10006);
    const auto previous=FindSocketReceive(overlapped);
    if(previous!=socketReceives.end()){
        if(!(*previous)->completed)return SocketFailure(EINVAL);
        socketReceives.erase(previous);
    }
    if(event)I_ResetEvent(event);
    Ptr<U>(overlapped)[0]=0x103;Ptr<U>(overlapped)[1]=0;
    for(auto& earlier:socketReceives)if(earlier->socket==socket)earlier->Try(true);
    auto* const held=request.get();socketReceives.push_back(std::move(request));
    if(!held->Try(true))return SocketStatus(997);
    if(held->error)return SocketStatus(held->error);
    if(received)*Ptr<U>(received)=held->bytes;
    *Ptr<U>(flags)=held->flags;return 0;
}
FN(WSARecv,U socket,U buffers,U count,U received,U flags,U overlapped,U completion){
    return ReceiveSocket(socket,buffers,count,received,flags,0,0,overlapped,completion);
}
FN(WSARecvFrom,U socket,U buffers,U count,U received,U flags,U address,U addressSize,U overlapped,U completion){
    return ReceiveSocket(socket,buffers,count,received,flags,address,addressSize,overlapped,completion);
}
FN(WSAGetOverlappedResult,U socket,U overlapped,U received,U wait,U flags){
    if(!overlapped||!received||!flags){socketLastError=10014;return 0;}
    for(;;){
        {
            std::lock_guard lock(socketReceiveMutex);
            const auto it=FindSocketReceive(overlapped);
            if(it==socketReceives.end()){
                const U status=Ptr<U>(overlapped)[0];
                if(status!=0){socketLastError=status==0xc0000120u?995:status==0x103?996:10022;return 0;}
                *Ptr<U>(received)=Ptr<U>(overlapped)[1];*Ptr<U>(flags)=0;return 1;
            }
            auto& request=**it;
            if(request.socket!=socket){socketLastError=10022;return 0;}
            for(auto earlier=socketReceives.begin();earlier!=it;++earlier){
                if((*earlier)->socket==socket)(*earlier)->Try(true);
            }
            if(request.Try(true)){
                if(request.error){socketLastError=request.error;return 0;}
                // The game's byte-count gate must remain pending until this query.
                *Ptr<U>(received)=request.bytes;*Ptr<U>(flags)=request.flags;return 1;
            }
            if(!wait){socketLastError=996;return 0;}
        }
        I_Sleep(1);
    }
}
FN(WSACreateEvent){return I_CreateEventA(0,1,0,0);}
FN(WSACloseEvent,U h){
    std::lock_guard lock(socketReceiveMutex);
    auto* event=RetainHandle(h);
    if(!event)return socketLastError=10006,0;
    if(event->kind!=Handle::Event||event->closed){ReleaseHandle(event);return socketLastError=10006,0;}
    event->closed=true;
    // Retire closes the event before freeing the record or closing its socket.
    CancelSocketReceives([=](const auto& request){return request.event==H(h);});
    const U result=I_CloseHandle(h);ReleaseHandle(event);return result;
}
FN(WSASetEvent,U h){return I_SetEvent(h);}
FN(WSAResetEvent,U h){return I_ResetEvent(h);}
FN(WSAWaitForMultipleEvents,U count,U events,U all,U timeout,U alertable){
    if(alertable)return SocketStatus(10045);
    if(!events||!count||count>64)return SocketStatus(10022);
    struct WaitReferences {
        std::vector<Handle*> handles;
        ~WaitReferences(){for(auto* handle:handles)ReleaseHandle(handle);}
    } references;
    std::vector<U> held;
    for(U i=0;i<count;++i){
        auto* handle=RetainHandle(Ptr<U>(events)[i]);
        if(!handle)return SocketStatus(10006);
        references.handles.push_back(handle);held.push_back(Word(handle));
    }
    const U start=Tick();
    for(;;){
        PumpSocketReceives();
        const U result=I_WaitForMultipleObjects(count,Word(held.data()),all,0);
        if(result!=258)return result;
        if(timeout!=~0u&&Tick()-start>=timeout)return 258;
        I_Sleep(1);
    }
}
U I_wsprintfA(U out,U format,...) {va_list args;va_start(args,format);int n=vsprintf(Ptr<char>(out),Ptr<char>(format),args);va_end(args);return n;}

// DirectInput 8 ANSI records, shared with the original 32-bit callers.
struct InputGuid {U first;unsigned short second,third;unsigned char tail[8];};
struct InputInstance {U size;InputGuid instance,product;U type;char name[260],productName[260];InputGuid ff;unsigned short usagePage,usage;};
struct InputObject {
    U size;InputGuid guid;U offset,type,flags;char name[260];
    U maxForce,forceResolution;unsigned short collection,designator,usagePage,usage;
    U dimension;unsigned short exponent,report;
};
struct InputProperty {U size,headerSize,object,how;int value,maximum;};
struct JoystickState {
    int axes[8];U pov[4];unsigned char buttons[128];int dynamics[24];
};
static_assert(sizeof(InputInstance)==580);
static_assert(sizeof(InputObject)==316 && __builtin_offsetof(InputObject,type)==24);
static_assert(sizeof(JoystickState)==272 && __builtin_offsetof(JoystickState,buttons)==48);
struct InputDevice {
    void** table;bool keyboard;U references=1;U dataSize=256;
    SDL_GameController* controller=nullptr;
    InputInstance description{};
    int minimum[6]={0,0,0,0,0,0},maximum[6]={65535,65535,65535,65535,65535,65535};
    U deadzone[6]={};bool acquired=false,disconnected=false;
};
U NFS_PLATFORM_CALL DeviceRelease(U self){auto* d=Ptr<InputDevice>(self);if(--d->references==0){if(d->controller)SDL_GameControllerClose(d->controller);delete d;return 0;}return d->references;}
U NFS_PLATFORM_CALL DeviceAddRef(U self){return ++Ptr<InputDevice>(self)->references;}
U NFS_PLATFORM_CALL DeviceQuery(U self,U,U out){if(!out)return 0x80070057;*Ptr<U>(out)=self;DeviceAddRef(self);return 0;}
U NFS_PLATFORM_CALL DeviceOk(U){return 0;}
U NFS_PLATFORM_CALL DeviceSetFormat(U self,U format){
    if(!format||Ptr<U>(format)[0]!=24)return 0x80070057;
    auto* d=Ptr<InputDevice>(self);const U bytes=Ptr<U>(format)[3];
    // The game requests c_dfDIJoystick2 (0x110), not a private object layout.
    if(d->controller&&(bytes!=272||Ptr<U>(format)[4]!=0))return 0x80004001;
    d->dataSize=bytes;return 0;
}
U NFS_PLATFORM_CALL DeviceCooperative(U,U,U){return 0;}
InputGuid InputGuidFor(U first,bool key=false) {
    return {first,static_cast<unsigned short>(key?0xd33c:first>=0xa0000000?0xc9f3:0xd5a0),0x11cf,{0xbf,0xc7,0x44,0x45,0x53,0x54,0,0}};
}
InputInstance DescribeInput(bool keyboard) {
    InputInstance info{};info.size=sizeof(info);
    info.instance=info.product=InputGuidFor(keyboard?0x6f1d2b61:0x6f1d2b60);
    info.type=keyboard?0x413:0x212;
    snprintf(info.name,sizeof(info.name),"SDL %s",keyboard?"Keyboard":"Mouse");
    memcpy(info.productName,info.name,sizeof(info.name));
    info.usagePage=1;info.usage=keyboard?6:2;return info;
}
bool InitControllers() {
    if(SDL_WasInit(SDL_INIT_GAMECONTROLLER)&SDL_INIT_GAMECONTROLLER)return true;
    if(SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER)==0)return true;
    nfs::LogError("SDL gamepad initialization: %s",SDL_GetError());return false;
}
InputInstance DescribeController(int index) {
    InputInstance info{};info.size=sizeof(info);info.type=0x215; // DI8DEVTYPE_GAMEPAD / STANDARD.
    const U id=static_cast<U>(SDL_JoystickGetDeviceInstanceID(index));
    info.instance={0x53444c50,static_cast<unsigned short>(id),static_cast<unsigned short>(id>>16),{0x52,0x6f,0x63,0x6b,0x70,0x61,0x64,0}};
    const auto guid=SDL_JoystickGetDeviceGUID(index);memcpy(&info.product,&guid,sizeof(guid));
    info.product.first=SDL_JoystickGetDeviceVendor(index)|(static_cast<U>(SDL_JoystickGetDeviceProduct(index))<<16);
    const char* name=SDL_GameControllerNameForIndex(index);
    snprintf(info.name,sizeof(info.name),"%s",name?name:"SDL Gamepad");
    memcpy(info.productName,info.name,sizeof(info.name));info.usagePage=1;info.usage=5;
    return info;
}
InputObject ControllerObject(U number) {
    InputObject o{};o.size=sizeof(o);o.usagePage=1;
    if(number<6){
        static const U guids[]={0xa36d02e0,0xa36d02e1,0xa36d02e2,0xa36d02f4,0xa36d02f5,0xa36d02e3};
        static const char* names[]={"Left stick X","Left stick Y","Left trigger","Right stick X","Right stick Y","Right trigger"};
        o.guid=InputGuidFor(guids[number]);o.offset=number*4;o.type=2|(number<<8);o.usage=0x30+number;
        snprintf(o.name,sizeof(o.name),"%s",names[number]);
    }else if(number==6){
        o.guid=InputGuidFor(0xa36d02f2);o.offset=32;o.type=0x10;o.usage=0x39;
        snprintf(o.name,sizeof(o.name),"D-pad");
    }else{
        const U button=number-7;o.guid=InputGuidFor(0xa36d02f0);o.offset=48+button;o.type=4|(button<<8);o.usagePage=9;o.usage=button+1;
        snprintf(o.name,sizeof(o.name),"Button %u",button+1);
    }
    return o;
}
U NFS_PLATFORM_CALL DeviceEnumerateObjects(U self,U callback,U context,U flags){
    if(!callback)return 0x80070057;
    if(!Ptr<InputDevice>(self)->controller)return 0;
    // No force-feedback actuator/effect capabilities are advertised.
    if(flags&0x7f000000)return 0;
    using Callback=int NFS_PLATFORM_CALL(void*,void*);
    for(U i=0;i<18;++i){auto o=ControllerObject(i);if((flags&0xff)&&!(o.type&flags&0xff))continue;
        if(!(*Ptr<Callback>(callback))(&o,Ptr(context)))break;}
    return 0;
}
int PropertyAxis(const InputProperty& p) {
    if(p.how==1)return p.object<24&&p.object%4==0?static_cast<int>(p.object/4):-1;
    if(p.how==2)return (p.object&3)&&((p.object>>8)&0xffff)<6?static_cast<int>((p.object>>8)&0xffff):-1;
    return -1;
}
U NFS_PLATFORM_CALL DeviceSetProperty(U self,U property,U record){
    if(!record)return 0x80070057;
    auto* d=Ptr<InputDevice>(self);auto& p=*Ptr<InputProperty>(record);
    if(p.headerSize!=16||p.size<20)return 0x80070057;
    if(!d->controller)return 0; // Preserve existing keyboard/mouse setup.
    if(property==9&&p.how==0&&p.value==0)return 0; // Disabling autocentre needs no haptics.
    if(property!=4&&property!=5&&property!=2)return 0x80004001;
    if(property==2)return p.how==0&&p.value==0?0:0x80004001; // Absolute axes only.
    if(property==4&&(p.size!=24||p.value>=p.maximum))return 0x80070057;
    if(property==5&&(p.value<0||p.value>10000))return 0x80070057;
    const int axis=PropertyAxis(p);if(p.how!=0&&axis<0)return 0x80070057;
    for(int i=0;i<6;++i)if(p.how==0||axis==i){if(property==4){d->minimum[i]=p.value;d->maximum[i]=p.maximum;}else d->deadzone[i]=p.value;}
    return 0;
}
U NFS_PLATFORM_CALL DeviceGetProperty(U self,U property,U record){
    if(!record)return 0x80070057;auto* d=Ptr<InputDevice>(self);auto& p=*Ptr<InputProperty>(record);
    if(!d->controller||p.headerSize!=16||p.size<20)return 0x80004001;
    const int axis=PropertyAxis(p);if(axis<0)return 0x80070057;
    if(property==4&&p.size==24){p.value=d->minimum[axis];p.maximum=d->maximum[axis];return 0;}
    if(property==5){p.value=d->deadzone[axis];return 0;}return 0x80004001;
}
U NFS_PLATFORM_CALL DeviceCaps(U self,U out){
    if(!out)return 0x80070057;auto* caps=Ptr<U>(out);U size=caps[0];if(size!=24&&size!=44)return 0x80070057;
    auto* d=Ptr<InputDevice>(self);memset(caps,0,size);caps[0]=size;caps[1]=1;
    caps[2]=d->controller?0x215:d->keyboard?0x413:0x212;
    caps[3]=d->controller?6:d->keyboard?0:3;caps[4]=d->controller?11:d->keyboard?256:3;caps[5]=d->controller?1:0;return 0;
}
U NFS_PLATFORM_CALL DeviceInfo(U self,U out){
    if(!out)return 0x80070057;const U size=*Ptr<U>(out);if(size!=560&&size!=580)return 0x80070057;
    auto* d=Ptr<InputDevice>(self);auto info=d->controller?d->description:DescribeInput(d->keyboard);info.size=size;
    memcpy(Ptr(out),&info,size);return 0;
}
U NFS_PLATFORM_CALL DeviceObjectInfo(U self,U out,U object,U how){
    if(!out||!Ptr<InputDevice>(self)->controller)return 0x80070057;
    const U size=*Ptr<U>(out);if(size!=292&&size!=316)return 0x80070057;
    for(U i=0;i<18;++i){auto o=ControllerObject(i);if((how==1&&o.offset==object)||(how==2&&o.type==object)){o.size=size;memcpy(Ptr(out),&o,size);return 0;}}
    return 0x80070002;
}
bool ControllerAttached(InputDevice* d){return (SDL_WasInit(SDL_INIT_GAMECONTROLLER)&SDL_INIT_GAMECONTROLLER)&&SDL_GameControllerGetAttached(d->controller);}
// JoystickPoll_7f28a4 retries Acquire while it returns INPUTLOST. Removal is
// permanent for this instance, so it must terminate that retry loop.
U NFS_PLATFORM_CALL DeviceAcquire(U self){auto* d=Ptr<InputDevice>(self);if(d->controller&&!ControllerAttached(d))return 0x80004005;d->acquired=true;return 0;}
U NFS_PLATFORM_CALL DeviceUnacquire(U self){Ptr<InputDevice>(self)->acquired=false;return 0;}
// Let GetDeviceState publish a neutral final sample before reporting removal.
// ReadChannel_6d8310 otherwise retains its previous sample on a Poll failure.
U NFS_PLATFORM_CALL DevicePoll(U self){auto* d=Ptr<InputDevice>(self);if(d->controller&&!ControllerAttached(d))return 0;return d->controller&&!d->acquired?0x8007000c:0;}
// ReadChannel_6d8310 requires actuator control acknowledgement after Acquire
// even for pads with no effects. This does not expose a haptic capability.
U NFS_PLATFORM_CALL DeviceCommand(U,U command){return command==0x10||command==0x20?0:0x80004001;}
U NFS_PLATFORM_CALL DeviceCreateEffect(U,U,U,U out,U){if(out)*Ptr<U>(out)=0;return 0x80004001;}
U NFS_PLATFORM_CALL DeviceEnumerateEffects(U,U,U,U){return 0;}
U ReadController(InputDevice* d,U size,U out){
    if(size!=sizeof(JoystickState)||size!=d->dataSize)return 0x80070057;
    JoystickState state{};for(auto& pov:state.pov)pov=~0u;
    for(int i=0;i<6;++i)state.axes[i]=(i==2||i==5)?d->minimum[i]:static_cast<int>((static_cast<long long>(d->minimum[i])+d->maximum[i])/2);
    if(!ControllerAttached(d)){
        memcpy(Ptr(out),&state,sizeof(state));
        // Both game readers publish a sample only on success. Deliver release
        // of held controls once, then let their normal removal handling run.
        if(!d->disconnected){nfs::LogInfo("SDL gamepad disconnected: %s",d->description.name);d->disconnected=true;return 0;}
        return 0x8007001e;
    }
    if(!d->acquired){memcpy(Ptr(out),&state,sizeof(state));return 0x8007000c;}
    SDL_GameControllerUpdate();
    static const SDL_GameControllerAxis axes[]={SDL_CONTROLLER_AXIS_LEFTX,SDL_CONTROLLER_AXIS_LEFTY,SDL_CONTROLLER_AXIS_TRIGGERLEFT,SDL_CONTROLLER_AXIS_RIGHTX,SDL_CONTROLLER_AXIS_RIGHTY,SDL_CONTROLLER_AXIS_TRIGGERRIGHT};
    for(int i=0;i<6;++i){
        int value=SDL_GameControllerGetAxis(d->controller,axes[i]);
        if(i==2||i==5)value=static_cast<int>(static_cast<long long>(std::max(0,value))*65535/32767)-32768;
        const int dead=static_cast<int>(d->deadzone[i]*32768u/10000u);
        if(dead){if(std::abs(value)<=dead)value=0;else if(dead<32768)value=value<0?-static_cast<int>((static_cast<long long>(-value-dead)*32768)/(32768-dead)):static_cast<int>((static_cast<long long>(value-dead)*32767)/(32767-dead));else value=0;}
        // Integer-only range scaling preserves the game's floating-point environment.
        state.axes[i]=static_cast<int>(d->minimum[i]+(static_cast<long long>(value+32768)*(static_cast<long long>(d->maximum[i])-d->minimum[i]))/65535);
    }
    static const SDL_GameControllerButton buttons[]={SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,SDL_CONTROLLER_BUTTON_GUIDE};
    for(U i=0;i<11;++i)state.buttons[i]=SDL_GameControllerGetButton(d->controller,buttons[i])?0x80:0;
    const int x=!!SDL_GameControllerGetButton(d->controller,SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-!!SDL_GameControllerGetButton(d->controller,SDL_CONTROLLER_BUTTON_DPAD_LEFT);
    const int y=!!SDL_GameControllerGetButton(d->controller,SDL_CONTROLLER_BUTTON_DPAD_DOWN)-!!SDL_GameControllerGetButton(d->controller,SDL_CONTROLLER_BUTTON_DPAD_UP);
    if(x||y)state.pov[0]=y<0?(x<0?31500:x>0?4500:0):y>0?(x<0?22500:x>0?13500:18000):x>0?9000:27000;
    memcpy(Ptr(out),&state,sizeof(state));return 0;
}
U NFS_PLATFORM_CALL DeviceRead(U self,U size,U out){if(!out)return 0x80070057;auto* d=Ptr<InputDevice>(self);SDL_PumpEvents();if(d->controller)return ReadController(d,size,out);memset(Ptr(out),0,size);if(d->keyboard){int count;auto* keys=SDL_GetKeyboardState(&count);const int map[][2]={{1,SDL_SCANCODE_ESCAPE},{2,SDL_SCANCODE_1},{3,SDL_SCANCODE_2},{4,SDL_SCANCODE_3},{5,SDL_SCANCODE_4},{6,SDL_SCANCODE_5},{7,SDL_SCANCODE_6},{8,SDL_SCANCODE_7},{9,SDL_SCANCODE_8},{10,SDL_SCANCODE_9},{11,SDL_SCANCODE_0},{14,SDL_SCANCODE_BACKSPACE},{15,SDL_SCANCODE_TAB},{16,SDL_SCANCODE_Q},{17,SDL_SCANCODE_W},{18,SDL_SCANCODE_E},{19,SDL_SCANCODE_R},{20,SDL_SCANCODE_T},{21,SDL_SCANCODE_Y},{22,SDL_SCANCODE_U},{23,SDL_SCANCODE_I},{24,SDL_SCANCODE_O},{25,SDL_SCANCODE_P},{28,SDL_SCANCODE_RETURN},{29,SDL_SCANCODE_LCTRL},{30,SDL_SCANCODE_A},{31,SDL_SCANCODE_S},{32,SDL_SCANCODE_D},{33,SDL_SCANCODE_F},{34,SDL_SCANCODE_G},{35,SDL_SCANCODE_H},{36,SDL_SCANCODE_J},{37,SDL_SCANCODE_K},{38,SDL_SCANCODE_L},{42,SDL_SCANCODE_LSHIFT},{44,SDL_SCANCODE_Z},{45,SDL_SCANCODE_X},{46,SDL_SCANCODE_C},{47,SDL_SCANCODE_V},{48,SDL_SCANCODE_B},{49,SDL_SCANCODE_N},{50,SDL_SCANCODE_M},{54,SDL_SCANCODE_RSHIFT},{56,SDL_SCANCODE_LALT},{57,SDL_SCANCODE_SPACE},{59,SDL_SCANCODE_F1},{60,SDL_SCANCODE_F2},{61,SDL_SCANCODE_F3},{62,SDL_SCANCODE_F4},{63,SDL_SCANCODE_F5},{64,SDL_SCANCODE_F6},{65,SDL_SCANCODE_F7},{66,SDL_SCANCODE_F8},{67,SDL_SCANCODE_F9},{68,SDL_SCANCODE_F10},{87,SDL_SCANCODE_F11},{88,SDL_SCANCODE_F12},{156,SDL_SCANCODE_KP_ENTER},{157,SDL_SCANCODE_RCTRL},{184,SDL_SCANCODE_RALT},{199,SDL_SCANCODE_HOME},{200,SDL_SCANCODE_UP},{201,SDL_SCANCODE_PAGEUP},{203,SDL_SCANCODE_LEFT},{205,SDL_SCANCODE_RIGHT},{207,SDL_SCANCODE_END},{208,SDL_SCANCODE_DOWN},{209,SDL_SCANCODE_PAGEDOWN},{210,SDL_SCANCODE_INSERT},{211,SDL_SCANCODE_DELETE}};for(const auto& pair:map)if(static_cast<U>(pair[0])<size&&pair[1]<count)Ptr<unsigned char>(out)[pair[0]]=keys[pair[1]]?0x80:0;}else if(size>=16){int x,y;U buttons=SDL_GetRelativeMouseState(&x,&y);Ptr<int>(out)[0]=x;Ptr<int>(out)[1]=y;for(U i=0;i<3;++i)Ptr<unsigned char>(out)[12+i]=(buttons&(i==0?SDL_BUTTON_LMASK:i==1?SDL_BUTTON_RMASK:SDL_BUTTON_MMASK))?0x80:0;}return 0;}
U NFS_PLATFORM_CALL InputCreateDevice(U,U guid,U out,U outer){
    if(!guid||!out)return 0x80070057;*Ptr<U>(out)=0;if(outer)return 0x80040110;
    static void* table[32]{};
    if(!table[0]){
        table[0]=reinterpret_cast<void*>(&DeviceQuery);table[1]=reinterpret_cast<void*>(&DeviceAddRef);table[2]=reinterpret_cast<void*>(&DeviceRelease);
        table[3]=reinterpret_cast<void*>(&DeviceCaps);table[4]=reinterpret_cast<void*>(&DeviceEnumerateObjects);table[5]=reinterpret_cast<void*>(&DeviceGetProperty);table[6]=reinterpret_cast<void*>(&DeviceSetProperty);
        table[7]=reinterpret_cast<void*>(&DeviceAcquire);table[8]=reinterpret_cast<void*>(&DeviceUnacquire);table[9]=reinterpret_cast<void*>(&DeviceRead);table[11]=reinterpret_cast<void*>(&DeviceSetFormat);
        table[13]=reinterpret_cast<void*>(&DeviceCooperative);table[14]=reinterpret_cast<void*>(&DeviceObjectInfo);table[15]=reinterpret_cast<void*>(&DeviceInfo);table[18]=reinterpret_cast<void*>(&DeviceCreateEffect);table[19]=reinterpret_cast<void*>(&DeviceEnumerateEffects);
        table[22]=reinterpret_cast<void*>(&DeviceCommand);table[25]=reinterpret_cast<void*>(&DevicePoll);
    }
    const auto& requested=*Ptr<InputGuid>(guid);
    for(bool keyboard:{true,false}){auto info=DescribeInput(keyboard);if(!memcmp(&requested,&info.instance,sizeof(requested))){*Ptr<U>(out)=Word(new InputDevice{table,keyboard});return 0;}}
    if(!InitControllers())return 0x80004005;
    for(int i=0;i<SDL_NumJoysticks();++i){
        if(!SDL_IsGameController(i))continue;auto info=DescribeController(i);if(memcmp(&requested,&info.instance,sizeof(requested)))continue;
        SDL_GameController* controller=SDL_GameControllerOpen(i);if(!controller){nfs::LogError("SDL gamepad open: %s",SDL_GetError());return 0x80004005;}
        auto* d=new InputDevice{table,false};d->controller=controller;d->description=info;d->dataSize=272;
        nfs::LogInfo("SDL gamepad opened: %s, axes=6, buttons=11, POV=1, vendor=%04x product=%04x",info.name,SDL_JoystickGetDeviceVendor(i),SDL_JoystickGetDeviceProduct(i));
        *Ptr<U>(out)=Word(d);return 0;
    }
    return 0x80070002;
}
U NFS_PLATFORM_CALL InputEnumDevices(U,U type,U callback,U context,U flags){
    if(!callback)return 0x80070057;
    if(flags&0x100)return 0; // No force-feedback devices are advertised.
    using Callback=int NFS_PLATFORM_CALL(void*,void*);
    for(bool keyboard:{true,false}) {
        const U deviceType=keyboard?0x13:0x12;
        if(type!=0&&type!=1&&type!=(keyboard?3u:2u)&&type!=deviceType)continue;
        auto info=DescribeInput(keyboard);if(!(*Ptr<Callback>(callback))(&info,Ptr(context)))return 0;
    }
    if(type!=0&&type!=1&&type!=4&&type!=0x15)return 0;
    if(!InitControllers())return 0x80004005;
    SDL_PumpEvents();
    for(int i=0;i<SDL_NumJoysticks();++i){
        if(!SDL_IsGameController(i))continue;auto info=DescribeController(i);
        if(!(*Ptr<Callback>(callback))(&info,Ptr(context)))break;
    }
    return 0;
}
FN(DirectInput8Create,U,U,U,U out,U){static void* table[12]{};table[0]=reinterpret_cast<void*>(&DeviceQuery);table[1]=reinterpret_cast<void*>(&DeviceAddRef);table[2]=reinterpret_cast<void*>(&DeviceRelease);table[3]=reinterpret_cast<void*>(&InputCreateDevice);table[4]=reinterpret_cast<void*>(&InputEnumDevices);*Ptr<U>(out)=Word(new InputDevice{table,true});return 0;}
FN(ToUnicode,U key,U,U,U out,U capacity,U){if(!capacity||key<32||key>126)return 0;*Ptr<unsigned short>(out)=key;return 1;}

// SDL consumes the same PCM ring the game mixer writes through Lock/Unlock.
// SDL2-compat may invert its device/stream locks when CloseAudioDevice races
// SDL_Quit. Keep teardown and device operations in one lifetime boundary.
std::recursive_mutex audioLifetimeMutex;
bool audioShutdown = false;
struct AudioDevice {void** table;U references=1;};
std::atomic<U> benchAudioIdentity{0};
// Only BJV5/BAI5 owns this transport. All fields are protected by the SDL
// device lock; the callback never touches replay state or calls game code.
struct ScopedBenchAudioEnvironment final {
    int savedErrno = errno;
    nfs::platform::render::detail::ScopedNativeFpEnvironment fp;
    ~ScopedBenchAudioEnvironment() noexcept { errno = savedErrno; }
};
struct BenchPcmFifo {
    static constexpr U capacity = 1024u * 1024u;
    std::vector<unsigned char> bytes;
    U read = 0, count = 0;
    void Initialize() { bytes.resize(capacity); }
    U Free() const { return capacity - count; }
    void Push(const unsigned char* source, U size) {
        const U write = (read + count) % capacity;
        const U first = std::min(size, capacity - write);
        memcpy(bytes.data() + write, source, first);
        memcpy(bytes.data(), source + first, size - first);
        count += size;
    }
    U Pop(unsigned char* target, U size) {
        size = std::min(size, count);
        const U first = std::min(size, capacity - read);
        memcpy(target, bytes.data() + read, first);
        memcpy(target + first, bytes.data(), size - first);
        read = (read + size) % capacity;
        count -= size;
        return size;
    }
};
struct AudioBuffer {void** table;U references=1;SDL_AudioDeviceID device=0;std::vector<unsigned char> data;std::atomic<U> cursor{0};std::atomic<bool> playing{false};SDL_AudioSpec spec{};bool loop=false;
    bool bench = false, locked = false, lockEnqueue = false;
    U lockOffset = 0, lockBytes = 0;
    unsigned long long blocked = 0;
    BenchPcmFifo fifo;
    U produced = 0, consumed = 0, silence = 0;
    U benchIdentity = 0;
    U inputStatus = 0, inputPlay = 0, inputWrite = 0;
};
thread_local AudioBuffer* benchLockedBuffer = nullptr;
constexpr U benchDeviceCapacity = 64;
AudioBuffer* benchDevices[benchDeviceCapacity]{};
U benchDeviceCount = 0;
bool RegisterBenchAudioBuffer(AudioBuffer* b) {
    ScopedBenchAudioEnvironment environment;
    std::lock_guard lock(audioLifetimeMutex);
    if (benchDeviceCount == benchDeviceCapacity) return false;
    b->inputStatus = b->playing ? 1u : 0u;
    b->inputPlay = b->cursor;
    b->inputWrite = b->data.empty() ? 0u : (b->inputPlay + b->spec.size) % b->data.size();
    U at = 0;
    while (at < benchDeviceCount && benchDevices[at]->benchIdentity < b->benchIdentity) ++at;
    if (at < benchDeviceCount && benchDevices[at]->benchIdentity == b->benchIdentity) return false;
    for (U i = benchDeviceCount; i > at; --i) benchDevices[i] = benchDevices[i - 1];
    benchDevices[at] = b;
    ++benchDeviceCount;
    return true;
}
void UnregisterBenchAudioBuffer(AudioBuffer* b) {
    for (U i = 0; i < benchDeviceCount; ++i) if (benchDevices[i] == b) {
        for (U j = i + 1; j < benchDeviceCount; ++j) benchDevices[j - 1] = benchDevices[j];
        benchDevices[--benchDeviceCount] = nullptr;
        return;
    }
}
void CaptureBenchAudioDeviceInputsImpl() {
    ScopedBenchAudioEnvironment environment;
    if (benchLockedBuffer) nfs::replay::BenchFailure("benchmark audio capture while locked");
    struct Row {AudioBuffer* buffer; U id, status, play, write;};
    Row rows[benchDeviceCapacity]{};
    U count;
    {
        std::lock_guard lock(audioLifetimeMutex);
        count = benchDeviceCount;
        for (U i = 0; i < count; ++i) {
            auto* b = benchDevices[i];
            if (b->device && !audioShutdown) SDL_LockAudioDevice(b->device);
            const U play = b->cursor;
            rows[i] = {b, b->benchIdentity, b->playing ? 1u : 0u, play,
                       b->data.empty() ? 0u : (play + b->spec.size) % b->data.size()};
            if (b->device && !audioShutdown) SDL_UnlockAudioDevice(b->device);
        }
    }
    // No lifetime/SDL lock may be held across the strict journal boundary.
    if (nfs::replay::BenchAudioExchange(24u, count) != count)
        nfs::replay::BenchFailure("benchmark audio device count mismatch");
    for (U i = 0; i < count; ++i) {
        if (nfs::replay::BenchAudioExchange(23u, rows[i].id) != rows[i].id)
            nfs::replay::BenchFailure("benchmark audio receiver identity mismatch");
        rows[i].status = nfs::replay::BenchAudioExchange(20u, rows[i].status);
        rows[i].play = nfs::replay::BenchAudioExchange(21u, rows[i].play);
        rows[i].write = nfs::replay::BenchAudioExchange(22u, rows[i].write);
    }
    bool valid = true;
    {
        std::lock_guard lock(audioLifetimeMutex);
        valid = count == benchDeviceCount;
        for (U i = 0; valid && i < count; ++i)
            valid = benchDevices[i] == rows[i].buffer && benchDevices[i]->benchIdentity == rows[i].id;
        if (valid) for (U i = 0; i < count; ++i) {
            auto* b = benchDevices[i];
            if (rows[i].status > 1u || (b->data.empty() ? (rows[i].play != 0u || rows[i].write != 0u) : (rows[i].play >= b->data.size() || rows[i].write >= b->data.size()))) {valid = false;break;}
        }
        if (valid) for (U i = 0; i < count; ++i) {
            benchDevices[i]->inputStatus = rows[i].status;
            benchDevices[i]->inputPlay = rows[i].play;
            benchDevices[i]->inputWrite = rows[i].write;
        }
    }
    if (!valid) nfs::replay::BenchFailure("benchmark audio snapshot lifetime/range mismatch");
}

void AbortBenchAudioTransportLocked() {
    auto* b = benchLockedBuffer;
    if (!b) return;
    ScopedBenchAudioEnvironment environment;
    benchLockedBuffer = nullptr;
    b->locked = b->lockEnqueue = false;
    if (b->device && !audioShutdown) SDL_UnlockAudioDevice(b->device);
    audioLifetimeMutex.unlock();
}
void ReportBenchAudioTransport(AudioBuffer* b) {
    if (!b->bench || b->locked || !nfs::replay::BenchAudioReady()) return;
    ScopedBenchAudioEnvironment environment;
    U produced, consumed, silence;
    unsigned long long blocked;
    {
        std::lock_guard lock(audioLifetimeMutex);
        if (b->device && !audioShutdown) SDL_LockAudioDevice(b->device);
        produced = b->produced; consumed = b->consumed; silence = b->silence;
        blocked = b->blocked;
        b->produced = b->consumed = b->silence = 0;
        b->blocked = 0;
        if (b->device && !audioShutdown) SDL_UnlockAudioDevice(b->device);
    }
    nfs::replay::BenchAudioTransport(produced, consumed, silence);
    if (blocked) nfs::replay::BenchAudioBlocked(blocked);
}
void AudioCallback(void* context,Uint8* output,int bytes){auto& b=*static_cast<AudioBuffer*>(context);memset(output,b.spec.silence,bytes);if(!b.playing||b.data.empty())return;
    if (b.bench) {
        U cursor = b.cursor;
        U done = 0;
        while (done < static_cast<U>(bytes)) {
            const U n = std::min<U>(bytes - done, b.data.size() - cursor);
            const U copied = b.fifo.Pop(output + done, n);
            b.consumed += copied;
            b.silence += n - copied;
            done += n;
            cursor += n;
            if (cursor == b.data.size()) {
                cursor = 0;
                if (!b.loop) { b.playing = false; break; }
            }
        }
        b.cursor = cursor;
        return;
    }
    U cursor=b.cursor;int done=0;while(done<bytes){U n=std::min<U>(bytes-done,b.data.size()-cursor);memcpy(output+done,b.data.data()+cursor,n);done+=n;cursor+=n;if(cursor==b.data.size()){cursor=0;if(!b.loop){b.playing=false;break;}}}b.cursor=cursor;}
U AudioFormat(AudioBuffer* b,U format){
    if(b->bench){
        ScopedBenchAudioEnvironment environment;
        if (benchLockedBuffer == b) nfs::replay::BenchFailure("benchmark audio format while locked");
        const char* failure=nullptr;
        {std::lock_guard lock(audioLifetimeMutex);
                if(b->device&&!audioShutdown)SDL_LockAudioDevice(b->device);
                if(b->fifo.count)failure="benchmark audio format with pending PCM";
                if(b->device&&!audioShutdown)SDL_UnlockAudioDevice(b->device);
        }
        if(failure)nfs::replay::BenchFailure(failure);
        ReportBenchAudioTransport(b);
    }
std::lock_guard lock(audioLifetimeMutex);if(audioShutdown)return 0x88780078;if(b->device){SDL_CloseAudioDevice(b->device);b->device=0;}const auto* p=Ptr<unsigned short>(format);if(p[0]!=1)return 0x80004001;b->spec.freq=*reinterpret_cast<const U*>(p+2);b->spec.channels=p[1];b->spec.format=p[7]==8?AUDIO_U8:p[7]==16?AUDIO_S16LSB:0;b->spec.samples=1024;b->spec.callback=AudioCallback;b->spec.userdata=b;if(!b->spec.format)return 0x80004001;b->device=SDL_OpenAudioDevice(nullptr,0,&b->spec,&b->spec,0);if(!b->device){nfs::LogError("SDL audio: %s",SDL_GetError());return 0x88780078;}SDL_PauseAudioDevice(b->device,0);if(b->bench){ScopedBenchAudioEnvironment environment;b->inputWrite=b->data.empty()?0u:(b->inputPlay+b->spec.size)%b->data.size();}return 0;}
U NFS_PLATFORM_CALL AudioRelease(U self){auto* benchBuffer=Ptr<AudioBuffer>(self);if(benchBuffer->bench){
    ScopedBenchAudioEnvironment environment;
    if (benchLockedBuffer == benchBuffer) nfs::replay::BenchFailure("benchmark audio release while locked");
    auto* b=benchBuffer;audioLifetimeMutex.lock();
    if(--b->references){U remaining=b->references;audioLifetimeMutex.unlock();return remaining;}
    if(b->device&&!audioShutdown)SDL_CloseAudioDevice(b->device);
    b->device=0;
    const U produced=b->produced,consumed=b->consumed,silence=b->silence;
    const unsigned long long blocked=b->blocked;
    UnregisterBenchAudioBuffer(b);
    delete b;audioLifetimeMutex.unlock();
    if(nfs::replay::BenchAudioReady()){nfs::replay::BenchAudioTransport(produced,consumed,silence);if(blocked)nfs::replay::BenchAudioBlocked(blocked);}
    return 0;
}std::lock_guard lock(audioLifetimeMutex);auto* b=Ptr<AudioBuffer>(self);if(--b->references)return b->references;if(b->device&&!audioShutdown)SDL_CloseAudioDevice(b->device);delete b;return 0;}
U NFS_PLATFORM_CALL AudioDeviceRelease(U self){auto* b=Ptr<AudioDevice>(self);if(--b->references)return b->references;delete b;return 0;}
U NFS_PLATFORM_CALL AudioPosition(U self,U play,U write){auto* b=Ptr<AudioBuffer>(self);U pos=b->cursor;
    if (b->bench && nfs::replay::BenchAudioReady()) {
        ScopedBenchAudioEnvironment environment;
        if(play)*Ptr<U>(play)=b->inputPlay;
        if(write)*Ptr<U>(write)=b->inputWrite;
        return 0;
    }
    if(play)*Ptr<U>(play)=pos;if(write)*Ptr<U>(write)=b->data.empty()?0:(pos+b->spec.size)%b->data.size();return 0;}
U NFS_PLATFORM_CALL AudioStatus(U self,U out){auto* b=Ptr<AudioBuffer>(self);U status=b->playing?1:0;if(b->bench&&nfs::replay::BenchAudioReady()){ScopedBenchAudioEnvironment environment;status=b->inputStatus;}*Ptr<U>(out)=status;return 0;}
U NFS_PLATFORM_CALL AudioLock(U self,U offset,U bytes,U first,U firstSize,U second,U secondSize,U flags){auto* b=Ptr<AudioBuffer>(self);if(b->data.empty())return 0x88780032;if(flags&2){offset=0;bytes=b->data.size();}if(offset>=b->data.size()||bytes>b->data.size())return 0x88780032;
    if (b->bench && benchLockedBuffer) nfs::replay::BenchFailure("nested benchmark audio lock");
    if (b->bench) {
        ScopedBenchAudioEnvironment environment;
        audioLifetimeMutex.lock();
        // Waiting happens before any producer write and never while holding
        // the SDL lock. The SDL consumer needs no game/library mutex.
        const auto begin = std::chrono::steady_clock::now();
        bool waited = false;
        for (;;) {
            if (b->device && !audioShutdown) SDL_LockAudioDevice(b->device);
            const bool enqueue = b->playing && bytes != 0;
            const char* failure = nullptr;
            if (enqueue && (!b->device || audioShutdown)) failure = "benchmark audio consumer unavailable";
            if (enqueue && bytes > BenchPcmFifo::capacity) failure = "benchmark audio commit exceeds FIFO capacity";
            if (failure) {
                if (b->device && !audioShutdown) SDL_UnlockAudioDevice(b->device);
                audioLifetimeMutex.unlock();
                nfs::replay::BenchFailure(failure);
            }
            if (!enqueue || bytes <= b->fifo.Free()) break;
            SDL_UnlockAudioDevice(b->device);
            waited = true;
            if (std::chrono::steady_clock::now() - begin >= std::chrono::seconds(5)) {
                audioLifetimeMutex.unlock();
                nfs::replay::BenchFailure("benchmark audio FIFO backpressure timeout");
            }
            SDL_Delay(1u);
        }
        b->locked = true;
        benchLockedBuffer = b;
        b->lockEnqueue = b->playing && bytes != 0;
        b->lockOffset = offset;
        b->lockBytes = bytes;
        if (waited) b->blocked += static_cast<unsigned long long>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - begin).count());
    } else {audioLifetimeMutex.lock();if(b->device&&!audioShutdown)SDL_LockAudioDevice(b->device);}
    U n=std::min<U>(bytes,b->data.size()-offset);*Ptr<U>(first)=Word(b->data.data()+offset);*Ptr<U>(firstSize)=n;if(second)*Ptr<U>(second)=bytes>n?Word(b->data.data()):0;if(secondSize)*Ptr<U>(secondSize)=bytes-n;return 0;}
U NFS_PLATFORM_CALL AudioUnlock(U self,U,U,U,U){auto* b=Ptr<AudioBuffer>(self);
    if (b->bench) {
        ScopedBenchAudioEnvironment environment;
        if (!b->locked || benchLockedBuffer != b) nfs::replay::BenchFailure("benchmark audio unlock without lock");
        // PumpMix advances its incoming pointer cell. Only the original Lock
        // descriptor identifies the committed ring span, including wrapping.
        if (b->lockEnqueue) {
            const U first = std::min<U>(b->lockBytes, b->data.size() - b->lockOffset);
            b->fifo.Push(b->data.data() + b->lockOffset, first);
            b->fifo.Push(b->data.data(), b->lockBytes - first);
            b->produced += b->lockBytes;
        }
        b->locked = false;
        b->lockEnqueue = false;
        benchLockedBuffer = nullptr;
        if(b->device&&!audioShutdown)SDL_UnlockAudioDevice(b->device);
        audioLifetimeMutex.unlock();
        ReportBenchAudioTransport(b);
        return 0;
    }
    if(b->device&&!audioShutdown)SDL_UnlockAudioDevice(b->device);audioLifetimeMutex.unlock();return 0;}
U NFS_PLATFORM_CALL AudioPlay(U self,U,U,U flags){auto* b=Ptr<AudioBuffer>(self);if(b->bench){ScopedBenchAudioEnvironment environment;std::lock_guard lock(audioLifetimeMutex);const bool held=b->locked;if(!held&&b->device&&!audioShutdown)SDL_LockAudioDevice(b->device);b->loop=flags&1;b->playing=true;b->inputStatus=1u;if(!held&&b->device&&!audioShutdown)SDL_UnlockAudioDevice(b->device);return 0;}b->loop=flags&1;b->playing=true;return 0;}
U NFS_PLATFORM_CALL AudioStop(U self){auto* b=Ptr<AudioBuffer>(self);if(b->bench){ScopedBenchAudioEnvironment environment;std::lock_guard lock(audioLifetimeMutex);const bool held=b->locked;if(!held&&b->device&&!audioShutdown)SDL_LockAudioDevice(b->device);b->playing=false;b->inputStatus=0u;if(!held&&b->device&&!audioShutdown)SDL_UnlockAudioDevice(b->device);return 0;}Ptr<AudioBuffer>(self)->playing=false;return 0;}
U NFS_PLATFORM_CALL AudioSetPosition(U self,U pos){auto* b=Ptr<AudioBuffer>(self);if(pos>=b->data.size())return 0x88780032;if(b->bench){ScopedBenchAudioEnvironment environment;std::lock_guard lock(audioLifetimeMutex);const bool held=b->locked;if(!held&&b->device&&!audioShutdown)SDL_LockAudioDevice(b->device);b->cursor=pos;b->inputPlay=pos;b->inputWrite=b->data.empty()?0u:(pos+b->spec.size)%b->data.size();if(!held&&b->device&&!audioShutdown)SDL_UnlockAudioDevice(b->device);return 0;}b->cursor=pos;return 0;}
U NFS_PLATFORM_CALL AudioSetFormat(U self,U format){return AudioFormat(Ptr<AudioBuffer>(self),format);}
U NFS_PLATFORM_CALL AudioCreateBuffer(U,U description,U out,U){static void* table[24]{};table[2]=reinterpret_cast<void*>(&AudioRelease);table[4]=reinterpret_cast<void*>(&AudioPosition);table[9]=reinterpret_cast<void*>(&AudioStatus);table[11]=reinterpret_cast<void*>(&AudioLock);table[12]=reinterpret_cast<void*>(&AudioPlay);table[13]=reinterpret_cast<void*>(&AudioSetPosition);table[14]=reinterpret_cast<void*>(&AudioSetFormat);table[18]=reinterpret_cast<void*>(&AudioStop);table[19]=reinterpret_cast<void*>(&AudioUnlock);table[20]=reinterpret_cast<void*>(&DeviceOk);auto* b=new AudioBuffer;b->table=table;b->bench=nfs::replay::BenchAudioRequested();if(b->bench){ScopedBenchAudioEnvironment environment;b->benchIdentity=benchAudioIdentity.fetch_add(1u)+1u;if(!b->benchIdentity){delete b;nfs::replay::BenchFailure("benchmark audio receiver identity overflow");}b->fifo.Initialize();}auto* desc=Ptr<U>(description);b->data.resize(desc[2]?desc[2]:65536);if(desc[4]){U result=AudioFormat(b,desc[4]);if(result){delete b;return result;}}if(b->bench&&!RegisterBenchAudioBuffer(b)){AudioRelease(Word(b));nfs::replay::BenchFailure("benchmark audio device registry capacity");}*Ptr<U>(out)=Word(b);return 0;}
U NFS_PLATFORM_CALL AudioCaps(U,U out){auto* c=Ptr<U>(out);U n=c[0];memset(c,0,n);c[0]=n;c[1]=0x17f;c[2]=4000;c[3]=192000;c[4]=1;c[5]=c[6]=256;return 0;}
U NFS_PLATFORM_CALL AudioCooperative(U,U,U){return 0;}
FN(DirectSoundCreate,U,U out,U){static void* table[12]{};table[2]=reinterpret_cast<void*>(&AudioDeviceRelease);table[3]=reinterpret_cast<void*>(&AudioCreateBuffer);table[4]=reinterpret_cast<void*>(&AudioCaps);table[6]=reinterpret_cast<void*>(&AudioCooperative);*Ptr<U>(out)=Word(new AudioDevice{table});return 0;}
FN(DirectSoundCaptureCreate,U,U out,U){*Ptr<U>(out)=0;return 0x88780078;}
FN(waveOutGetNumDevs){return SDL_GetNumAudioDevices(0)>0?1:0;}
FN(waveInGetNumDevs){return 0;}
FN(waveOutGetDevCapsA,U,U out,U size){memset(Ptr(out),0,size);if(size>=52){auto* p=Ptr<unsigned char>(out);snprintf(reinterpret_cast<char*>(p+8),32,"SDL PCM output");*reinterpret_cast<U*>(p+40)=0xfff;*reinterpret_cast<unsigned short*>(p+44)=2;}return 0;}

struct Wave {SDL_AudioDeviceID device=0;SDL_AudioSpec spec{};std::mutex mutex;std::deque<U> headers;U offset=0,callback=0,context=0,flags=0;std::atomic<unsigned long long> bytes{0};};
void WaveNotify(Wave* w,U message,U header){if((w->flags&0x70000)==0x30000&&w->callback){using Callback=void NFS_PLATFORM_CALL(void*,U,U,U,U);(*Ptr<Callback>(w->callback))(w,message,w->context,header,0);}else if((w->flags&0x70000)==0x50000&&w->callback)I_SetEvent(w->callback);}
void WaveCallback(void* userdata,Uint8* out,int size){nfs_linux_initialize_thread();auto* w=static_cast<Wave*>(userdata);memset(out,w->spec.silence,size);std::vector<U> completed;{std::lock_guard lock(w->mutex);int written=0;while(written<size&&!w->headers.empty()){U header=w->headers.front();auto* words=Ptr<U>(header);U n=std::min<U>(size-written,words[1]-w->offset);memcpy(out+written,Ptr<unsigned char>(words[0])+w->offset,n);written+=n;w->offset+=n;w->bytes+=n;if(w->offset==words[1]){words[4]=(words[4]&~16u)|1;w->headers.pop_front();w->offset=0;completed.push_back(header);}}}for(U header:completed)WaveNotify(w,0x3bd,header);}
FN(waveOutOpen,U out,U,U format,U callback,U context,U flags){std::lock_guard lifetime(audioLifetimeMutex);if(audioShutdown)return 4;auto* p=Ptr<unsigned short>(format);if(p[0]!=1)return 32;if(flags&1)return 0;auto* w=new Wave;w->callback=callback;w->context=context;w->flags=flags;w->spec.freq=*reinterpret_cast<U*>(p+2);w->spec.channels=p[1];w->spec.format=p[7]==16?AUDIO_S16LSB:p[7]==8?AUDIO_U8:0;w->spec.samples=1024;w->spec.callback=WaveCallback;w->spec.userdata=w;if(!w->spec.format){delete w;return 32;}w->device=SDL_OpenAudioDevice(nullptr,0,&w->spec,&w->spec,0);if(!w->device){nfs::LogError("SDL wave output: %s",SDL_GetError());delete w;return 4;}*Ptr<U>(out)=Word(w);SDL_PauseAudioDevice(w->device,0);WaveNotify(w,0x3bb,0);return 0;}
FN(waveOutWrite,U self,U header,U){auto* w=Ptr<Wave>(self);std::lock_guard lock(w->mutex);auto* words=Ptr<U>(header);if(!(words[4]&2))return 34;words[4]=(words[4]&~1u)|16;w->headers.push_back(header);return 0;}
FN(waveOutPrepareHeader,U,U header,U){Ptr<U>(header)[4]|=2;return 0;}
FN(waveOutUnprepareHeader,U,U header,U){if(Ptr<U>(header)[4]&16)return 33;Ptr<U>(header)[4]&=~2u;return 0;}
FN(waveOutReset,U self){auto* w=Ptr<Wave>(self);std::deque<U> pending;{std::lock_guard lock(w->mutex);pending.swap(w->headers);w->offset=0;for(U header:pending)Ptr<U>(header)[4]=(Ptr<U>(header)[4]&~16u)|1;}for(U header:pending)WaveNotify(w,0x3bd,header);return 0;}
FN(waveOutClose,U self){std::lock_guard lifetime(audioLifetimeMutex);auto* w=Ptr<Wave>(self);{std::lock_guard lock(w->mutex);if(!w->headers.empty())return 33;}if(!audioShutdown)SDL_CloseAudioDevice(w->device);WaveNotify(w,0x3bc,0);delete w;return 0;}
FN(waveOutGetPosition,U self,U out,U){auto* w=Ptr<Wave>(self);U kind=*Ptr<U>(out);auto bytes=w->bytes.load();if(kind==4)Ptr<U>(out)[1]=bytes;else if(kind==2)Ptr<U>(out)[1]=bytes/(w->spec.channels*SDL_AUDIO_BITSIZE(w->spec.format)/8);else{*Ptr<U>(out)=1;Ptr<U>(out)[1]=bytes*1000/(w->spec.freq*w->spec.channels*SDL_AUDIO_BITSIZE(w->spec.format)/8);}return 0;}
FN(waveOutSetVolume,U,U){return 8;}

U FillProcess(Handle* h,U out){while(h->next<h->paths.size()){auto path=h->paths[h->next++];FILE* file=fopen((path+"/comm").c_str(),"r");if(!file)continue;auto* p=Ptr<U>(out);U size=p[0];if(size<296){fclose(file);return Error(EINVAL);}memset(p,0,296);p[0]=size;p[2]=strtoul(std::filesystem::path(path).filename().c_str(),nullptr,10);p[5]=1;p[7]=8;if(!fgets(reinterpret_cast<char*>(p+9),260,file)){fclose(file);continue;}fclose(file);auto* name=reinterpret_cast<char*>(p+9);name[strcspn(name,"\r\n")]=0;return 1;}lastError=18;return 0;}
FN(CreateToolhelp32Snapshot,U flags,U){if(!(flags&2))return ~0u;auto* h=new Handle(Handle::Search);for(const auto& entry:std::filesystem::directory_iterator("/proc")){auto name=entry.path().filename().string();if(!name.empty()&&std::all_of(name.begin(),name.end(),[](char c){return c>='0'&&c<='9';}))h->paths.push_back(entry.path().string());}return Word(h);}
FN(Process32First,U handle,U out){H(handle)->next=0;return FillProcess(H(handle),out);}
FN(Process32Next,U handle,U out){return FillProcess(H(handle),out);}
FN(GetStartupInfoA,U out){memset(Ptr(out),0,68);*Ptr<U>(out)=68;return 0;}
FN(GetDiskFreeSpaceA,U directory,U sectors,U bytes,U freeClusters,U clusters){struct statvfs st{};if(statvfs(Path(Ptr<char>(directory)).c_str(),&st))return Error();if(sectors)*Ptr<U>(sectors)=1;if(bytes)*Ptr<U>(bytes)=st.f_frsize;if(freeClusters)*Ptr<U>(freeClusters)=std::min<unsigned long long>(st.f_bavail,0x7fffffff);if(clusters)*Ptr<U>(clusters)=std::min<unsigned long long>(st.f_blocks,0x7fffffff);return 1;}
FN(SetStdHandle,U,U){lastError=50;return 0;}
FN(DuplicateHandle,U,U handle,U,U out,U,U,U options){
    if(!out||!handle)return Error(EINVAL);
    Handle* h;
    if(handle==~1u)h=CurrentThreadHandle();
    else if(handle==~0u){h=new Handle(Handle::Process);h->id=getpid();*Ptr<U>(out)=Word(h);return 1;}
    else h=H(handle);
    h->references.fetch_add(1);*Ptr<U>(out)=Word(h);
    if((options&1)&&handle!=~1u)ReleaseHandle(h);
    return 1;
}
FN(FatalAppExitA,U,U text){nfs::LogError("Linux fatal: %s",Ptr<char>(text));abort();}
FN(DebugBreak){__builtin_trap();}
#undef FN
} // namespace

namespace nfs::replay {
void AbortBenchAudioTransport() { AbortBenchAudioTransportLocked(); }
void CaptureBenchAudioDeviceInputs() { CaptureBenchAudioDeviceInputsImpl(); }
bool BenchAudioTransportIdle() { return benchLockedBuffer == nullptr; }
bool BenchAudioMutexAvailableForNested(unsigned value) {
    if (value == 0) return true; // No initialized native mutex can be held.
    auto* handle = RetainHandle(value);
    if (!handle) return false;
    bool idle;
    {
        std::lock_guard lock(handle->mutex);
        idle = handle->kind == Handle::Mutex && !handle->closed &&
            (handle->owner != static_cast<unsigned>(syscall(SYS_gettid)) || handle->recursion == 0);
    }
    ReleaseHandle(handle);
    return idle;
}
}

// Retain the actual adapter function type in each addressable slot, including
// its calling convention. These symbols are read through the original i386
// import address aliases; the pointer objects themselves are platform-owned.
#define NFS_LINUX_BIND_IMPORT(address, name)                                  \
    static_assert(sizeof(&I_##name) == 4);                                    \
    extern "C" { decltype(&I_##name) nfs_linux_import_##address = &I_##name; }

// The platform does not implement these services. Keep their individual
// stack contracts and diagnose the exact unsupported call before stopping.
#define NFS_LINUX_UNSUPPORTED_IMPORT(address, name, ...)                      \
    [[noreturn]] static unsigned NFS_PLATFORM_CALL I_##name(__VA_ARGS__) {     \
        nfs::LogError("Linux: unsupported service " #name " (0x" #address ")"); \
        std::abort();                                                        \
    }                                                                        \
    NFS_LINUX_BIND_IMPORT(address, name)

#include "platform/linux/import_slots.inc"

#undef NFS_LINUX_UNSUPPORTED_IMPORT
#undef NFS_LINUX_BIND_IMPORT

// Called after game shutdown, while late mixer releases may still finish.
extern "C" void nfs_linux_finish_sdl() {
    std::lock_guard lock(audioLifetimeMutex);
    audioShutdown = true;
    SDL_Quit();
    nfs::LogInfo("Linux SDL shutdown complete");
}
