#include "game/nis/nisactivity.h"

#include "core/hook.h"

namespace nfs::nis {
struct NISActivityDispatchEntries {
    static unsigned char Dispatch(void* face, volatile unsigned* event,
                                   void* const volatile* target) {
        // The sequencer context is the second interface, at whole-object +0x50.
        auto* const object = reinterpret_cast<NISActivity*>(reinterpret_cast<unsigned>(face) - 0x50u);
        return object->DispatchEventArguments(*event, *target);
    }
    static bool Ready(NISActivity* object) { return object->AreCarsReady(); }
};

__attribute__((naked)) unsigned char NFS_THISCALL Dispatch_6f7120(void*, void*, void*) {
    asm volatile("push %%ecx\n\tlea 12(%%esp),%%eax\n\tpush %%eax\n\t"
                 "lea 12(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $12,%%esp\n\tpop %%ecx\n\tret $8"
                 :: "i"(&NISActivityDispatchEntries::Dispatch));
}
__attribute__((naked)) bool NFS_THISCALL AllReady_6f71b0(void*) {
    asm volatile("push %%ecx\n\tpush %%ecx\n\tcall %P0\n\t"
                 "add $4,%%esp\n\tpop %%ecx\n\tret"
                 :: "i"(&NISActivityDispatchEntries::Ready));
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x006f7120, nfs::nis::Dispatch_6f7120);
NFS_DIAGNOSTIC_CODE(0x006f7120, nfs::nis::Dispatch_6f7120);
NFS_BIND_CODE(0x006f71b0, nfs::nis::AllReady_6f71b0);
NFS_DIAGNOSTIC_CODE(0x006f71b0, nfs::nis::AllReady_6f71b0);
