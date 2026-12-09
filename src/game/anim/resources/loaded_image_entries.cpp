#include "game/anim/resources/loaded_image.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::anim {
namespace {
unsigned HashImageName(const unsigned char* name) {
    return LoadedAnimationImage::SymbolBucket(reinterpret_cast<const char*>(name));
}
}  // namespace
NFS_TAKE_EDX_CDECL_R(0, unsigned, HashNameToByte_491500, (const unsigned char*), HashImageName)
struct LoadedImageEntries {
    static unsigned Find(LoadedAnimationImage* image, const volatile unsigned* name) {
        return image->FindArgument(name[0]);
    }
    static LoadedAnimationImage* Destroy(LoadedAnimationImage* image, const volatile unsigned char* flags) {
        return image->DestroyArgument(flags[0]);
    }
};
// Release callbacks precede the native flag read. Keep its original stack cell.
__attribute__((naked)) void* NFS_THISCALL Delete_491580(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4"
                 :: "i"(&LoadedImageEntries::Destroy));
}
}  // namespace nfs::anim

namespace nfs::audio {
// The original module register is EBX. ECX is saved by the original entry;
// forward the address of its name cell so later candidates observe it again.
NFS_TAKES_EBX_CDECL __attribute__((naked)) unsigned Lookup_491dd0(const char*) {
    asm volatile("push %%ecx; lea 8(%%esp),%%eax; push %%eax; push %%ebx; "
                 "call %P0; add $8,%%esp; pop %%ecx; ret"
                 :: "i"(&anim::LoadedImageEntries::Find));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x00491dd0, nfs::audio::Lookup_491dd0);
NFS_DIAGNOSTIC_CODE(0x00491dd0, nfs::audio::Lookup_491dd0);

NFS_BIND_CODE(0x00491500, nfs::anim::HashNameToByte_491500);
NFS_DIAGNOSTIC_CODE(0x00491500, nfs::anim::HashNameToByte_491500);

NFS_BIND_CODE(0x00491580, nfs::anim::Delete_491580);
NFS_DIAGNOSTIC_CODE(0x00491580, nfs::anim::Delete_491580);
