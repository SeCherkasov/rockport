#include "game/thread/current_thread.h"
#include "game/thread/thread_handle_registry.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {
namespace {
template <class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
CurrentThread::ExitCallback* LoadExitCallback() {
    return reinterpret_cast<CurrentThread::ExitCallback*>(NFS_OBJ(bss_009C31B0));
}


unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
DuplicateCallingThread(void* callingThread, platform::ProcessHandleFunction* process,
                       void** duplicated) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    unsigned reply;
    asm volatile(
        "push $2\n\tpush $1\n\tpush $0\n\tpush %%ebx\n\t"
        "call *%%edi\n\tpush %%eax\n\tpush %%esi\n\tcall *%%edi\n\t"
        "push %%eax\n\tcall %P[duplicate]\n\tadd $28,%%esp"
        : "=a"(reply)
        : "S"(callingThread), "D"(process), "b"(duplicated),
          [duplicate] "i"(&platform::DuplicateHandle)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

struct __attribute__((may_alias)) InstallArguments {
    CurrentThread::ExitCallback* volatile callback;
    volatile unsigned context;
};

unsigned __attribute__((noipa)) InstallIncoming(const InstallArguments* incoming) {
    Global<volatile unsigned>(NFS_AT(bss_009C31B0)) =
        reinterpret_cast<unsigned>(incoming->callback);
    const unsigned context = incoming->context;
    Global<volatile unsigned>(NFS_AT(bss_009C31B4)) = context;
    return context;
}
}  // namespace

void* CurrentThread::Handle() {
    const unsigned slot = ThreadHandleRegistry::HandleTlsSlot();
    if (slot != 0xffffffffu) {
        void* const cached = platform::ThreadLocalValue(slot);
        if (cached != nullptr) return cached;
    }
    // Keep the established deterministic failure result. The original used an
    // uninitialised scratch word when DuplicateHandle did not write its output.
    void* duplicated = nullptr;
    void* const callingThread = platform::CurrentThread();
    auto* const currentProcess = platform::CaptureCurrentProcess();
    if (DuplicateCallingThread(callingThread, currentProcess, &duplicated) != 0)
        ThreadHandleRegistry::Publish(duplicated, 1);
    return duplicated;
}

int CurrentThread::Priority() {
    const unsigned native = static_cast<unsigned>(
        platform::ThreadPriority(platform::CurrentThread()));
    return __builtin_bit_cast(int, native + 0x7fu);
}

unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
CurrentThread::SetPriority(int level) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    int native = __builtin_bit_cast(int, static_cast<unsigned>(level) - 0x7fu);
    asm volatile(
        "push %%eax\n\tcall %P[current]\n\tpush %%eax\n\t"
        "call %P[set]\n\tadd $8,%%esp"
        : "+a"(native)
        : [current] "i"(&platform::CurrentThread), [set] "i"(&platform::SetThreadPriority)
        : "ecx", "edx", "cc", "memory",
          "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return native != 0 ? 1u : 0u;
}

unsigned CurrentThread::Sleep(const unsigned* milliseconds) {
    return platform::SleepAlertable(*milliseconds, 1);
}

unsigned __attribute__((naked)) CurrentThread::InstallExitCallback(ExitCallback*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&InstallIncoming) : "memory");
}

int CurrentThread::RunExitCallback(void* argument) {
    ExitCallback* const callback = LoadExitCallback();
    if (callback == nullptr) return 0;
    return callback(argument, NFS_OBJ(bss_009C31B4));
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x00835187, nfs::thread::CurrentThread::Handle);
NFS_DIAGNOSTIC_CODE(0x00835187, nfs::thread::CurrentThread::Handle);
NFS_BIND_CODE(0x008351de, nfs::thread::CurrentThread::Priority);
NFS_DIAGNOSTIC_CODE(0x008351de, nfs::thread::CurrentThread::Priority);
NFS_BIND_CODE(0x008351ef, nfs::thread::CurrentThread::SetPriority);
NFS_DIAGNOSTIC_CODE(0x008351ef, nfs::thread::CurrentThread::SetPriority);
NFS_BIND_CODE(0x0083526b, nfs::thread::CurrentThread::Sleep);
NFS_DIAGNOSTIC_CODE(0x0083526b, nfs::thread::CurrentThread::Sleep);
NFS_BIND_CODE(0x008352b9, nfs::thread::CurrentThread::InstallExitCallback);
NFS_DIAGNOSTIC_CODE(0x008352b9, nfs::thread::CurrentThread::InstallExitCallback);
NFS_BIND_CODE(0x008352ce, nfs::thread::CurrentThread::RunExitCallback);
NFS_DIAGNOSTIC_CODE(0x008352ce, nfs::thread::CurrentThread::RunExitCallback);
