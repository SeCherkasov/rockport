#include "game/anim/legacy/canimscene.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
bool NFS_THISCALL Scene_BindToGame(CAnimScene*);
// 44FE30/44FED0 replace AL only, including the upper switch scratch and the
// physical reply of BindToGame. Keep this native entry separate from void C++ use.
__attribute__((naked, noipa)) unsigned NFS_THISCALL CAnimScene::StartPlaybackEntry(CAnimScene*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
                 "mov %%ecx,%%esi\n\tmov 0x1c(%%esi),%%eax\n\t"
                 "test %%eax,%%eax\n\tjz 1f\n\tdec %%eax\n\tjz 2f\n\t"
                 "dec %%eax\n\tjmp 3f\n\t"
                 "1: mov 0x28(%%esi),%%ecx\n\tmov (%%esi),%%eax\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%esi,%%ecx\n\tcall *0x10(%%eax)\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tmov %%esi,%%ecx\n\tcall %P0\n\t"
                 "2: movl $2,0x1c(%%esi)\n\t"
                 "3: mov $1,%%al\n\tpop %%esi\n\t.cfi_restore 6\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret" :: "i"(&Scene_BindToGame));
}
unsigned NFS_THISCALL Scene_SeekToEnd(CAnimScene* scene) { return scene->SeekToEnd(); }
unsigned NFS_THISCALL Scene_Kind(const CAnimScene* scene) { return scene->GetSceneKind(); }
struct SceneStateEntries {
    static void SetState(CAnimScene* scene, const volatile unsigned* words) {
        scene->SetStateArgument(words[0]);
    }
    static void SetTime(CAnimScene* scene, const volatile unsigned* words) {
        scene->SetTimeArgument(words[0]);
    }
    static SceneProperty* Find(CAnimScene* scene, void* const volatile* key) {
        return scene->FindPropertyArgument(*key);
    }
    static void* FindOrAdd(CAnimScene* scene, const volatile unsigned* words) {
        void* const key = reinterpret_cast<void*>(words[0]);
        return scene->FindOrAddPropertyArgument(key, words[1]);
    }
};
#define SCENE_ACTUAL_ENTRY(name, helper, cleanup) \
    __attribute__((naked)) void name() { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tadd $8,%%esp\n\tret $" #cleanup \
                     :: "i"(&SceneStateEntries::helper)); \
    }
SCENE_ACTUAL_ENTRY(Scene_SetState, SetState, 4)
SCENE_ACTUAL_ENTRY(Scene_SetTime, SetTime, 4)
SCENE_ACTUAL_ENTRY(Scene_FindProperty, Find, 4)
SCENE_ACTUAL_ENTRY(Scene_FindOrAddProperty, FindOrAdd, 8)
#undef SCENE_ACTUAL_ENTRY

__attribute__((naked, noipa)) unsigned char NFS_THISCALL DefaultSceneSlot3(const CAnimScene*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

bool NFS_THISCALL Scene_Unload(CAnimScene* scene) { return scene->Unload(); }
unsigned NFS_THISCALL Scene_IsPaused(const CAnimScene* scene) { return scene->IsPaused() ? 1u : 0u; }
unsigned NFS_THISCALL Scene_Configuration(const CAnimScene* scene) { return scene->GetConfiguration(); }
unsigned char NFS_THISCALL Scene_StartPending(const CAnimScene* scene) { return scene->IsStartPending(); }
float NFS_THISCALL Scene_ElapsedTime(const CAnimScene* scene) { return scene->GetElapsedTime(); }
float NFS_THISCALL Scene_StartTime(const CAnimScene* scene) { return scene->GetStartTime(); }
float NFS_THISCALL Scene_EndTime(const CAnimScene* scene) { return scene->GetEndTime(); }
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044fd90, nfs::anim::Scene_SetState);
NFS_DIAGNOSTIC_CODE(0x0044fd90, nfs::anim::Scene_SetState);
NFS_BIND_CODE(0x0044fe30, nfs::anim::CAnimScene::StartPlaybackEntry);
NFS_DIAGNOSTIC_CODE(0x0044fe30, nfs::anim::CAnimScene::StartPlaybackEntry);
NFS_BIND_CODE(0x0044fed0, nfs::anim::CAnimScene::StartPlaybackEntry);
NFS_DIAGNOSTIC_CODE(0x0044fed0, nfs::anim::CAnimScene::StartPlaybackEntry);
NFS_BIND_CODE(0x00447970, nfs::anim::Scene_SeekToEnd);
NFS_DIAGNOSTIC_CODE(0x00447970, nfs::anim::Scene_SeekToEnd);
NFS_BIND_CODE(0x004478a0, nfs::anim::Scene_Kind);
NFS_DIAGNOSTIC_CODE(0x004478a0, nfs::anim::Scene_Kind);
NFS_BIND_CODE(0x0044ff00, nfs::anim::Scene_Unload);
NFS_DIAGNOSTIC_CODE(0x0044ff00, nfs::anim::Scene_Unload);
NFS_BIND_CODE(0x0044ae10, nfs::anim::Scene_FindProperty);
NFS_DIAGNOSTIC_CODE(0x0044ae10, nfs::anim::Scene_FindProperty);
NFS_BIND_CODE(0x0044cf90, nfs::anim::Scene_FindOrAddProperty);
NFS_DIAGNOSTIC_CODE(0x0044cf90, nfs::anim::Scene_FindOrAddProperty);
NFS_BIND_CODE(0x00450be0, nfs::anim::Scene_SetTime);
NFS_DIAGNOSTIC_CODE(0x00450be0, nfs::anim::Scene_SetTime);
NFS_BIND_CODE(0x00447950, nfs::anim::Scene_IsPaused);
NFS_DIAGNOSTIC_CODE(0x00447950, nfs::anim::Scene_IsPaused);
NFS_BIND_CODE(0x004478d0, nfs::anim::Scene_Configuration);
NFS_DIAGNOSTIC_CODE(0x004478d0, nfs::anim::Scene_Configuration);
NFS_BIND_CODE(0x0044e690, nfs::anim::Scene_StartPending);
NFS_DIAGNOSTIC_CODE(0x0044e690, nfs::anim::Scene_StartPending);
NFS_BIND_CODE(0x0044e660, nfs::anim::Scene_ElapsedTime);
NFS_DIAGNOSTIC_CODE(0x0044e660, nfs::anim::Scene_ElapsedTime);
NFS_BIND_CODE(0x0044e670, nfs::anim::Scene_StartTime);
NFS_DIAGNOSTIC_CODE(0x0044e670, nfs::anim::Scene_StartTime);
NFS_BIND_CODE(0x0044e680, nfs::anim::Scene_EndTime);
NFS_DIAGNOSTIC_CODE(0x0044e680, nfs::anim::Scene_EndTime);

NFS_BIND_CODE(0x0044e6a0, nfs::anim::DefaultSceneSlot3);
NFS_DIAGNOSTIC_CODE(0x0044e6a0, nfs::anim::DefaultSceneSlot3);
