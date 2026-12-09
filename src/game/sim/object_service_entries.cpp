#include "game/sim/service_slot.h"
#include "core/hook.h"

namespace nfs::sim {
struct ServicePublicationEntries {
    static void* Post(SimObject* object, volatile unsigned* arguments) {
        return object->PostServiceArguments(arguments);
    }
    static void PostOnce(SingleServiceSlot* slot, volatile unsigned* arguments) {
        slot->PostOnceArguments(arguments);
    }
};

__attribute__((naked)) void NFS_THISCALL PostOnce_6f4620(
    void*, unsigned, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&ServicePublicationEntries::PostOnce));
}
}  // namespace nfs::sim

namespace nfs::car {
__attribute__((naked)) void* NFS_THISCALL PostCounted_6f4400(
    void*, unsigned, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&sim::ServicePublicationEntries::Post));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006f4400, nfs::car::PostCounted_6f4400);
NFS_DIAGNOSTIC_CODE(0x006f4400, nfs::car::PostCounted_6f4400);
NFS_BIND_CODE(0x006f4620, nfs::sim::PostOnce_6f4620);
NFS_DIAGNOSTIC_CODE(0x006f4620, nfs::sim::PostOnce_6f4620);
