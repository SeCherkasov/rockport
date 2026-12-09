#include "game/thread/worker_task.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/thread/original_data/objects.h"

namespace nfs::thread {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned __attribute__((noipa)) PinIncoming(WorkerTask* self,
                                          const volatile int* actualIndex) {
    auto& guard = Global<volatile unsigned>(NFS_AT(bss_009C361C));
    if ((*reinterpret_cast<volatile unsigned char*>(&guard) & 1u) == 0) {
        guard |= 1u;
        Global<volatile int>(NFS_AT(bss_009C3618)) = 0;
    }
    int* const count = &Global<int>(NFS_AT(bss_009C3618));
    if (__atomic_fetch_add(count, 0, __ATOMIC_SEQ_CST) == 0) {
        unsigned info[9];
        FillWords(info, 0u, 9u);
        platform::ReadSystemInfo(info);
        __atomic_exchange_n(count, static_cast<int>(info[5]), __ATOMIC_SEQ_CST);
    }

    // Native reads the incoming index only after the system-info callback.
    const int index = *actualIndex;
    unsigned mask = 0xffffffffu;
    if (index >= 0) {
        int shift = index;
        if (shift >= __atomic_fetch_add(count, 0, __ATOMIC_SEQ_CST))
            shift %= __atomic_fetch_add(count, 0, __ATOMIC_SEQ_CST);
        mask = 1u << (static_cast<unsigned>(shift) & 31u);
    }
    return platform::SetThreadAffinity(self->record->handle, mask);
}
}  // namespace

unsigned NFS_THISCALL WorkerTask::PinTo(WorkerTask*, int) {
    // Native's absent-record path keeps the caller's full EAX unchanged.
    asm volatile("cmpl $0,(%%ecx)\n\tjz 1f\n\tlea 4(%%esp),%%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t1: ret $4"
                 :: "i"(&PinIncoming) : "memory");
}
}  // namespace nfs::thread

NFS_BIND_CODE(0x0083550a, nfs::thread::WorkerTask::PinTo);
NFS_DIAGNOSTIC_CODE(0x0083550a, nfs::thread::WorkerTask::PinTo);
