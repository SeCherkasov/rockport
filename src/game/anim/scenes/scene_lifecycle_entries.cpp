#include "game/anim/legacy/canimscene.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SceneLifecycleEntries {
    __attribute__((naked, noipa))
    static CAnimScene* NFS_THISCALL DeleteFromStack(CAnimScene*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                     "call %P0\n\tadd $8,%%esp\n\tret $4"
                     :: "i"(&Delete));
    }
    static CAnimScene* Construct(CAnimScene* scene, const volatile unsigned* words) {
        scene->InitializeArguments(words);
        return scene;
    }
    static unsigned Create(CAnimPlayer* player, const volatile unsigned* words) {
        return CAnimScene::CreateArguments(*player, words);
    }
    static void Render(CAnimScene* scene, const volatile unsigned* words) {
        scene->RenderEffectsArguments(words[0], words[1]);
    }
    static CAnimScene* Delete(CAnimScene* scene, const volatile unsigned* flags) {
        return scene->DeleteArgument(*flags);
    }
};
__attribute__((naked)) void* NFS_THISCALL CAnimScene_CAnimScene(void*, void*, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $16"
                 :: "i"(&SceneLifecycleEntries::Construct));
}
__attribute__((naked)) void* NFS_THISCALL CAnimPlayer_CreateAnimInstance(void*, void*, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $16"
                 :: "i"(&SceneLifecycleEntries::Create));
}
__attribute__((naked)) void NFS_THISCALL RenderEffects_44adb0(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tadd $8,%%esp\n\tret $8"
                 :: "i"(&SceneLifecycleEntries::Render));
}
__attribute__((naked, noipa))
math::Matrix4* NFS_THISCALL AddressInitialSceneMatrix(CAnimScene*) {
    constexpr auto offset = offsetof(CAnimScene, initialMatrix);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" : : "i"(offset) : "eax");
}

__attribute__((naked, noipa))
math::Matrix4* NFS_THISCALL CAnimScene::CombinedMatrixEntry(CAnimScene*) {
    constexpr unsigned offset = offsetof(CAnimScene, combinedMatrix);
    static_assert(offset == 0xd0);
    asm volatile("lea %c0(%%ecx),%%eax\n\tret" :: "i"(offset) : "eax");
}

void NFS_THISCALL ClearAnimEntities_44ea30(void* self) { static_cast<CAnimScene*>(self)->ClearAnimEntities(); }
bool NFS_THISCALL UnBind_44fd60(void* self) { return static_cast<CAnimScene*>(self)->UnBind(); }
bool NFS_THISCALL Stop_44fe60(void* self) { return static_cast<CAnimScene*>(self)->Stop(); }
bool NFS_THISCALL CAnimScene_Init_450c30(void* self) { return static_cast<CAnimScene*>(self)->Configure(); }
void NFS_THISCALL Destroy_44e5f0(void* self) { static_cast<CAnimScene*>(self)->Destroy(); }
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044adb0, nfs::anim::RenderEffects_44adb0);
NFS_DIAGNOSTIC_CODE(0x0044adb0, nfs::anim::RenderEffects_44adb0);
NFS_BIND_CODE(0x0044ea30, nfs::anim::ClearAnimEntities_44ea30);
NFS_DIAGNOSTIC_CODE(0x0044ea30, nfs::anim::ClearAnimEntities_44ea30);
NFS_BIND_CODE(0x0044fd60, nfs::anim::UnBind_44fd60);
NFS_DIAGNOSTIC_CODE(0x0044fd60, nfs::anim::UnBind_44fd60);
NFS_BIND_CODE(0x0044fe60, nfs::anim::Stop_44fe60);
NFS_DIAGNOSTIC_CODE(0x0044fe60, nfs::anim::Stop_44fe60);
NFS_BIND_CODE(0x00450c30, nfs::anim::CAnimScene_Init_450c30);
NFS_DIAGNOSTIC_CODE(0x00450c30, nfs::anim::CAnimScene_Init_450c30);
NFS_BIND_CODE(0x0044fbb0, nfs::anim::CAnimScene_CAnimScene);
NFS_DIAGNOSTIC_CODE(0x0044fbb0, nfs::anim::CAnimScene_CAnimScene);
NFS_BIND_CODE(0x00450dc0, nfs::anim::CAnimPlayer_CreateAnimInstance);
NFS_DIAGNOSTIC_CODE(0x00450dc0, nfs::anim::CAnimPlayer_CreateAnimInstance);
NFS_BIND_CODE(0x0044e5f0, nfs::anim::Destroy_44e5f0);
NFS_DIAGNOSTIC_CODE(0x0044e5f0, nfs::anim::Destroy_44e5f0);
NFS_BIND_CODE(0x0044fd40, nfs::anim::SceneLifecycleEntries::DeleteFromStack);
NFS_DIAGNOSTIC_CODE(0x0044fd40, nfs::anim::SceneLifecycleEntries::DeleteFromStack);

NFS_BIND_CODE(0x0044e6b0, nfs::anim::AddressInitialSceneMatrix);
NFS_DIAGNOSTIC_CODE(0x0044e6b0, nfs::anim::AddressInitialSceneMatrix);
NFS_BIND_CODE(0x0044e6c0, nfs::anim::CAnimScene::CombinedMatrixEntry);
NFS_DIAGNOSTIC_CODE(0x0044e6c0, nfs::anim::CAnimScene::CombinedMatrixEntry);
