#include "game/frontend/online/onlineracer.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"

namespace nfs::frontend {
namespace {
using RawWord = unsigned __attribute__((may_alias));
thread::SystemMutex* ReadMutex(OnlineRacer* self) {
    return static_cast<thread::SystemMutex*>(
        *reinterpret_cast<void* volatile*>(&self->field_f90));
}
}  // namespace

unsigned OnlineRacer::CopyPositionBorrowed(
    OnlineRacer* self, const volatile unsigned& destination) {
    thread::SystemMutex::LockNative(ReadMutex(self));
    // The callback may change the actual argument home or alias either record.
    auto* const out = reinterpret_cast<volatile RawWord*>(destination);
    out[0] = self->recordedPositionWords[0];
    out[1] = self->recordedPositionWords[1];
    out[2] = self->recordedPositionWords[2];
    return thread::SystemMutex::UnlockNative(ReadMutex(self));
}

unsigned OnlineRacer::CopyPosition(void* destination) {
    const volatile unsigned home = reinterpret_cast<unsigned>(destination);
    return CopyPositionBorrowed(this, home);
}

unsigned NFS_THISCALL OnlineRacer::CopyPositionEntry(OnlineRacer*, void*) {
    asm volatile(
        "lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "ret $4"
        :: [body] "i"(&OnlineRacer::CopyPositionBorrowed) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00734c90, nfs::frontend::OnlineRacer::CopyPositionEntry);
NFS_DIAGNOSTIC_CODE(0x00734c90, nfs::frontend::OnlineRacer::CopyPositionEntry);
