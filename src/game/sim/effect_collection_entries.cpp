#include "game/sim/effect_collection.h"
#include "core/hook.h"

namespace nfs::sim {
struct EffectCollectionEntries {
    static void Apply(EffectCollection* collection, volatile unsigned* arguments) {
        collection->ApplyArguments(arguments);
    }
};

__attribute__((naked)) void NFS_THISCALL FindOrMakeEffect_6f4660(
    void*, unsigned, void*, const void*, const void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $20"
                 :: "i"(&EffectCollectionEntries::Apply));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f4660, nfs::sim::FindOrMakeEffect_6f4660);
NFS_DIAGNOSTIC_CODE(0x006f4660, nfs::sim::FindOrMakeEffect_6f4660);
