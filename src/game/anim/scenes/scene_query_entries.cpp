#include "game/anim/legacy/canimscene.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SceneQueryEntries {
    static unsigned Active(const CAnimScene* scene) {
        return scene->HasActivePlayback() ? 1u : 0u;
    }
    static unsigned Pause(CAnimScene* scene) { return scene->PauseResult(); }
    static unsigned CopyTime(const CAnimScene* scene, const volatile unsigned* words,
                             unsigned* output) {
        return scene->CopyElapsedTimeArgument(words[0], *output);
    }
    static unsigned Name(CAnimScene* scene, const volatile unsigned* words) {
        return scene->GetNameArgument(words[0]);
    }
};

#define SCENE_WORD_ENTRY(name, helper, resultType) \
    __attribute__((naked)) resultType NFS_THISCALL name(void*) { \
        asm volatile("push %%ecx; push %%edx; push %%ecx; call %P0; add $4,%%esp; " \
                     "pop %%edx; pop %%ecx; ret" \
                     :: "i"(&SceneQueryEntries::helper)); \
    }
SCENE_WORD_ENTRY(NotZeroOrOne_447920, Active, int)
SCENE_WORD_ENTRY(SetOneIfTwo_44feb0, Pause, bool)
#undef SCENE_WORD_ENTRY

__attribute__((naked)) void NFS_THISCALL Fetch_447980(void*, unsigned*) {
    asm volatile("push %%edx; sub $4,%%esp; mov %%esp,%%edx; lea 12(%%esp),%%eax; "
                 "push %%edx; push %%eax; push %%ecx; call %P0; add $12,%%esp; "
                 "pop %%ecx; pop %%edx; ret $4"
                 :: "i"(&SceneQueryEntries::CopyTime));
}
__attribute__((naked)) unsigned NFS_THISCALL SceneName_4478b0(void*, char*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; "
                 "add $8,%%esp; ret $4" :: "i"(&SceneQueryEntries::Name));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00447920, nfs::anim::NotZeroOrOne_447920);
NFS_DIAGNOSTIC_CODE(0x00447920, nfs::anim::NotZeroOrOne_447920);
NFS_BIND_CODE(0x0044feb0, nfs::anim::SetOneIfTwo_44feb0);
NFS_DIAGNOSTIC_CODE(0x0044feb0, nfs::anim::SetOneIfTwo_44feb0);
NFS_BIND_CODE(0x00447980, nfs::anim::Fetch_447980);
NFS_DIAGNOSTIC_CODE(0x00447980, nfs::anim::Fetch_447980);
NFS_BIND_CODE(0x004478b0, nfs::anim::SceneName_4478b0);
NFS_DIAGNOSTIC_CODE(0x004478b0, nfs::anim::SceneName_4478b0);
