#include "game/anim/directory/directory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DirectoryLifecycleEntries {
    static void Deinitialize(WorldAnimInstanceDirectory* self, const volatile unsigned* words) {
        self->DeinitializeArguments(words);
    }
};
static void* InitializeDirectory(WorldAnimInstanceDirectory* self) { return self->Initialize(); }
__attribute__((naked)) void* NFS_THISCALL MakeFiveRings(void*) {
    asm volatile("push %%edx; push %%ecx; call %P0; add $4,%%esp; pop %%edx; lea 0x44(%%eax),%%ecx; xor %%cl,%%cl; ret" :: "i"(&InitializeDirectory));
}
void NFS_THISCALL Destroy_450490(void* self) { static_cast<WorldAnimInstanceDirectory*>(self)->Destroy(); }
__attribute__((naked)) void NFS_THISCALL DeInit_44efc0(void*, unsigned char, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&DirectoryLifecycleEntries::Deinitialize));
}
}  // namespace nfs::anim
namespace nfs::sweep06 {
void NFS_THISCALL WorldAnimInstanceDirectory_Init(void* self) {
    static_cast<anim::WorldAnimInstanceDirectory*>(self)->InitializePools();
}
}
NFS_BIND_CODE(0x00450450, nfs::anim::MakeFiveRings);
NFS_DIAGNOSTIC_CODE(0x00450450, nfs::anim::MakeFiveRings);
NFS_BIND_CODE(0x00450490, nfs::anim::Destroy_450490);
NFS_DIAGNOSTIC_CODE(0x00450490, nfs::anim::Destroy_450490);
NFS_BIND_CODE(0x0044d510, nfs::sweep06::WorldAnimInstanceDirectory_Init);
NFS_DIAGNOSTIC_CODE(0x0044d510, nfs::sweep06::WorldAnimInstanceDirectory_Init);
NFS_BIND_CODE(0x0044efc0, nfs::anim::DeInit_44efc0);
NFS_DIAGNOSTIC_CODE(0x0044efc0, nfs::anim::DeInit_44efc0);
