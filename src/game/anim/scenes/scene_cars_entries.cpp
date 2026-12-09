#include "game/anim/legacy/canimscene.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SceneCarEntries {
    static void Place(CAnimScene* scene, const volatile unsigned* words) { scene->PlaceCarArguments(words); }
    static void Release(CAnimScene* scene, const volatile unsigned* words) { scene->ReleaseCarSlotsArgument(words[0]); }
};
#define CAR_ARGUMENT_ENTRY(name, helper, cleanup) \
    __attribute__((naked)) void name() { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tadd $8,%%esp\n\tret $" #cleanup \
                     :: "i"(&SceneCarEntries::helper)); \
    }
CAR_ARGUMENT_ENTRY(Scene_PlaceCar, Place, 12)
CAR_ARGUMENT_ENTRY(Scene_ReleaseCarSlots, Release, 4)
#undef CAR_ARGUMENT_ENTRY
bool NFS_THISCALL Scene_BindToGame(CAnimScene* scene) { return scene->BindToGame(); }
void NFS_THISCALL Scene_BindCars(CAnimScene* scene) { scene->BindCars(); }
void NFS_THISCALL Scene_UnbindCars(CAnimScene* scene) { scene->UnbindCars(); }
void NFS_THISCALL Scene_ClearCarControllers(CAnimScene* scene) { scene->ClearCarControllers(); }
void NFS_THISCALL Scene_ResetCarSlots(CAnimScene* scene) { scene->ResetCarSlots(); }
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044b040, nfs::anim::Scene_PlaceCar);
NFS_DIAGNOSTIC_CODE(0x0044b040, nfs::anim::Scene_PlaceCar);
NFS_BIND_CODE(0x00450940, nfs::anim::Scene_ReleaseCarSlots);
NFS_DIAGNOSTIC_CODE(0x00450940, nfs::anim::Scene_ReleaseCarSlots);
NFS_BIND_CODE(0x0044e710, nfs::anim::Scene_BindToGame);
NFS_DIAGNOSTIC_CODE(0x0044e710, nfs::anim::Scene_BindToGame);
NFS_BIND_CODE(0x0044cfe0, nfs::anim::Scene_BindCars);
NFS_DIAGNOSTIC_CODE(0x0044cfe0, nfs::anim::Scene_BindCars);
NFS_BIND_CODE(0x0044e9b0, nfs::anim::Scene_UnbindCars);
NFS_DIAGNOSTIC_CODE(0x0044e9b0, nfs::anim::Scene_UnbindCars);
NFS_BIND_CODE(0x0044e920, nfs::anim::Scene_ClearCarControllers);
NFS_DIAGNOSTIC_CODE(0x0044e920, nfs::anim::Scene_ClearCarControllers);
NFS_BIND_CODE(0x004508b0, nfs::anim::Scene_ResetCarSlots);
NFS_DIAGNOSTIC_CODE(0x004508b0, nfs::anim::Scene_ResetCarSlots);
