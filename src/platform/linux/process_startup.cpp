// Linux process setup: crash reporting, SDL, renderer and resource directory.

#include "platform/startup.h"
#include "platform/game_directory.h"
#include "platform/perf_capture.h"
#include "platform/render_backend.h"
#include "platform/render_gpu.h"
#include "core/config.h"
#include "core/log.h"
#include "core/paths.h"
#include "core/hook.h"
#include <csignal>
#include <atomic>
#include "platform/legacy_abi.h"
#include <ucontext.h>
#include <execinfo.h>
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstdint>
#include <unistd.h>
extern "C" void nfs_linux_initialize_thread();
extern "C" void nfs_linux_finish_sdl();
extern "C" char __executable_start[], etext[];
namespace {
std::atomic<unsigned> exceptionFilter{0};
thread_local bool reportingCrash=false;
void Crash(int signal,siginfo_t* info,void* context) {
    if(reportingCrash)_exit(128+signal);
    reportingCrash=true;
    auto* state=static_cast<ucontext_t*>(context);
    unsigned ip=state->uc_mcontext.gregs[REG_EIP];
    unsigned owner=0;const char* name="unknown";
    if(ip >= reinterpret_cast<std::uintptr_t>(__executable_start) &&
       ip < reinterpret_cast<std::uintptr_t>(etext))
        nfs::OwnerOfOurCode(reinterpret_cast<void*>(ip),&owner,&name);
    nfs::LogError("Linux signal %d at %p, eip=%08x, esp=%08x, owner=%08x %s",
        signal,info->si_addr,ip,static_cast<unsigned>(state->uc_mcontext.gregs[REG_ESP]),owner,name);
    void* frames[32];int count=backtrace(frames,32);backtrace_symbols_fd(frames,count,2);
    unsigned filter=exceptionFilter.load();
    if(filter){
        // The reconstructed CRT filter accepts the legacy 32-bit records.
        unsigned record[20]{};record[0]=signal==SIGSEGV||signal==SIGBUS?0xc0000005u:signal==SIGILL?0xc000001du:signal==SIGFPE?0xc0000094u:0x40000015u;
        record[3]=ip;
        if(signal==SIGSEGV||signal==SIGBUS){record[4]=2;record[5]=(state->uc_mcontext.gregs[REG_ERR]&2)?1:0;record[6]=reinterpret_cast<unsigned>(info->si_addr);}
        unsigned registers[179]{};registers[0]=0x10007;
        const int sources[]={REG_GS,REG_FS,REG_ES,REG_DS,REG_EDI,REG_ESI,REG_EBX,REG_EDX,REG_ECX,REG_EAX,REG_EBP,REG_EIP,REG_CS,REG_EFL,REG_ESP,REG_SS};
        for(unsigned i=0;i<16;++i)registers[35+i]=state->uc_mcontext.gregs[sources[i]];
        void* pointers[]={record,registers};
        using Filter=int NFS_PLATFORM_CALL(void*);
        reinterpret_cast<Filter*>(filter)(pointers);
    }
    _exit(128+signal);
}
}
extern "C" unsigned nfs_linux_set_exception_filter(unsigned filter){return exceptionFilter.exchange(filter);}
namespace nfs::platform {
bool PrepareProcess() {
    nfs_linux_initialize_thread();LogInit();
    struct sigaction action{};action.sa_sigaction=Crash;action.sa_flags=SA_SIGINFO;
    sigemptyset(&action.sa_mask);
    for(int signal:{SIGSEGV,SIGBUS,SIGILL,SIGFPE,SIGABRT})sigaction(signal,&action,nullptr);
    LoadConfig();
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_GAMECONTROLLER|SDL_INIT_TIMER)) {
        LogError("SDL initialization: %s",SDL_GetError());return false;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE,8);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    if(!render::InitializeBackend())return false;
    return EnterGameDirectory();
}
void FinishProcess() {
    if(ConfiguredRenderBackend()==RenderBackend::Vulkan) {
        render::gpu::FlushVulkanPipelineCaches();
        render::gpu::FinishVulkanPresentation();
    }
    nfs_linux_finish_sdl();
    perf::Flush();
    LogShutdown();
}
}
