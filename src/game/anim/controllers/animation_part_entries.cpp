#include "game/anim/controllers/animation_part.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct AnimationPartEntries {
    static int Initialize(CAnimPart* self, void* const volatile& argument) {
        return self->InitializeArgument(argument);
    }
};
__attribute__((naked)) int NFS_THISCALL Init_44ab10(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&AnimationPartEntries::Initialize));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044ab10, nfs::anim::Init_44ab10);
NFS_DIAGNOSTIC_CODE(0x0044ab10, nfs::anim::Init_44ab10);
