#include "game/anim/resources/dynamic_loader.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DynamicLoaderSymbolEntries {
    static void* Read(DynamicAnimationLoader* self, const volatile unsigned* words) {
        return self->ReadSymbolArguments(words);
    }
};

__attribute__((naked)) void* NFS_THISCALL FetchEntry_491ca0(void*, void*, int) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8"
                 :: "i"(&DynamicLoaderSymbolEntries::Read));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00491ca0, nfs::anim::FetchEntry_491ca0);
NFS_DIAGNOSTIC_CODE(0x00491ca0, nfs::anim::FetchEntry_491ca0);
