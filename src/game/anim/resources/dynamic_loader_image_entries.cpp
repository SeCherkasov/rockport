#include "game/anim/resources/dynamic_loader.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DynamicLoaderImageEntries {
    static void Load(DynamicAnimationLoader* self, const volatile unsigned* word) {
        self->LoadArgument(*word);
    }
};
}  // namespace nfs::anim
namespace nfs::audio {
__attribute__((naked)) void NFS_THISCALL Load_491660(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&nfs::anim::DynamicLoaderImageEntries::Load));
}
}  // namespace nfs::audio
NFS_BIND_CODE(0x00491660, nfs::audio::Load_491660);
NFS_DIAGNOSTIC_CODE(0x00491660, nfs::audio::Load_491660);
