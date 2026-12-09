#include "game/anim/legacy/canimscene.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
void NFS_THISCALL Scene_SetCarPositions(CAnimScene* scene) { scene->SetCarAnimationPositions(); }
void NFS_THISCALL Scene_SelectNamedCars(CAnimScene* scene) { scene->SelectNamedCars(); }
void Scene_SelectNISCars() { CAnimScene::SelectNISCars(); }
void NFS_THISCALL Scene_CreateCarControllers(CAnimScene* scene) { scene->CreateCarAnimationControllers(); }
static void CreateEntities(CAnimScene* scene) { scene->CreateAnimEntities(); }
__attribute__((naked)) void NFS_THISCALL Scene_CreateEntities(void*) {
    asm volatile("push %%ecx\n\tpush %%ecx\n\tcall %P0\n\tadd $4,%%esp\n\tpop %%ecx\n\tret" :: "i"(&CreateEntities));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044aff0, nfs::anim::Scene_SetCarPositions);
NFS_DIAGNOSTIC_CODE(0x0044aff0, nfs::anim::Scene_SetCarPositions);
NFS_BIND_CODE(0x0044ae50, nfs::anim::Scene_SelectNamedCars);
NFS_DIAGNOSTIC_CODE(0x0044ae50, nfs::anim::Scene_SelectNamedCars);
NFS_BIND_CODE(0x0044aee0, nfs::anim::Scene_SelectNISCars);
NFS_DIAGNOSTIC_CODE(0x0044aee0, nfs::anim::Scene_SelectNISCars);
NFS_BIND_CODE(0x0044e750, nfs::anim::Scene_CreateCarControllers);
NFS_DIAGNOSTIC_CODE(0x0044e750, nfs::anim::Scene_CreateCarControllers);
NFS_BIND_CODE(0x0044d0c0, nfs::anim::Scene_CreateEntities);
NFS_DIAGNOSTIC_CODE(0x0044d0c0, nfs::anim::Scene_CreateEntities);
