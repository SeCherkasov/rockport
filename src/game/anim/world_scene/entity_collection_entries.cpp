#include "game/anim/world_scene/entity_collection.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct EntityCollectionEntries {
    static void* FindFlags(AnimationEntityCollection* collection, const volatile unsigned* word) {
        return collection->FindByFlagsArgument(*word);
    }
    static long double Duration(AnimationEntityCollection* collection) {
        return collection->LongestPlaybackDuration();
    }
};
__attribute__((naked)) void* NFS_THISCALL FindById_44a1f0(void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\tadd $8,%%esp\n\tret $4"
                 :: "i"(&EntityCollectionEntries::FindFlags));
}
void* NFS_THISCALL FindByName_44b130(void* self, const char* name) {
    return static_cast<AnimationEntityCollection*>(self)->FindByModelName(name);
}
__attribute__((naked)) long double NFS_THISCALL LongestProgress_44a340(void*) {
    asm volatile("push %%ecx\n\tpush %%ecx\n\tcall %P0\n\tadd $4,%%esp\n\tpop %%ecx\n\tret"
                 :: "i"(&EntityCollectionEntries::Duration));
}
}  // namespace nfs::anim
NFS_BIND_CODE(0x0044a1f0, nfs::anim::FindById_44a1f0);
NFS_DIAGNOSTIC_CODE(0x0044a1f0, nfs::anim::FindById_44a1f0);
NFS_BIND_CODE(0x0044b130, nfs::anim::FindByName_44b130);
NFS_DIAGNOSTIC_CODE(0x0044b130, nfs::anim::FindByName_44b130);
NFS_BIND_CODE(0x0044a340, nfs::anim::LongestProgress_44a340);
NFS_DIAGNOSTIC_CODE(0x0044a340, nfs::anim::LongestProgress_44a340);
