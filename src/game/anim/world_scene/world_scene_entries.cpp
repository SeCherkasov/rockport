#include "game/anim/world_scene/world_scene.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct WorldSceneEntries {
    __attribute__((naked, noipa))
    static CAnimWorldScene* NFS_THISCALL DeleteFromStack(CAnimWorldScene*, unsigned) {
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4"
                     :: "i"(&Delete));
    }
    static CAnimWorldScene* Delete(CAnimWorldScene* scene, const volatile unsigned* words) {
        return scene->DeleteArgument(words[0]);
    }
    static WorldSceneTree* Owner(CAnimWorldScene* scene, const volatile unsigned* words) {
        return scene->FindOwnerArgument(*reinterpret_cast<const void* const volatile*>(words));
    }
    static WorldSceneTree* Key(CAnimWorldScene* scene, const volatile unsigned* words) {
        return scene->FindKeyArgument(words[0]);
    }
    static void Time(CAnimWorldScene* scene, const volatile unsigned* words) { scene->UpdateTimeArgument(words[0]); }
    static void* Actor(CAnimWorldScene* scene, const volatile unsigned* words) {
        return scene->FindActorArgument(*reinterpret_cast<const volatile int*>(words));
    }
    static WorldSceneTree* Instantiate(CAnimWorldScene* scene, const volatile unsigned* words) {
        return scene->InstantiateArgument(*reinterpret_cast<void* const volatile*>(words));
    }
};
void* NFS_THISCALL Construct_44d1b0(void* self) { return static_cast<CAnimWorldScene*>(self)->Initialize(); }
void NFS_THISCALL Destroy_44d210(void* self) { static_cast<CAnimWorldScene*>(self)->Destroy(); }
void NFS_THISCALL ClearAll_44b3a0(void* self) { static_cast<CAnimWorldScene*>(self)->Clear(); }
void NFS_THISCALL WalkNothing_44d260(void* self, [[maybe_unused]] void* unused) {
    static_cast<CAnimWorldScene*>(self)->WalkMembers();
}
#define WORLD_ENTRY(result, name, parameter, helper) \
    __attribute__((naked)) result NFS_THISCALL name(void*, parameter) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4" \
                     :: "i"(&WorldSceneEntries::helper)); \
    }
WORLD_ENTRY(void*, FindByOwner_44b3e0, const void*, Owner)
WORLD_ENTRY(void*, FindByField0c_44b430, const void*, Key)
WORLD_ENTRY(void*, CAnimWorldScene_InstantiateAnimTree, void*, Instantiate)
#undef WORLD_ENTRY
}  // namespace nfs::anim
namespace nfs::dead {
#define WORLD_RETAIN_ECX(result, name, parameter, helper) \
    __attribute__((naked)) result NFS_THISCALL name(void*, parameter) { \
        asm volatile("push %%ecx\n\tlea 8(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tpop %%ecx\n\tret $4" \
                     :: "i"(&nfs::anim::WorldSceneEntries::helper)); \
    }
WORLD_RETAIN_ECX(void, UpdateTime_44b470, unsigned, Time)
WORLD_RETAIN_ECX(unsigned char*, FindActor_44b4f0, int, Actor)
#undef WORLD_RETAIN_ECX
}  // namespace nfs::dead
NFS_BIND_CODE(0x0044d1b0, nfs::anim::Construct_44d1b0);
NFS_DIAGNOSTIC_CODE(0x0044d1b0, nfs::anim::Construct_44d1b0);
NFS_BIND_CODE(0x0044d210, nfs::anim::Destroy_44d210);
NFS_DIAGNOSTIC_CODE(0x0044d210, nfs::anim::Destroy_44d210);
NFS_BIND_CODE(0x0044b3a0, nfs::anim::ClearAll_44b3a0);
NFS_DIAGNOSTIC_CODE(0x0044b3a0, nfs::anim::ClearAll_44b3a0);
NFS_BIND_CODE(0x0044d260, nfs::anim::WalkNothing_44d260);
NFS_DIAGNOSTIC_CODE(0x0044d260, nfs::anim::WalkNothing_44d260);
NFS_BIND_CODE(0x0044b3e0, nfs::anim::FindByOwner_44b3e0);
NFS_DIAGNOSTIC_CODE(0x0044b3e0, nfs::anim::FindByOwner_44b3e0);
NFS_BIND_CODE(0x0044b430, nfs::anim::FindByField0c_44b430);
NFS_DIAGNOSTIC_CODE(0x0044b430, nfs::anim::FindByField0c_44b430);
NFS_BIND_CODE(0x0044b470, nfs::dead::UpdateTime_44b470);
NFS_DIAGNOSTIC_CODE(0x0044b470, nfs::dead::UpdateTime_44b470);
NFS_BIND_CODE(0x0044b4f0, nfs::dead::FindActor_44b4f0);
NFS_DIAGNOSTIC_CODE(0x0044b4f0, nfs::dead::FindActor_44b4f0);
NFS_BIND_CODE(0x0044fff0, nfs::anim::CAnimWorldScene_InstantiateAnimTree);
NFS_DIAGNOSTIC_CODE(0x0044fff0, nfs::anim::CAnimWorldScene_InstantiateAnimTree);
NFS_BIND_CODE(0x0044ea80, nfs::anim::WorldSceneEntries::DeleteFromStack);
NFS_DIAGNOSTIC_CODE(0x0044ea80, nfs::anim::WorldSceneEntries::DeleteFromStack);
