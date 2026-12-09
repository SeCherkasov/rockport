#include "game/anim/legacy/canimscene.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct ScenePlaybackEntries {
    static void Time(CAnimScene* scene, const volatile unsigned* word) { scene->UpdateTimeArgument(*word); }
    static void Cars(CAnimScene* scene, const volatile unsigned* word) { scene->UpdateCarsArgument(*word); }
};
__attribute__((naked)) void NFS_THISCALL Scene_UpdateTime(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&ScenePlaybackEntries::Time));
}
__attribute__((naked)) void NFS_THISCALL Scene_UpdateCars(void*, unsigned) {
    asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\t"
                 "push %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tpop %%ecx\n\tret $4"
                 :: "i"(&ScenePlaybackEntries::Cars));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x004507c0, nfs::anim::Scene_UpdateTime);
NFS_DIAGNOSTIC_CODE(0x004507c0, nfs::anim::Scene_UpdateTime);
NFS_BIND_CODE(0x0044ff50, nfs::anim::Scene_UpdateCars);
NFS_DIAGNOSTIC_CODE(0x0044ff50, nfs::anim::Scene_UpdateCars);
