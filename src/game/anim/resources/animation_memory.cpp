#include "game/anim/resources/animation_memory.h"
#include "game/anim/resources/animation_runtime.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"

namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
void HeapFree(void* memory);
}  // namespace nfs::memory

namespace nfs::anim {
AnimationMemory::Allocate* AnimationMemory::SetAllocator(Allocate* callback) {
    *reinterpret_cast<Allocate* volatile*>(NFS_AT(bss_009117DC)) = callback;
    return callback;
}
AnimationMemory::Release* AnimationMemory::SetRelease(Release* callback) {
    *reinterpret_cast<Release* volatile*>(NFS_AT(bss_009117E0)) = callback;
    return callback;
}
void AnimationMemory::InitializeEngine() {
    SetAllocator(reinterpret_cast<Allocate*>(CodeAddress<unsigned>(0x00446320u)));
    SetRelease(&AnimationMemory::ReleaseForEngine);
    AnimationRuntime::Initialize(0xc800u);
}

__attribute__((naked)) void* AnimationMemory::AllocateForEngine(unsigned, unsigned) {
    // A value call would lose the observable original flags-cell store.
    asm volatile("movl $0,8(%%esp); jmp %P0" :: "i"(&memory::HeapAlloc));
}
__attribute__((naked)) void AnimationMemory::ReleaseForEngine(void*) {
    asm volatile("movl 4(%%esp),%%eax; push %%eax; call %P0; pop %%ecx; ret"
                 :: "i"(&memory::HeapFree));
}
}  // namespace nfs::anim
