#include "game/nis/nisactivity.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::nis {
struct NISActivityCopEntries {
    static void Spawn(NISActivity* object, volatile unsigned* kind) {
        object->SpawnCopSetArgument(*kind);
    }
};
__attribute__((naked)) void NFS_THISCALL SpawnCopSet(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&NISActivityCopEntries::Spawn));
}
}  // namespace nfs::nis
NFS_BIND_CODE(0x006f2f60, nfs::nis::SpawnCopSet);
NFS_DIAGNOSTIC_CODE(0x006f2f60, nfs::nis::SpawnCopSet);
