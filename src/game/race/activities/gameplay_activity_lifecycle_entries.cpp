#include "game/race/activities/gameplay_activity.h"

#include "core/hook.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/original.h"

namespace nfs::attrib {
void* NFS_THISCALL ConstructActivity_5f9ba0(void* self, const void* description) {
    return static_cast<race::GameplayActivity*>(self)->Initialize(
        static_cast<const unsigned*>(description));
}
void* NFS_THISCALL ConstructActivity_5f9c30(void* self, const void* source) {
    return static_cast<race::GameplayActivity*>(self)->InitializeCopy(
        static_cast<CollectionHandle*>(const_cast<void*>(source)));
}
void NFS_THISCALL Activate_5f9480(void* self) {
    static_cast<race::GameplayActivity*>(self)->Activate();
}
}
namespace nfs::race {
// The second slot in the GManager Temp table has a full-word default.
__attribute__((naked, noipa)) unsigned NFS_THISCALL GameplayActivityDefaultSlot1(const GameplayActivity*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

void NFS_THISCALL Destroy_5f7c10(void* self) {
    static_cast<GameplayActivity*>(self)->Destroy();
}
}

NFS_BIND_CODE(0x005f9ba0, nfs::attrib::ConstructActivity_5f9ba0);
NFS_DIAGNOSTIC_CODE(0x005f9ba0, nfs::attrib::ConstructActivity_5f9ba0);
NFS_BIND_CODE(0x005f9c30, nfs::attrib::ConstructActivity_5f9c30);
NFS_DIAGNOSTIC_CODE(0x005f9c30, nfs::attrib::ConstructActivity_5f9c30);
NFS_BIND_CODE(0x005f9480, nfs::attrib::Activate_5f9480);
NFS_DIAGNOSTIC_CODE(0x005f9480, nfs::attrib::Activate_5f9480);
NFS_BIND_CODE(0x005f7c10, nfs::race::Destroy_5f7c10);
NFS_DIAGNOSTIC_CODE(0x005f7c10, nfs::race::Destroy_5f7c10);
NFS_BIND_CODE(0x005f8a90, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayActivity>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005f8a90, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayActivity>::DeleteEntry);

NFS_BIND_CODE(0x005f7cf0, nfs::race::GameplayActivityDefaultSlot1);
NFS_DIAGNOSTIC_CODE(0x005f7cf0, nfs::race::GameplayActivityDefaultSlot1);
