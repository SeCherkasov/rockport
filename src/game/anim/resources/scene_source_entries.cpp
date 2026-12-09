#include "game/anim/resources/scene_sources.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SceneSourceEntries {
    static AnimationSceneSource* Initialize(AnimationSceneSource* self, const volatile unsigned* words) {
        return self->InitializeArgument(words[0]);
    }
    static AnimationSceneSourceEntry* Append(AnimationSceneSource* self, const volatile unsigned* words) {
        return self->AppendArguments(words);
    }
    static AnimationSceneSource* Find(const volatile unsigned* words) {
        return AnimationSceneSources::FindArgument(words[0]);
    }
    static AnimationSceneSource* Create(const volatile unsigned* words) {
        return AnimationSceneSources::CreateArguments(words);
    }
};
__attribute__((naked)) void* NFS_THISCALL Construct_44e470(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&SceneSourceEntries::Initialize));
}
__attribute__((naked)) void* NFS_THISCALL PushBack_44ac70(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8"
                 :: "i"(&SceneSourceEntries::Append));
}
__attribute__((naked)) void* FindNode_44ac30(const void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret"
                 :: "i"(&SceneSourceEntries::Find));
}
__attribute__((naked)) void* CreateAnimSceneData(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret"
                 :: "i"(&SceneSourceEntries::Create));
}
int LoaderAnimSceneData(void* chunk) { return AnimationSceneSources::Load(chunk); }
int UnloadSceneData_44acf0(unsigned* chunk) { return AnimationSceneSources::Unload(chunk); }
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044e470, nfs::anim::Construct_44e470);
NFS_DIAGNOSTIC_CODE(0x0044e470, nfs::anim::Construct_44e470);
NFS_BIND_CODE(0x0044e4d0, nfs::anim::CreateAnimSceneData);
NFS_DIAGNOSTIC_CODE(0x0044e4d0, nfs::anim::CreateAnimSceneData);
NFS_BIND_CODE(0x0044ac70, nfs::anim::PushBack_44ac70);
NFS_DIAGNOSTIC_CODE(0x0044ac70, nfs::anim::PushBack_44ac70);
NFS_BIND_CODE(0x0044ac30, nfs::anim::FindNode_44ac30);
NFS_DIAGNOSTIC_CODE(0x0044ac30, nfs::anim::FindNode_44ac30);
NFS_BIND_CODE(0x0044e530, nfs::anim::LoaderAnimSceneData);
NFS_DIAGNOSTIC_CODE(0x0044e530, nfs::anim::LoaderAnimSceneData);
NFS_BIND_CODE(0x0044acf0, nfs::anim::UnloadSceneData_44acf0);
NFS_DIAGNOSTIC_CODE(0x0044acf0, nfs::anim::UnloadSceneData_44acf0);
