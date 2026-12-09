#include "game/anim/world_scene/animation_origin.h"
#include "core/hook.h"

namespace nfs::anim {
struct AnimationOriginEntries {
    static void Set(const volatile unsigned* words, void* result) {
        AnimationOrigin::SetPositionArguments(words, *static_cast<AnimationOrigin::EntryResult*>(result));
    }
    static void Get(const volatile unsigned* words, void* result) {
        AnimationOrigin::GetPositionArguments(words, *static_cast<AnimationOrigin::EntryResult*>(result));
    }
};

__attribute__((naked)) void CAnimLocator_SetAnimOriginPosition(void*, unsigned short) {
    asm volatile("sub $12,%%esp; mov %%esp,%%edx; lea 16(%%esp),%%eax; "
                 "push %%edx; push %%eax; call %P0; add $8,%%esp; "
                 "pop %%eax; pop %%ecx; pop %%edx; ret"
                 :: "i"(&AnimationOriginEntries::Set));
}
__attribute__((naked)) bool LoadGlobals_446eb0(void*, unsigned short*, bool) {
    asm volatile("sub $12,%%esp; mov %%esp,%%edx; lea 16(%%esp),%%eax; "
                 "push %%edx; push %%eax; call %P0; add $8,%%esp; "
                 "pop %%eax; pop %%ecx; pop %%edx; ret"
                 :: "i"(&AnimationOriginEntries::Get));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00446e80, nfs::anim::CAnimLocator_SetAnimOriginPosition);
NFS_DIAGNOSTIC_CODE(0x00446e80, nfs::anim::CAnimLocator_SetAnimOriginPosition);
NFS_BIND_CODE(0x00446eb0, nfs::anim::LoadGlobals_446eb0);
NFS_DIAGNOSTIC_CODE(0x00446eb0, nfs::anim::LoadGlobals_446eb0);
