#include "game/thread/thread_launcher.h"
#include "game/thread/thread_handle.h"
#include "platform/threads.h"
#include "core/hook.h"
namespace nfs::thread {
// The existing runtime starter owns allocation, TLS adoption and native EH.
unsigned StartThread_85d600(void*,unsigned,void*,void*,unsigned,unsigned*);
namespace {
struct __attribute__((may_alias)) ThreadRecordView {
    unsigned unk_00;
    void* volatile handle;
    unsigned id;
};
struct __attribute__((may_alias)) StartArguments {
    void* volatile record;
    ThreadEntry* volatile function;
    void* volatile argument;
    void* unused;
    unsigned volatile stackSize;
    int volatile priority;
};
struct StartFrame {
    ThreadRecordView fallback;
    ThreadLaunchPacket packet;
};
static_assert(sizeof(StartFrame) == 24);
static_assert(offsetof(StartFrame,packet) == 12);
static_assert(offsetof(StartArguments,stackSize) == 16);
// Native7EC470..490 keeps five words pending before publishing claimed=0.
void* __attribute__((noipa,optimize("no-omit-frame-pointer")))
Begin(ThreadRecordView* record,StartFrame* frame,const volatile unsigned* stackSize) {
    void* handle;
    asm volatile("lea 8(%%esi),%%eax\n\tpush %%eax\n\tpush $4\n\t"
                 "lea 12(%%edi),%%eax\n\tpush %%eax\n\tpush $%c[entry]\n\t"
                 "push (%%ebx)\n\tmovl $0,12(%%edi)\n\tpush $0\n\t"
                 "call %P[begin]\n\tadd $24,%%esp\n\tmov %%eax,4(%%esi)"
                 : "=a"(handle)
                 : "S"(record),"D"(frame),"b"(stackSize),
                   [entry]"i"(&ThreadLauncher::Dispatch),[begin]"i"(&StartThread_85d600)
                 : "ecx","edx","cc","memory",
                   "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return handle;
}
bool __attribute__((noipa)) StartIncoming(StartArguments* incoming) {
    StartFrame frame;
    auto* record=static_cast<ThreadRecordView*>(incoming->record);
    if(record==nullptr)record=&frame.fallback;
    frame.packet.function=incoming->function;
    frame.packet.argument=reinterpret_cast<unsigned>(incoming->argument);
    if(Begin(record,&frame,&incoming->stackSize)==nullptr)return false;
    ThreadHandle::SetPriority(record,incoming->priority);
    platform::ResumeThread(record->handle);
    while(frame.packet.claimed==0)platform::SleepAlertable(1,1);
    if(incoming->record==nullptr)platform::CloseHandle(record->handle);
    return true;
}
int __attribute__((noipa,optimize("no-omit-frame-pointer")))
DispatchCopy(ThreadLaunchPacket* packet) {
    const unsigned claimed=packet->claimed;
    auto* const function=packet->function;
    const unsigned argument=packet->argument;
    (void)claimed;
    int result;
    // Native7EC1E6 publishes the argument before acknowledging the snapshot.
    asm volatile("push %%edi\n\tmovl $1,(%%esi)\n\tcall *%%ebx\n\tadd $4,%%esp"
                 : "=a"(result)
                 : "S"(packet),"b"(function),"D"(argument)
                 : "ecx","edx","cc","memory",
                   "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
}  // namespace
bool ThreadLauncher::Launch(void* record, ThreadEntry* function, void* argument,
                            void* reserved, unsigned stackSize, int priority) {
    return Start(record, reinterpret_cast<void*>(function), argument,
                 reinterpret_cast<unsigned>(reserved), stackSize, priority);
}

bool ThreadLauncher::Start(void*, void*, void*, unsigned, unsigned, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&StartIncoming):"memory");
}
int NFS_STDCALL ThreadLauncher::Dispatch(ThreadLaunchPacket* packet) {
    return DispatchCopy(packet);
}
}  // namespace nfs::thread
NFS_BIND_CODE(0x007ec44f,nfs::thread::ThreadLauncher::Start);
NFS_DIAGNOSTIC_CODE(0x007ec44f,nfs::thread::ThreadLauncher::Start);
NFS_BIND_CODE(0x007ec1d3,nfs::thread::ThreadLauncher::Dispatch);
NFS_DIAGNOSTIC_CODE(0x007ec1d3,nfs::thread::ThreadLauncher::Dispatch);
