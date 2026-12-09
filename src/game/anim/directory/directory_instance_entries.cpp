#include "game/anim/directory/directory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DirectoryInstanceEntries {
    static void Add(WorldAnimInstanceDirectory* directory, void* const volatile& value) {
        directory->AddInstanceArgument(value);
    }
    static unsigned Prepare(WorldAnimInstanceDirectory* directory,
                            const void* const volatile& key, void* output) {
        return directory->PrepareDefinitionRemoval(key,
            *static_cast<WorldAnimInstanceDirectory::DefinitionDispatch*>(output));
    }
};
__attribute__((naked)) void NFS_THISCALL AddInstance_44eea0(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
        :: "i"(&DirectoryInstanceEntries::Add));
}
void NFS_THISCALL WorldAnimInstanceDirectory_RemoveAndDeleteAllInstanceEntries(void* self) {
    static_cast<WorldAnimInstanceDirectory*>(self)->RemoveAllInstanceEntries();
}
__attribute__((naked)) void NFS_THISCALL RemoveAndDestroy_44bf30(void*, const void*) {
    // Two result words are below the original frame; the deleting argument stays put.
    asm volatile(
        "sub $8,%%esp\n\t"
        "lea 12(%%esp),%%eax\n\t"
        "mov %%esp,%%edx\n\t"
        "push %%edx; push %%eax; push %%ecx\n\t"
        "call %P0\n\t"
        "add $12,%%esp\n\t"
        "test %%eax,%%eax\n\t"
        "jz 1f\n\t"
        "mov (%%esp),%%ecx\n\t"
        "mov 4(%%esp),%%eax\n\t"
        "add $8,%%esp\n\t"
        "movl $1,4(%%esp)\n\t"
        "jmp *(%%eax)\n\t"
        "1: add $8,%%esp; ret $4"
        :: "i"(&DirectoryInstanceEntries::Prepare));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044eea0, nfs::anim::AddInstance_44eea0);
NFS_DIAGNOSTIC_CODE(0x0044eea0, nfs::anim::AddInstance_44eea0);
NFS_BIND_CODE(0x0044ee40, nfs::anim::WorldAnimInstanceDirectory_RemoveAndDeleteAllInstanceEntries);
NFS_DIAGNOSTIC_CODE(0x0044ee40, nfs::anim::WorldAnimInstanceDirectory_RemoveAndDeleteAllInstanceEntries);
NFS_BIND_CODE(0x0044bf30, nfs::anim::RemoveAndDestroy_44bf30);
NFS_DIAGNOSTIC_CODE(0x0044bf30, nfs::anim::RemoveAndDestroy_44bf30);
