#include "game/anim/resources/dynamic_loader.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct DynamicLoaderEntries {
    static DynamicAnimationLoader* Initialize(DynamicAnimationLoader* self, const volatile unsigned* words) { return self->InitializeArguments(words); }
    static DynamicAnimationLoader* InitializeDeferred(DynamicAnimationLoader* self, const volatile unsigned* words) { return self->InitializeDeferredArguments(words); }
    static bool FindNextSymbol(DynamicAnimationLoader* self, const volatile unsigned* words) { return self->FindNextSymbolArguments(words); }
    static bool FindNextAddress(DynamicAnimationLoader* self, const volatile unsigned* words) { return self->FindNextAddressArguments(words); }
};
__attribute__((naked)) bool NFS_THISCALL EAGL4_DynamicLoader_GetNextSymbol(void*, const char*, int*, void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $12" :: "i"(&DynamicLoaderEntries::FindNextSymbol));
}
__attribute__((naked)) bool NFS_THISCALL NextAddr_491f50(void*, void*, void*, unsigned*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $12" :: "i"(&DynamicLoaderEntries::FindNextAddress));
}
}  // namespace nfs::anim
namespace nfs::audio {
__attribute__((naked)) void* NFS_THISCALL Construct_4a91a0(void*, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $12" :: "i"(&nfs::anim::DynamicLoaderEntries::Initialize));
}
__attribute__((naked)) void* NFS_THISCALL Construct_4a91f0(void*, unsigned, unsigned, unsigned, unsigned char, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $20" :: "i"(&nfs::anim::DynamicLoaderEntries::InitializeDeferred));
}
void NFS_THISCALL Destroy_4a9250(void* self) { static_cast<nfs::anim::DynamicAnimationLoader*>(self)->Cleanup(); }
}  // namespace nfs::audio
namespace nfs::anim {
void NFS_THISCALL RunConstructors_4a20b0(void* self) {
    static_cast<DynamicAnimationLoader*>(self)->RunConstructors();
}
void NFS_THISCALL RunDestructors_4915e0(void* self) {
    static_cast<DynamicAnimationLoader*>(self)->RunDestructors();
}
}  // namespace nfs::anim
namespace nfs::sweep24 {
void NFS_THISCALL UnlinkAndFree_4a2030(void* self) {
    static_cast<nfs::anim::DynamicAnimationLoader*>(self)->ReleaseImage();
}
}  // namespace nfs::sweep24
NFS_BIND_CODE(0x004a20b0, nfs::anim::RunConstructors_4a20b0);
NFS_DIAGNOSTIC_CODE(0x004a20b0, nfs::anim::RunConstructors_4a20b0);
NFS_BIND_CODE(0x004915e0, nfs::anim::RunDestructors_4915e0);
NFS_DIAGNOSTIC_CODE(0x004915e0, nfs::anim::RunDestructors_4915e0);
NFS_BIND_CODE(0x004a2030, nfs::sweep24::UnlinkAndFree_4a2030);
NFS_DIAGNOSTIC_CODE(0x004a2030, nfs::sweep24::UnlinkAndFree_4a2030);
NFS_BIND_CODE(0x00491e90, nfs::anim::EAGL4_DynamicLoader_GetNextSymbol);
NFS_DIAGNOSTIC_CODE(0x00491e90, nfs::anim::EAGL4_DynamicLoader_GetNextSymbol);
NFS_BIND_CODE(0x00491f50, nfs::anim::NextAddr_491f50);
NFS_DIAGNOSTIC_CODE(0x00491f50, nfs::anim::NextAddr_491f50);
NFS_BIND_CODE(0x004a91a0, nfs::audio::Construct_4a91a0);
NFS_DIAGNOSTIC_CODE(0x004a91a0, nfs::audio::Construct_4a91a0);
NFS_BIND_CODE(0x004a91f0, nfs::audio::Construct_4a91f0);
NFS_DIAGNOSTIC_CODE(0x004a91f0, nfs::audio::Construct_4a91f0);
NFS_BIND_CODE(0x004a9250, nfs::audio::Destroy_4a9250);
NFS_DIAGNOSTIC_CODE(0x004a9250, nfs::audio::Destroy_4a9250);
