#include "game/anim/skeleton/skeleton.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct SkeletonEntries {
    static CAnimSkeleton* Delete(CAnimSkeleton* self, const volatile unsigned* word) { return self->DeleteArgument(*word); }
    static int LoadPayload(CAnimSkeleton* self, const volatile unsigned* words) { return self->LoadPayloadArguments(words); }
    static CAnimSkeleton* Find(const volatile unsigned* word) { return SkeletonRegistry::FindArgument(*word); }
    static int Unload(const volatile unsigned* word) { return SkeletonRegistry::UnloadArgument(*word); }
};
static CAnimSkeleton* InitializeSkeleton(CAnimSkeleton* self) { return self->Initialize(); }
__attribute__((naked)) CAnimSkeleton* NFS_THISCALL Skeleton_Initialize(void*) {
    asm volatile("push %%edx; push %%ecx; call %P0; add $4,%%esp; pop %%edx; xor %%ecx,%%ecx; ret" :: "i"(&InitializeSkeleton));
}
__attribute__((naked)) int NFS_THISCALL Skeleton_LoadPayload(void*, void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $8" :: "i"(&SkeletonEntries::LoadPayload));
}
void NFS_THISCALL Skeleton_Resolve(void* self) { static_cast<CAnimSkeleton*>(self)->Resolve(); }
void NFS_THISCALL Skeleton_Cleanup(void* self) { static_cast<CAnimSkeleton*>(self)->Cleanup(); }
__attribute__((naked)) CAnimSkeleton* NFS_THISCALL Skeleton_Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; push %%ecx; call %P0; add $8,%%esp; ret $4" :: "i"(&SkeletonEntries::Delete));
}
CAnimSkeleton* Skeleton_Allocate() { return SkeletonRegistry::Allocate(); }
void Skeleton_Release(void* self) { SkeletonRegistry::Release(static_cast<CAnimSkeleton*>(self)); }
__attribute__((naked)) CAnimSkeleton* Skeleton_Find(unsigned) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret" :: "i"(&SkeletonEntries::Find));
}
int Skeleton_Load(void* chunk) { return SkeletonRegistry::Load(chunk); }
__attribute__((naked)) int Skeleton_Unload(void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret" :: "i"(&SkeletonEntries::Unload));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044b1c0, nfs::anim::Skeleton_Initialize);
NFS_DIAGNOSTIC_CODE(0x0044b1c0, nfs::anim::Skeleton_Initialize);
NFS_BIND_CODE(0x0044b1f0, nfs::anim::Skeleton_LoadPayload);
NFS_DIAGNOSTIC_CODE(0x0044b1f0, nfs::anim::Skeleton_LoadPayload);
NFS_BIND_CODE(0x00447bd0, nfs::anim::Skeleton_Resolve);
NFS_DIAGNOSTIC_CODE(0x00447bd0, nfs::anim::Skeleton_Resolve);
NFS_BIND_CODE(0x0044b240, nfs::anim::Skeleton_Cleanup);
NFS_DIAGNOSTIC_CODE(0x0044b240, nfs::anim::Skeleton_Cleanup);
NFS_BIND_CODE(0x0044b360, nfs::anim::Skeleton_Delete);
NFS_DIAGNOSTIC_CODE(0x0044b360, nfs::anim::Skeleton_Delete);
NFS_BIND_CODE(0x00447b40, nfs::anim::Skeleton_Allocate);
NFS_DIAGNOSTIC_CODE(0x00447b40, nfs::anim::Skeleton_Allocate);
NFS_BIND_CODE(0x00447b80, nfs::anim::Skeleton_Release);
NFS_DIAGNOSTIC_CODE(0x00447b80, nfs::anim::Skeleton_Release);
NFS_BIND_CODE(0x0044b280, nfs::anim::Skeleton_Find);
NFS_DIAGNOSTIC_CODE(0x0044b280, nfs::anim::Skeleton_Find);
NFS_BIND_CODE(0x0044b2c0, nfs::anim::Skeleton_Load);
NFS_DIAGNOSTIC_CODE(0x0044b2c0, nfs::anim::Skeleton_Load);
NFS_BIND_CODE(0x0044d130, nfs::anim::Skeleton_Unload);
NFS_DIAGNOSTIC_CODE(0x0044d130, nfs::anim::Skeleton_Unload);
