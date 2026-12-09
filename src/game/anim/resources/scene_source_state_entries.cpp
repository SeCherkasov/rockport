#include "game/anim/resources/scene_sources.h"
#include "game/memory/scalar_deleting_storage.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SceneSourceStateEntries {
    static void Key(const AnimationSceneSource* self, void* registers) {
        self->ReadKey(*static_cast<AnimationSceneSource::EntryRegisters*>(registers));
    }
    static void Destroy(AnimationSceneSource* self, void* registers) {
        self->DestroyEntries(*static_cast<AnimationSceneSource::EntryRegisters*>(registers));
    }
};

// Scratch holds EAX/ECX/EDX; the latter two begin with the incoming values.
#define SOURCE_RESULT_ENTRY(name, helper, resultType) \
    __attribute__((naked)) resultType NFS_THISCALL name(void*) { \
        asm volatile("push %%edx; push %%ecx; sub $4,%%esp; mov %%esp,%%eax; " \
                     "push %%eax; push %%ecx; call %P0; add $8,%%esp; " \
                     "pop %%eax; pop %%ecx; pop %%edx; ret" \
                     :: "i"(&SceneSourceStateEntries::helper)); \
    }
SOURCE_RESULT_ENTRY(LoadIndirect_447880, Key, unsigned)
SOURCE_RESULT_ENTRY(Destroy_44e4a0, Destroy, void)
#undef SOURCE_RESULT_ENTRY
}  // namespace nfs::anim

NFS_BIND_CODE(0x00447880, nfs::anim::LoadIndirect_447880);
NFS_DIAGNOSTIC_CODE(0x00447880, nfs::anim::LoadIndirect_447880);
NFS_BIND_CODE(0x00447890, nfs::anim::LoadIndirect_447880);
NFS_DIAGNOSTIC_CODE(0x00447890, nfs::anim::LoadIndirect_447880);
NFS_BIND_CODE(0x0044e4a0, nfs::anim::Destroy_44e4a0);
NFS_DIAGNOSTIC_CODE(0x0044e4a0, nfs::anim::Destroy_44e4a0);

NFS_BIND_CODE(0x0044fb90,
    nfs::memory::DeleteOwnedStorage<0x0044fb90, &nfs::anim::Destroy_44e4a0>);
NFS_DIAGNOSTIC_CODE(0x0044fb90,
    nfs::memory::DeleteOwnedStorage<0x0044fb90, &nfs::anim::Destroy_44e4a0>);
