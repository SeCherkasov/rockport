#include "game/anim/resources/animation_runtime.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct AnimationRuntimeEntries {
    static void Initialize(const volatile unsigned* capacity) {
        AnimationRuntime::InitializeArgument(capacity[0]);
    }
};
void Shutdown_4a8650() { AnimationRuntime::Shutdown(); }
}  // namespace nfs::anim

namespace nfs::audio {
__attribute__((naked)) void InitInternal_4a8600(unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret"
                 :: "i"(&anim::AnimationRuntimeEntries::Initialize));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004a8600, nfs::audio::InitInternal_4a8600);
NFS_DIAGNOSTIC_CODE(0x004a8600, nfs::audio::InitInternal_4a8600);
NFS_BIND_CODE(0x004a8650, nfs::anim::Shutdown_4a8650);
NFS_DIAGNOSTIC_CODE(0x004a8650, nfs::anim::Shutdown_4a8650);
