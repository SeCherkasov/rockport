#include "game/anim/resources/animation_memory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
namespace {
unsigned SetAllocationWord(unsigned callback) {
    return reinterpret_cast<unsigned>(AnimationMemory::SetAllocator(
        reinterpret_cast<AnimationMemory::Allocate*>(callback)));
}
unsigned SetReleaseWord(unsigned callback) {
    return reinterpret_cast<unsigned>(AnimationMemory::SetRelease(
        reinterpret_cast<AnimationMemory::Release*>(callback)));
}
}  // namespace

__attribute__((naked)) unsigned SetAllocator_491330(unsigned) {
    asm volatile("push %%ecx; push %%edx; pushl 12(%%esp); call %P0; "
                 "add $4,%%esp; pop %%edx; pop %%ecx; ret"
                 :: "i"(&SetAllocationWord));
}
__attribute__((naked)) unsigned SetRelease_491340(unsigned) {
    asm volatile("push %%ecx; push %%edx; pushl 12(%%esp); call %P0; "
                 "add $4,%%esp; pop %%edx; pop %%ecx; ret"
                 :: "i"(&SetReleaseWord));
}
__attribute__((naked)) void* MyEAGLMallocOverride(unsigned, unsigned) {
    asm volatile("jmp %P0" :: "i"(&AnimationMemory::AllocateForEngine));
}
void Register_446340() { AnimationMemory::InitializeEngine(); }
}  // namespace nfs::anim

NFS_BIND_CODE(0x00491330, nfs::anim::SetAllocator_491330);
NFS_DIAGNOSTIC_CODE(0x00491330, nfs::anim::SetAllocator_491330);
NFS_BIND_CODE(0x00491340, nfs::anim::SetRelease_491340);
NFS_DIAGNOSTIC_CODE(0x00491340, nfs::anim::SetRelease_491340);
NFS_BIND_CODE(0x00446300, nfs::anim::MyEAGLMallocOverride);
NFS_DIAGNOSTIC_CODE(0x00446300, nfs::anim::MyEAGLMallocOverride);
NFS_BIND_CODE(0x00446320, nfs::anim::MyEAGLMallocOverride);
NFS_DIAGNOSTIC_CODE(0x00446320, nfs::anim::MyEAGLMallocOverride);
NFS_BIND_CODE(0x00446330, nfs::anim::AnimationMemory::ReleaseForEngine);
NFS_DIAGNOSTIC_CODE(0x00446330, nfs::anim::AnimationMemory::ReleaseForEngine);
NFS_BIND_CODE(0x00446340, nfs::anim::Register_446340);
NFS_DIAGNOSTIC_CODE(0x00446340, nfs::anim::Register_446340);
