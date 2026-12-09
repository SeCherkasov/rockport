#include "game/thread/thread_handle_registry.h"
#include "game/runtime/exit_registry.h"
#include "platform/threads.h"
#include "core/hook.h"

namespace nfs::thread {
namespace {
struct __attribute__((may_alias)) TrackArguments {
    void* volatile handle;
    volatile unsigned add;
};
void __attribute__((noipa)) CloseIncoming(ThreadHandleRegistry* self,
    const volatile unsigned char* force) {
    void* const section = self->criticalSection;
    platform::EnterCriticalSection(section);
    for (unsigned index = 0; index != 16; ++index) {
        void* const handle = self->handles[index];
        if (handle == nullptr) continue;
        unsigned exitCode = 0;
        if (*force == 0 && platform::ThreadExitCode(handle, &exitCode) != 0 &&
            exitCode == 0x103u) continue;
        // The query can change a slot; native closes its freshly read value.
        platform::CloseHandle(self->handles[index]);
        self->handles[index] = nullptr;
    }
    platform::LeaveCriticalSection(section);
}

void __attribute__((noipa)) TrackIncoming(ThreadHandleRegistry* self,
    TrackArguments* incoming) {
    void* handle = incoming->handle;
    asm volatile("" : "+r"(handle) : : "memory");
    if (handle == nullptr) return;
    void* const section = self->criticalSection;
    // Native reuses its first formal word for the lock before entering it.
    incoming->handle = section;
    platform::EnterCriticalSection(section);
    if ((incoming->add & 0xffu) != 0) {
        for (unsigned index = 0; index != 16; ++index) {
            if (self->handles[index] == nullptr) {
                self->handles[index] = handle;
                handle = nullptr;
                break;
            }
        }
        if (handle != nullptr) platform::CloseHandle(handle);
    } else {
        for (unsigned index = 0; index != 16; ++index) {
            if (self->handles[index] == handle) {
                platform::CloseHandle(handle);
                self->handles[index] = nullptr;
                break;
            }
        }
    }
    platform::LeaveCriticalSection(incoming->handle);
}

}  // namespace

constinit unsigned ThreadHandleRegistry::threadLocalIndex_{0xffffffffu};

struct __attribute__((may_alias)) ThreadHandleRegistry::PublishArguments {
    void* volatile value;
    volatile unsigned enable;
};

int ThreadHandleRegistry::PublishIncoming(const PublishArguments* incoming) {
    volatile unsigned& indexCell = ThreadLocalIndex();
    unsigned index = indexCell;
    if (index == 0xffffffffu) {
        index = platform::AllocateThreadLocalSlot();
        indexCell = index;
        if (index == 0xffffffffu) return -1;
    }
    ThreadHandleRegistry* const registry = &ThreadHandleRegistry::Global();
    if ((incoming->enable & 0xffu) != 0) {
        if (incoming->value != nullptr) {
            ThreadHandleRegistry::Track(registry, incoming->value, 1);
        } else {
            void* const held = platform::ThreadLocalValue(index);
            if (held != nullptr) ThreadHandleRegistry::Track(registry, held, 0);
        }
    } else {
        ThreadHandleRegistry::CloseFinished(registry, 0);
    }
    void* value = incoming->value;
    asm volatile("" : "+r"(value) : : "memory");
    return platform::SetThreadLocalValue(indexCell, value);
}

ThreadHandleRegistry& ThreadHandleRegistry::Global() {
    alignas(8) static constinit ThreadHandleRegistry registry{};
    return registry;
}

ThreadHandleRegistry* NFS_THISCALL ThreadHandleRegistry::Initialize(
    ThreadHandleRegistry* self) {
    for (unsigned index = 0; index != 16; ++index) self->handles[index] = nullptr;
    platform::InitializeCriticalSection(self->criticalSection);
    return self;
}

void NFS_THISCALL ThreadHandleRegistry::Shutdown(ThreadHandleRegistry* self) {
    CloseFinished(self, 1);
    platform::DeleteCriticalSection(self->criticalSection);
}

int ThreadHandleRegistry::InitializeGlobal() {
    Initialize(&Global());
    return runtime::ExitRegistry::RegisterCallback(&ShutdownGlobal) != nullptr ? 0 : -1;
}

void ThreadHandleRegistry::ShutdownGlobal() { Shutdown(&Global()); }

void NFS_THISCALL ThreadHandleRegistry::CloseFinished(ThreadHandleRegistry*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&CloseIncoming) : "memory");
}

void NFS_THISCALL ThreadHandleRegistry::Track(ThreadHandleRegistry*, void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&TrackIncoming) : "memory");
}

int ThreadHandleRegistry::Publish(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ThreadHandleRegistry::PublishIncoming) : "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x00835038, nfs::thread::ThreadHandleRegistry::Initialize);
NFS_DIAGNOSTIC_CODE(0x00835038, nfs::thread::ThreadHandleRegistry::Initialize);
NFS_BIND_CODE(0x00835054, nfs::thread::ThreadHandleRegistry::CloseFinished);
NFS_DIAGNOSTIC_CODE(0x00835054, nfs::thread::ThreadHandleRegistry::CloseFinished);
NFS_BIND_CODE(0x008350b3, nfs::thread::ThreadHandleRegistry::Track);
NFS_DIAGNOSTIC_CODE(0x008350b3, nfs::thread::ThreadHandleRegistry::Track);
NFS_BIND_CODE(0x00835120, nfs::thread::ThreadHandleRegistry::Publish);
NFS_DIAGNOSTIC_CODE(0x00835120, nfs::thread::ThreadHandleRegistry::Publish);
NFS_BIND_CODE(0x008352e9, nfs::thread::ThreadHandleRegistry::Shutdown);
NFS_DIAGNOSTIC_CODE(0x008352e9, nfs::thread::ThreadHandleRegistry::Shutdown);
NFS_BIND_CODE(0x0088f283, nfs::thread::ThreadHandleRegistry::ShutdownGlobal);
NFS_DIAGNOSTIC_CODE(0x0088f283, nfs::thread::ThreadHandleRegistry::ShutdownGlobal);

NFS_BIND_CODE(0x0088def6, nfs::thread::ThreadHandleRegistry::InitializeGlobal);
NFS_DIAGNOSTIC_CODE(0x0088def6, nfs::thread::ThreadHandleRegistry::InitializeGlobal);
